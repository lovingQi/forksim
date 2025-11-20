cmake_minimum_required(VERSION 3.5.1)
project(jarvis_msgs)

find_package(catkin REQUIRED COMPONENTS
		std_msgs
		geometry_msgs
		message_generation
		)

################################################
## Declare ROS messages, services and actions ##
################################################

# Generate messages in the 'msg' folder
add_message_files(
		FILES
		CmdData.msg
		Cmd.msg
		Fault.msg
		Info.msg
		Odom.msg
		OdomSteer.msg
		OdomFlt.msg
		Sonar.msg
		Vel.msg
		VelSteer.msg
		VelFlt.msg
		VelSingleSteer.msg
		Clearance.msg
		FollowVel.msg
		Json.msg
		imu.msg
		LocInit.msg
		LocResult.msg
		Map.msg
		PlanPath.msg
		Param.msg
		Test.msg
        	Turning.msg
		Clean.msg
		CleanRes.msg
		Clean2.msg
		CleanRes2.msg
		Rotate.msg
		RotateRes.msg
		VelAckerman.msg
		MotorAckerman.msg
 		FollowVelAck.msg
		Motor.msg
		RobotStatus.msg
		Steer.msg
		CameraCmd.msg
		CameraResult.msg
		WheelCmps.msg
)

add_service_files(
  FILES
  RecordBag.srv
  GetTagId.srv
  JsonCmdSrv.srv
)

# Generate added messages and services with any dependencies listed here
generate_messages(
		DEPENDENCIES
		std_msgs
		geometry_msgs
)

###################################
## catkin specific configuration ##
###################################
catkin_package(
		CATKIN_DEPENDS
		message_runtime
)
