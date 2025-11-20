# Forklift Control

This package provides control systems for the Forklift robot, including steering, driving, and fork lifting control.

## Features

- Integrated fork control for material handling operations
- Twist multiplexer for managing multiple velocity command sources
- Keyboard teleoperation support
- Real-time fork status monitoring
- Visualization support for RViz

## Nodes

### fork_control_node

Controls the forklift's lifting mechanism.

**Subscribed Topics:**
- `fork/command` (`std_msgs/Float64`): Target fork height in meters

**Published Topics:**
- `cmd_fork` (`geometry_msgs/Point`): Fork command to Gazebo (z component)
- `fork/state` (`sensor_msgs/JointState`): Current fork joint state
- `fork/status` (`std_msgs/String`): Fork status (LOW, HIGH, MOVING_UP, MOVING_DOWN, SUPPORT_LEGS)
- `fork/visualization_marker` (`visualization_msgs/Marker`): Visualization marker for RViz

**Parameters:**
- `~visualize` (bool, default: true): Enable visualization markers
- `~lift_threshold` (double, default: 0.05): Height threshold for "high" position (m)
- `~fork_max_speed` (double, default: 0.04): Maximum fork speed (m/s)
- `~heartbeat_rate` (double, default: 0.1): Status publishing rate (s)
- `~update_rate` (int, default: 10): Interpolation update rate (Hz)

## Usage

### Basic Control Launch

```bash
# Launch control system
roslaunch forklift_control control.launch

# Launch fork control
roslaunch forklift_control fork_control.launch
```

### Teleoperation

```bash
# Launch keyboard teleoperation
roslaunch forklift_control teleop.launch
```

Keyboard controls:
- `i` / `k`: Forward / Backward
- `j` / `l`: Turn left / Turn right
- `u` / `o`: Forward-left / Forward-right
- `m` / `.`: Backward-left / Backward-right
- `q` / `z`: Increase / Decrease speed
- `space`: Stop

### Fork Control API

#### Command Fork Movement

```bash
# Lift fork to 0.2 meters (HIGH position)
rostopic pub /fork/command std_msgs/Float64 "data: 0.2"

# Lower fork to ground level (LOW position)
rostopic pub /fork/command std_msgs/Float64 "data: 0.0"

# Activate support legs (negative height)
rostopic pub /fork/command std_msgs/Float64 "data: -0.05"
```

#### Monitor Fork Status

```bash
# View current fork status
rostopic echo /fork/status

# View fork joint state
rostopic echo /fork/state
```

#### Python Example

```python
#!/usr/bin/env python
import rospy
from std_msgs.msg import Float64, String

class ForkController:
    def __init__(self):
        rospy.init_node('fork_controller_example')
        
        self.fork_pub = rospy.Publisher('/fork/command', Float64, queue_size=10)
        self.status_sub = rospy.Subscriber('/fork/status', String, self.status_callback)
        
        self.current_status = "UNKNOWN"
        
    def status_callback(self, msg):
        self.current_status = msg.data
        rospy.loginfo("Fork status: %s", self.current_status)
    
    def lift_fork(self, height):
        """Lift fork to specified height in meters"""
        msg = Float64()
        msg.data = height
        self.fork_pub.publish(msg)
        rospy.loginfo("Commanding fork to height: %.2f m", height)
    
    def wait_for_status(self, target_status, timeout=10.0):
        """Wait until fork reaches target status"""
        rate = rospy.Rate(10)
        start_time = rospy.Time.now()
        
        while not rospy.is_shutdown():
            if self.current_status == target_status:
                return True
            
            if (rospy.Time.now() - start_time).to_sec() > timeout:
                rospy.logwarn("Timeout waiting for status: %s", target_status)
                return False
            
            rate.sleep()
        
        return False

if __name__ == '__main__':
    try:
        controller = ForkController()
        rospy.sleep(1.0)  # Wait for connections
        
        # Lift fork
        controller.lift_fork(0.3)
        controller.wait_for_status("HIGH")
        
        rospy.sleep(2.0)
        
        # Lower fork
        controller.lift_fork(0.0)
        controller.wait_for_status("LOW")
        
    except rospy.ROSInterruptException:
        pass
```

#### C++ Example

```cpp
#include <ros/ros.h>
#include <std_msgs/Float64.h>
#include <std_msgs/String.h>

class ForkController {
private:
    ros::NodeHandle nh_;
    ros::Publisher fork_pub_;
    ros::Subscriber status_sub_;
    std::string current_status_;

public:
    ForkController() : current_status_("UNKNOWN") {
        fork_pub_ = nh_.advertise<std_msgs::Float64>("/fork/command", 10);
        status_sub_ = nh_.subscribe("/fork/status", 10, &ForkController::statusCallback, this);
    }
    
    void statusCallback(const std_msgs::String::ConstPtr& msg) {
        current_status_ = msg->data;
        ROS_INFO("Fork status: %s", current_status_.c_str());
    }
    
    void liftFork(double height) {
        std_msgs::Float64 msg;
        msg.data = height;
        fork_pub_.publish(msg);
        ROS_INFO("Commanding fork to height: %.2f m", height);
    }
};

int main(int argc, char** argv) {
    ros::init(argc, argv, "fork_controller_example");
    
    ForkController controller;
    ros::Duration(1.0).sleep();
    
    // Lift fork
    controller.liftFork(0.3);
    ros::Duration(3.0).sleep();
    
    // Lower fork
    controller.liftFork(0.0);
    
    ros::spin();
    return 0;
}
```

## Fork Status States

- **UNKNOWN**: Initial state, fork position unknown
- **LOW**: Fork at ground level (height ≈ 0)
- **HIGH**: Fork raised above threshold (height > 0.05 m)
- **MOVING_UP**: Fork is currently moving upward
- **MOVING_DOWN**: Fork is currently moving downward
- **SUPPORT_LEGS**: Support legs activated (height < -0.01 m)

## Configuration Files

### control.yaml
Steering and drive control parameters.

### fork_control.yaml
Fork control parameters including speed limits and thresholds.

### twist_mux.yaml
Velocity command multiplexer configuration for managing multiple control sources.

## Topics

### Subscribed
- `fork/command` (`std_msgs/Float64`): Fork height command
- `cmd_vel` (various sources via twist_mux): Velocity commands

### Published
- `cmd_fork` (`geometry_msgs/Point`): Fork command to Gazebo
- `fork/state` (`sensor_msgs/JointState`): Fork joint state
- `fork/status` (`std_msgs/String`): Fork status
- `fork/visualization_marker` (`visualization_msgs/Marker`): Visualization
- `odom` (`nav_msgs/Odometry`): Odometry (from Gazebo plugin)

## Dependencies

- `roscpp`
- `std_msgs`
- `sensor_msgs`
- `geometry_msgs`
- `visualization_msgs`
- `twist_mux`
- `teleop_twist_keyboard`
- `controller_manager`

## Notes

- Fork movement is smoothly interpolated to avoid sudden jumps
- Multiple velocity command sources are managed via twist_mux
- Fork status is published at regular intervals (heartbeat)
- Visualization markers show fork position in RViz
- The fork control is designed to work with Gazebo's fork_lifter plugin

