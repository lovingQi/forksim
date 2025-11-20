# Forklift Description

This package contains the URDF robot description, 3D meshes, and sensor configurations for the Forklift robot.

## Features

- Complete URDF model with fork lifting mechanism
- Single-wheel steering (Ackermann-like) drive system
- Modular sensor configuration via environment variables
- Support for multiple sensor types
- Gazebo simulation ready

## Supported Sensors

### SICK Laser Scanner
2D laser scanner for navigation and obstacle detection.

**Configuration:**
```bash
export FORKLIFT_LASER=1
export FORKLIFT_LASER_MODEL=sick_s300
export FORKLIFT_LASER_TOPIC=scan
export FORKLIFT_LASER_OFFSET="1.4 0 0.02"
export FORKLIFT_LASER_RPY="3.14159 0 0"
```

### Kinect Depth Camera
RGB-D camera for 3D perception.

**Configuration:**
```bash
export FORKLIFT_KINECT=1
export FORKLIFT_KINECT_VERSION=2  # 1 or 2
export FORKLIFT_KINECT_TOPIC=kinect
export FORKLIFT_KINECT_OFFSET="0.5 0 0.7"
export FORKLIFT_KINECT_RPY="0 0.5 0"
```

### Velodyne LiDAR
3D LiDAR for advanced perception.

**Configuration:**
```bash
export FORKLIFT_VELODYNE=1
export FORKLIFT_VELODYNE_MODEL=VLP16  # VLP16 or HDL32E
export FORKLIFT_VELODYNE_TOPIC=velodyne_points
export FORKLIFT_VELODYNE_OFFSET="0 0 0.1"
export FORKLIFT_VELODYNE_RPY="0 0 0"
```

### Camera
Standard RGB camera.

**Configuration:**
```bash
export FORKLIFT_CAMERA=1
export FORKLIFT_CAMERA_TOPIC=camera
export FORKLIFT_CAMERA_OFFSET="0.5 0 0.8"
export FORKLIFT_CAMERA_RPY="0 0 0"
```

## Usage

### Basic Launch

```bash
# Launch robot description with default configuration
roslaunch forklift_description description.launch

# View in RViz
rosrun rviz rviz -d $(rospack find forklift_description)/rviz/forklift.rviz
```

### With Sensors

```bash
# Enable SICK laser and Kinect
export FORKLIFT_LASER=1
export FORKLIFT_KINECT=1
roslaunch forklift_description description.launch

# Enable all sensors
export FORKLIFT_LASER=1
export FORKLIFT_KINECT=1
export FORKLIFT_VELODYNE=1
export FORKLIFT_CAMERA=1
roslaunch forklift_description description.launch
```

### Custom Configuration

You can provide custom URDF additions via the `FORKLIFT_URDF_EXTRAS` environment variable:

```bash
export FORKLIFT_URDF_EXTRAS=/path/to/your/custom.urdf
roslaunch forklift_description description.launch
```

## Robot Structure

### Links
- `base_footprint`: Ground projection of the robot
- `base_link`: Main robot body
- `base_fork`: Fork base (prismatic joint for lifting)
- `left_fork`, `right_fork`: Fork tines
- `steer_link`: Steering mechanism
- `sd_wheel_link`: Steered drive wheel
- `fixed_left_wheel_link`, `fixed_right_wheel_link`: Fixed rear wheels
- `sensor_mount`: Mounting point for sensors

### Joints
- `fork_joint`: Prismatic joint for fork lifting (limits: -1 to 1 m)
- `base2steer_joint`: Revolute joint for steering (limits: -1.57 to 1.57 rad)
- `steer2sd_wheel_joint`: Continuous joint for drive wheel

## Coordinate Frames

All sensor offsets are relative to `base_link`:
- X: Forward
- Y: Left
- Z: Up

## Files

- `urdf/forklift.urdf.xacro`: Main robot description
- `urdf/forklift.gazebo`: Gazebo-specific configurations
- `urdf/materials.xacro`: Material definitions
- `urdf/accessories.urdf.xacro`: Sensor collection
- `urdf/accessories/`: Individual sensor configurations
- `meshes/`: 3D mesh files
- `launch/description.launch`: Launch file for loading robot description
- `rviz/forklift.rviz`: RViz configuration

## Dependencies

- `urdf`
- `xacro`
- `robot_state_publisher`
- `velodyne_description` (optional, for Velodyne support)
- `kinect2_description` (optional, for Kinect v2 support)

## Notes

- The fork mechanism uses a prismatic joint controlled by Gazebo plugin
- Steering is single-wheel Ackermann-like configuration
- GPU-accelerated sensors can be enabled/disabled via `use_gpu` argument
- All environment variables are optional and have sensible defaults

