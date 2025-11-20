# 转向适配器使用指南

## 问题背景

你的控制程序下发的控制量是：
- **前舵轮转角** (steering angle, rad)
- **前舵轮线速度** (wheel linear velocity, m/s)

而 forklift 包的 Gazebo 控制器接收的是：
- **车体线速度** (linear.x, m/s)
- **转向角速度** (angular.z, rad/s)

## 解决方案

### 方案 1：适配器节点（推荐）✅

使用 `steering_adapter_node` 将你的控制量转换为 `cmd_vel` 格式。

#### 使用步骤

1. **编译适配器节点**

```bash
cd /home/xbl/Desktop/forksim
catkin_make -DCATKIN_WHITELIST_PACKAGES="forklift_control"
source devel/setup.bash
```

2. **启动适配器**

```bash
roslaunch forklift_control steering_adapter.launch
```

3. **从你的程序发布控制量**

**话题接口：**
- 输入话题 1: `/your_controller/steering_angle` (std_msgs/Float64)
  - 数据：前舵轮转角 (弧度)
- 输入话题 2: `/your_controller/wheel_velocity` (std_msgs/Float64)
  - 数据：前舵轮线速度 (m/s)

**Python 示例：**

```python
#!/usr/bin/env python
import rospy
from std_msgs.msg import Float64

rospy.init_node('your_controller')

# 创建发布者
steering_pub = rospy.Publisher('/your_controller/steering_angle', Float64, queue_size=10)
velocity_pub = rospy.Publisher('/your_controller/wheel_velocity', Float64, queue_size=10)

rate = rospy.Rate(50)  # 50 Hz

while not rospy.is_shutdown():
    # 你的控制算法计算出的值
    target_steering_angle = 0.3  # 弧度
    target_wheel_velocity = 0.5  # m/s
    
    # 发布
    steering_pub.publish(Float64(target_steering_angle))
    velocity_pub.publish(Float64(target_wheel_velocity))
    
    rate.sleep()
```

**C++ 示例：**

```cpp
#include <ros/ros.h>
#include <std_msgs/Float64.h>

int main(int argc, char** argv) {
    ros::init(argc, argv, "your_controller");
    ros::NodeHandle nh;
    
    // 创建发布者
    ros::Publisher steering_pub = nh.advertise<std_msgs::Float64>(
        "/your_controller/steering_angle", 10);
    ros::Publisher velocity_pub = nh.advertise<std_msgs::Float64>(
        "/your_controller/wheel_velocity", 10);
    
    ros::Rate rate(50);  // 50 Hz
    
    while (ros::ok()) {
        // 你的控制算法计算出的值
        std_msgs::Float64 steering_msg;
        steering_msg.data = 0.3;  // 弧度
        
        std_msgs::Float64 velocity_msg;
        velocity_msg.data = 0.5;  // m/s
        
        // 发布
        steering_pub.publish(steering_msg);
        velocity_pub.publish(velocity_msg);
        
        rate.sleep();
    }
    
    return 0;
}
```

#### 工作原理

适配器节点执行以下转换：

```
输入：
  - steering_angle (α, rad)      # 转角
  - wheel_velocity (v_wheel, m/s) # 轮速

转换：
  1. linear.x = v_wheel           # 直接使用轮速
  2. angular.z = dα/dt            # 转角对时间的导数

输出：
  - cmd_vel (geometry_msgs/Twist)
```

#### 参数配置

在 `steering_adapter.launch` 中可以调整参数：

```xml
<param name="wheel_diameter" value="0.16"/>   <!-- 轮直径 -->
<param name="wheelbase" value="1.190"/>       <!-- 轴距 -->
<param name="control_rate" value="50.0"/>     <!-- 控制频率 -->
<param name="kp_steering" value="2.0"/>       <!-- PD控制P增益 -->
<param name="kd_steering" value="0.1"/>       <!-- PD控制D增益 -->
```

---

### 方案 2：修改 Gazebo 插件

如果你需要更底层的控制，可以修改 Gazebo 插件直接接收转角和轮速。

**优点：** 更直接，无需中间转换
**缺点：** 需要修改底层代码，维护成本高

**实现位置：**
- 文件：`src/gazebo_oru/gazebo_plugins_oru/src/gazebo_ros_steer_drive.cpp`
- 修改：`cmdVelCallback` 函数，改为接收自定义消息

---

### 方案 3：直接控制关节

如果你想完全绕过 cmd_vel，可以直接发布关节命令。

**话题：**
- `/forklift/joint_states` - 发布关节状态
- 使用 `ros_control` 的 `JointPositionController`

**缺点：** 需要重新配置控制器，复杂度高

---

## 推荐使用方案 1

方案 1（适配器节点）是最佳选择，因为：
- ✅ 不修改现有代码
- ✅ 易于调试和测试
- ✅ 可以独立运行和停止
- ✅ 参数可调
- ✅ 支持热插拔

## 测试验证

```bash
# 终端 1：启动 Gazebo 仿真
roslaunch forklift_description description.launch

# 终端 2：启动适配器
roslaunch forklift_control steering_adapter.launch

# 终端 3：测试发送命令
rostopic pub /your_controller/steering_angle std_msgs/Float64 "data: 0.5"
rostopic pub /your_controller/wheel_velocity std_msgs/Float64 "data: 0.3"

# 终端 4：监控输出
rostopic echo /cmd_vel
```

## 调试技巧

1. **查看适配器输出：**
```bash
rosnode info /steering_adapter
rostopic echo /cmd_vel
```

2. **调整控制频率：**
如果转换不够平滑，增加 `control_rate` 参数

3. **查看转换效果：**
```bash
rqt_plot /your_controller/steering_angle/data /cmd_vel/angular/z
```

## 常见问题

**Q: 转角变化太快导致抖动？**
A: 增加 PD 控制的 D 增益 (`kd_steering`)

**Q: 响应太慢？**
A: 增加控制频率 (`control_rate`) 和 P 增益 (`kp_steering`)

**Q: 需要更精确的控制？**
A: 考虑使用方案 2 修改 Gazebo 插件

## 联系与支持

如有问题，请检查：
1. 话题名称是否正确映射
2. 消息类型是否匹配
3. 节点是否正常运行 (`rosnode list`)

