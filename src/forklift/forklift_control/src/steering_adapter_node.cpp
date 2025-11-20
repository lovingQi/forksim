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
#include <boost/thread/mutex.hpp>

class SteeringAdapter {
private:
    ros::NodeHandle nh_;
    ros::Publisher cmd_vel_pub_;
    ros::Subscriber steering_angle_sub_;
    ros::Subscriber wheel_velocity_sub_;
    
    double current_steering_angle_;  // 当前转角 (rad)
    double current_wheel_velocity_;  // 当前轮速 (m/s)
    double last_steering_angle_;     // 上一次转角
    
    double wheel_diameter_;          // 轮直径 (m)
    double wheelbase_;               // 轴距 (m)
    double control_rate_;            // 控制频率 (Hz)
    
    boost::mutex mutex_;
    ros::Timer timer_;
    
    // PD控制参数（用于转角速度计算）
    double kp_steering_;
    double kd_steering_;

public:
    SteeringAdapter() : 
        current_steering_angle_(0.0),
        current_wheel_velocity_(0.0),
        last_steering_angle_(0.0)
    {
        // 加载参数
        ros::NodeHandle private_nh("~");
        private_nh.param("wheel_diameter", wheel_diameter_, 0.16);
        private_nh.param("wheelbase", wheelbase_, 1.190);
        private_nh.param("control_rate", control_rate_, 50.0);
        private_nh.param("kp_steering", kp_steering_, 2.0);
        private_nh.param("kd_steering", kd_steering_, 0.1);
        
        // 发布者
        cmd_vel_pub_ = nh_.advertise<geometry_msgs::Twist>("cmd_vel", 10);
        
        // 订阅者 - 接收你的控制量
        steering_angle_sub_ = nh_.subscribe("control/steering_angle", 10, 
            &SteeringAdapter::steeringAngleCallback, this);
        wheel_velocity_sub_ = nh_.subscribe("control/wheel_velocity", 10,
            &SteeringAdapter::wheelVelocityCallback, this);
        
        // 定时器 - 定期发布 cmd_vel
        timer_ = nh_.createTimer(ros::Duration(1.0 / control_rate_),
            &SteeringAdapter::publishCmdVel, this);
        
        ROS_INFO("[SteeringAdapter] Node initialized");
        ROS_INFO("  - wheel_diameter: %.3f m", wheel_diameter_);
        ROS_INFO("  - wheelbase: %.3f m", wheelbase_);
        ROS_INFO("  - control_rate: %.1f Hz", control_rate_);
    }
    
    void steeringAngleCallback(const std_msgs::Float64::ConstPtr& msg) {
        boost::mutex::scoped_lock lock(mutex_);
        current_steering_angle_ = msg->data;
    }
    
    void wheelVelocityCallback(const std_msgs::Float64::ConstPtr& msg) {
        boost::mutex::scoped_lock lock(mutex_);
        current_wheel_velocity_ = msg->data;
    }
    
    void publishCmdVel(const ros::TimerEvent& event) {
        boost::mutex::scoped_lock lock(mutex_);
        
        geometry_msgs::Twist cmd_vel;
        
        // 1. 线速度：直接使用前舵轮线速度
        cmd_vel.linear.x = current_wheel_velocity_;
        cmd_vel.linear.y = 0.0;
        cmd_vel.linear.z = 0.0;
        
        // 2. 转向角速度：使用PD控制计算
        // 方法A：简单差分（如果你的转角命令是目标值）
        double dt = 1.0 / control_rate_;
        double steering_angle_velocity = (current_steering_angle_ - last_steering_angle_) / dt;
        
        // 方法B：如果你需要更平滑的控制，可以用PD控制
        // steering_angle_velocity = kp_steering_ * (target - current) - kd_steering_ * current_velocity;
        
        cmd_vel.angular.x = 0.0;
        cmd_vel.angular.y = 0.0;
        cmd_vel.angular.z = steering_angle_velocity;
        
        // 发布
        cmd_vel_pub_.publish(cmd_vel);
        
        // 更新上一次转角
        last_steering_angle_ = current_steering_angle_;
        
        // 调试输出
        ROS_DEBUG("[SteeringAdapter] angle=%.3f, vel=%.3f -> linear.x=%.3f, angular.z=%.3f",
                  current_steering_angle_, current_wheel_velocity_,
                  cmd_vel.linear.x, cmd_vel.angular.z);
    }
};

int main(int argc, char** argv) {
    ros::init(argc, argv, "steering_adapter_node");
    
    SteeringAdapter adapter;
    
    ROS_INFO("[SteeringAdapter] Running...");
    ros::spin();
    
    return 0;
}

