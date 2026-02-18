cmake_minimum_required(VERSION 3.16)
project(ros2_control_ethersweep LANGUAGES CXX)

if(CMAKE_CXX_COMPILER_ID MATCHES "(GNU|Clang)")
  add_compile_options(-Wall -Wextra)
endif()

# find dependencies
set(HW_IF_INCLUDE_DEPENDS
  pluginlib
  rcpputils
  hardware_interface
  jsoncpp
)
set(REF_GEN_INCLUDE_DEPENDS
  kdl_parser
  rclcpp
  trajectory_msgs
)
set(CONTROLLER_INCLUDE_DEPENDS
  pluginlib
  rcpputils
  controller_interface
  realtime_tools
  trajectory_msgs
)

find_package(ament_cmake REQUIRED)
foreach(Dependency IN ITEMS ${HW_IF_INCLUDE_DEPENDS})
  find_package(${Dependency} REQUIRED)
endforeach()
foreach(Dependency IN ITEMS ${REF_GEN_INCLUDE_DEPENDS})
  find_package(${Dependency} REQUIRED)
endforeach()
foreach(Dependency IN ITEMS ${CONTROLLER_INCLUDE_DEPENDS})
  find_package(${Dependency} REQUIRED)
endforeach()

install(
  DIRECTORY bringup/launch bringup/config
  DESTINATION share/ros2_control_ethersweep
)

install(FILES servo_config.yaml
  DESTINATION share/ros2_control_ethersweep
)

# ...existing code...

add_library(ros2_control_ethersweep SHARED
  hardware/hardware_real_erc.cpp
  hardware/resposta_feedback.cpp
 #hardware/hardware_.cpp
  #...otros archivos fuente si los tienes...
)

add_executable(resposta_feedback hardware/resposta_feedback.cpp)
ament_target_dependencies(resposta_feedback rclcpp sensor_msgs)
target_link_libraries(resposta_feedback nlohmann_json::nlohmann_json)

install(TARGETS
  resposta_feedback
  DESTINATION lib/${PROJECT_NAME}
)

find_package(nlohmann_json REQUIRED)

ament_target_dependencies(ros2_control_ethersweep
  ${HW_IF_INCLUDE_DEPENDS}
  ${REF_GEN_INCLUDE_DEPENDS}
  ${CONTROLLER_INCLUDE_DEPENDS}
)

#target_link_libraries(hardware_ nlohmann_json::nlohmann_json)

install(TARGETS ros2_control_ethersweep
  ARCHIVE DESTINATION lib
  LIBRARY DESTINATION lib
  RUNTIME DESTINATION bin
)

pluginlib_export_plugin_description_file(hardware_interface ros2_control_ethersweep.xml)
pluginlib_export_plugin_description_file(controller_interface ros2_control_ethersweep.xml)

ament_export_dependencies(${HW_IF_INCLUDE_DEPENDS} ${REF_GEN_INCLUDE_DEPENDS} ${CONTROLLER_INCLUDE_DEPENDS})
ament_package()
