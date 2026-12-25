[English](leader_follower.md) · 한국어

# leader_follower

> **요약**: 사람이 *리더* 로봇을 손으로 움직이면 *팔로워* 로봇이 따라 한다. 팔은 관절 하나하나, 바퀴는 몸체 속도로 따라 한다. 팔로워에서 돌고, 두 부분 모두 꺼진 채로 시작한다.

```mermaid
flowchart LR
  subgraph L["리더 앱"]
    LJ["joint_states"]
    LT["arm/torque_state · wheel/torque_state"]
  end
  LJ --> N[leader_follower]
  LT --> N
  N -- arm_joint_command --> A[팔 controller]
  N -- cmd_vel_leader --> M[twist_mux]
```

두 로봇은 토픽 이름이 같아서, 앱끼리 바로 이으면 `cmd_vel`, `arm_joint_command`, `tf`가 섞인다. 그래서 이 노드는 리더를 듣기만 하는 두 번째 `Context`를 받는다.

```cpp
#include "srf_teleop/nodes/leader_follower_node.hpp"

// leader: a second srf_engine::App in this program, connected to the leader robot and publishing nothing
nodes.push_back(std::make_unique<srf_teleop::LeaderFollowerNode>(context, leader.context()));
```

## 동작

- **팔**: `off` → `align`(리더의 자세까지 천천히) → `follow`(1:1). 리더가 조용해지거나 토크가 꺼져 있지 않으면 `hold`(마지막 명령 유지)로 갔다가 다시 `align`. 끄면 명령만 멈추고 팔은 자세를 유지한다. 팔로워 자신의 팔 토크가 `off`가 되면 팔 쪽은 **스스로 꺼진다**. 힘 빠진 팔에 명령이 쌓이면 토크가 돌아올 때 팔이 튀기 때문이다.
- **바퀴**: 리더의 바퀴 속도를 몸체의 v · w로 바꾸고, 작은 값은 0으로 만들고, 속도와 가속도를 제한한다. 바퀴 각도까지 맞추지는 않으므로 어긋남이 쌓인다. 같은 문제가 생기거나 팔로워 자신의 바퀴 토크가 `off`가 되면 바로 0을 보내고 **스스로 꺼진다**. 다시 켜 줘야 한다.
- **토크 상태**: `"on"`, `"off"`, `"unknown"` 가운데 하나. 로봇의 하드웨어 드라이버가 적어도 `leader_timeout`마다 되풀이해서 낸다(예: `opencr_srf::TorqueNode`, 20 Hz). 리더 보드가 살아 있다는 신호이기도 하다. 드라이버와 이 노드는 서로를 include하지 않는다. 양쪽이 토픽 이름과 `QOS_TORQUE_STATE`(0.2 s보다 오래된 메시지는 버린다)를 각자 적어 둔다.

- **E-STOP**: 팔로워 자신의 `hardware/e_stop`이 true가 되면 두 쪽이 모두 **스스로 꺼지고**, 풀 때까지 켤 수 없다. 푼 뒤에는 사람이 다시 켠다. 리더의 E-STOP은 이 노드에게는 움직이지 않는 리더로만 보인다.
- **켜기를 거절할 때**: 리더가 조용할 때, 리더의 토크가 `off`가 아닐 때, 팔로워 자신의 토크가 `off`일 때. 팔은 팔로워 자신의 `joint_states`도 한 번은 받아야 한다.
- **덜 찬 리더 메시지** (관절이나 바퀴가 빠졌거나 숫자가 아님): 버린다. 그래서 조용한 것으로 친다.
- `twist_mux`에는 기본으로 `cmd_vel_leader` 입력이 없다. `teleop`보다 낮은 우선순위로 하나 더해서, 뷰어 앞의 사람이 이기게 한다.

스레드, 한 번 쓰는 과정 처음부터 끝까지, 상태 그림: [구조](architecture_KO.md).

## 인터페이스

| 방향 | 이름 | 타입 |
|---|---|---|
| 입력 (리더) | `joint_states` | `sensor_msgs/JointState`. 팔 관절, `wheel_left_joint`, `wheel_right_joint`와 그 속도가 들어 있다 |
| 입력 (리더와 자신) | `arm/torque_state` · `wheel/torque_state` | `std_msgs/String` |
| 입력 (자신) | `joint_states` | `sensor_msgs/JointState` |
| 입력 (자신) | `hardware/e_stop` | `std_msgs/Bool`, latched |
| 출력 | `arm_joint_command` | `sensor_msgs/JointState`, 팔 쪽이 맞추거나 따라가는 동안 100 Hz |
| 출력 | `cmd_vel_leader` | `geometry_msgs/Twist` (`QOS_CMD_VEL`), 바퀴 쪽이 켜져 있는 동안 100 Hz |
| 출력 | `leader_follower/state` | `std_msgs/String` JSON `{arm, arm_reason, base, base_reason}`, latched |
| 출력 | `leader/joint_states` | 받은 그대로의 리더 메시지 (녹화, 뷰어용) |
| 서비스 | `leader_follower/enable_arm` · `leader_follower/enable_base` | `std_srvs/SetBool`. 거절할 때는 까닭을 말한다 |

| 파라미터 | 기본값 | |
|---|---|---|
| `joints` | `joint1` … `joint4`, `gripper_left_joint` | 읽기 전용, 정확히 다섯 개 |
| `lower_limits` | -2.8274, -1.7907, -0.9425, -1.7907, -0.010 | OpenMANIPULATOR-X, rad, 그리퍼는 m. 정확히 다섯 개 |
| `upper_limits` | 2.8274, 1.5708, 1.3823, 2.0420, 0.019 | 위와 같음 |
| `align_speed` · `align_gripper_speed` | 0.3 rad/s · 0.01 m/s | |
| `align_tolerance` | 0.1 rad | 1:1로 넘어가기 전에 팔로워의 잰 관절이 이만큼 가까워야 한다 |
| `max_joint_speed` · `max_gripper_speed` | 1.4 rad/s · 0.1 m/s | |
| `gripper_closing` | 0.005 m | 리더의 그리퍼가 이보다 더 닫히면 끝까지 닫는다 |
| `wheel_radius` · `wheel_separation` | 0.033 · 0.287 m | 리더의 치수 |
| `max_linear_speed` · `max_angular_speed` | 0.22 m/s · 1.0 rad/s | |
| `max_linear_accel` · `max_angular_accel` | 1.0 m/s² · 4.0 rad/s² | 문제가 생겨 멈출 때는 쓰지 않는다 |
| `linear_deadband` · `angular_deadband` | 0.005 m/s · 0.03 rad/s | 이보다 느리면 0 |
| `leader_timeout` | 0.2 s | |
| `enable_command` · `enable_cmd_vel` | `true` | 두 명령 토픽을 켜고 끈다 |

`joints` 말고는 모두 실행 중에 바꿀 수 있다. 속도, 가속도, 치수, 제한 시간은 0보다 커야 하고, 두 deadband는 0 이상이어야 한다.
