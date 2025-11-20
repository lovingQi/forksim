#include "forklift_test/keyboard_controller.h"
#include <ros/ros.h>
#include <signal.h>

// 全局指针用于信号处理
forklift_test::KeyboardController* g_controller = nullptr;

void signalHandler(int sig) {
    if (g_controller) {
        ROS_INFO("\n[KeyboardController] Caught signal %d, shutting down...", sig);
        ros::shutdown();
    }
}

int main(int argc, char** argv) {
    // 初始化ROS节点
    ros::init(argc, argv, "keyboard_controller", ros::init_options::NoSigintHandler);
    
    // 创建节点句柄
    ros::NodeHandle nh;
    ros::NodeHandle private_nh("~");
    
    // 注册信号处理器
    signal(SIGINT, signalHandler);
    signal(SIGTERM, signalHandler);
    
    ROS_INFO("=======================================================");
    ROS_INFO("  Forklift Keyboard Controller Node Starting...");
    ROS_INFO("=======================================================");
    
    try {
        // 创建键盘控制器
        forklift_test::KeyboardController controller(nh, private_nh);
        g_controller = &controller;
        
        ROS_INFO("[KeyboardController] Node is running");
        ROS_INFO("[KeyboardController] Press 'H' to show help");
        
        // 主循环
        ros::Rate rate(50);  // 50Hz
        
        while (ros::ok()) {
            // 更新控制器（读取按键并发布）
            controller.update();
            
            // 处理ROS回调
            ros::spinOnce();
            
            // 休眠以保持频率
            rate.sleep();
        }
        
    } catch (const std::exception& e) {
        ROS_ERROR("[KeyboardController] Exception: %s", e.what());
        return 1;
    }
    
    ROS_INFO("[KeyboardController] Node stopped");
    return 0;
}

