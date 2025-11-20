cmake_minimum_required(VERSION 2.8.3)
project(forklift_control)

find_package(catkin REQUIRED COMPONENTS
  roscpp
  std_msgs
  sensor_msgs
  geometry_msgs
  visualization_msgs
  jarvis_msgs
)

find_package(Boost REQUIRED COMPONENTS system thread)

catkin_package(
  INCLUDE_DIRS include
  CATKIN_DEPENDS roscpp std_msgs sensor_msgs geometry_msgs visualization_msgs jarvis_msgs
  DEPENDS Boost
)

###########
## Build ##
###########

include_directories(
  include
  ${catkin_INCLUDE_DIRS}
  ${Boost_INCLUDE_DIRS}
)

add_executable(fork_control_node src/fork_control_node.cpp)
add_dependencies(fork_control_node ${catkin_EXPORTED_TARGETS})
target_link_libraries(fork_control_node 
  ${catkin_LIBRARIES}
  ${Boost_LIBRARIES}
)

add_executable(steering_adapter_node src/steering_adapter_node.cpp)
add_dependencies(steering_adapter_node ${catkin_EXPORTED_TARGETS})
target_link_libraries(steering_adapter_node 
  ${catkin_LIBRARIES}
  ${Boost_LIBRARIES}
)

#############
## Install ##
#############

install(TARGETS fork_control_node steering_adapter_node
  ARCHIVE DESTINATION ${CATKIN_PACKAGE_LIB_DESTINATION}
  LIBRARY DESTINATION ${CATKIN_PACKAGE_LIB_DESTINATION}
  RUNTIME DESTINATION ${CATKIN_PACKAGE_BIN_DESTINATION}
)

install(DIRECTORY launch config
  DESTINATION ${CATKIN_PACKAGE_SHARE_DESTINATION}
)

install(DIRECTORY include/${PROJECT_NAME}/
  DESTINATION ${CATKIN_PACKAGE_INCLUDE_DESTINATION}
)

