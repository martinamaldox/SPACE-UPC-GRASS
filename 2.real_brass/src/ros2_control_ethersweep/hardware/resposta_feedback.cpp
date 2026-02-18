#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/joint_state.hpp>
#include <nlohmann/json.hpp>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <thread>
#include <vector>
#include <string>

/*FALTARIA FER PROVES DE FEEDBACK POSTERIOR A LA IMPLEMENTACIÓ DE HARDWARE DES ETHERSWEEPS*/


using std::placeholders::_1;

const std::string UDP_IP = "192.168.3.109"; //IP DE ORDINADOR O PORTATIL PERSONAL
const std::vector<int> UDP_PORTS = {2000, 2001, 2002, 2003, 2004}; //UN PORT PER A CADA ETHERSWEEP
const std::vector<std::string> MOTOR_IPS = {
    "192.168.3.30", 
    "192.168.3.31", 
    "192.168.3.32", 
    "192.168.3.33", 
    "192.168.3.34"
};

const int MOTOR_PORT = 8888; //PORT DE MISSATGE DELS MOTORS
const std::vector<double> REDUCTION_RATIOS = {30.0, 1.5 * 44.4, 36.9, 21.11, 12.555}; //REDUCTORES DES MOTORS 
const std::vector<double> MOTOR_DIRECCTIONS = {-1.0, -1.0, -1.0, -1.0, 1.0}; // DIRECCIONS DE CADA MOTOR 

class JointStatePublisher : public rclcpp::Node {
public:
    JointStatePublisher()
    : Node("resposta_hardware")
    {
        publisher_ = this->create_publisher<sensor_msgs::msg::JointState>("joint_states", 10);
        udp_thread_ = std::thread(&JointStatePublisher::udp_listener, this);
        RCLCPP_INFO(this->get_logger(), "Nodo resposta_feedback.cpp inicializado correctamente.");

        // Timer para enviar feedback cada 0.1s (100ms)
        timer_ = this->create_wall_timer(
            std::chrono::milliseconds(100),
            std::bind(&JointStatePublisher::send_feedback_request, this)
        );
    }

    ~JointStatePublisher() {
        running_ = false;
        if (udp_thread_.joinable()) udp_thread_.join();
    }

private:
    rclcpp::Publisher<sensor_msgs::msg::JointState>::SharedPtr publisher_;
    std::thread udp_thread_;
    bool running_ = true;
    rclcpp::TimerBase::SharedPtr timer_; // <-- Añade esto
    
    //ENVIA UN PRIMER MISSATGE ALS MOTORS PER A QUE ENVIIN FEEDBACK
    void send_feedback_request() {
        size_t n = std::min(MOTOR_IPS.size(), UDP_PORTS.size());
        for (size_t i = 0; i < n; ++i) {
            nlohmann::json j;
            j["mode"] = 5;
            j["ip"] = UDP_IP;
            j["port"] = UDP_PORTS[i];
            std::string message = j.dump();

            int sock = socket(AF_INET, SOCK_DGRAM, 0);
            if (sock < 0) continue;
            sockaddr_in addr;
            addr.sin_family = AF_INET;
            addr.sin_port = htons(MOTOR_PORT);
            inet_pton(AF_INET, MOTOR_IPS[i].c_str(), &addr.sin_addr);
            sendto(sock, message.c_str(), message.size(), 0, (sockaddr*)&addr, sizeof(addr));
            close(sock);
        }
    }

    //ES DEDICA A ESCOLTAR ELS PORTA QUE TENIM DECLARATS A UDP_PORTS (ON ENVIARÁN FEEDBACK ELS MOTORS)
    void udp_listener() {
        // Escucha en todos los puertos UDP_PORTS
        std::vector<int> socks;
        for (int port : UDP_PORTS) {
            int sock = socket(AF_INET, SOCK_DGRAM, 0);
            if (sock < 0) continue;
            sockaddr_in addr;
            addr.sin_family = AF_INET;
            addr.sin_port = htons(port);
            inet_pton(AF_INET, UDP_IP.c_str(), &addr.sin_addr);
            if (bind(sock, (sockaddr*)&addr, sizeof(addr)) < 0) {
                close(sock);
                continue;
            }
            socks.push_back(sock);
            RCLCPP_INFO(this->get_logger(), "Escuchando UDP en %s:%d", UDP_IP.c_str(), port);
        }

        fd_set readfds;
        while (rclcpp::ok() && running_) {
            FD_ZERO(&readfds);
            int maxfd = -1;
            for (int sock : socks) {
                FD_SET(sock, &readfds);
                if (sock > maxfd) maxfd = sock;
            }
            timeval tv; tv.tv_sec = 0; tv.tv_usec = 500000; // 0.5s timeout
            int activity = select(maxfd + 1, &readfds, nullptr, nullptr, &tv);
            if (activity > 0) {
                for (size_t sock_idx = 0; sock_idx < socks.size(); ++sock_idx) {
                    int sock = socks[sock_idx];
                    if (FD_ISSET(sock, &readfds)) {
                        char buffer[1024] = {0};
                        sockaddr_in sender_addr;
                        socklen_t addrlen = sizeof(sender_addr);
                        ssize_t len = recvfrom(sock, buffer, sizeof(buffer) - 1, 0,
                                              (sockaddr*)&sender_addr, &addrlen);
                        if (len > 0) {
                            buffer[len] = '\0';
                            try {
                                std::string msg_text(buffer);
                                RCLCPP_INFO(this->get_logger(), "Mensaje recibido: %s", msg_text.c_str());
                                auto msg_dict = nlohmann::json::parse(msg_text);

                                if (msg_dict.contains("position") && msg_dict.contains("name")) {
                                    auto joint_msg = sensor_msgs::msg::JointState();
                                    joint_msg.header.stamp = this->now();

                                    joint_msg.name = msg_dict["name"].get<std::vector<std::string>>();
                                    joint_msg.position = msg_dict["position"].get<std::vector<double>>();
                                    if (sock_idx < joint_msg.position.size()) {
                                        joint_msg.position[sock_idx]*=MOTOR_DIRECCTIONS[sock_idx]*REDUCTION_RATIOS[sock_idx];// modificar posició segons 
                                    }
                                    if (msg_dict.contains("velocity"))
                                        joint_msg.velocity = msg_dict["velocity"].get<std::vector<double>>();
                                    if (msg_dict.contains("effort"))
                                        joint_msg.effort = msg_dict["effort"].get<std::vector<double>>();
                                    publisher_->publish(joint_msg);
                                    RCLCPP_INFO(this->get_logger(), "Publicado: posición[0]=%f", joint_msg.position.empty() ? 0.0 : joint_msg.position[0]);
                                } else {
                                    RCLCPP_INFO(this->get_logger(), "Feedback recibido: %s", msg_text.c_str());
                                }
                            } catch (const std::exception& e) {
                                RCLCPP_ERROR(this->get_logger(), "Error procesando mensaje UDP: %s", e.what());
                            }
                        }
                    }
                }
            }
        }
        for (int sock : socks) close(sock);
    }
};

int main(int argc, char* argv[]) {
    rclcpp::init(argc, argv);
    auto node = std::make_shared<JointStatePublisher>();
    rclcpp::spin(node);
    rclcpp::shutdown();
    return 0;
}