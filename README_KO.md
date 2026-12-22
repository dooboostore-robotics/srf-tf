[English](README.md) · 한국어

# srf-tf — 좌표 변환 (TF)

> **요약**: srf 로봇의 frame tree. **`Buffer`**는 frame(map, odom, body, lidar, camera …) 사이의 변환을 timestamp별 history와 함께 보관하고 lookup 시 보간한다. **`TransformListener`**는 `tf` / `tf_static` topic에서 받아 Buffer를 채우고, **`TransformBroadcaster`** / **`StaticTransformBroadcaster`**는 그 topic으로 publish 한다. Node: **robot_state_publisher**(URDF → TF)와 **tf_echo**. ROS 2의 tf2, tf2_ros, robot_state_publisher, tf2_echo와 같은 역할이다.

[srf 패밀리](https://github.com/dooboostore-robotics/srf#the-srf-family)의 하나로, [srf-engine](https://github.com/dooboostore-robotics/srf-engine) 위에 만든 static 라이브러리 하나, `srf_tf`(CMake target `srf_tf::srf_tf`)다. srf-engine에서 떼어 냈다(예전에는 `srf_engine/tf/`와 `srf_engine::nodes::RobotStatePublisher` / `TfEcho`, namespace `srf_engine`). topic, QoS, node 이름, 파라미터는 그대로다. quaternion / transform 수학은 srf-engine에 남아 있다(`srf_engine/math.hpp`, `srf_engine::math`).

| 헤더 | 내용 |
|---|---|
| `srf_tf/buffer.hpp` | `Buffer`, `TransformException`, `LookupException`, `ConnectivityException`, `ExtrapolationException` |
| `srf_tf/tf_topics.hpp` | `TransformListener`, `TransformBroadcaster`, `StaticTransformBroadcaster`, `TF_TOPIC_NAME`, `TF_STATIC_TOPIC_NAME` |
| `srf_tf/nodes/robot_state_publisher_node.hpp` | `RobotStatePublisherNode` — [문서](docs/robot_state_publisher.md) |
| `srf_tf/nodes/tf_echo_node.hpp` | `TfEchoNode` — [문서](docs/tf_echo.md) |
| `srf_tf/robot_body.hpp` | `BodyShape`, `body_shapes()`, `inside()` — URDF 링크의 충돌 모양 (상자 · 원기둥 · 구, STL 메시는 외곽 상자) 으로 센서 점 중 자기 몸에 든 것을 가린다. `package://<패키지>/<경로>` 는 `packages[<패키지>]/<경로>` (App 의 표, 보통 `context.packages()`) 로 찾고, 못 읽은 메시는 빼고 `warnings` 에 적는다 |

## 사용법

로봇의 각 부분(map, odom, body, lidar, camera …)은 저마다 좌표 frame을 가진다. TF는 그 사이의 변환을 **tree**로 관리하고, timestamp별 history로 보간한다. 규약은 tf2와 같다: `Transform`은 "**child frame의 점을 parent frame으로**" 옮기고, quaternion은 `(x, y, z, w)`다.

```mermaid
flowchart TD
    map -- "cartographer" --> odom
    odom -- "ekf / diff_drive_odometry" --> base_footprint
    base_footprint -- "robot_state_publisher (tf_static)" --> base_link
    base_link -- "tf_static" --> base_scan
    base_link -- "tf (joint_states)" --> wheel_left_link
```

### Broadcast 하기

```cpp
srf_tf::TransformBroadcaster tf(*this);              // tf (움직이는 변환, QOS_TF)
srf_tf::StaticTransformBroadcaster static_tf(*this); // tf_static (고정 변환, latched)

srf_engine::msgs::TransformStamped t;
t.header = {now(), "odom"};        // parent
t.child_frame_id = "base_footprint";
t.transform.translation = {x, y, 0.0};
t.transform.rotation = srf_engine::math::from_yaw(yaw);
tf.send_transform(t);              // vector도 받는다
```

### 받아서 조회하기

```cpp
srf_tf::Buffer buffer;                              // cache_time = 10 s
srf_tf::TransformListener listener(buffer, *this);  // tf · tf_static subscribe (Reentrant)

auto t = buffer.lookup_transform("map", "base_scan");             // 가장 최근 공통 시각
auto t2 = buffer.lookup_transform("map", "base_scan", stamp);     // 그 시각 기준 (보간)
auto t3 = buffer.lookup_transform("map", "base_scan", {}, 0.5);   // 없으면 최대 0.5초 기다림
bool ok = buffer.can_transform("map", "base_scan");
auto p = buffer.transform(point_stamped, "map");                  // PointStamped / PoseStamped 변환
```

`lookup_transform(target, source)` = **source의 점을 target으로 옮기는 변환**(= target에서 본 source의 pose).

| 동작 | 설명 |
|---|---|
| 움직이는 변환 | child별, timestamp별 history를 `cache_time`초 동안 보관. 사이 시각은 보간한다(위치는 선형, 회전은 slerp) |
| 고정 변환 | 시간과 무관하게 하나만 보관 |
| 시각 생략 | 경로 위 움직이는 변환들의 **가장 최근 공통 시각** |
| `timeout > 0` | 변환이 나타날 때까지 최대 그만큼 기다렸다가 다시 시도 |
| 시계가 뒤로 감 | 최신보다 `cache_time` 넘게 옛 시각이 오면 (시뮬레이터 리셋, bag 반복 재생) 그 child 의 history 를 비우고 새로 받는다 |
| parent가 바뀜 | 경고를 남기고 그 child의 이전 history를 버린다 |
| 순환 | `ConnectivityException` |

예외(모두 `TransformException`을 상속):

| 예외 | 언제 |
|---|---|
| `LookupException` | 그 frame을 아직 아무도 broadcast 하지 않았다 |
| `ConnectivityException` | 두 frame이 tree에서 이어져 있지 않다 / 아직 값이 없다 / 순환 |
| `ExtrapolationException` | 요청한 시각이 history 밖이다("history is a–b s but c s was requested") |

## 뷰어 플러그인

이 라이브러리의 웹 뷰어 표시는 여기 `viz/`에 있고(srf-nav와 같은 방식), srf-viz의 `srf_viz::web` target이 있는 곳에서만 빌드된다:

| 뷰어 | Target | 등록 |
|---|---|---|
| 웹 | `srf_tf::viz_web` | `srf_tf::viz::register_web_plugins(registry, {"tf"})` (`srf_tf_web_plugins.hpp`) — TF 프레임 축과 URDF 로봇 모델 (visual · collision · 링크 축 · 관절 축) 을 2D · 3D 화면에 그리고 Visual / Collision / Axes / Joint Axes 버튼을 단다. 그리기만 한다: TF 버퍼와 URDF 해석은 srf-viz 코어가 가진다 (`tf` · `tf_static` · `robot_description` · `joint_states` 도 코어가 중계) (`/plugins/tf.js`, 패널 없음). 3D 화면에서는 프레임 높이 (z) 에 그린다 (바닥 프레임은 4 cm 띄움, 기울기는 안 본다) |

## 빌드

srf-engine을 이 repo 옆에 둔다(또는 `-DSRF_ENGINE_DIR=`를 준다. 둘 다 없으면 GitHub에서 한 번 받아 온다):

```bash
git clone https://github.com/dooboostore-robotics/srf-engine.git
git clone https://github.com/dooboostore-robotics/srf-tf.git && cd srf-tf
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j"$(nproc)"
ctest --test-dir build --output-on-failure      # srf_tf_tests
```

내 프로젝트에서는 srf-engine 다음에:

```cmake
add_subdirectory(../srf-tf srf_tf)
target_link_libraries(my_robot PRIVATE srf_tf::srf_tf)
```

## 라이선스

MIT — [LICENSE](LICENSE) 참고.
