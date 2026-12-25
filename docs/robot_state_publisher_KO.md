[English](robot_state_publisher.md) · 한국어

# robot_state_publisher — URDF 로 로봇 몸 안의 TF 만들기

> **요약**: `robot_description` 파라미터 (URDF 글) 를 읽어 `robot_description` 토픽 (latched), 고정 관절의 `tf_static`, 움직이는 관절의 `tf` (`joint_states` 가 올 때마다) 를 낸다. ROS 의 `robot_state_publisher` 와 같은 일을 한다.

## 언제 쓰나

- 로봇 링크 (바퀴, 라이다, 카메라, 팔 마디 …) 사이의 프레임 관계를 **URDF 파일 하나에** 적고 TF 로 내고 싶을 때.
- 뷰어 (Qt, 웹) 가 로봇 모델 (메시) 을 그리게 하고 싶을 때. 뷰어는 `robot_description` 토픽을 구독한다.
- `base_footprint → base_scan` 같은 센서 자리가 필요한 노드를 쓸 때 ([cartographer](https://github.com/dooboostore-robotics/srf-cartographer/blob/main/README_KO.md), [collision_monitor](https://github.com/dooboostore-robotics/srf-nav/blob/main/docs/collision_monitor_KO.md), nav2 costmap 등).

## 흐름도

```mermaid
flowchart LR
    P["robot_description 파라미터<br/>(URDF 문자열)"] --> R[robot_state_publisher]
    J["joint_states<br/>(관절 각도/위치)"] --> R
    R -- "robot_description<br/>(std_msgs/String, latched)" --> V[뷰어 · 다른 노드]
    R -- "tf_static<br/>(고정 관절, 한 번)" --> B[TF 버퍼]
    R -- "tf<br/>(움직이는 관절, joint_states 마다)" --> B
```

```mermaid
flowchart TD
    A[robot_description 을 주거나 바꿈] --> V{URDF 검사 통과?}
    V -- 아니오 --> REJ[파라미터 변경 거절<br/>앞의 값 유지]
    V -- 예 --> PARSE[parse_urdf]
    PARSE --> M[움직이는 관절 표 만들기<br/>continuous · revolute · prismatic]
    PARSE --> T1[robot_description 토픽 발행, latched]
    PARSE --> T2[고정 관절 → tf_static 발행]
    PARSE --> W[floating · planar 관절은 경고하고 건너뜀]
```

## 동작 원리

1. **확인하고 다시 만들기**: `robot_description` 은 검사가 달린 파라미터다 (`parse_urdf` 가 되는지 본다). 틀린 URDF 면 **바꾸는 것 자체를 거절하므로** 앞의 로봇이 그대로 남는다. 빈 문자열은 되고, "아직 로봇이 없다" 는 뜻이다. 값이 바뀌면 (`on_change`) 모두 처음부터 다시 만든다.
2. **고정 관절** (`type="fixed"`): 관절의 `<origin xyz rpy>` 를 `parent → child` 변환으로 바꿔 `tf_static` 에 한 번 낸다. `tf_static` 은 latched 라 늦게 듣기 시작한 쪽도 받는다.
3. **움직이는 관절** (`continuous`, `revolute`, `prismatic`): `joint_states` 가 올 때마다 `tf` 로 낸다
   - 도는 관절: `origin ∘ rotation(axis, position)`
   - 미끄러지는 관절: `origin ∘ translation(axis × position)`
   스탬프는 `joint_states.header.stamp` 다.
4. **모르는 관절 이름**: URDF 의 움직이는 관절이 아닌 이름은 무시하고, 이름마다 한 번 디버그 로그를 남긴다 (그래서 바퀴와 팔이 서로 다른 드라이버에서 와도 된다).
5. **길이 확인**: `joint_states` 의 `name` 과 `position` 길이가 다르면 오류 로그를 남기고 그 메시지를 버린다.
6. **xacro**: [URDF 파서](https://github.com/dooboostore-robotics/srf-engine/blob/main/docs/README_KO.md#urdf) 는 `${name}` 인자 바꿔 넣기만 안다. 이 노드는 기본 인자 (`namespace=""`) 로 읽는다.

## 인터페이스

### 토픽

| 방향 | 이름 | 타입 | QoS | 설명 |
|---|---|---|---|---|
| 입력 | `joint_states` | `sensor_msgs/JointState` | `QOS_DEFAULT` | 관절 위치 |
| 출력 | `robot_description` | `std_msgs/String` | `QOS_LATCHED` | URDF 원문 |
| 출력 | `tf_static` | `tf2_msgs/TFMessage` | `QOS_TF_STATIC` | 고정 관절 |
| 출력 | `tf` | `tf2_msgs/TFMessage` | `QOS_TF` | 움직이는 관절 |

### 파라미터

| 이름 | 타입 | 기본값 | 검사 | 설명 |
|---|---|---|---|---|
| `robot_description` | string | `""` | 비었거나 `parse_urdf` 가 됨 | URDF 글. 실행 중에 바꾸면 모두 다시 만든다 |
| `publish_tf` · `enable_tf_static` · `enable_robot_description` | bool | `true` | | 그 토픽을 낸다. 실행 중에 바꿀 수 있다. `publish_tf` 가 꺼져 있으면 `joint_states` 를 무시한다. latched 토픽이 꺼진 동안 바꾼 URDF 는 그 토픽을 켤 때 나간다 |

## 예제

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

실행 중에 바꾸기 (다른 노드에서):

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

(`call_service` 와 `logger()` 는 내 노드의 멤버다.) 파라미터 서비스를 쓰는 법은 [엔진 안내: 파라미터 서비스](https://github.com/dooboostore-robotics/srf-engine/blob/main/docs/README_KO.md#파라미터-서비스) 를 보라. 읽은 결과는 `rsp.robot()` 으로 얻는다 (`const UrdfRobot*`, 없으면 `nullptr`).

## ROS 2 와 다른 점

- `floating` 과 `planar` 관절은 지원하지 않는다 (경고하고 건너뛴다).
- `mimic` 관절이 없고, `publish_frequency`, `ignore_timestamp`, `frame_prefix` 같은 ROS 파라미터도 없다. TF 는 `joint_states` 가 올 때만 낸다.
- 틀린 URDF 는 파라미터 검사에서 거절되므로 실행 중에 로봇이 사라지는 일이 없다.

## 주의와 한계

- 움직이는 관절의 TF 는 `joint_states` 가 와야 생긴다. 바퀴 관절 상태를 아무도 내지 않으면 바퀴 링크의 TF 가 없어 뷰어에 바퀴가 안 보일 수 있다.
- URDF 를 바꿔 고정 관절이 **사라져도** 앞의 `tf_static` 기록은 남는다 (지우는 메시지가 없다).
- `robot_description` 을 바꾸는 일은 파라미터 서비스를 부른 스레드에서, `joint_states` 콜백은 노드의 strand 에서 돈다. 둘 다 관절 표를 만질 때 같은 mutex 를 잡으므로 `joint_states` 가 오는 중에 URDF 를 바꿔도 안전하다. 새 관절 표는 다음 `joint_states` 메시지부터 쓴다.

## 관련 문서

- [엔진 안내: URDF](https://github.com/dooboostore-robotics/srf-engine/blob/main/docs/README_KO.md#urdf) · [TF](../README_KO.md#사용법) · [구조](architecture_KO.md)
- [tf_echo](tf_echo_KO.md) — 만든 TF 를 확인하기
- [diff_drive_odometry](https://github.com/dooboostore-robotics/srf-localization/blob/main/docs/diff_drive_odometry_KO.md) — `odom → base_footprint`

## 소스 위치

- [`include/srf_tf/nodes/robot_state_publisher_node.hpp`](../include/srf_tf/nodes/robot_state_publisher_node.hpp)
- [`src/nodes/robot_state_publisher_node.cpp`](../src/nodes/robot_state_publisher_node.cpp)
- [`include/srf_engine/urdf.hpp`](https://github.com/dooboostore-robotics/srf-engine/blob/main/include/srf_engine/urdf.hpp)
