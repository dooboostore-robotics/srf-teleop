[English](architecture.md) · 한국어

# 구조

> **요약**: 서로 독립인 두 부분이다. 라이브러리 `srf_teleop`은 팔로워 로봇에서 도는 노드 하나, `leader_follower`다. `viz/`의 뷰어 플러그인은 [srf-viz](https://github.com/dooboostore-robotics/srf-viz) 뷰어 안에서 키와 버튼을 `cmd_vel_teleop`으로 바꾼다. 노드의 토픽, 서비스, 파라미터는 [leader_follower](leader_follower_KO.md)에, 키와 속도는 [README](../README_KO.md#뷰어-플러그인)에 있다.

## 부품

```mermaid
flowchart LR
    subgraph VIEW["뷰어 (웹 · Qt · 터미널)"]
        K["키 · 버튼"] --> S["모는 동안<br/>20 Hz로 되풀이"]
    end
    S -->|cmd_vel_teleop| MUX["twist_mux"]
    LC["리더 Context<br/>듣기만 한다"] --> N
    subgraph F["팔로워 App"]
        N["leader_follower"]
        MUX
        A["팔 controller"]
    end
    N -->|cmd_vel_leader| MUX
    N -->|arm_joint_command| A
```

| 부품 | 코드 | 하는 일 |
|---|---|---|
| 노드 | `src/nodes/leader_follower_node.cpp` | 10 ms마다 `tick`: `tick_arm`은 관절 값을 제한해서 보내고 `tick_base`는 바퀴를 맡는다. `trouble`은 리더를 따라갈 수 없는 까닭을 말한다 |
| 웹 플러그인 | `viz/web/front/*.ts` → `artifacts/viz/web/srf_teleop.js` | `DriveKeys`(키보드)와 `HeldDrive`(버튼)가 명령을 되풀이하고 멈춘다. `Speed`는 둘이 같이 쓰고, `TeleopPlugin`이 패널이다. `srf_teleop_web_plugins.cpp`는 파일을 등록만 한다. 두 패널이 같은 파일이다 |
| Qt 플러그인 | `viz/qt/teleop_plugin.cpp` | Qt 뷰어용으로 같은 패널과 키 |
| 터미널 플러그인 | `viz/tui/teleop_plugin.cpp`, `teleop_dialog.cpp` | 주 메뉴의 줄과 창 |
| 터미널 모델 | `viz/core/` | `TeleopModel`(키 → 방향과 속도), `GroundProfile` · `DroneProfile`(어떤 키, 어떤 한도), `TeleopSender`(명령을 되풀이), `TeleopChannel`(대상들에게 보냄) |

## 스레드

- **`leader_follower`**: 노드가 띄우는 스레드는 없다. 자기 구독, 서비스, 10 ms 타이머가 노드의 strand에서 하나씩 차례로 돈다. 리더의 메시지는 두 번째 `Context`에서, 그 strand 밖으로 들어오므로 mutex 하나로 상태를 지킨다.
- **웹과 Qt**: 브라우저 페이지나 Qt 화면 스레드의 50 ms 타이머가, 키나 버튼을 누르고 있는 동안 명령을 되풀이한다.
- **터미널**: `TeleopSender`가 자기 스레드(20 Hz)를 갖는다. 화면을 그리는 것이 느려도 로봇에서 명령이 끊기지 않게 하려는 것이다. 화면이 1초 동안 조용하면 멈춤을 보낸다. 멈춤은 세 번 보내고 그 뒤로는 아무것도 보내지 않는다. teleop의 0이 내비게이션을 막지 않게 하려는 것이다.

## 흐름

`leader_follower`로 팔과 바퀴를 한 번 쓰는 과정:

```mermaid
sequenceDiagram
    participant P as 사람
    participant L as 리더 App
    participant N as leader_follower
    participant R as 팔로워 로봇
    P->>L: 손으로 움직일 수 있게 토크를 끈다
    L->>N: joint_states, torque_state "off"
    P->>N: leader_follower/enable_arm true
    alt 리더가 조용하거나 토크가 꺼져 있지 않다
        N-->>P: 거절, 까닭과 함께
    else
        N-->>P: 받아들임
        N->>R: arm_joint_command, 리더의 자세까지 천천히
        N->>R: arm_joint_command, 1:1
    end
    P->>N: leader_follower/enable_base true
    N->>R: cmd_vel_leader
    Note over L,N: 연결이 leader_timeout (0.2 s) 동안 끊긴다
    N->>R: cmd_vel_leader 0, 한 번
    Note over N: 바퀴: 꺼짐, 다시 켜야 한다<br/>팔: 그대로 유지, 명령을 더 내지 않는다
    L->>N: joint_states가 다시 온다
    N->>R: arm_joint_command, 리더의 자세까지 천천히
```

뷰어 플러그인에서는 키를 놓으면 0을 보낸다. 그 전에 뷰어나 연결이 죽으면 `twist_mux`가 자기 timeout 뒤에 그 입력을 버리고 로봇이 멈춘다.

## 상태

팔 쪽(`leader_follower/state`의 `arm`):

```mermaid
stateDiagram-v2
    [*] --> off
    off --> align: enable_arm을 받아들임
    align --> follow: 명령과 잰 관절이 모두 리더의 자세에 왔다
    align --> hold: 리더가 조용하거나 토크가 꺼져 있지 않다
    follow --> hold: 리더가 조용하거나 토크가 꺼져 있지 않다
    hold --> align: 리더가 돌아왔다
    align --> off: enable_arm false, 또는 자기 토크가 꺼짐
    follow --> off: enable_arm false, 또는 자기 토크가 꺼짐
    hold --> off: enable_arm false, 또는 자기 토크가 꺼짐
```

`align`에서 그리퍼는 기다리지 않는다. 물건을 쥐고 닫힌 그리퍼는 리더의 위치까지 갈 수 없기 때문이다.

바퀴 쪽은 `on` 아니면 `off`다. 문제가 생기면 `off`가 되고, `enable_base`를 다시 부를 때까지 꺼져 있다.

## 메시지

이 저장소는 메시지를 새로 정의하지 않는다. [srf-engine](https://github.com/dooboostore-robotics/srf-engine)(`srf_engine/msgs.hpp`)의 `sensor_msgs/JointState`, `geometry_msgs/Twist`, `std_msgs/String`, `std_srvs/SetBool`을 쓴다. `leader_follower/state`의 JSON은 [leader_follower](leader_follower_KO.md#인터페이스)에 적혀 있다.
