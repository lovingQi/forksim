/**
 * @file steering_adapter_node.cpp
 * @brief 适配器节点：将前舵轮转角+线速度转换为 cmd_vel
 * 
 * 输入：自定义控制量（转角 + 线速度）
 * 输出：geometry_msgs/Twist (cmd_vel)
 */

#include <ros/ros.h>
#include <geometry_msgs/Twist.h>
#include <std_msgs/Float64.h>
#include <sensor_msgs/JointState.h>
#include <boost/thread/mutex.hpp>
#include <cmath>
#include <jarvis_msgs/VelSingleSteer.h>

class SteeringAdapter {
private:
    ros::NodeHandle nh_;
    ros::Publisher cmd_vel_pub_;
    ros::Subscriber steering_angle_sub_;
    ros::Subscriber wheel_velocity_sub_;
    ros::Subscriber joint_states_sub_;      // 订阅joint_states
    ros::Subscriber vel_single_steer_sub_;  // 实车方案订阅者
    bool use_real_robot_;                   // 是否使用实车方案
    
    double current_steering_angle_;  // 当前转角 (rad)
    double current_wheel_velocity_;  // 当前轮速 (m/s)
    double last_steering_angle_;     // 上一次转角
    
    double actual_steering_angle_;           // 实际转向角 (rad)
    double actual_steering_velocity_;        // 实际转向角速度 (rad/s)
    bool joint_state_received_;              // 是否收到joint_states
    
    double wheel_diameter_;          // 轮直径 (m)
    double wheelbase_;               // 轴距 (m)
    double control_rate_;            // 控制频率 (Hz)
    
    boost::mutex mutex_;
    ros::Timer timer_;
    
    // PD控制参数（用于转角速度计算）
    double kp_steering_;
    double kd_steering_;
    double steering_deadzone_;               // 转向死区 (rad)
    double max_steering_velocity_;           // 最大转向角速度 (rad/s)

public:
    SteeringAdapter() : 
        current_steering_angle_(0.0),
        current_wheel_velocity_(0.0),
        last_steering_angle_(0.0),
        actual_steering_angle_(0.0),
        actual_steering_velocity_(0.0),
        joint_state_received_(false),
        use_real_robot_(false)
    {
        // 加载参数
        ros::NodeHandle private_nh("~");
        private_nh.param("wheel_diameter", wheel_diameter_, 0.16);
        private_nh.param("wheelbase", wheelbase_, 1.190);
        private_nh.param("control_rate", control_rate_, 50.0);
        private_nh.param("kp_steering", kp_steering_, 2.0);
        private_nh.param("kd_steering", kd_steering_, 0.1);
        private_nh.param("steering_deadzone", steering_deadzone_, 0.001);  // 默认0.001 rad
        private_nh.param("max_steering_velocity", max_steering_velocity_, 1.0);  // 默认1.0 rad/s
        private_nh.param("use_real_robot", use_real_robot_, true);
        
        // 发布者
        cmd_vel_pub_ = nh_.advertise<geometry_msgs::Twist>("cmd_vel", 10);
        
        // 订阅者 - 接收你的控制量
        if (use_real_robot_) {
            // 实车方案：订阅 jvel_flt
            vel_single_steer_sub_ = nh_.subscribe("jvel_flt", 10,
                &SteeringAdapter::velSingleSteerCallback, this);
            ROS_INFO("[SteeringAdapter] Using REAL ROBOT mode - subscribing to jvel_flt");
        } else {
            // 仿真方案：订阅原有的两个话题
            steering_angle_sub_ = nh_.subscribe("control/steering_angle", 10, 
                &SteeringAdapter::steeringAngleCallback, this);
            wheel_velocity_sub_ = nh_.subscribe("control/wheel_velocity", 10,
                &SteeringAdapter::wheelVelocityCallback, this);
            ROS_INFO("[SteeringAdapter] Using SIMULATION mode - subscribing to control/steering_angle and control/wheel_velocity");
        }
        joint_states_sub_ = nh_.subscribe("/joint_states", 10,
            &SteeringAdapter::jointStatesCallback, this);
        
        // 定时器 - 定期发布 cmd_vel
        timer_ = nh_.createTimer(ros::Duration(1.0 / control_rate_),
            &SteeringAdapter::publishCmdVel, this);
        
        ROS_INFO("[SteeringAdapter] Node initialized");
        ROS_INFO("  - wheel_diameter: %.3f m", wheel_diameter_);
        ROS_INFO("  - wheelbase: %.3f m", wheelbase_);
        ROS_INFO("  - control_rate: %.1f Hz", control_rate_);
        ROS_INFO("  - kp_steering: %.3f", kp_steering_);
        ROS_INFO("  - kd_steering: %.3f", kd_steering_);
        ROS_INFO("  - steering_deadzone: %.4f rad", steering_deadzone_);
        ROS_INFO("  - max_steering_velocity: %.3f rad/s", max_steering_velocity_);
    }
    
    void steeringAngleCallback(const std_msgs::Float64::ConstPtr& msg) {
        boost::mutex::scoped_lock lock(mutex_);
        current_steering_angle_ = msg->data;
    }
    
    void wheelVelocityCallback(const std_msgs::Float64::ConstPtr& msg) {
        boost::mutex::scoped_lock lock(mutex_);
        current_wheel_velocity_ = msg->data;
    }
    
    void velSingleSteerCallback(const jarvis_msgs::VelSingleSteer::ConstPtr& msg) {
        boost::mutex::scoped_lock lock(mutex_);
        current_steering_angle_ = msg->wheel_angle;
        current_wheel_velocity_ = msg->wheel_speed;
    }
    
    void jointStatesCallback(const sensor_msgs::JointState::ConstPtr& msg) {
        boost::mutex::scoped_lock lock(mutex_);
        
        // 查找 base2steer_joint
        for (size_t i = 0; i < msg->name.size(); ++i) {
            if (msg->name[i] == "base2steer_joint") {
                actual_steering_angle_ = msg->position[i];
                if (i < msg->velocity.size()) {
                    actual_steering_velocity_ = msg->velocity[i];
                }
                joint_state_received_ = true;
                break;
            }
        }
    }
    
    void publishCmdVel(const ros::TimerEvent& event) {
        boost::mutex::scoped_lock lock(mutex_);
        
        geometry_msgs::Twist cmd_vel;
        
        // 1. 线速度：直接使用前舵轮线速度
        cmd_vel.linear.x = current_wheel_velocity_;
        cmd_vel.linear.y = 0.0;
        cmd_vel.linear.z = 0.0;
        
        // 2. 转向角速度：使用PD闭环控制
        double steering_angle_velocity = 0.0;
        
        if (joint_state_received_) {
            // 计算转向角误差
            double angle_error = current_steering_angle_ - actual_steering_angle_;
            
            // 死区处理
            if (std::fabs(angle_error) < steering_deadzone_) {
                angle_error = 0.0;
            }
            
            // PD控制
            steering_angle_velocity = kp_steering_ * angle_error - kd_steering_ * actual_steering_velocity_;
            
            // 限幅
            if (steering_angle_velocity > max_steering_velocity_) {
                steering_angle_velocity = max_steering_velocity_;
            } else if (steering_angle_velocity < -max_steering_velocity_) {
                steering_angle_velocity = -max_steering_velocity_;
            }
        } else {
            // 如果没有收到joint_states反馈，使用开环控制（向后兼容）
            double dt = 1.0 / control_rate_;
            steering_angle_velocity = (current_steering_angle_ - last_steering_angle_) / dt;
            ROS_WARN_THROTTLE(1.0, "[SteeringAdapter] No joint_states feedback, using open-loop control");
        }
        
        cmd_vel.angular.x = 0.0;
        cmd_vel.angular.y = 0.0;
        cmd_vel.angular.z = steering_angle_velocity;
        
        // 发布
        cmd_vel_pub_.publish(cmd_vel);
        
        // 更新上一次转角
        last_steering_angle_ = current_steering_angle_;
        
        // 调试输出
        if (joint_state_received_) {
            ROS_DEBUG("[SteeringAdapter] target=%.3f, actual=%.3f, error=%.3f, vel_cmd=%.3f",
                      current_steering_angle_, actual_steering_angle_, 
                      current_steering_angle_ - actual_steering_angle_, steering_angle_velocity);
        } else {
            ROS_DEBUG("[SteeringAdapter] angle=%.3f, vel=%.3f -> linear.x=%.3f, angular.z=%.3f",
                      current_steering_angle_, current_wheel_velocity_,
                      cmd_vel.linear.x, cmd_vel.angular.z);
        }
    }
};

int main(int argc, char** argv) {
    ros::init(argc, argv, "steering_adapter_node");
    
    SteeringAdapter adapter;
    
    ROS_INFO("[SteeringAdapter] Running...");
    ros::spin();
    
    return 0;
}

