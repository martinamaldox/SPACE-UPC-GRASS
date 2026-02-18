import os
import yaml
from launch import LaunchDescription, actions
from launch_ros.actions import Node
from launch.substitutions import LaunchConfiguration
import launch.conditions
from ament_index_python.packages import get_package_share_directory  # Add this import

def generate_launch_description():

    # Ruta del URDF
    urdf_path = os.path.join(
        get_package_share_directory('brass_erc'),
        'urdf',
        'brass_erc.urdf'
    )
    with open(urdf_path, 'r') as infp:
        robot_description_content = infp.read()

    # Ruta del SRDF
    srdf_path = os.path.join(
        get_package_share_directory('moveit_configuration'),
        'config',
        'brass_erc.srdf'
    )
    with open(srdf_path, 'r') as srfp:
        robot_description_semantic_content = srfp.read()

    # Cargar parámetros necesarios para inicializar el robot correctamente
    moveit_config_pkg = get_package_share_directory('moveit_configuration')
    
    # Cargar cada YAML como un diccionario
    with open(os.path.join(moveit_config_pkg, 'config', 'kinematics.yaml'), 'r') as f:
        kinematics_yaml = yaml.safe_load(f)

    #with open(os.path.join(moveit_config_pkg, 'config', 'ompl_planning.yaml'), 'r') as f:
    #    ompl_yaml = yaml.safe_load(f)

    with open(os.path.join(moveit_config_pkg, 'config', 'joint_limits.yaml'), 'r') as f:
        joint_limits_yaml = yaml.safe_load(f)

    #with open(os.path.join(moveit_config_pkg, 'config', 'planning_pipeline_config.yaml'), 'r') as f:
    #    planning_pipeline_yaml = yaml.safe_load(f)

    # Nodes
    robot_state_publisher_node = Node(
        package='robot_state_publisher',
        executable='robot_state_publisher',
        name='robot_state_publisher',
        output='screen',
        parameters=[{'robot_description': robot_description_content}]
    )

    joint_state_publisher_node = Node(
        package='joint_state_publisher',
        executable='joint_state_publisher',
        name='joint_state_publisher',
        condition=launch.conditions.UnlessCondition(LaunchConfiguration('gui'))
    )

    joint_state_publisher_gui_node = Node(
        package='joint_state_publisher_gui',
        executable='joint_state_publisher_gui',
        name='joint_state_publisher_gui',
        condition=launch.conditions.IfCondition(LaunchConfiguration('gui'))
    )

    rviz_node = Node(
        package='rviz2',
        executable='rviz2',
        name='rviz2',
        output='screen',
        parameters=[
            {'robot_description': robot_description_content},
            {'robot_description_semantic': robot_description_semantic_content},
            kinematics_yaml,
            #ompl_yaml,
            joint_limits_yaml,
            ##planning_pipeline_yaml
        ]
    )
    
    move_group_node = Node(
        package='moveit_ros_move_group',
        executable='move_group',
        output='screen',
        parameters=[
            {'robot_description': robot_description_content},
            {'robot_description_semantic': robot_description_semantic_content},
            kinematics_yaml,
            #ompl_yaml,
            joint_limits_yaml,
            #planning_pipeline_yaml
        ]
    )

    # Return the launch description
    return LaunchDescription([
        actions.DeclareLaunchArgument(
            name='gui',
            default_value='True',
            description='Flag to enable joint_state_publisher_gui'
        ),
        joint_state_publisher_node,
        joint_state_publisher_gui_node,
        robot_state_publisher_node,
        move_group_node,  # Use 'move_group_node' instead of 'move_group'
        rviz_node
    ])

