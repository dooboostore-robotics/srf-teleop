English · [한국어](architecture_KO.md)

# Architecture

> **Summary**: Two independent parts. The library `srf_teleop` is one node, `leader_follower`, that runs on the follower robot. The viewer plugins in `viz/` turn keys and buttons into `cmd_vel_teleop` inside a [srf-viz](https://github.com/dooboostore-robotics/srf-viz) viewer. Topics, services and parameters of the node are in [leader_follower](leader_follower.md), keys and speeds in the [README](../README.md#viewer-plugins).

## Parts

```mermaid
flowchart LR
    subgraph VIEW["viewer (web · Qt · terminal)"]
        K["keys · buttons"] --> S["repeat at 20 Hz<br/>while driving"]
    end
    S -->|cmd_vel_teleop| MUX["twist_mux"]
    LC["leader Context<br/>only listens"] --> N
    subgraph F["follower App"]
        N["leader_follower"]
        MUX
        A["arm controller"]
    end
    N -->|cmd_vel_leader| MUX
    N -->|arm_joint_command| A
```

| Part | Code | What it does |
|---|---|---|
| node | `src/nodes/leader_follower_node.cpp` | `tick` every 10 ms: `tick_arm` limits and sends the joints, `tick_base` the wheels; `trouble` says why the leader cannot be followed |
| web plugin | `viz/web/front/*.ts` → `artifacts/viz/web/srf_teleop.js` | `DriveKeys` (keyboard) and `HeldDrive` (buttons) repeat the command and stop it, `Speed` is shared by both, `TeleopPlugin` is the panel; `srf_teleop_web_plugins.cpp` only registers the file, the same one for both panels |
| Qt plugin | `viz/qt/teleop_plugin.cpp` | The same panel and keys for the Qt viewer |
| terminal plugin | `viz/tui/teleop_plugin.cpp`, `teleop_dialog.cpp` | Main menu line and window |
| terminal model | `viz/core/` | `TeleopModel` (key → direction and speed), `GroundProfile` · `DroneProfile` (which keys, which limits), `TeleopSender` (repeats the command), `TeleopChannel` (sends it to the targets) |

## Threads

- **`leader_follower`**: the node starts no thread. Its own subscriptions, services and the 10 ms timer run one after another on the node's strand. The leader's messages come from the second `Context`, outside that strand, so one mutex guards the state.
- **Web and Qt**: a 50 ms timer in the browser page or on the Qt screen thread repeats the command while a key or button is held.
- **Terminal**: `TeleopSender` has its own thread (20 Hz), so that slow drawing does not make the command run out on the robot. It sends stop if the screen has been silent for 1 s. A stop is sent three times and then nothing more, so that a zero from teleop does not block navigation.

## Flow

One arm and wheel session of `leader_follower`:

```mermaid
sequenceDiagram
    participant P as person
    participant L as leader App
    participant N as leader_follower
    participant R as follower robot
    P->>L: torque off, so that it can be moved
    L->>N: joint_states, torque_state "off"
    P->>N: leader_follower/enable_arm true
    alt leader silent, or torque not off
        N-->>P: refused, with the reason
    else
        N-->>P: accepted
        N->>R: arm_joint_command, slowly to the leader's pose
        N->>R: arm_joint_command, 1:1
    end
    P->>N: leader_follower/enable_base true
    N->>R: cmd_vel_leader
    Note over L,N: link breaks for leader_timeout (0.2 s)
    N->>R: cmd_vel_leader 0, once
    Note over N: wheels: off, must be enabled again<br/>arm: hold, no more commands
    L->>N: joint_states again
    N->>R: arm_joint_command, slowly to the leader's pose
```

For the viewer plugins, letting go of the key sends 0. If the viewer or the link dies before that, `twist_mux` drops the input after its own timeout and the robot stops.

## States

The arm part (`arm` in `leader_follower/state`):

```mermaid
stateDiagram-v2
    [*] --> off
    off --> align: enable_arm accepted
    align --> follow: command and measured joints are at the leader's pose
    align --> hold: leader silent, or its torque not off
    follow --> hold: leader silent, or its torque not off
    hold --> align: leader is back
    align --> off: enable_arm false, or own torque off
    follow --> off: enable_arm false, or own torque off
    hold --> off: enable_arm false, or own torque off
```

The gripper is not waited for in `align`: closed on an object it cannot reach the leader's position.

The wheel part is only `on` or `off`. Any trouble turns it `off`, and it stays off until `enable_base` is called again.

## Messages

This repository defines no message. It uses `sensor_msgs/JointState`, `geometry_msgs/Twist`, `std_msgs/String` and `std_srvs/SetBool` of [srf-engine](https://github.com/dooboostore-robotics/srf-engine) (`srf_engine/msgs.hpp`). The JSON text of `leader_follower/state` is described in [leader_follower](leader_follower.md#interface).
