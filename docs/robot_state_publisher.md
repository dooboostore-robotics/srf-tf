English · [한국어](robot_state_publisher_KO.md)

# robot_state_publisher — TF inside the robot body from a URDF

> **Summary**: Reads the `robot_description` parameter (URDF text) and publishes the `robot_description` topic (latched), `tf_static` for fixed joints, and `tf` for moving joints (every time `joint_states` arrives). Same role as ROS's `robot_state_publisher`.

## When to use

- When you want to define the frame relationships between the robot's links (wheels, lidar, camera, arm segments, …) **in a single URDF file** and publish them as TF.
- When you want viewers (Qt, web) to draw the robot model (meshes) — viewers subscribe to the `robot_description` topic.
- When using nodes that need sensor positions such as `base_footprint → base_scan` ([cartographer](https://github.com/dooboostore-robotics/srf-cartographer#readme), [collision_monitor](https://github.com/dooboostore-robotics/srf-nav/blob/main/docs/collision_monitor.md), nav2 costmap, etc.).

## Flow diagram

```mermaid
flowchart LR
    P["robot_description parameter<br/>(URDF string)"] --> R[robot_state_publisher]
    J["joint_states<br/>(joint angles/positions)"] --> R
    R -- "robot_description<br/>(std_msgs/String, latched)" --> V[viewers · other nodes]
    R -- "tf_static<br/>(fixed joints, once)" --> B[TF buffer]
    R -- "tf<br/>(moving joints, every joint_states)" --> B
```

```mermaid
flowchart TD
    A[robot_description set/changed] --> V{URDF validation passes?}
    V -- no --> REJ[parameter change rejected<br/>previous value kept]
    V -- yes --> PARSE[parse_urdf]
    PARSE --> M[build moving joint table<br/>continuous · revolute · prismatic]
    PARSE --> T1[publish robot_description topic, latched]
    PARSE --> T2[fixed joints → publish tf_static]
    PARSE --> W[floating · planar joints skipped with a warning]
```

## How it works

1. **Validation and rebuild**: `robot_description` is a parameter with a validator (whether `parse_urdf` succeeds). An invalid URDF causes **the change itself to be rejected**, so the previous robot stays. An empty string is allowed and means "no robot yet". When the value changes (`on_change`), everything is rebuilt from scratch.
2. **Fixed joints** (`type="fixed"`): converts the joint's `<origin xyz rpy>` into a `parent → child` transform and publishes it once on `tf_static`. `tf_static` is latched, so late listeners receive it too.
3. **Moving joints** (`continuous`, `revolute`, `prismatic`): every time `joint_states` arrives, it publishes on `tf`
   - revolute joints: `origin ∘ rotation(axis, position)`
   - prismatic joints: `origin ∘ translation(axis × position)`
   stamped with `joint_states.header.stamp`.
4. **Unknown joint names**: names that are not moving joints in the URDF are ignored, with a debug log once per name (so wheels and arm can come from different drivers).
5. **Length check**: if `name` and `position` in `joint_states` differ in length, the message is dropped with an error log.
6. **xacro**: the [URDF parser](https://github.com/dooboostore-robotics/srf-engine/blob/main/docs/README.md#urdf) supports only `${name}` argument substitution. This node reads with the default arguments (`namespace=""`).

## Interface

### Topics

| Direction | Name | Type | QoS | Description |
|---|---|---|---|---|
| In | `joint_states` | `sensor_msgs/JointState` | `QOS_DEFAULT` | Joint positions |
| Out | `robot_description` | `std_msgs/String` | `QOS_LATCHED` | URDF source |
| Out | `tf_static` | `tf2_msgs/TFMessage` | `QOS_TF_STATIC` | Fixed joints |
| Out | `tf` | `tf2_msgs/TFMessage` | `QOS_TF` | Moving joints |

### Parameters

| Name | Type | Default | Validation | Description |
|---|---|---|---|---|
| `robot_description` | string | `""` | Empty or `parse_urdf` succeeds | URDF text. Changing it at runtime rebuilds everything |
| `publish_tf` · `enable_tf_static` · `enable_robot_description` | bool | `true` | | Publish that topic. Changeable at run time. While `publish_tf` is off, `joint_states` is ignored; a URDF set while a latched topic is off goes out when that topic is switched on |

## Example

```cpp
#include <fstream>
#include <sstream>
#include "srf_tf/nodes/robot_state_publisher_node.hpp"

std::ifstream file("robot.urdf");
std::stringstream urdf;
urdf << file.rdbuf();

nodes.push_back(std::make_unique<srf_tf::RobotStatePublisherNode>(
    context, "robot_state_publisher",
    std::map<std::string, srf_engine::ParamValue>{{"robot_description", urdf.str()}}));
```

Replacing it at runtime (from another node):

```cpp
#include "srf_engine/parameter_rpc.hpp"
using namespace srf_engine::msgs::rcl_interfaces;

SetParametersRequest request;
request.parameters.push_back({"robot_description", srf_engine::parameter_value_message(srf_engine::ParamValue{new_urdf})});
const auto response = call_service<SetParametersRequest, SetParametersResponse>(
    "robot_state_publisher/set_parameters", request);
if (!response.results[0].successful) {
  logger().warn("URDF rejected: %s", response.results[0].reason.c_str());
}
```

(`call_service` and `logger()` are members of your node.) For how to use the parameter services, see [Engine guide: parameter services](https://github.com/dooboostore-robotics/srf-engine/blob/main/docs/README.md#parameter-services). The parsed result is available via `rsp.robot()` (`const UrdfRobot*`, `nullptr` if none).

## Differences from ROS 2

- `floating` and `planar` joints are not supported (skipped with a warning).
- There are no `mimic` joints or ROS parameters such as `publish_frequency`, `ignore_timestamp`, or `frame_prefix`. TF is published only when `joint_states` arrives.
- An invalid URDF is rejected at parameter validation, so the robot never disappears at runtime.

## Caveats and limitations

- TF for moving joints appears only once `joint_states` arrives. If nobody publishes wheel joint states, there is no TF for the wheel links and the viewer may not show the wheels.
- If you change the URDF so that a fixed joint **disappears**, the old `tf_static` record remains (there is no message to delete it).
- `robot_description` changes are handled on the thread that called the parameter service, while the `joint_states` callback runs on the node's strand. Both take the same mutex around the joint table, so swapping the URDF while `joint_states` is flowing is safe: the new joint table applies from the next `joint_states` message.

## Related docs

- [Engine guide: URDF](https://github.com/dooboostore-robotics/srf-engine/blob/main/docs/README.md#urdf) · [TF](../README.md#usage) · [Architecture](architecture.md)
- [tf_echo](tf_echo.md) — check the TF you produce
- [diff_drive_odometry](https://github.com/dooboostore-robotics/srf-localization/blob/main/docs/diff_drive_odometry.md) — `odom → base_footprint`

## Source locations

- [`include/srf_tf/nodes/robot_state_publisher_node.hpp`](../include/srf_tf/nodes/robot_state_publisher_node.hpp)
- [`src/nodes/robot_state_publisher_node.cpp`](../src/nodes/robot_state_publisher_node.cpp)
- [`include/srf_engine/urdf.hpp`](https://github.com/dooboostore-robotics/srf-engine/blob/main/include/srf_engine/urdf.hpp)
