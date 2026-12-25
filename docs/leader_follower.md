English · [한국어](leader_follower_KO.md)

# leader_follower

> **Summary**: A person moves the *leader* robot by hand; the *follower* robot copies it — the arm joint by joint, the wheels by body velocity. Runs on the follower. Both parts start switched off.

```mermaid
flowchart LR
  subgraph L["leader app"]
    LJ["joint_states"]
    LT["arm/torque_state · wheel/torque_state"]
  end
  LJ --> N[leader_follower]
  LT --> N
  N -- arm_joint_command --> A[arm controller]
  N -- cmd_vel_leader --> M[twist_mux]
```

The two robots use the same topic names, so linking the apps directly would mix `cmd_vel`, `arm_joint_command` and `tf`. The node therefore takes a second `Context` that only listens to the leader.

```cpp
#include "srf_teleop/nodes/leader_follower_node.hpp"

// leader: a second srf_engine::App in this program, connected to the leader robot and publishing nothing
nodes.push_back(std::make_unique<srf_teleop::LeaderFollowerNode>(context, leader.context()));
```

## How it works

- **Arm**: `off` → `align` (slowly to the leader's pose) → `follow` (1:1). When the leader goes silent or its torque is not off: `hold` (keeps the last command), then `align` again. Switching it off only stops the commands; the arm holds its pose. If the follower's own arm torque becomes `off`, the arm part **switches itself off**: commands piled up on a limp arm would make it jump when the torque returns.
- **Wheels**: the leader's wheel speeds become body v · w, small values become 0, speed and acceleration are limited. The wheel angle is not matched, so an offset adds up. On the same troubles, or when the follower's own wheel torque becomes `off`, it sends 0 at once and **switches itself off**: it has to be enabled again.
- **Torque state**: `"on"`, `"off"` or `"unknown"`, repeated by the robot's hardware driver at least every `leader_timeout` (e.g. `opencr_srf::TorqueNode` at 20 Hz). It is also the heartbeat of the leader's board. The driver and this node do not include each other: each side writes down the topic names and `QOS_TORQUE_STATE` (messages older than 0.2 s are dropped).

- **E-STOP**: when the follower's own `hardware/e_stop` turns true, both parts **switch themselves off** and cannot be enabled until the reset. After the reset a person enables them again. The leader's E-STOP reaches this node only as a leader that stopped moving.
- **Refused enabling**: while the leader is silent, its torque is not `off`, or the follower's own torque is `off`; the arm also needs the follower's own `joint_states` once.
- **Incomplete leader message** (a joint or wheel missing, or not a number): dropped, so it counts as silence.
- `twist_mux` has no input for `cmd_vel_leader` by default: add one, below `teleop` in priority, so that a person at the viewer wins.

Threads, one run from start to end, and the states as a figure: [architecture](architecture.md).

## Interface

| Direction | Name | Type |
|---|---|---|
| In (leader) | `joint_states` | `sensor_msgs/JointState` with the arm joints, `wheel_left_joint`, `wheel_right_joint` and their velocities |
| In (leader and own) | `arm/torque_state` · `wheel/torque_state` | `std_msgs/String` |
| In (own) | `joint_states` | `sensor_msgs/JointState` |
| In (own) | `hardware/e_stop` | `std_msgs/Bool`, latched |
| Out | `arm_joint_command` | `sensor_msgs/JointState`, 100 Hz while the arm part aligns or follows |
| Out | `cmd_vel_leader` | `geometry_msgs/Twist` (`QOS_CMD_VEL`), 100 Hz while the wheel part is on |
| Out | `leader_follower/state` | `std_msgs/String` JSON `{arm, arm_reason, base, base_reason}`, latched |
| Out | `leader/joint_states` | the leader's message as received (recording, viewers) |
| Service | `leader_follower/enable_arm` · `leader_follower/enable_base` | `std_srvs/SetBool`; a refusal says why |

| Parameter | Default | |
|---|---|---|
| `joints` | `joint1` … `joint4`, `gripper_left_joint` | read-only, exactly five |
| `lower_limits` | -2.8274, -1.7907, -0.9425, -1.7907, -0.010 | OpenMANIPULATOR-X, rad, gripper m; exactly five |
| `upper_limits` | 2.8274, 1.5708, 1.3823, 2.0420, 0.019 | same |
| `align_speed` · `align_gripper_speed` | 0.3 rad/s · 0.01 m/s | |
| `align_tolerance` | 0.1 rad | the follower's measured joints must be this close before 1:1 |
| `max_joint_speed` · `max_gripper_speed` | 1.4 rad/s · 0.1 m/s | |
| `gripper_closing` | 0.005 m | a leader gripper closed further than this closes fully |
| `wheel_radius` · `wheel_separation` | 0.033 · 0.287 m | of the leader |
| `max_linear_speed` · `max_angular_speed` | 0.22 m/s · 1.0 rad/s | |
| `max_linear_accel` · `max_angular_accel` | 1.0 m/s² · 4.0 rad/s² | not used when stopping on trouble |
| `linear_deadband` · `angular_deadband` | 0.005 m/s · 0.03 rad/s | slower is 0 |
| `leader_timeout` | 0.2 s | |
| `enable_command` · `enable_cmd_vel` | `true` | switch the two command topics |

All but `joints` can be changed while running. The speeds, accelerations, sizes and the timeout must be greater than 0, the two deadbands 0 or more.
