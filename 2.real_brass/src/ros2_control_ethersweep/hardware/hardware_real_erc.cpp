/*FALTARIA SEBRE DE QUINA MANERA FAREM EL TRACTAMENT DE LES VELOCITAT I POSICIONS, A LA VEGADA QUE HI HA QUE 
ELIMINAR AQUEST RETARD QUE PRESENTA EL PROJECTE DE 15-16 SEGONS*/

#include <hardware_interface/system_interface.hpp>
#include <hardware_interface/types/hardware_interface_type_values.hpp>
#include <trajectory_msgs/msg/joint_trajectory.hpp>
#include <rclcpp/rclcpp.hpp>
#include <pluginlib/class_list_macros.hpp>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <vector>
#include <string>
#include <nlohmann/json.hpp>
#include <mutex>
#include <memory>
#include <rclcpp/rclcpp.hpp>
#include <trajectory_msgs/msg/joint_trajectory.hpp>


namespace ros2_control_ethersweep
{

class RobotSystem : public hardware_interface::SystemInterface
{
public:
  RobotSystem() = default;
  ~RobotSystem() override
  {
    // Cierra los sockets al destruir el objeto
    for (int sock : tx_sockets_) if (sock >= 0) close(sock);
  }

  hardware_interface::CallbackReturn on_init(const hardware_interface::HardwareInfo & info) override;
  hardware_interface::return_type read(const rclcpp::Time &, const rclcpp::Duration &) override;
  // ENVIAR COMANDOS DEL ROS2_CONTROL A LOS MOTORES CON LAS IPS
  hardware_interface::return_type write(const rclcpp::Time & time, const rclcpp::Duration & period) override;
  // === AÑADE AQUÍ LOS MÉTODOS DE EXPORTACIÓN DE INTERFACES ===
  std::vector<hardware_interface::StateInterface> export_state_interfaces() override;
  std::vector<hardware_interface::CommandInterface> export_command_interfaces() override;
  //=== FIN DE LOS MÉTODOS DE EXPORTACIÓN DE INTEFACES ===
  

private:
  hardware_interface::HardwareInfo info_;
  std::vector<double> hw_positions_;
  std::vector<double> hw_velocities_;
  std::vector<double> hw_position_commands_;   
  std::vector<double> hw_velocity_commands_;   
  std::vector<int> tx_sockets_;
  //PER DISMINUIR LA FRECUENCIA DE MISSATJES PER NO SATURAR EL ETHERSWEEP
  size_t write_counter_ = 0;
  size_t write_downsample_ = 100; // Enviar solo cada 10 ciclos (si update_rate=100Hz, envía a 10Hz)
  //prova 
  std::shared_ptr<rclcpp::Node> traj_node_;
  rclcpp::Subscription<trajectory_msgs::msg::JointTrajectory>::SharedPtr traj_sub_;
  std::vector<double> traj_positions_;
  std::vector<double> traj_velocities_;
  std::mutex traj_mutex_;
};


hardware_interface::CallbackReturn RobotSystem::on_init(const hardware_interface::HardwareInfo & info) {

  info_ = info;
  //INICIALIZAMOS LOS VECTORES SEGUN LOS JOINTS DETECTADOS 
  if (hardware_interface::SystemInterface::on_init(info) != hardware_interface::CallbackReturn::SUCCESS) {
      return hardware_interface::CallbackReturn::ERROR;
  }
  size_t num_joints = info.joints.size();
  hw_positions_.resize(num_joints, 0.0);
  hw_velocities_.resize(num_joints, 0.0);
  hw_position_commands_.resize(num_joints, 0.0);
  hw_velocity_commands_.resize(num_joints, 0.0);
  //ENS SUSCRIBIM AL TOPIC ARM_CONTROLLER/JOINT_TRAJECTORY 
  traj_positions_.resize(hw_position_commands_.size(), 0.0);
  traj_velocities_.resize(hw_velocity_commands_.size(), 0.0);

  traj_node_ = std::make_shared<rclcpp::Node>("traj_listener_node");
  traj_sub_ = traj_node_->create_subscription<trajectory_msgs::msg::JointTrajectory>(
    "/arm_controller/joint_trajectory", 10,
    [this](const trajectory_msgs::msg::JointTrajectory::SharedPtr msg) {
      if (!msg->points.empty()) {
        std::lock_guard<std::mutex> lock(traj_mutex_);
        const auto& point = msg->points.back();
        for (size_t i = 0; i < std::min(traj_positions_.size(), point.positions.size()); ++i) {
          traj_positions_[i] = point.positions[i];
        }
        for (size_t i = 0; i < std::min(traj_velocities_.size(), point.velocities.size()); ++i) {
          traj_velocities_[i] = point.velocities[i];
        }
      }
    }
  );
  // Lanza el spin en un hilo aparte
  std::thread([node = traj_node_]() { rclcpp::spin(node); }).detach();
 
  return hardware_interface::CallbackReturn::SUCCESS;
}

hardware_interface::return_type RobotSystem::read(const rclcpp::Time &, const rclcpp::Duration &) {
  std::lock_guard<std::mutex> lock(traj_mutex_);
  for (size_t i = 0; i < hw_positions_.size(); ++i) {
    hw_positions_[i] = traj_positions_[i];
    hw_velocities_[i] = traj_velocities_[i];
  }
  return hardware_interface::return_type::OK;
}

hardware_interface::return_type RobotSystem::write(const rclcpp::Time &, const rclcpp::Duration &) {
  std::vector<std::string> motor_ips = {
    "192.168.3.30", 
    "192.168.3.31", 
    "192.168.3.32", 
    "192.168.3.33", 
    "192.168.3.34"
  };
  int puerto_destino = 8888;

  const std::vector<double> REDUCTION_RATIOS = {30.0, 1.5 * 44.4, 36.9, 21.11, 12.555};
  const std::vector<double> MOTOR_DIRECCTIONS = {-1.0, -1.0, -1.0, -1.0, 1.0};


  //PER A MANTENIR UNA FRECUENCIA DE ENVIAR A 10HZ, TENGUENT EN COMPTE EL DOCUMENT ROS2_CONTROLLERS.YAML
  write_counter_++;
  if (write_counter_ < write_downsample_) {
    return hardware_interface::return_type::OK;
  }
  write_counter_ = 0;

  int nom = 30;

  for (size_t i = 0; i < hw_position_commands_.size(); ++i) {
    //consideram el 0.034 com a posició màxima, mentres que feim una conversió normal a la velocitat
    double pos_cmd_scaled = (traj_positions_[i] / 0.034) * 360.0;

    // Escala o adapta los comandos si es necesario
    int pos_cmd = pos_cmd_scaled* REDUCTION_RATIOS[i] * MOTOR_DIRECCTIONS[i];// RANG DE RADIANS (-0.034,0.034)
    int vel_cmd = traj_velocities_[i]*4000;                             // RANG DE VELOCITATS (-1,1)

    if(vel_cmd<0){vel_cmd= -vel_cmd;}


    //ENVIA PER SA TERMINAL ES MISSATGES DE COMANDOS DE POSICIÓ I VELOCITAT PER A CADA MOTOR
    RCLCPP_INFO(rclcpp::get_logger("RobotSystem"),
    "articulacio %d: pos_cmd = %d, vel_cmd = %d",
    nom, pos_cmd , vel_cmd);

    // Crea el mensaje JSON en el mismo formato que el ejemplo del gamepad
    nlohmann::json mensaje_json = {
        {"mode", 4},
        {"degrees", pos_cmd}, //ara es un int a vore si no "vibra" 
        {"speed", vel_cmd},   
        {"stepmode", 32},
        {"hold", 1}
    };
    std::string mensaje = mensaje_json.dump();

    // Crea el socket UDP
    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0) {
        std::cerr << "Error al crear el socket" << std::endl;
        continue;
    }

    // Configura la dirección de destino
    sockaddr_in addr_destino;
    addr_destino.sin_family = AF_INET;
    addr_destino.sin_port = htons(puerto_destino);
    inet_pton(AF_INET, motor_ips[i].c_str(), &addr_destino.sin_addr);

    // Envía el mensaje
    ssize_t enviado = sendto(sock, mensaje.c_str(), mensaje.size(), 0,
                             (sockaddr*)&addr_destino, sizeof(addr_destino));
    if (enviado < 0) {
        std::cerr << "Error al enviar el mensaje" << std::endl;
    }

    close(sock);
    nom++;
}

  return hardware_interface::return_type::OK;
}

std::vector<hardware_interface::StateInterface> RobotSystem::export_state_interfaces() {
  std::vector<hardware_interface::StateInterface> state_interfaces;
    for (size_t i = 0; i < hw_positions_.size(); ++i) {
      state_interfaces.emplace_back(info_.joints[i].name, hardware_interface::HW_IF_POSITION, &hw_positions_[i]);
      state_interfaces.emplace_back(info_.joints[i].name, hardware_interface::HW_IF_VELOCITY, &hw_velocities_[i]);
    }
    return state_interfaces;
}

std::vector<hardware_interface::CommandInterface> RobotSystem::export_command_interfaces() {
  std::vector<hardware_interface::CommandInterface> command_interfaces;
  for (size_t i = 0; i < hw_position_commands_.size(); ++i) {
    command_interfaces.emplace_back(info_.joints[i].name, hardware_interface::HW_IF_POSITION, &hw_position_commands_[i]);
    command_interfaces.emplace_back(info_.joints[i].name, hardware_interface::HW_IF_VELOCITY, &hw_velocity_commands_[i]);
  }
  return command_interfaces;
}

} // namespace ros2_control_ethersweep

PLUGINLIB_EXPORT_CLASS(ros2_control_ethersweep::RobotSystem, hardware_interface::SystemInterface)
