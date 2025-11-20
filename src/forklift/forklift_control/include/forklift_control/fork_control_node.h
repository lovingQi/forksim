#ifndef FORKLIFT_FORK_CONTROL_NODE_H
#define FORKLIFT_FORK_CONTROL_NODE_H

#include <ros/ros.h>
#include <std_msgs/Float64.h>
#include <std_msgs/String.h>
#include <sensor_msgs/JointState.h>
#include <geometry_msgs/Point.h>
#include <visualization_msgs/Marker.h>
#include <boost/thread/mutex.hpp>

namespace forklift_control {

class ForkControlNode {
public:
    // Fork status constants
    static const std::string STATUS_UNKNOWN;
    static const std::string STATUS_LOW;
    static const std::string STATUS_HIGH;
    static const std::string STATUS_MOVING_UP;
    static const std::string STATUS_MOVING_DOWN;
    static const std::string STATUS_SUPPORT_LEGS;

    ForkControlNode(ros::NodeHandle& nh, ros::NodeHandle& private_nh);
    ~ForkControlNode();

private:
    // ROS node handles
    ros::NodeHandle nh_;
    ros::NodeHandle private_nh_;

    // Publishers
    ros::Publisher fork_cmd_pub_;        // Publishes to Gazebo
    ros::Publisher fork_state_pub_;      // Publishes joint state
    ros::Publisher fork_status_pub_;     // Publishes status string
    ros::Publisher marker_pub_;          // Visualization markers

    // Subscribers
    ros::Subscriber fork_command_sub_;   // Receives fork commands

    // Timer
    ros::Timer heartbeat_timer_;

    // Parameters
    bool visualize_;
    double lift_threshold_;
    double fork_max_speed_;
    double heartbeat_rate_;
    int update_rate_;

    // State variables
    std::string current_status_;
    double current_position_z_;
    boost::mutex state_mutex_;

    // Callback functions
    void forkCommandCallback(const std_msgs::Float64::ConstPtr& msg);
    void publishHeartbeat(const ros::TimerEvent& event);

    // Helper functions
    void sendInterpolatedCommands(double current, double target);
    void publishState();
    void publishVisualization();
    void updateStatus(const std::string& status);
};

} // namespace forklift_control

#endif // FORKLIFT_FORK_CONTROL_NODE_H

