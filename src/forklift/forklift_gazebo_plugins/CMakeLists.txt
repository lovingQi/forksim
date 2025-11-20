cmake_minimum_required(VERSION 2.8.3)
project(forklift_gazebo_plugins)

add_definitions(-std=c++11)

find_package(catkin REQUIRED COMPONENTS
  gazebo_ros
  gazebo_msgs
  roscpp
  std_msgs
  geometry_msgs
  nav_msgs
  tf
  gazebo_plugins
  jarvis_msgs
)

find_package(gazebo REQUIRED)
find_package(Boost REQUIRED COMPONENTS thread)

catkin_package(
  INCLUDE_DIRS include
  LIBRARIES gazebo_ros_steer_drive gazebo_ros_fork_lifter
  CATKIN_DEPENDS gazebo_ros gazebo_msgs roscpp std_msgs geometry_msgs nav_msgs tf jarvis_msgs
  DEPENDS Boost
)

###########
## Build ##
###########

include_directories(
  include
  ${Boost_INCLUDE_DIR}
  ${catkin_INCLUDE_DIRS}
  ${GAZEBO_INCLUDE_DIRS}
)

link_directories(${GAZEBO_LIBRARY_DIRS})

# Steer drive plugin
add_library(gazebo_ros_steer_drive src/gazebo_ros_steer_drive.cpp)
target_link_libraries(gazebo_ros_steer_drive 
  ${GAZEBO_LIBRARIES} 
  ${Boost_LIBRARIES} 
  ${catkin_LIBRARIES}
)

# Fork lifter plugin
add_library(gazebo_ros_fork_lifter src/gazebo_ros_fork_lifter.cpp)
target_link_libraries(gazebo_ros_fork_lifter 
  ${GAZEBO_LIBRARIES} 
  ${Boost_LIBRARIES} 
  ${catkin_LIBRARIES}
)

#############
## Install ##
#############

install(TARGETS 
  gazebo_ros_steer_drive
  gazebo_ros_fork_lifter
  ARCHIVE DESTINATION ${CATKIN_PACKAGE_LIB_DESTINATION}
  LIBRARY DESTINATION ${CATKIN_PACKAGE_LIB_DESTINATION}
  RUNTIME DESTINATION ${CATKIN_PACKAGE_BIN_DESTINATION}
)

install(DIRECTORY include/${PROJECT_NAME}/
  DESTINATION ${CATKIN_PACKAGE_INCLUDE_DESTINATION}
)

