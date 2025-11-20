cmake_minimum_required(VERSION 3.0.2)
project(forklift_test)

add_compile_options(-std=c++11)

find_package(catkin REQUIRED COMPONENTS
  roscpp
  std_msgs
  geometry_msgs
  jarvis_msgs
)

catkin_package(
  INCLUDE_DIRS include
  CATKIN_DEPENDS roscpp std_msgs geometry_msgs jarvis_msgs
)

include_directories(
  include
  ${catkin_INCLUDE_DIRS}
)

# 键盘控制器节点
add_executable(keyboard_controller_node 
  src/keyboard_controller.cpp
  src/keyboard_controller_node.cpp
)
target_link_libraries(keyboard_controller_node ${catkin_LIBRARIES})

# 安装
install(TARGETS keyboard_controller_node
  RUNTIME DESTINATION ${CATKIN_PACKAGE_BIN_DESTINATION}
)

install(DIRECTORY launch config rviz worlds
  DESTINATION ${CATKIN_PACKAGE_SHARE_DESTINATION}
  USE_SOURCE_PERMISSIONS
)

