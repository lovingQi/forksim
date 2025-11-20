#!/bin/bash

# Forklift Test 快速启动脚本

echo "╔════════════════════════════════════════════════════════════╗"
echo "║         Forklift Test - Quick Start Script                ║"
echo "╚════════════════════════════════════════════════════════════╝"
echo ""

# 检查是否在正确的目录
if [ ! -f "devel/setup.bash" ]; then
    echo "❌ 错误：请在工作空间根目录运行此脚本"
    echo "   cd /home/xbl/Desktop/cbforign"
    echo "   ./src/forklift_test/run_test.sh"
    exit 1
fi

# 配置环境
echo "📦 配置 ROS 环境..."
source devel/setup.bash

# 检查功能包是否存在
if ! rospack find forklift_test > /dev/null 2>&1; then
    echo "❌ 错误：找不到 forklift_test 功能包"
    echo "   请先编译：catkin_make"
    exit 1
fi

echo "✅ 环境配置完成"
echo ""

# 检查依赖
echo "🔍 检查依赖..."

# 检查 xterm
if ! command -v xterm &> /dev/null; then
    echo "⚠️  警告：未安装 xterm"
    echo "   键盘控制终端可能无法弹出"
    echo "   安装命令：sudo apt-get install xterm"
    echo ""
    read -p "是否继续？(y/n) " -n 1 -r
    echo ""
    if [[ ! $REPLY =~ ^[Yy]$ ]]; then
        exit 1
    fi
fi

# 检查 Gazebo
if ! command -v gzserver &> /dev/null; then
    echo "❌ 错误：未安装 Gazebo"
    echo "   安装命令：sudo apt-get install ros-$ROS_DISTRO-gazebo-ros-pkgs"
    exit 1
fi

echo "✅ 依赖检查完成"
echo ""

# 显示使用说明
echo "╔════════════════════════════════════════════════════════════╗"
echo "║ 即将启动叉车测试环境                                        ║"
echo "╠════════════════════════════════════════════════════════════╣"
echo "║ 将会打开：                                                  ║"
echo "║   • Gazebo 仿真窗口                                         ║"
echo "║   • RViz 可视化窗口                                         ║"
echo "║   • xterm 键盘控制终端（重要！）                            ║"
echo "╠════════════════════════════════════════════════════════════╣"
echo "║ 键盘控制（在 xterm 窗口中）：                              ║"
echo "║   ↑/↓  : 增加/减少速度                                      ║"
echo "║   ←/→  : 左转/右转                                          ║"
echo "║   U/D  : 叉车上升/下降                                      ║"
echo "║   空格 : 重置所有                                           ║"
echo "║   Q    : 退出                                               ║"
echo "╚════════════════════════════════════════════════════════════╝"
echo ""

read -p "按 Enter 键开始启动..." 

echo ""
echo "🚀 启动中..."
echo ""

# 启动测试环境
roslaunch forklift_test test_forklift.launch

echo ""
echo "✅ 测试环境已关闭"

