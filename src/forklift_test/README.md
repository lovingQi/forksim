# Forklift Test Package

一个用于测试叉车机器人的ROS功能包，提供键盘控制接口，支持运动控制和叉车升降操作。

## 功能特性

- ✅ **键盘控制**：使用方向键控制叉车运动和转向
- ✅ **叉车升降**：使用U/D键控制叉车高度
- ✅ **转向适配器**：将转向角和轮速转换为cmd_vel命令
- ✅ **Gazebo仿真**：完整的物理仿真环境
- ✅ **RViz可视化**：实时显示机器人状态和叉车位置
- ✅ **增量控制**：精确控制每个参数的增减

## 系统要求

- ROS Melodic/Noetic
- Gazebo 9+
- xterm（用于独立的键盘控制终端）

## 依赖项

```bash
sudo apt-get install ros-$ROS_DISTRO-gazebo-ros-pkgs
sudo apt-get install ros-$ROS_DISTRO-rviz
sudo apt-get install xterm
```

## 编译

```bash
cd /home/xbl/Desktop/cbforign
catkin_make -DCATKIN_WHITELIST_PACKAGES="forklift_test"
source devel/setup.bash
```

或者编译整个工作空间：

```bash
cd /home/xbl/Desktop/cbforign
catkin_make
source devel/setup.bash
```

## 使用方法

### 快速启动

```bash
roslaunch forklift_test test_forklift.launch
```

这将启动：
- Gazebo仿真环境
- 叉车机器人模型
- 键盘控制器（在独立的xterm终端中）
- 转向适配器节点
- 叉车控制节点
- RViz可视化

### 键盘控制说明

在弹出的键盘控制终端中：

| 按键 | 功能 | 说明 |
|------|------|------|
| ↑ | 增加速度 | 每次增加0.1 m/s |
| ↓ | 减少速度 | 每次减少0.1 m/s（可倒车） |
| → | 增加转向角 | 每次增加0.1 rad（右转） |
| ← | 减少转向角 | 每次减少0.1 rad（左转） |
| U | 叉车上升 | 每次上升5cm |
| D | 叉车下降 | 每次下降5cm |
| Space | 重置所有 | 所有值归零 |
| H | 显示帮助 | 刷新显示界面 |
| Q | 退出 | 关闭控制器 |

### 控制逻辑

```
键盘输入 → 转向角 + 轮速 → 转向适配器 → cmd_vel → Gazebo
         → 叉车高度命令 → 叉车控制器 → cmd_fork → Gazebo
```

## 配置文件

### control_params.yaml

控制键盘控制器的参数：

```yaml
velocity_increment: 0.1      # 速度增量 (m/s)
max_velocity: 2.0            # 最大速度
steering_increment: 0.1      # 转向增量 (rad)
max_steering: 1.57           # 最大转向角 (90度)
fork_increment: 0.05         # 叉车增量 (m)
max_fork_height: 1.0         # 最大叉车高度
```

### steering_adapter.yaml

配置转向适配器参数：

```yaml
wheel_diameter: 0.16         # 轮直径
wheelbase: 1.190             # 轴距
control_rate: 50.0           # 控制频率
kp_steering: 2.0             # PD控制P增益
kd_steering: 0.1             # PD控制D增益
```

## 话题接口

### 发布的话题

- `/control/steering_angle` (std_msgs/Float64) - 转向角命令
- `/control/wheel_velocity` (std_msgs/Float64) - 轮速命令
- `/fork/command` (std_msgs/Float64) - 叉车高度命令

### 订阅的话题

- `/cmd_vel` (geometry_msgs/Twist) - 转向适配器输出（由Gazebo接收）
- `/cmd_fork` (geometry_msgs/Point) - 叉车控制输出（由Gazebo接收）

### 状态话题

- `/odom` (nav_msgs/Odometry) - 机器人里程计
- `/fork/status` (std_msgs/String) - 叉车状态
- `/fork/visualization_marker` (visualization_msgs/Marker) - 叉车可视化

## 启动参数

```bash
# 不启动RViz
roslaunch forklift_test test_forklift.launch rviz:=false

# 使用不同的世界文件
roslaunch forklift_test test_forklift.launch world_file:=/path/to/your.world

# 暂停启动Gazebo
roslaunch forklift_test test_forklift.launch paused:=true

# 不显示Gazebo GUI
roslaunch forklift_test test_forklift.launch gui:=false
```

## 故障排除

### 问题1：键盘控制终端没有弹出

**解决方案：** 确保安装了xterm
```bash
sudo apt-get install xterm
```

### 问题2：方向键不响应

**解决方案：** 
- 确保键盘控制终端获得了焦点
- 点击xterm窗口使其激活
- 按'H'键刷新显示

### 问题3：机器人不移动

**解决方案：**
- 检查话题是否正常发布：`rostopic echo /cmd_vel`
- 检查转向适配器是否运行：`rosnode list | grep steering`
- 查看节点日志：`rosnode info /steering_adapter`

### 问题4：叉车不升降

**解决方案：**
- 检查叉车控制节点：`rosnode list | grep fork`
- 查看叉车状态：`rostopic echo /fork/status`
- 确认命令发布：`rostopic echo /fork/command`

### 问题5：编译错误

**解决方案：**
```bash
# 确保所有依赖都已编译
cd /home/xbl/Desktop/cbforign
catkin_make -DCATKIN_WHITELIST_PACKAGES=""
catkin_make

# 清理并重新编译
catkin_make clean
catkin_make
```

## 架构说明

### 节点图

```
keyboard_controller_node
    ↓ (steering_angle, wheel_velocity, fork_command)
    ├→ steering_adapter_node
    │     ↓ (cmd_vel)
    │     └→ Gazebo (steer_drive_controller)
    │
    └→ fork_control_node
          ↓ (cmd_fork)
          └→ Gazebo (fork_lifter_controller)
```

### 控制流程

1. **键盘输入** → 捕获方向键和字母键
2. **状态更新** → 增量更新速度、转向角、叉车高度
3. **命令发布** → 发布到对应ROS话题
4. **转向适配** → 将转向角+轮速转换为cmd_vel
5. **Gazebo执行** → 物理引擎执行运动

## 开发者信息

### 文件结构

```
forklift_test/
├── include/forklift_test/
│   └── keyboard_controller.h      # 键盘控制器类定义
├── src/
│   ├── keyboard_controller.cpp    # 控制器实现
│   └── keyboard_controller_node.cpp # 主节点
├── launch/
│   └── test_forklift.launch       # 主启动文件
├── config/
│   ├── control_params.yaml        # 控制参数
│   └── steering_adapter.yaml      # 适配器参数
├── rviz/
│   └── forklift_test.rviz         # RViz配置
└── README.md                       # 本文件
```

### 扩展功能

如需添加新功能，可以：

1. **修改控制参数**：编辑`config/control_params.yaml`
2. **添加新按键**：在`keyboard_controller.cpp`的`processKey()`函数中添加
3. **调整转向逻辑**：修改`config/steering_adapter.yaml`中的PD参数
4. **更改可视化**：编辑`rviz/forklift_test.rviz`

## 许可证

BSD 3-Clause License

## 联系方式

如有问题或建议，请联系维护者。

---

**享受控制叉车的乐趣！** 🚜

