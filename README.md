English · [한국어](README_KO.md)

# srf-tf — coordinate transforms (TF)

> **Summary**: The frame tree of an srf robot. **`Buffer`** keeps the transforms between frames (map, odom, body, lidar, camera …) with per-timestamp history and interpolates lookups; **`TransformListener`** fills it from the `tf` / `tf_static` topics; **`TransformBroadcaster`** / **`StaticTransformBroadcaster`** publish to them. Nodes: **robot_state_publisher** (URDF → TF) and **tf_echo**. Same roles as ROS 2's tf2, tf2_ros, robot_state_publisher and tf2_echo.

Part of the [srf family](https://github.com/dooboostore-robotics/srf#the-srf-family): one static library, `srf_tf` (CMake target `srf_tf::srf_tf`), built on [srf-engine](https://github.com/dooboostore-robotics/srf-engine). Moved out of srf-engine (was `srf_engine/tf/` and `srf_engine::nodes::RobotStatePublisher` / `TfEcho`, namespace `srf_engine`). Topics, QoS, node names and parameters are unchanged. The quaternion / transform math stays in srf-engine (`srf_engine/math.hpp`, `srf_engine::math`).

| Header | Contents |
|---|---|
| `srf_tf/buffer.hpp` | `Buffer`, `TransformException`, `LookupException`, `ConnectivityException`, `ExtrapolationException` |
| `srf_tf/tf_topics.hpp` | `TransformListener`, `TransformBroadcaster`, `StaticTransformBroadcaster`, `TF_TOPIC_NAME`, `TF_STATIC_TOPIC_NAME` |
| `srf_tf/nodes/robot_state_publisher_node.hpp` | `RobotStatePublisherNode` — [docs](docs/robot_state_publisher.md) |
| `srf_tf/nodes/tf_echo_node.hpp` | `TfEchoNode` — [docs](docs/tf_echo.md) |
| `srf_tf/robot_body.hpp` | `BodyShape`, `body_shapes()`, `inside()` — tells which sensor points fall on the robot's own body, using each URDF link's collision shape (box, cylinder, sphere; an STL mesh becomes its bounding box). `package://<package>/<path>` is resolved as `packages[<package>]/<path>` (the App's table, usually `context.packages()`); unreadable meshes are skipped and listed in `warnings` |

## Usage

Each part of a robot (map, odom, body, lidar, camera …) has its own coordinate frame. TF manages the transforms between them as a **tree** and interpolates from per-timestamp history. The conventions match tf2: a `Transform` maps "**points in the child frame into the parent frame**", and quaternions are `(x, y, z, w)`.

```mermaid
flowchart TD
    map -- "cartographer" --> odom
    odom -- "ekf / diff_drive_odometry" --> base_footprint
    base_footprint -- "robot_state_publisher (tf_static)" --> base_link
    base_link -- "tf_static" --> base_scan
    base_link -- "tf (joint_states)" --> wheel_left_link
```

### Broadcasting

```cpp
srf_tf::TransformBroadcaster tf(*this);              // tf (moving transforms, QOS_TF)
srf_tf::StaticTransformBroadcaster static_tf(*this); // tf_static (fixed transforms, latched)

srf_engine::msgs::TransformStamped t;
t.header = {now(), "odom"};        // parent
t.child_frame_id = "base_footprint";
t.transform.translation = {x, y, 0.0};
t.transform.rotation = srf_engine::math::from_yaw(yaw);
tf.send_transform(t);              // also accepts a vector
```

### Receiving and looking up

```cpp
srf_tf::Buffer buffer;                              // cache_time = 10 s
srf_tf::TransformListener listener(buffer, *this);  // subscribes to tf · tf_static (Reentrant)

auto t = buffer.lookup_transform("map", "base_scan");             // latest common time
auto t2 = buffer.lookup_transform("map", "base_scan", stamp);     // at that time (interpolated)
auto t3 = buffer.lookup_transform("map", "base_scan", {}, 0.5);   // if missing, wait up to 0.5 s
bool ok = buffer.can_transform("map", "base_scan");
auto p = buffer.transform(point_stamped, "map");                  // transform PointStamped / PoseStamped
```

`lookup_transform(target, source)` = **the transform that maps points in source into target** (= the pose of source as seen from target).

| Behavior | Description |
|---|---|
| Moving transforms | Per-child, per-timestamp history kept for `cache_time` seconds. Times in between are interpolated (linear position, slerp rotation) |
| Static transforms | Only one is kept, independent of time |
| Time omitted | The **latest common time** across the moving transforms on the path |
| `timeout > 0` | Waits up to that long for the transform to appear, then retries |
| Clock goes backwards | A stamp older than the latest by more than `cache_time` (simulator reset, looping bag) clears that child's history and starts over |
| Parent changes | Logs a warning and discards that child's previous history |
| Cycle | `ConnectivityException` |

Exceptions (all derive from `TransformException`):

| Exception | When |
|---|---|
| `LookupException` | Nobody has broadcast that frame yet |
| `ConnectivityException` | The two frames are not connected in the tree / no value yet / cycle |
| `ExtrapolationException` | Requested time is outside the history ("history is a–b s but c s was requested") |

## Viewer plugin

The web viewer display for this library lives here in `viz/` (like srf-nav's), built only where srf-viz's `srf_viz::web` exists:

| Viewer | Target | Register |
|---|---|---|
| Web | `srf_tf::viz_web` | `srf_tf::viz::register_web_plugins(registry, {"tf"})` (`srf_tf_web_plugins.hpp`) — TF frame axes and the URDF robot model (visual, collision, link and joint axes) on the 2D and 3D views, with the Visual / Collision / Axes / Joint Axes buttons. It only draws: the TF buffer and URDF parsing stay in the srf-viz core, which relays `tf`, `tf_static`, `robot_description`, `joint_states` (`/plugins/tf.js`, no panel). In 3D, frames are drawn at their height (z; floor frames are lifted 4 cm, tilt is ignored) |

## Build

Put srf-engine next to this repo (or pass `-DSRF_ENGINE_DIR=`; without either it is fetched from GitHub once):

```bash
git clone https://github.com/dooboostore-robotics/srf-engine.git
git clone https://github.com/dooboostore-robotics/srf-tf.git && cd srf-tf
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j"$(nproc)"
ctest --test-dir build --output-on-failure      # srf_tf_tests
```

In your project, after srf-engine:

```cmake
add_subdirectory(../srf-tf srf_tf)
target_link_libraries(my_robot PRIVATE srf_tf::srf_tf)
```

## License

MIT — see [LICENSE](LICENSE).
