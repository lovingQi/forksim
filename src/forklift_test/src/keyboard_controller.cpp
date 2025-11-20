#include "forklift_test/keyboard_controller.h"
#include <cmath>
#include <sstream>

namespace forklift_test {

KeyboardController::KeyboardController(ros::NodeHandle& nh, ros::NodeHandle& private_nh)
    : nh_(nh)
    , private_nh_(private_nh)
    , wheel_velocity_(0.0)
    , steering_angle_(0.0)
    , fork_height_(0.0)
    , termios_initialized_(false)
    , running_(true)
{
    // 加载参数
    loadParameters();
    
    // 初始化发布者
    steering_pub_ = nh_.advertise<std_msgs::Float64>("/control/steering_angle", 10);
    velocity_pub_ = nh_.advertise<std_msgs::Float64>("/control/wheel_velocity", 10);
    fork_pub_ = nh_.advertise<std_msgs::Float64>("/fork/command", 10);
    
    // 初始化termios
    initTermios();
    
    ROS_INFO("[KeyboardController] Initialized successfully");
    ROS_INFO("[KeyboardController] Publishing to:");
    ROS_INFO("[KeyboardController]   - /control/steering_angle");
    ROS_INFO("[KeyboardController]   - /control/wheel_velocity");
    ROS_INFO("[KeyboardController]   - /fork/command");
    
    // 显示初始状态
    displayStatus();
}

KeyboardController::~KeyboardController() {
    restoreTermios();
    ROS_INFO("[KeyboardController] Shutting down");
}

void KeyboardController::loadParameters() {
    // 速度参数
    private_nh_.param("velocity_increment", velocity_increment_, 0.1);
    private_nh_.param("max_velocity", max_velocity_, 2.0);
    private_nh_.param("min_velocity", min_velocity_, -2.0);
    
    // 转向参数
    private_nh_.param("steering_increment", steering_increment_, 0.1);
    private_nh_.param("max_steering", max_steering_, 1.57);
    private_nh_.param("min_steering", min_steering_, -1.57);
    
    // 叉车参数
    private_nh_.param("fork_increment", fork_increment_, 0.05);
    private_nh_.param("max_fork_height", max_fork_height_, 0.5);
    private_nh_.param("min_fork_height", min_fork_height_, -0.1);
    
    ROS_INFO("[KeyboardController] Parameters loaded:");
    ROS_INFO("[KeyboardController]   velocity_increment: %.2f m/s", velocity_increment_);
    ROS_INFO("[KeyboardController]   steering_increment: %.2f rad", steering_increment_);
    ROS_INFO("[KeyboardController]   fork_increment: %.2f m", fork_increment_);
}

void KeyboardController::initTermios() {
    // 获取当前终端设置
    if (tcgetattr(STDIN_FILENO, &original_termios_) < 0) {
        ROS_ERROR("[KeyboardController] Failed to get terminal attributes");
        return;
    }
    
    struct termios raw = original_termios_;
    
    // 设置为原始模式
    raw.c_lflag &= ~(ECHO | ICANON);  // 禁用回显和规范模式
    raw.c_cc[VMIN] = 0;               // 非阻塞读取
    raw.c_cc[VTIME] = 0;              // 无超时
    
    if (tcsetattr(STDIN_FILENO, TCSANOW, &raw) < 0) {
        ROS_ERROR("[KeyboardController] Failed to set terminal attributes");
        return;
    }
    
    termios_initialized_ = true;
    ROS_INFO("[KeyboardController] Terminal initialized in raw mode");
}

void KeyboardController::restoreTermios() {
    if (termios_initialized_) {
        tcsetattr(STDIN_FILENO, TCSANOW, &original_termios_);
        ROS_INFO("[KeyboardController] Terminal settings restored");
    }
}

char KeyboardController::getKey() {
    char c = 0;
    
    // 设置非阻塞读取
    int flags = fcntl(STDIN_FILENO, F_GETFL, 0);
    fcntl(STDIN_FILENO, F_SETFL, flags | O_NONBLOCK);
    
    // 尝试读取一个字符
    ssize_t n = read(STDIN_FILENO, &c, 1);
    
    // 恢复标志
    fcntl(STDIN_FILENO, F_SETFL, flags);
    
    if (n > 0) {
        return c;
    }
    
    return 0;
}

bool KeyboardController::processArrowKey() {
    // 方向键序列: ESC [ A/B/C/D
    // 已经读取了ESC (0x1B)，现在读取 [
    char c1 = getKey();
    if (c1 != '[') {
        return false;
    }
    
    // 读取方向键代码
    char c2 = getKey();
    
    switch (c2) {
        case 'A':  // 上箭头
            wheel_velocity_ += velocity_increment_;
            wheel_velocity_ = clamp(wheel_velocity_, min_velocity_, max_velocity_);
            ROS_INFO("[KeyboardController] UP: velocity = %.2f m/s", wheel_velocity_);
            return true;
            
        case 'B':  // 下箭头
            wheel_velocity_ -= velocity_increment_;
            wheel_velocity_ = clamp(wheel_velocity_, min_velocity_, max_velocity_);
            ROS_INFO("[KeyboardController] DOWN: velocity = %.2f m/s", wheel_velocity_);
            return true;
            
        case 'C':  // 右箭头
            steering_angle_ -= steering_increment_;
            steering_angle_ = clamp(steering_angle_, min_steering_, max_steering_);
            ROS_INFO("[KeyboardController] RIGHT: steering = %.2f rad", steering_angle_);
            return true;
            
        case 'D':  // 左箭头
            steering_angle_ += steering_increment_;
            steering_angle_ = clamp(steering_angle_, min_steering_, max_steering_);
            ROS_INFO("[KeyboardController] LEFT: steering = %.2f rad", steering_angle_);
            return true;
            
        default:
            return false;
    }
}

void KeyboardController::processKey(char key) {
    switch (key) {
        case 0x1B:  // ESC - 可能是方向键
            processArrowKey();
            break;
            
        case 'u':
        case 'U':
            fork_height_ += fork_increment_;
            fork_height_ = clamp(fork_height_, min_fork_height_, max_fork_height_);
            ROS_INFO("[KeyboardController] U: fork height = %.2f m", fork_height_);
            break;
            
        case 'd':
        case 'D':
            fork_height_ -= fork_increment_;
            fork_height_ = clamp(fork_height_, min_fork_height_, max_fork_height_);
            ROS_INFO("[KeyboardController] D: fork height = %.2f m", fork_height_);
            break;
            
        case ' ':  // 空格 - 重置所有
            resetAll();
            ROS_INFO("[KeyboardController] SPACE: Reset all values to zero");
            break;
            
        case 'q':
        case 'Q':
            running_ = false;
            ROS_INFO("[KeyboardController] Q: Quitting...");
            ros::shutdown();
            break;
            
        case 'h':
        case 'H':
            displayStatus();
            break;
            
        default:
            // 忽略其他按键
            break;
    }
}

void KeyboardController::publishCommands() {
    // 发布转向角
    std_msgs::Float64 steering_msg;
    steering_msg.data = steering_angle_;
    steering_pub_.publish(steering_msg);
    
    // 发布轮速
    std_msgs::Float64 velocity_msg;
    velocity_msg.data = wheel_velocity_;
    velocity_pub_.publish(velocity_msg);
    
    // 发布叉车高度
    std_msgs::Float64 fork_msg;
    fork_msg.data = fork_height_;
    fork_pub_.publish(fork_msg);
}

void KeyboardController::displayStatus() {
    // 清屏
    std::cout << "\033[2J\033[1;1H";
    
    // 显示标题
    std::cout << "╔════════════════════════════════════════════════════════════╗\n";
    std::cout << "║       Forklift Keyboard Controller (C++)                  ║\n";
    std::cout << "╠════════════════════════════════════════════════════════════╣\n";
    std::cout << "║ Controls:                                                  ║\n";
    std::cout << "║   ↑/↓       : Increase/Decrease Wheel Velocity            ║\n";
    std::cout << "║   ←/→       : Decrease/Increase Steering Angle            ║\n";
    std::cout << "║   U/D       : Fork Up/Down                                 ║\n";
    std::cout << "║   Space     : Reset All to Zero                            ║\n";
    std::cout << "║   H         : Show this help                               ║\n";
    std::cout << "║   Q         : Quit                                         ║\n";
    std::cout << "╠════════════════════════════════════════════════════════════╣\n";
    std::cout << "║ Current Status:                                            ║\n";
    
    // 显示当前状态
    char buffer[256];
    snprintf(buffer, sizeof(buffer), 
             "║   Wheel Velocity:  %6.2f m/s  (%.0f%%)                    ║",
             wheel_velocity_, 
             (wheel_velocity_ / max_velocity_) * 100.0);
    std::cout << buffer << "\n";
    
    snprintf(buffer, sizeof(buffer), 
             "║   Steering Angle:  %6.2f rad  (%6.1f°)                 ║",
             steering_angle_,
             steering_angle_ * 180.0 / M_PI);
    std::cout << buffer << "\n";
    
    snprintf(buffer, sizeof(buffer), 
             "║   Fork Height:     %6.2f m    (%.0f%%)                    ║",
             fork_height_,
             (fork_height_ / max_fork_height_) * 100.0);
    std::cout << buffer << "\n";
    
    std::cout << "╠════════════════════════════════════════════════════════════╣\n";
    std::cout << "║ Increments:                                                ║\n";
    
    snprintf(buffer, sizeof(buffer), 
             "║   Velocity:  %.2f m/s   Steering: %.2f rad   Fork: %.2f m  ║",
             velocity_increment_, steering_increment_, fork_increment_);
    std::cout << buffer << "\n";
    
    std::cout << "╚════════════════════════════════════════════════════════════╝\n";
    std::cout << std::flush;
}

void KeyboardController::resetAll() {
    wheel_velocity_ = 0.0;
    steering_angle_ = 0.0;
    fork_height_ = 0.0;
    displayStatus();
}

double KeyboardController::clamp(double value, double min_val, double max_val) {
    if (value < min_val) return min_val;
    if (value > max_val) return max_val;
    return value;
}

void KeyboardController::update() {
    // 读取按键
    char key = getKey();
    
    // 如果有按键，处理它
    if (key != 0) {
        processKey(key);
    }
    
    // 发布命令
    publishCommands();
}

} // namespace forklift_test

