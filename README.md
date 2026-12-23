English · [한국어](README_KO.md)

# srf-teleop — driving a robot by hand (teleoperation)

> **Summary**: Two ways for a person to drive a robot: the **keyboard and buttons** of a viewer (plugins for [srf-viz](https://github.com/dooboostore-robotics/srf-viz): web, Qt, terminal), and **another robot** moved by hand (`leader_follower`). It uses topics and services only and depends on no hardware driver.

Part of the [srf family](https://github.com/dooboostore-robotics/srf#the-srf-family): static libraries on top of [srf-engine](https://github.com/dooboostore-robotics/srf-engine).

| CMake target | What it is |
|---|---|
| `srf_teleop::srf_teleop` | `LeaderFollowerNode` (`srf_teleop/nodes/leader_follower_node.hpp`) — [docs/leader_follower.md](docs/leader_follower.md) |
| `srf_teleop::viz_web` · `viz_qt` · `viz_tui` | Viewer plugins — [below](#viewer-plugins) |

## Build

Put srf-engine next to this repo (or pass `-DSRF_ENGINE_DIR=`; without either it is fetched from GitHub once):

```bash
git clone https://github.com/dooboostore-robotics/srf-engine.git
git clone https://github.com/dooboostore-robotics/srf-teleop.git && cd srf-teleop
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j 4
ctest --test-dir build --output-on-failure      # srf_teleop_tests
```

Add `-DSRF_VIZ_DIR=../srf-viz` to build and test the viewer plugins too.

In your project, after srf-engine (and srf-viz, if you use a viewer):

```cmake
add_subdirectory(../srf-teleop srf_teleop)
target_link_libraries(my_robot PRIVATE srf_teleop::srf_teleop)
target_link_libraries(my_viewer PRIVATE srf_viz::web srf_teleop::viz_web)
```

## Viewer plugins

| Viewer | Register |
|---|---|
| Web | `srf_teleop::viz::register_web_plugins(registry, {"teleop"})` (`srf_teleop_web_plugins.hpp`) |
| Qt | `srf_teleop::viz::register_qt_plugins(registry, {"teleop"})` (`srf_teleop_qt_plugins.hpp`) |
| Terminal | `registry.add("teleop", [] { return std::make_unique<srf_teleop::viz::TeleopTuiPlugin>(std::make_unique<srf_teleop::viz::GroundProfile>(), "d"); })` (`tui/teleop_plugin.hpp`, `core/ground_profile.hpp`) |

All of them publish `cmd_vel_teleop` (`geometry_msgs/Twist`, `QOS_CMD_VEL`: a command more than 0.3 s late is dropped), only to the robots picked as targets in the viewer header. Letting go sends 0. When the link breaks, the timeout on the receiving side stops the robot — [twist_mux](https://github.com/dooboostore-robotics/srf-mux), 0.5 s.

| Key | Web · Qt | Terminal (the direction stays on) |
|---|---|---|
| Forward / back · turn | `W/S` · `A/D` or arrows | `w/x` · `a/d` or arrows; wheels also `q/e/z/c` diagonals |
| Sideways · up / down (drone) | `U/O` · `I/K` | `u/o` · `i/k` (`teleop_drone`) |
| Speed | `Q` / `Z` | `=` / `-` |
| Stop | let go | `s` · Space · `Esc` |

`teleop_drone`: on the web the same panel with the speed limit raised to 1.0 m/s, in the terminal the `DroneProfile`. The Qt `teleop` drives drones too.

## License

MIT — see [LICENSE](LICENSE).
