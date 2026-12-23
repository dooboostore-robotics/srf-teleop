[English](README.md) · 한국어

# srf-teleop — 사람이 로봇을 몬다 (teleoperation)

> **요약**: 사람이 로봇을 모는 길 둘. 뷰어의 **키보드 · 버튼**([srf-viz](https://github.com/dooboostore-robotics/srf-viz)의 web · Qt · 터미널 플러그인)과, 손으로 움직이는 **다른 로봇**(`leader_follower`). 토픽과 서비스만 쓰고 하드웨어 드라이버에는 기대지 않는다.

[srf 패밀리](https://github.com/dooboostore-robotics/srf#the-srf-family)의 하나로, [srf-engine](https://github.com/dooboostore-robotics/srf-engine) 위에 만든 static 라이브러리다.

| CMake target | 내용 |
|---|---|
| `srf_teleop::srf_teleop` | `LeaderFollowerNode` (`srf_teleop/nodes/leader_follower_node.hpp`) — [docs/leader_follower.md](docs/leader_follower.md) |
| `srf_teleop::viz_web` · `viz_qt` · `viz_tui` | 뷰어 플러그인 — [아래](#viewer-plugins) |

## 빌드

srf-engine을 이 repo 옆에 둔다(또는 `-DSRF_ENGINE_DIR=`를 준다. 둘 다 없으면 GitHub에서 한 번 받아 온다):

```bash
git clone https://github.com/dooboostore-robotics/srf-engine.git
git clone https://github.com/dooboostore-robotics/srf-teleop.git && cd srf-teleop
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j 4
ctest --test-dir build --output-on-failure      # srf_teleop_tests
```

뷰어 플러그인까지 빌드하고 시험하려면 `-DSRF_VIZ_DIR=../srf-viz`를 더한다.

내 프로젝트에서는 srf-engine (과 뷰어를 쓰면 srf-viz) 다음에:

```cmake
add_subdirectory(../srf-teleop srf_teleop)
target_link_libraries(my_robot PRIVATE srf_teleop::srf_teleop)
target_link_libraries(my_viewer PRIVATE srf_viz::web srf_teleop::viz_web)
```

## Viewer plugins

| 뷰어 | 등록 |
|---|---|
| Web | `srf_teleop::viz::register_web_plugins(registry, {"teleop"})` (`srf_teleop_web_plugins.hpp`) |
| Qt | `srf_teleop::viz::register_qt_plugins(registry, {"teleop"})` (`srf_teleop_qt_plugins.hpp`) |
| 터미널 | `registry.add("teleop", [] { return std::make_unique<srf_teleop::viz::TeleopTuiPlugin>(std::make_unique<srf_teleop::viz::GroundProfile>(), "d"); })` (`tui/teleop_plugin.hpp`, `core/ground_profile.hpp`) |

모두 `cmd_vel_teleop`(`geometry_msgs/Twist`, `QOS_CMD_VEL`: 0.3 s 넘게 늦은 명령은 버린다)을 뷰어 머리 줄에서 고른 대상 로봇에게만 낸다. 키를 놓으면 0을 보낸다. 연결이 끊기면 받는 쪽의 제한 시간이 세운다 — [twist_mux](https://github.com/dooboostore-robotics/srf-mux) 0.5 s.

| 키 | Web · Qt | 터미널 (누른 방향을 잡아 둔다) |
|---|---|---|
| 앞뒤 · 회전 | `W/S` · `A/D` 또는 방향키 | `w/x` · `a/d` 또는 방향키, 바퀴는 `q/e/z/c` 사선 |
| 옆 · 위아래 (드론) | `U/O` · `I/K` | `u/o` · `i/k` (`teleop_drone`) |
| 속도 | `Q` / `Z` | `=` / `-` |
| 정지 | 키를 놓는다 | `s` · Space · `Esc` |

`teleop_drone`: 웹은 같은 패널에 속도 한계만 1.0 m/s, 터미널은 `DroneProfile`. Qt는 `teleop` 하나로 드론도 몬다.

## 라이선스

MIT — [LICENSE](LICENSE) 참고.
