# Forklift Robot

Common packages for Forklift robot, including robot description, control, and sensor configurations. These packages are designed for simulation, desktop development, and real robot deployment.

## Packages

- **forklift_description**: URDF robot description, meshes, and sensor configurations
- **forklift_control**: Controllers for steering, driving, and fork lifting
- **forklift_gazebo_plugins**: Gazebo plugins for steer drive and fork lifter control

## Features

- Modular sensor configuration system (similar to Jackal)
- Integrated fork control for material handling
- Support for multiple sensors: SICK laser, Kinect, Velodyne, cameras
- Environment variable-based configuration
- Gazebo simulation support
- **Fully independent**: No external dependencies on orunav_* or gazebo_plugins_oru

## Quick Start

### Basic Usage

```bash
# Launch robot description
roslaunch forklift_description description.launch

# Launch control system
roslaunch forklift_control control.launch

# Launch fork control
roslaunch forklift_control fork_control.launch
```

### Sensor Configuration

Configure sensors using environment variables before launching:

```bash
# Enable SICK laser
export FORKLIFT_LASER=1
export FORKLIFT_LASER_MODEL=sick_s300

# Enable Kinect v2
export FORKLIFT_KINECT=1
export FORKLIFT_KINECT_VERSION=2

# Enable Velodyne
export FORKLIFT_VELODYNE=1
export FORKLIFT_VELODYNE_MODEL=VLP16
```

See [forklift_description/README.md](forklift_description/README.md) for detailed sensor configuration options.

## Fork Control

The forklift includes integrated fork control for lifting and lowering operations:

```bash
# Command fork to move to specific height (in meters)
rostopic pub /fork/command std_msgs/Float64 "data: 0.5"

# Monitor fork status
rostopic echo /fork/status
```

See [forklift_control/README.md](forklift_control/README.md) for detailed control API.

## Steering Adapter

If your control program outputs steering angle and wheel velocity instead of cmd_vel:

```bash
# Launch the steering adapter
roslaunch forklift_control steering_adapter.launch
```

See [STEERING_ADAPTER_GUIDE.md](STEERING_ADAPTER_GUIDE.md) for details.

## Installation

### Dependencies

```bash
sudo apt-get install ros-noetic-gazebo-ros-pkgs ros-noetic-gazebo-ros-control
sudo apt-get install ros-noetic-velodyne-description ros-noetic-twist-mux
```

### Build

```bash
cd your_catkin_workspace/src
git clone <your-forklift-repo>
cd ..
catkin_make
source devel/setup.bash
```

## Gazebo Plugins

The forklift package includes two custom Gazebo plugins:

1. **gazebo_ros_steer_drive**: Single-wheel steering (Ackermann-like) drive control
2. **gazebo_ros_fork_lifter**: Fork lifting mechanism control

These plugins are built as part of the `forklift_gazebo_plugins` package and are automatically loaded when using Gazebo simulation.

## Documentation

- [Sensor Configuration Guide](forklift_description/README.md)
- [Control API Reference](forklift_control/README.md)
- [Steering Adapter Guide](STEERING_ADAPTER_GUIDE.md)

## Architecture

```
forklift/
├── forklift_description/       # Robot URDF, meshes, sensors
├── forklift_control/           # Control nodes and configs
│   ├── fork_control_node       # Fork lifting control
│   └── steering_adapter_node   # Steering angle adapter
└── forklift_gazebo_plugins/    # Gazebo simulation plugins
    ├── libgazebo_ros_steer_drive.so
    └── libgazebo_ros_fork_lifter.so
```

## License

BSD 3-Clause License. See [LICENSE](LICENSE) for details.

## Acknowledgments

- Original steer drive and fork lifter plugins from ORU (Örebro University)
- Package structure inspired by Clearpath Robotics' Jackal robot packages

## Usage in Other Projects

This forklift package is **completely self-contained** and can be used in any ROS project without dependencies on the original forksim project. Simply:

1. Copy the entire `forklift/` directory to your project's `src/` folder
2. Run `catkin_make`
3. Source your workspace and start using it!

No need for `orunav_*` packages or `gazebo_plugins_oru`.
