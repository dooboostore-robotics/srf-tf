[English](architecture.md) · 한국어

# 구조

> **요약**: 라이브러리 하나와 노드 둘이다. `TransformListener` 가 `tf` 와 `tf_static` 으로 `Buffer` 를 채우고, 내 노드는 그 버퍼에 묻는다. [robot_state_publisher](robot_state_publisher_KO.md) 는 URDF 로 TF 를 만들고, [tf_echo](tf_echo_KO.md) 는 그것을 찍어 보인다. 쓰는 법은 [README](../README_KO.md#사용법) 에 있다.

## 부분

```mermaid
flowchart LR
    BR["TransformBroadcaster<br/>StaticTransformBroadcaster"] -->|"tf · tf_static"| L["TransformListener"]
    RSP["robot_state_publisher"] --> BR
    subgraph N["내 노드, tf_echo, …"]
        L --> B["Buffer"]
        B --> Q["lookup_transform<br/>can_transform · transform"]
    end
```

| 부분 | 코드 | 하는 일 |
|---|---|---|
| 버퍼 | `buffer.hpp`, `buffer.cpp` | 트리 (자식 → 부모). 고정 프레임은 변환 하나, 움직이는 프레임은 `cache_time` 초의 이력 |
| 토픽 | `tf_topics.hpp`, `tf_topics.cpp` | 리스너와 브로드캐스터. 버퍼가 거절한 변환은 로그로 남기고, 메시지의 나머지는 그대로 받는다 |
| robot_state_publisher | `RobotStatePublisherNode` | URDF → `robot_description`, `tf_static`, `tf` |
| tf_echo | `TfEchoNode` | 변환 하나를 `rate` 로 로그에 찍는다 |
| robot_body | `robot_body.hpp`, `robot_body.cpp` | URDF 의 충돌 형상. 센서 점에서 로봇 자신의 몸을 뺄 때 쓴다 |
| 뷰어 | `viz/` | 웹 · Qt · 터미널 플러그인 |

TF 가 필요한 노드는 저마다 자기 버퍼와 리스너를 갖는다.

## 스레드

이 라이브러리는 스레드를 만들지 않는다. `Buffer` 는 자기 잠금이 있어 어느 스레드에서나 쓸 수 있다.

- **리스너**: 콜백이 reentrant 다. 노드의 다른 콜백 뒤에서 기다리지 않는다. 그래서 콜백이 `lookup_transform(…, timeout)` 에서 기다리는 동안에도 다른 워커로 새 TF 가 들어온다. `executor_threads = 0` (시험, 시뮬레이션) 이면 콜백은 발행하는 스레드에서 돈다. 바로 그 스레드가 조회에서 기다리면 새것이 오지 않아 제한 시간이 다 된다.
- **robot_state_publisher**: `joint_states` 는 노드의 strand 에서, 새 URDF 는 파라미터를 바꾼 스레드에서 처리한다. 관절 표는 mutex 하나가 지킨다.
- **tf_echo**: 노드의 strand 에서 도는 타이머.

## 흐름

기다려야 하는 조회 하나:

```mermaid
sequenceDiagram
    participant P as robot_state_publisher, SLAM …
    participant L as TransformListener
    participant B as Buffer
    participant N as 내 노드
    P->>L: 10.00 s 까지의 tf
    L->>B: set_transform
    N->>B: lookup_transform(map, base_scan, 10.02, timeout 0.5)
    Note over B: 10.02 의 이력이 아직 없다: 기다린다
    P->>L: 10.05 s 의 tf
    L->>B: set_transform
    alt 길 위의 모든 프레임이 10.02 까지 옴
        B-->>N: 10.00 과 10.05 사이를 보간한 변환
    else 0.5 s 뒤에도 없음
        B-->>N: ExtrapolationException, LookupException<br/>또는 ConnectivityException
    end
    P->>L: 고리를 만들 변환
    L->>B: set_transform
    B-->>L: ConnectivityException, 경고 로그
```

## 메시지

이 저장소는 메시지를 정의하지 않는다. [srf-engine](https://github.com/dooboostore-robotics/srf-engine) 의 `tf2_msgs/TFMessage`, `geometry_msgs/TransformStamped`, `sensor_msgs/JointState`, `std_msgs/String` (`srf_engine/msgs.hpp`) 을 쓰고, 필드는 ROS 2 메시지와 같다.
