#include "forklift_control/fork_control_node.h"
#include <cmath>

namespace forklift_control {

// Status constants
const std::string ForkControlNode::STATUS_UNKNOWN = "UNKNOWN";
const std::string ForkControlNode::STATUS_LOW = "LOW";
const std::string ForkControlNode::STATUS_HIGH = "HIGH";
const std::string ForkControlNode::STATUS_MOVING_UP = "MOVING_UP";
const std::string ForkControlNode::STATUS_MOVING_DOWN = "MOVING_DOWN";
const std::string ForkControlNode::STATUS_SUPPORT_LEGS = "SUPPORT_LEGS";

ForkControlNode::ForkControlNode(ros::NodeHandle& nh, ros::NodeHandle& private_nh)
    : nh_(nh), private_nh_(private_nh), current_status_(STATUS_UNKNOWN), current_position_z_(0.0)
{
    // Load parameters
    private_nh_.param<bool>("visualize", visualize_, true);
    private_nh_.param<double>("lift_threshold", lift_threshold_, 0.05);
    private_nh_.param<double>("fork_max_speed", fork_max_speed_, 0.04);
    private_nh_.param<double>("heartbeat_rate", heartbeat_rate_, 0.1);
    private_nh_.param<int>("update_rate", update_rate_, 10);

    // Setup publishers
    fork_cmd_pub_ = nh_.advertise<geometry_msgs::Point>("cmd_fork", 10);
    fork_state_pub_ = nh_.advertise<sensor_msgs::JointState>("fork/state", 10);
    fork_status_pub_ = nh_.advertise<std_msgs::String>("fork/status", 10);
    
    if (visualize_) {
        ROS_INFO("[ForkControl]: Visualization enabled");
        marker_pub_ = nh_.advertise<visualization_msgs::Marker>("fork/visualization_marker", 10);
    }

    // Setup subscribers
    fork_command_sub_ = nh_.subscribe("fork/command", 1, 
                                      &ForkControlNode::forkCommandCallback, this);

    // Setup timer
    heartbeat_timer_ = nh_.createTimer(ros::Duration(heartbeat_rate_), 
                                       &ForkControlNode::publishHeartbeat, this);

    ROS_INFO("[ForkControl]: Fork control node initialized");
    ROS_INFO("[ForkControl]:   - lift_threshold: %.3f m", lift_threshold_);
    ROS_INFO("[ForkControl]:   - fork_max_speed: %.3f m/s", fork_max_speed_);
    ROS_INFO("[ForkControl]:   - update_rate: %d Hz", update_rate_);
}

ForkControlNode::~ForkControlNode() {
    ROS_INFO("[ForkControl]: Fork control node shutting down");
}

void ForkControlNode::forkCommandCallback(const std_msgs::Float64::ConstPtr& msg) {
    double target_height = msg->data;
    
    ROS_INFO("[ForkControl]: Received fork command: %.3f m", target_height);

    boost::mutex::scoped_lock lock(state_mutex_);
    double current_pos = current_position_z_;
    lock.unlock();

    // Determine target status
    if (target_height > lift_threshold_) {
        // Lift the forks high
        ROS_INFO("[ForkControl]: Moving forks to HIGH position");
        if (current_status_ != STATUS_HIGH) {
            updateStatus(STATUS_MOVING_UP);
            sendInterpolatedCommands(current_pos, target_height);
            updateStatus(STATUS_HIGH);
            
            lock.lock();
            current_position_z_ = target_height;
            lock.unlock();
        }
    } 
    else if (target_height < -0.01) {
        // Activate support legs
        ROS_INFO("[ForkControl]: Activating support legs");
        if (current_status_ != STATUS_SUPPORT_LEGS) {
            updateStatus(STATUS_MOVING_DOWN);
            sendInterpolatedCommands(current_pos, target_height);
            updateStatus(STATUS_SUPPORT_LEGS);
            
            lock.lock();
            current_position_z_ = target_height;
            lock.unlock();
        }
    }
    else {
        // Lower the forks to normal position
        ROS_INFO("[ForkControl]: Moving forks to LOW position");
        if (current_status_ != STATUS_LOW) {
            updateStatus(STATUS_MOVING_DOWN);
            sendInterpolatedCommands(current_pos, target_height);
            updateStatus(STATUS_LOW);
            
            lock.lock();
            current_position_z_ = target_height;
            lock.unlock();
        }
    }
}

void ForkControlNode::sendInterpolatedCommands(double current, double target) {
    ros::Rate rate(update_rate_);
    
    double distance = std::fabs(target - current);
    double time_to_move = distance / fork_max_speed_;
    int steps = static_cast<int>(time_to_move * update_rate_);
    
    if (steps < 1) steps = 1;
    
    double increment = (target - current) / static_cast<double>(steps);
    
    geometry_msgs::Point cmd;
    cmd.x = 0.0;
    cmd.y = 0.0;
    
    for (int i = 0; i <= steps; ++i) {
        cmd.z = current + increment * i;
        fork_cmd_pub_.publish(cmd);
        
        ROS_DEBUG("[ForkControl]: Sending fork command z: %.3f", cmd.z);
        
        rate.sleep();
    }
    
    // Ensure final position is reached
    cmd.z = target;
    fork_cmd_pub_.publish(cmd);
}

void ForkControlNode::publishHeartbeat(const ros::TimerEvent& event) {
    publishState();
    
    if (visualize_) {
        publishVisualization();
    }
}

void ForkControlNode::publishState() {
    boost::mutex::scoped_lock lock(state_mutex_);
    
    // Publish joint state
    sensor_msgs::JointState joint_state;
    joint_state.header.stamp = ros::Time::now();
    joint_state.name.push_back("fork_joint");
    joint_state.position.push_back(current_position_z_);
    joint_state.velocity.push_back(0.0);
    joint_state.effort.push_back(0.0);
    fork_state_pub_.publish(joint_state);
    
    // Publish status
    std_msgs::String status_msg;
    status_msg.data = current_status_;
    fork_status_pub_.publish(status_msg);
}

void ForkControlNode::publishVisualization() {
    visualization_msgs::Marker marker;
    marker.header.frame_id = "base_link";
    marker.header.stamp = ros::Time::now();
    marker.ns = "fork_position";
    marker.id = 0;
    marker.type = visualization_msgs::Marker::CUBE;
    marker.action = visualization_msgs::Marker::ADD;
    
    boost::mutex::scoped_lock lock(state_mutex_);
    marker.pose.position.x = 0.18;
    marker.pose.position.y = 0.0;
    marker.pose.position.z = current_position_z_;
    lock.unlock();
    
    marker.pose.orientation.w = 1.0;
    marker.scale.x = 0.8;
    marker.scale.y = 0.4;
    marker.scale.z = 0.02;
    
    // Color based on status
    if (current_status_ == STATUS_HIGH) {
        marker.color.r = 0.0;
        marker.color.g = 1.0;
        marker.color.b = 0.0;
    } else if (current_status_ == STATUS_LOW) {
        marker.color.r = 1.0;
        marker.color.g = 1.0;
        marker.color.b = 0.0;
    } else if (current_status_ == STATUS_MOVING_UP || current_status_ == STATUS_MOVING_DOWN) {
        marker.color.r = 1.0;
        marker.color.g = 0.5;
        marker.color.b = 0.0;
    } else {
        marker.color.r = 0.5;
        marker.color.g = 0.5;
        marker.color.b = 0.5;
    }
    marker.color.a = 0.8;
    
    marker.lifetime = ros::Duration(0.5);
    
    marker_pub_.publish(marker);
}

void ForkControlNode::updateStatus(const std::string& status) {
    boost::mutex::scoped_lock lock(state_mutex_);
    current_status_ = status;
    ROS_INFO("[ForkControl]: Status updated to: %s", status.c_str());
}

} // namespace forklift_control

int main(int argc, char** argv) {
    ros::init(argc, argv, "fork_control_node");
    
    ros::NodeHandle nh;
    ros::NodeHandle private_nh("~");
    
    forklift_control::ForkControlNode node(nh, private_nh);
    
    ROS_INFO("[ForkControl]: Node running, waiting for commands...");
    
    ros::spin();
    
    return 0;
}

