English · [한국어](architecture_KO.md)

# Architecture

> **Summary**: A library and two nodes. `TransformListener` fills a `Buffer` from `tf` and `tf_static`, your node asks the buffer. [robot_state_publisher](robot_state_publisher.md) makes TF out of the URDF, [tf_echo](tf_echo.md) prints it. How to use them is in the [README](../README.md#usage).

## Parts

```mermaid
flowchart LR
    BR["TransformBroadcaster<br/>StaticTransformBroadcaster"] -->|"tf · tf_static"| L["TransformListener"]
    RSP["robot_state_publisher"] --> BR
    subgraph N["your node, tf_echo, …"]
        L --> B["Buffer"]
        B --> Q["lookup_transform<br/>can_transform · transform"]
    end
```

| Part | Code | What it does |
|---|---|---|
| buffer | `buffer.hpp`, `buffer.cpp` | The tree (child → parent), one transform per static frame, `cache_time` seconds of history per moving frame |
| topics | `tf_topics.hpp`, `tf_topics.cpp` | Listener and broadcasters. A transform the buffer refuses is logged, the rest of the message still counts |
| robot_state_publisher | `RobotStatePublisherNode` | URDF → `robot_description`, `tf_static`, `tf` |
| tf_echo | `TfEchoNode` | Logs one transform at `rate` |
| robot_body | `robot_body.hpp`, `robot_body.cpp` | The collision shapes of the URDF, to leave the robot's own body out of sensor points |
| viewers | `viz/` | Web, Qt and terminal plugins |

Each node that needs TF has its own buffer and listener.

## Threads

This library starts no thread. `Buffer` has its own lock and may be used from any thread.

- **Listener**: its callbacks are reentrant: they do not wait behind the other callbacks of the node. So a callback may wait in `lookup_transform(…, timeout)` while new TF comes in on another worker. With `executor_threads = 0` (tests, simulation) callbacks run on the thread that publishes: if that same thread waits in a lookup, nothing new arrives and the timeout runs out.
- **robot_state_publisher**: `joint_states` runs on the node's strand, a new URDF on the thread that set the parameter. One mutex guards the joint table.
- **tf_echo**: a timer on the node's strand.

## Flow

One lookup that has to wait:

```mermaid
sequenceDiagram
    participant P as robot_state_publisher, SLAM …
    participant L as TransformListener
    participant B as Buffer
    participant N as your node
    P->>L: tf up to 10.00 s
    L->>B: set_transform
    N->>B: lookup_transform(map, base_scan, 10.02, timeout 0.5)
    Note over B: no history at 10.02 yet: waits
    P->>L: tf at 10.05 s
    L->>B: set_transform
    alt all frames on the path reach 10.02
        B-->>N: transform, interpolated between 10.00 and 10.05
    else still missing after 0.5 s
        B-->>N: ExtrapolationException, LookupException<br/>or ConnectivityException
    end
    P->>L: a transform that would close a circle
    L->>B: set_transform
    B-->>L: ConnectivityException, logged as a warning
```

## Messages

This repository defines no message. It uses `tf2_msgs/TFMessage`, `geometry_msgs/TransformStamped`, `sensor_msgs/JointState` and `std_msgs/String` of [srf-engine](https://github.com/dooboostore-robotics/srf-engine) (`srf_engine/msgs.hpp`), which have the fields of the ROS 2 messages.
