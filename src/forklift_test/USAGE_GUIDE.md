# Forklift Test 使用指南

## 快速开始

### 1. 编译功能包

```bash
cd /home/xbl/Desktop/cbforign
catkin_make
source devel/setup.bash
```

### 2. 启动测试环境

```bash
roslaunch forklift_test test_forklift.launch
```

启动后将自动打开：
- ✅ Gazebo仿真窗口（显示叉车和环境）
- ✅ RViz可视化窗口（显示机器人模型和TF）
- ✅ Xterm键盘控制终端（独立窗口，用于控制）

### 3. 开始控制

在**xterm键盘控制终端**中使用以下按键：

```
╔════════════════════════════════════════════════════════════╗
║       Forklift Keyboard Controller (C++)                  ║
╠════════════════════════════════════════════════════════════╣
║ Controls:                                                  ║
║   ↑/↓       : Increase/Decrease Wheel Velocity            ║
║   ←/→       : Decrease/Increase Steering Angle            ║
║   U/D       : Fork Up/Down                                 ║
║   Space     : Reset All to Zero                            ║
║   H         : Show this help                               ║
║   Q         : Quit                                         ║
╠════════════════════════════════════════════════════════════╣
║ Current Status:                                            ║
║   Wheel Velocity:   0.00 m/s  (0%)                        ║
║   Steering Angle:   0.00 rad  (  0.0°)                    ║
║   Fork Height:      0.00 m    (0%)                        ║
╚════════════════════════════════════════════════════════════╝
```

## 详细操作说明

### 运动控制

#### 前进/后退
1. 按 **↑** 键：速度增加 0.1 m/s
2. 多次按 **↑** 键：持续加速（最大 2.0 m/s）
3. 按 **↓** 键：速度减少 0.1 m/s
4. 继续按 **↓** 键：可以倒车（最小 -2.0 m/s）

#### 转向
1. 按 **→** 键：向右转（转向角增加 0.1 rad ≈ 5.7°）
2. 按 **←** 键：向左转（转向角减少 0.1 rad）
3. 最大转向角：±90°（±1.57 rad）

#### 组合操作
- **前进+右转**：按住 ↑ 多次，然后按 → 多次
- **倒车+左转**：按住 ↓ 多次，然后按 ← 多次
- **停止**：按 **Space** 键，所有值归零

### 叉车控制

#### 升起叉车
1. 按 **U** 键：叉车上升 5cm
2. 多次按 **U** 键：持续上升（最大 1.0 m）
3. 观察 RViz 中的绿色标记（叉车位置）

#### 降低叉车
1. 按 **D** 键：叉车下降 5cm
2. 多次按 **D** 键：持续下降（最小 0.0 m）

### 重置和退出

- **重置所有**：按 **Space** 键
  - 速度 → 0
  - 转向角 → 0
  - 叉车高度 → 0

- **退出程序**：按 **Q** 键
  - 优雅关闭所有节点
  - 恢复终端设置

## 实际操作示例

### 示例1：简单前进

```
1. 按 ↑ 键 5次  → 速度达到 0.5 m/s
2. 观察叉车在Gazebo中前进
3. 按 Space 键  → 停止
```

### 示例2：转弯行驶

```
1. 按 ↑ 键 3次  → 速度 0.3 m/s
2. 按 → 键 5次  → 右转约 28.5°
3. 叉车将沿弧线右转行驶
4. 按 ← 键 5次  → 回正方向
5. 按 Space 键  → 停止
```

### 示例3：叉车升降

```
1. 按 U 键 10次 → 叉车升至 0.5 m
2. 观察 RViz 中绿色标记上升
3. 按 D 键 10次 → 叉车降回地面
```

### 示例4：复杂操作

```
1. 按 ↑ 键 4次  → 前进速度 0.4 m/s
2. 按 → 键 3次  → 右转 17°
3. 按 U 键 6次  → 叉车升至 0.3 m
4. 等待 5 秒（叉车带货前进）
5. 按 Space 键  → 停止
6. 按 D 键 6次  → 放下货物
```

## 监控和调试

### 查看话题数据

在新终端中运行：

```bash
# 查看转向角
rostopic echo /control/steering_angle

# 查看轮速
rostopic echo /control/wheel_velocity

# 查看叉车命令
rostopic echo /fork/command

# 查看cmd_vel（转向适配器输出）
rostopic echo /cmd_vel

# 查看叉车状态
rostopic echo /fork/status
```

### 查看节点状态

```bash
# 列出所有节点
rosnode list

# 查看键盘控制器信息
rosnode info /keyboard_controller

# 查看转向适配器信息
rosnode info /steering_adapter

# 查看叉车控制器信息
rosnode info /fork_control
```

### 可视化话题关系

```bash
# 生成节点图
rosrun rqt_graph rqt_graph

# 查看TF树
rosrun tf view_frames
evince frames.pdf
```

## 常见问题

### Q1: 键盘控制终端没有弹出？

**A:** 安装 xterm
```bash
sudo apt-get install xterm
```

### Q2: 按键没有反应？

**A:** 
- 点击 xterm 窗口使其获得焦点
- 确保没有按下 Caps Lock
- 按 'H' 键刷新显示

### Q3: 叉车不移动？

**A:** 检查话题连接
```bash
rostopic hz /cmd_vel        # 应该显示 ~50 Hz
rostopic hz /control/steering_angle
rostopic hz /control/wheel_velocity
```

### Q4: 转向不灵敏？

**A:** 调整转向适配器参数
```bash
# 编辑配置文件
nano ~/Desktop/cbforign/src/forklift_test/config/steering_adapter.yaml

# 增加 kp_steering 值（如 3.0 或 4.0）
kp_steering: 3.0
```

### Q5: 叉车升降太慢？

**A:** 调整叉车参数
```bash
# 编辑配置文件
nano ~/Desktop/cbforign/src/forklift_test/config/control_params.yaml

# 增加 fork_increment 值
fork_increment: 0.1  # 从 0.05 改为 0.1
```

## 高级用法

### 自定义世界文件

```bash
roslaunch forklift_test test_forklift.launch \
  world_file:=/path/to/your/custom.world
```

### 仅启动Gazebo（不启动RViz）

```bash
roslaunch forklift_test test_forklift.launch rviz:=false
```

### 修改控制参数

编辑 `config/control_params.yaml`:

```yaml
# 更快的速度增量
velocity_increment: 0.2      # 默认 0.1

# 更大的转向增量
steering_increment: 0.15     # 默认 0.1

# 更快的叉车升降
fork_increment: 0.1          # 默认 0.05
```

重新启动launch文件使配置生效。

### 录制和回放

录制操作：
```bash
rosbag record -a -O forklift_test.bag
```

回放操作：
```bash
rosbag play forklift_test.bag
```

## 系统架构

```
┌─────────────────────┐
│  Keyboard Input     │
│  (xterm terminal)   │
└──────────┬──────────┘
           │
           ↓
┌─────────────────────┐
│ keyboard_controller │
│      _node          │
└──────┬──────┬───────┘
       │      │
       │      └─────────────────┐
       ↓                        ↓
┌──────────────┐      ┌─────────────────┐
│  steering_   │      │  fork_control   │
│  adapter     │      │     _node       │
└──────┬───────┘      └────────┬────────┘
       │                       │
       ↓                       ↓
┌──────────────────────────────────────┐
│           Gazebo Simulation          │
│  ┌────────────┐    ┌──────────────┐ │
│  │ Steer Drive│    │ Fork Lifter  │ │
│  │ Controller │    │  Controller  │ │
│  └────────────┘    └──────────────┘ │
└──────────────────────────────────────┘
```

## 技术细节

### 控制流程

1. **键盘输入** → 捕获方向键（ESC序列）
2. **状态更新** → 增量更新内部状态变量
3. **命令发布** → 50Hz 发布到ROS话题
4. **转向适配** → 转向角+轮速 → cmd_vel（Twist）
5. **Gazebo执行** → 物理引擎模拟运动

### 话题频率

- `/control/steering_angle`: 50 Hz
- `/control/wheel_velocity`: 50 Hz
- `/fork/command`: 50 Hz
- `/cmd_vel`: 50 Hz
- `/odom`: 100 Hz (Gazebo)

### 坐标系

- `world`: 全局固定坐标系
- `base_footprint`: 机器人底盘投影
- `base_link`: 机器人主体
- `sd_wheel_link`: 前舵轮

## 下一步

完成基础测试后，您可以：

1. **集成到主项目**：将forklift替换jackal
2. **添加传感器**：激光雷达、相机等
3. **连接规划器**：TEB local planner、MPC等
4. **实现自动控制**：替换键盘输入为算法输出

## 支持

如有问题，请查看：
- README.md - 完整文档
- 源代码注释 - 详细实现说明
- ROS日志 - `rosnode list`, `rostopic echo`

祝您使用愉快！🚜

