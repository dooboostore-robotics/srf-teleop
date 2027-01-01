English · [한국어](README_KO.md)

# srf-teleop — driving a robot by hand (teleoperation)

**Drive it yourself.** With the keyboard and buttons of a viewer, or by moving a second robot with your hands. [See it on the site](https://dooboostore-robotics.github.io/package/srf-teleop).

![Panel with speed sliders, arrow buttons and STOP](docs/images/front/hero.jpg)

*The driving panel of the web viewer.*

| In every viewer | Leader and follower | Careful by design |
|---|---|---|
| Browser, desktop window and terminal have the same controls. Let go, and the robot stops. | Move one robot by hand, and a second one does the same, arm and wheels. | The arm lines up slowly first. If the leader falls silent, the follower stops. |

## Try it: without robots

The tests play a leader and check what the arm of the follower does, also when the leader falls silent:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j 4
SRF_TEST_FILTER=arm_ ./build/srf_teleop_tests
```

```text
running 12 tests
[ OK ] arm_aligns_slowly_before_following
[ OK ] arm_keeps_aligning_while_the_follower_is_not_there
[ OK ] arm_respects_joint_and_speed_limits
[ OK ] arm_holds_when_the_leader_goes_silent_and_realigns
[ OK ] stale_leader_board_stops_arm_and_base
[ OK ] starts_off_and_arm_and_base_are_separate
all tests passed (6 ran)
```

The robots in the test are made up; two real ones have not been tried yet. Build it as in [Build](#build).

## What is inside

> **Summary**: Two ways for a person to drive a robot: the **keyboard and buttons** of a viewer (plugins for [srf-viz](https://github.com/dooboostore-robotics/srf-viz): web, Qt, terminal), and **another robot** moved by hand (`leader_follower`). It uses topics and services only and depends on no hardware driver.

Part of the [srf family](https://github.com/dooboostore-robotics/srf#the-srf-family): static libraries on top of [srf-engine](https://github.com/dooboostore-robotics/srf-engine).

| CMake target | What it is |
|---|---|
| `srf_teleop::srf_teleop` | `LeaderFollowerNode` (`srf_teleop/nodes/leader_follower_node.hpp`) — [docs/leader_follower.md](docs/leader_follower.md) |
| `srf_teleop::viz_web` · `viz_qt` · `viz_tui` | Viewer plugins — [below](#viewer-plugins) |

## Flow

```mermaid
flowchart LR
    V["viewer plugin<br/>keyboard · buttons"] -->|cmd_vel_teleop| M["twist_mux<br/>(srf-mux)"]
    L["leader robot<br/>moved by hand"] -->|"joint_states<br/>torque_state"| N["leader_follower<br/>on the follower"]
    N -->|cmd_vel_leader| M
    N -->|arm_joint_command| A["arm controller"]
    M --> W["wheels of<br/>the driven robot"]
```

Parts, threads, what happens when the link breaks, and the states of the arm: [architecture](docs/architecture.md).

## Build

Put srf-engine next to this repo (or pass `-DSRF_ENGINE_DIR=`; without either it is fetched from GitHub once):

```bash
git clone https://github.com/dooboostore-robotics/srf-engine.git
git clone https://github.com/dooboostore-robotics/srf-teleop.git && cd srf-teleop
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j 4
ctest --test-dir build --output-on-failure      # srf_teleop_tests
```

Add `-DSRF_VIZ_DIR=../srf-viz` to build and test the viewer plugins too (`srf_teleop_web` drives the panel in a real Chrome; without Chrome it is skipped).

In your project, after srf-engine (and srf-viz, if you use a viewer):

```cmake
add_subdirectory(../srf-teleop srf_teleop)
target_link_libraries(my_robot PRIVATE srf_teleop::srf_teleop)
target_link_libraries(my_viewer PRIVATE srf_viz::web srf_teleop::viz_web)
```

## Viewer plugins

![Teleop panel of the web viewer: speed sliders, direction buttons, STOP and stop all](docs/images/teleop.png)

| Viewer | Register |
|---|---|
| Web | `srf_teleop::viz::register_web_plugins(registry, {"teleop"})` (`srf_teleop_web_plugins.hpp`) |
| Qt | `srf_teleop::viz::register_qt_plugins(registry, {"teleop"})` (`srf_teleop_qt_plugins.hpp`) |
| Terminal | `registry.add("teleop", [] { return std::make_unique<srf_teleop::viz::TeleopTuiPlugin>(); })` (`tui/teleop_plugin.hpp`) |

All of them publish `cmd_vel_teleop` (`geometry_msgs/Twist`, `QOS_CMD_VEL`: a command more than 0.3 s late is dropped), only to the robots picked as targets in the viewer header. Letting go sends 0. When the link breaks, the timeout on the receiving side stops the robot — [twist_mux](https://github.com/dooboostore-robotics/srf-mux), 0.5 s.

| Key | Web · Qt | Terminal (the direction stays on) |
|---|---|---|
| Forward / back · turn | `W/S` · `A/D` or arrows | `w/x` · `a/d` or arrows; `q/e/z/c` diagonals |
| Sideways · up / down | `U/O` · `I/K` | `u/o` · `i/k` |
| Speed | `Q` / `Z` (× 1.25) | `=` or `+` / `-` or `_` |
| Stop | let go | `s` · Space; `Esc` stops and closes the window |
| Choose the targets | viewer header | `t` (stops first) |

| Speed | Web | Qt | Terminal |
|---|---|---|---|
| At first | 0.18 m/s | 0.26 m/s | 0.15 m/s |
| At most | `max_linear` | `max_linear` | `max_linear` |

The `S` key on the web and the back button (web, Qt) drive at 0.65 × the speed. With two or more robots linked, the web and Qt panels also show a button that stops **all** of them, not only the targets (`Stop all`).

One panel for every robot: what a robot cannot do, such as up and down on wheels, it ignores. The speeds are given when the plugin is registered, what is left out keeps its default: `register_web_plugins(registry, {"teleop"}, {.max_linear = 1.0})` for a drone, the same with `register_qt_plugins`, in the terminal `TeleopTuiPlugin({.max_linear = 1.0})`.

| `TeleopLimits` | Default | |
|---|---|---|
| `min_linear`, `max_linear` | 0.05, 0.30 m/s | forward, sideways, up |
| `min_angular`, `max_angular` | 0.3, 1.8 rad/s | turn |

## License

MIT — see [LICENSE](LICENSE).
