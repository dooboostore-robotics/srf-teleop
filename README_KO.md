[English](README.md) · 한국어

# srf-teleop — 사람이 로봇을 몬다 (teleoperation)

**직접 몰아 본다.** 뷰어의 키보드와 버튼으로, 또는 로봇 한 대를 손으로 움직여서 다른 한 대를 몬다. [소개 페이지](https://dooboostore-robotics.github.io/package/srf-teleop).

![속도 슬라이더, 화살표 버튼, STOP이 있는 패널](docs/images/front/hero.jpg)

*웹 뷰어의 주행 패널.*

| 어느 뷰어에서나 | 리더와 팔로워 | 조심스럽게 움직인다 |
|---|---|---|
| 브라우저, 데스크톱 창, 터미널에서 똑같이 몬다. 손을 떼면 로봇이 선다. | 로봇 한 대를 손으로 움직이면 다른 한 대가 팔도 바퀴도 그대로 따라 한다. | 팔은 먼저 천천히 자세를 맞춘다. 리더가 조용해지면 팔로워가 멈춘다. |

## 해 보기: 로봇 없이

시험 프로그램이 리더 노릇을 하고, 팔로워의 팔이 어떻게 하는지 본다. 리더가 조용해질 때도 본다:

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

시험 속 로봇은 지어낸 것이다. 진짜 로봇 두 대로는 아직 해 보지 않았다. [빌드](#빌드)대로 빌드한다.

## 무엇이 들어 있나

> **요약**: 사람이 로봇을 모는 길 둘. 뷰어의 **키보드 · 버튼**([srf-viz](https://github.com/dooboostore-robotics/srf-viz)의 web · Qt · 터미널 플러그인)과, 손으로 움직이는 **다른 로봇**(`leader_follower`). 토픽과 서비스만 쓰고 하드웨어 드라이버에는 기대지 않는다.

[srf 패밀리](https://github.com/dooboostore-robotics/srf/blob/main/README_KO.md#srf-패밀리)의 하나로, [srf-engine](https://github.com/dooboostore-robotics/srf-engine) 위에 만든 static 라이브러리다.

| CMake target | 내용 |
|---|---|
| `srf_teleop::srf_teleop` | `LeaderFollowerNode` (`srf_teleop/nodes/leader_follower_node.hpp`) — [docs/leader_follower.md](docs/leader_follower_KO.md) |
| `srf_teleop::viz_web` · `viz_qt` · `viz_tui` | 뷰어 플러그인 — [아래](#뷰어-플러그인) |

## 흐름

```mermaid
flowchart LR
    V["뷰어 플러그인<br/>키보드 · 버튼"] -->|cmd_vel_teleop| M["twist_mux<br/>(srf-mux)"]
    L["리더 로봇<br/>손으로 움직임"] -->|"joint_states<br/>torque_state"| N["leader_follower<br/>팔로워에서 돈다"]
    N -->|cmd_vel_leader| M
    N -->|arm_joint_command| A["팔 컨트롤러"]
    M --> W["모는 로봇의<br/>바퀴"]
```

짜임 · 스레드 · 연결이 끊길 때 · 팔의 상태: [architecture](docs/architecture_KO.md).

## 빌드

srf-engine을 이 repo 옆에 둔다(또는 `-DSRF_ENGINE_DIR=`를 준다. 둘 다 없으면 GitHub에서 한 번 받아 온다):

```bash
git clone https://github.com/dooboostore-robotics/srf-engine.git
git clone https://github.com/dooboostore-robotics/srf-teleop.git && cd srf-teleop
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j 4
ctest --test-dir build --output-on-failure      # srf_teleop_tests
```

뷰어 플러그인까지 빌드하고 시험하려면 `-DSRF_VIZ_DIR=../srf-viz`를 더한다 (`srf_teleop_web` 은 진짜 Chrome 으로 패널을 움직여 본다. Chrome 이 없으면 건너뛴다).

내 프로젝트에서는 srf-engine (과 뷰어를 쓰면 srf-viz) 다음에:

```cmake
add_subdirectory(../srf-teleop srf_teleop)
target_link_libraries(my_robot PRIVATE srf_teleop::srf_teleop)
target_link_libraries(my_viewer PRIVATE srf_viz::web srf_teleop::viz_web)
```

## 뷰어 플러그인

![웹 뷰어의 teleop 패널: 속도 막대, 방향 버튼, STOP, 전체 정지](docs/images/teleop.png)

| 뷰어 | 등록 |
|---|---|
| Web | `srf_teleop::viz::register_web_plugins(registry, {"teleop"})` (`srf_teleop_web_plugins.hpp`) |
| Qt | `srf_teleop::viz::register_qt_plugins(registry, {"teleop"})` (`srf_teleop_qt_plugins.hpp`) |
| 터미널 | `registry.add("teleop", [] { return std::make_unique<srf_teleop::viz::TeleopTuiPlugin>(); })` (`tui/teleop_plugin.hpp`) |

모두 `cmd_vel_teleop`(`geometry_msgs/Twist`, `QOS_CMD_VEL`: 0.3 s 넘게 늦은 명령은 버린다)을 뷰어 머리 줄에서 고른 대상 로봇에게만 낸다. 키를 놓으면 0을 보낸다. 연결이 끊기면 받는 쪽의 제한 시간이 세운다 — [twist_mux](https://github.com/dooboostore-robotics/srf-mux) 0.5 s.

| 키 | Web · Qt | 터미널 (누른 방향을 잡아 둔다) |
|---|---|---|
| 앞뒤 · 회전 | `W/S` · `A/D` 또는 방향키 | `w/x` · `a/d` 또는 방향키, 바퀴는 `q/e/z/c` 사선 |
| 옆 · 위아래 | `U/O` · `I/K` | `u/o` · `i/k` |
| 속도 | `Q` / `Z` (× 1.25) | `=` 또는 `+` / `-` 또는 `_` |
| 정지 | 키를 놓는다 | `s` · Space, `Esc` 는 세우고 창을 닫는다 |
| 대상 고르기 | 뷰어 머리 줄 | `t` (먼저 세운다) |

| 속도 | Web | Qt | 터미널 |
|---|---|---|---|
| 처음 | 0.18 m/s | 0.26 m/s | 0.15 m/s |
| 가장 빠르게 | `max_linear` | `max_linear` | `max_linear` |

웹의 `S` 키와 뒤로 버튼 (웹 · Qt) 은 0.65 배로 간다. 로봇이 둘 넘게 붙으면 웹 · Qt 패널에 대상만이 아니라 **모든** 로봇을 세우는 `전체 정지` 버튼이 나온다.

어느 로봇이나 이 패널 하나로 몬다. 바퀴 로봇의 위아래처럼 못 하는 것은 로봇이 무시한다. 속도 범위는 플러그인을 등록할 때 주고, 안 준 것은 기본값이다: 드론이면 `register_web_plugins(registry, {"teleop"}, {.max_linear = 1.0})`, `register_qt_plugins` 도 같다. 터미널은 `TeleopTuiPlugin({.max_linear = 1.0})`.

| `TeleopLimits` | 기본값 | |
|---|---|---|
| `min_linear`, `max_linear` | 0.05, 0.30 m/s | 앞뒤, 옆, 위아래 |
| `min_angular`, `max_angular` | 0.3, 1.8 rad/s | 회전 |

## 라이선스

MIT — [LICENSE](LICENSE) 참고.
