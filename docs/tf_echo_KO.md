[English](tf_echo.md) · 한국어

# tf_echo — 두 프레임 사이의 변환을 주기적으로 찍기

> **요약**: `target_frame` 에서 본 `source_frame` 의 변환을 `rate` Hz 마다 로그로 남긴다 (콘솔 + `rosout`). 출력 형식은 ROS 의 `tf2_echo` 와 같다.

## 언제 쓰나

- TF 트리가 잘 이어졌는지, 센서 자리가 맞는지 **눈으로 확인** 할 때.
- `srf topic echo rosout` 으로 멀리서 로봇의 자세를 볼 때 (로그가 토픽으로도 나간다).

## 흐름도

```mermaid
flowchart LR
    TF["tf / tf_static"] --> L[TransformListener]
    L --> B[(Buffer)]
    T["타이머 (1/rate 초)"] --> E[tf_echo.tick]
    B -- "lookup_transform(target, source)" --> E
    E -- "info 로그" --> C[콘솔 + rosout]
```

```mermaid
stateDiagram-v2
    state "쉼" as Idle
    state "조회" as Lookup
    state "성공" as Success
    state "실패" as Failure
    [*] --> Idle: target 이나 source 가 비었음
    Idle --> Lookup: 두 이름 다 있음
    Lookup --> Success: 조회됨 → info 로그
    Lookup --> Failure: TransformException
    Failure --> Failure: 같은 오류는 다시 안 찍음
    Failure --> Success: "조회가 다시 된다" info 로그, 그다음 값
    Success --> Lookup: 다음 타이머
```

## 동작 원리

1. 노드가 자기 `Buffer` 와 `TransformListener` 를 갖는다.
2. `rate` Hz 타이머마다 `buffer.lookup_transform(target_frame, source_frame)` 을 부른다 (시각을 주지 않으므로 **모두에게 있는 가장 최근 시각** 의 변환이 온다).
3. 되면 이 형식으로 info 로그를 남긴다:
   ```
   At time 12.345
   - Translation: [0.100, 0.000, 0.200]
   - Rotation: in Quaternion [0.000, 0.000, 0.000, 1.000]
   - Rotation: in RPY (radian) [0.000, 0.000, 0.000]
   ```
4. 안 되면 오류 글을 경고로 한 번 찍고, **같은 오류가 이어지는 동안은 조용하다**. 다시 되면 "`<target> -> <source> 조회가 다시 된다`" 를 남긴다.
5. `target_frame` 이나 `source_frame` 이 비어 있으면 아무것도 하지 않는다.

## 인터페이스

### 토픽

| 방향 | 이름 | 타입 | QoS | 설명 |
|---|---|---|---|---|
| 입력 | `tf` | `tf2_msgs/TFMessage` | `QOS_TF` | (TransformListener, Reentrant) |
| 입력 | `tf_static` | `tf2_msgs/TFMessage` | `QOS_TF_STATIC` | |
| 출력 | `rosout` | `rcl_interfaces/Log` | `QOS_DEFAULT` | 노드의 logger 가 낸다 |

### 파라미터

| 이름 | 타입 | 기본값 | 검사 | 설명 |
|---|---|---|---|---|
| `target_frame` | string | `""` | | 기준 프레임 (예: `map`) |
| `source_frame` | string | `""` | | 볼 프레임 (예: `base_footprint`) |
| `rate` | double | `1.0` | > 0 | 찍는 속도 (Hz). 바꾸면 타이머를 다시 만든다 |

## 예제

```cpp
#include "srf_tf/nodes/tf_echo_node.hpp"

nodes.push_back(std::make_unique<srf_tf::TfEchoNode>(
    context, "tf_echo",
    std::map<std::string, srf_engine::ParamValue>{
        {"target_frame", std::string("map")},
        {"source_frame", std::string("base_footprint")},
        {"rate", 2.0},
    }));
```

`target_frame`/`source_frame` 은 타이머마다 읽으므로, 실행 중에 파라미터 서비스로 바꾸면 바로 적용된다.

## ROS 2 와 다른 점

- 명령줄 도구가 아니라 **노드** 다. App 에 넣고 파라미터로 볼 대상을 바꾼다.
- stdout 이 아니라 노드 로그 (콘솔 + `rosout` 토픽) 로 나가므로 녹화하고 멀리서 볼 수 있다.

## 주의와 한계

- 특정 시각의 변환을 조회할 수 없고, 소수 자릿수를 정하는 설정도 없다.

## 관련 문서

- [TF](../README_KO.md#사용법) · [구조](architecture_KO.md)
- [robot_state_publisher](robot_state_publisher_KO.md)

## 소스 위치

- [`include/srf_tf/nodes/tf_echo_node.hpp`](../include/srf_tf/nodes/tf_echo_node.hpp)
- [`src/nodes/tf_echo_node.cpp`](../src/nodes/tf_echo_node.cpp)
