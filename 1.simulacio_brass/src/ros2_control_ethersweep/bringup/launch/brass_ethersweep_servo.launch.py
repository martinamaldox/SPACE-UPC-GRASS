from launch import LaunchDescription
from launch.actions import RegisterEventHandler
from launch.actions import TimerAction
from launch.event_handlers import OnProcessExit
from launch.substitutions import Command, FindExecutable, PathJoinSubstitution

from launch_ros.actions import Node
from launch_ros.substitutions import FindPackageShare

from moveit_configs_utils import MoveItConfigsBuilder
import os
from ament_index_python.packages import get_package_share_directory

from launch_ros.actions import ComposableNodeContainer
from launch_ros.descriptions import ComposableNode
from launch.actions import TimerAction
import yaml

def load_file(package_name, file_path):
    package_path = get_package_share_directory(package_name)
    absolute_file_path = os.path.join(package_path, file_path)
    try:
        with open(absolute_file_path, "r") as file:
            return file.read()
    except EnvironmentError:  # parent of IOError, OSError *and* WindowsError where available
        print(f"Error al cargar el archivo: {absolute_file_path}")
        return None


def load_yaml(package_name, file_path):
    package_path = get_package_share_directory(package_name)
    absolute_file_path = os.path.join(package_path, file_path)
    try:
        with open(absolute_file_path, "r") as file:
            return yaml.safe_load(file)
    except EnvironmentError:  # parent of IOError, OSError *and* WindowsError where available
        print(f"Error al cargar el archivo YAML: {absolute_file_path}")
        return None


def generate_launch_description():
    moveit_config = (
        MoveItConfigsBuilder("brass")
        .robot_description(file_path="config/brass_erc.urdf.xacro")
        .robot_description_semantic(file_path="config/brass_erc.srdf")
        .trajectory_execution(file_path="config/moveit_controllers.yaml")
        .robot_description_kinematics(file_path="config/kinematics.yaml")
        .planning_pipelines(
            pipelines=["ompl", "chomp", "pilz_industrial_motion_planner"]
        )
        .to_moveit_configs()
    )

    # Carga los parámetros del servo
    servo_yaml = load_yaml("ros2_control_ethersweep", "servo_config.yaml")
    if not servo_yaml:
        raise RuntimeError("No se pudo cargar el archivo servo_config.yaml.")
        
    #COMPROBAR SI HACE ALGO ÚTIL

    servo_params = {"moveit_servo": servo_yaml}

    # Inicia el nodo move_group
    #necesari
    move_group_node = Node(
        package="moveit_ros_move_group",
        executable="move_group",
        output="screen",
        parameters=[moveit_config.to_dict()],
        arguments=["--ros-args", "--log-level", "info"],
    )

	#necesari
    rviz_base = os.path.join(
            get_package_share_directory("brass_moveit_config"), "config"
        )
    rviz_full_config = os.path.join(rviz_base, "moveit_def.rviz")
    
    rviz_node = Node(
        package="rviz2",
        executable="rviz2",
        name="rviz2",
        output="log",
        arguments=["-d", rviz_full_config],
        parameters=[
            moveit_config.robot_description,
            moveit_config.robot_description_semantic,
            moveit_config.planning_pipelines,
            moveit_config.robot_description_kinematics,
        ],
    )

    # ros2_control hardware 
    #necesari
    ros2_controllers_path = os.path.join(
        get_package_share_directory("brass_moveit_config"),
        "config",
        "ros2_controllers.yaml",
    )

    ros2_control_node = Node(
        package="controller_manager",
        executable="ros2_control_node",
        parameters=[ros2_controllers_path],
        remappings=[
            ("/controller_manager/robot_description", "/robot_description"),
        ],
        output="screen",
        #prefix=['xterm -e gdb -ex run --args']
    )

    joint_state_broadcaster_spawner = TimerAction(
    period=0.0,  # Espera 0.0 segundos para asegurar que ros2_control_node está listo
    actions=[
        Node(
            package="controller_manager",
            executable="spawner",
            arguments=["joint_state_broadcaster", "--controller-manager", "/controller_manager"],
            output="screen",
        )
    ],
)

    arm_controller_spawner = TimerAction(
    period=0.0,
    actions=[
        Node(
        package="controller_manager",
        executable="spawner",
        arguments=["arm_controller", "-c", "/controller_manager"],
    )
    ],
    )
    

    container = ComposableNodeContainer(
        name="moveit_servo_demo_container",
        namespace="nodo_compuesto",
        package="rclcpp_components",
        executable="component_container_mt",
        composable_node_descriptions=[
        #necessari
            ComposableNode(
                package="robot_state_publisher",
                plugin="robot_state_publisher::RobotStatePublisher",
                name="robot_state_publisher",
                parameters=[moveit_config.robot_description],
            ),            
            #necesari
            ComposableNode(
                package="moveit_servo",
                plugin="moveit_servo::JoyToServoPub",
                name="controller_to_servo_node",
            ),
            ComposableNode(
                package="joy",
                plugin="joy::Joy",
                name="joy_node",
            ),
        ],
        output="screen",
    )
    #necesari
    servo_node = Node(
        package="moveit_servo",
        executable="servo_node_main",
        parameters=[
            servo_params,
            moveit_config.robot_description,
            moveit_config.robot_description_semantic,
            moveit_config.robot_description_kinematics,
        ],
        output="screen",
    )

    nodes = [
        rviz_node,
        move_group_node,
        ros2_control_node,
        joint_state_broadcaster_spawner,
        arm_controller_spawner,
        servo_node,
        container,
    ]

    return LaunchDescription(nodes)

