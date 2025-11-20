#ifndef FORKLIFT_TEST_KEYBOARD_CONTROLLER_H
#define FORKLIFT_TEST_KEYBOARD_CONTROLLER_H

#include <ros/ros.h>
#include <std_msgs/Float64.h>
#include <geometry_msgs/Twist.h>
#include <termios.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/select.h>
#include <iostream>
#include <string>

namespace forklift_test {

class KeyboardController {
public:
    /**
     * @brief 构造函数
     * @param nh ROS节点句柄
     * @param private_nh 私有节点句柄
     */
    KeyboardController(ros::NodeHandle& nh, ros::NodeHandle& private_nh);
    
    /**
     * @brief 析构函数 - 恢复终端设置
     */
    ~KeyboardController();
    
    /**
     * @brief 主更新循环 - 读取按键并发布命令
     */
    void update();

private:
    // ROS节点句柄
    ros::NodeHandle nh_;
    ros::NodeHandle private_nh_;
    
    // ROS发布者
    ros::Publisher steering_pub_;    // 发布转向角
    ros::Publisher velocity_pub_;    // 发布轮速
    ros::Publisher fork_pub_;        // 发布叉车命令
    
    // 当前状态变量
    double wheel_velocity_;          // 当前轮速 (m/s)
    double steering_angle_;          // 当前转向角 (rad)
    double fork_height_;             // 当前叉车高度 (m)
    
    // 控制参数
    double velocity_increment_;      // 速度增量 (m/s)
    double steering_increment_;      // 转向增量 (rad)
    double fork_increment_;          // 叉车增量 (m)
    double max_velocity_;            // 最大速度 (m/s)
    double min_velocity_;            // 最小速度 (m/s)
    double max_steering_;            // 最大转向角 (rad)
    double min_steering_;            // 最小转向角 (rad)
    double max_fork_height_;         // 最大叉车高度 (m)
    double min_fork_height_;         // 最小叉车高度 (m)
    
    // Termios相关
    struct termios original_termios_;  // 原始终端设置
    bool termios_initialized_;         // 是否已初始化
    
    // 运行标志
    bool running_;
    
    // 私有方法
    
    /**
     * @brief 初始化termios设置为原始模式
     */
    void initTermios();
    
    /**
     * @brief 恢复原始termios设置
     */
    void restoreTermios();
    
    /**
     * @brief 非阻塞读取一个按键
     * @return 按键字符，如果没有按键返回0
     */
    char getKey();
    
    /**
     * @brief 处理按键输入
     * @param key 按键字符
     */
    void processKey(char key);
    
    /**
     * @brief 处理方向键（需要读取转义序列）
     * @return true如果是方向键并已处理
     */
    bool processArrowKey();
    
    /**
     * @brief 发布当前控制命令到ROS话题
     */
    void publishCommands();
    
    /**
     * @brief 显示控制说明和当前状态
     */
    void displayStatus();
    
    /**
     * @brief 重置所有控制值为0
     */
    void resetAll();
    
    /**
     * @brief 限制值在指定范围内
     * @param value 要限制的值
     * @param min_val 最小值
     * @param max_val 最大值
     * @return 限制后的值
     */
    double clamp(double value, double min_val, double max_val);
    
    /**
     * @brief 加载参数
     */
    void loadParameters();
};

} // namespace forklift_test

#endif // FORKLIFT_TEST_KEYBOARD_CONTROLLER_H

