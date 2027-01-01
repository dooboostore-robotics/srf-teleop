#pragma once
// 키보드 주행 상태. 키 → 잡아 둔 방향 × 설정 속도 = 명령. 로봇이 못 하는 방향 (바퀴 로봇의 옆 · 위아래) 은 로봇이 무시한다.
// w/x 앞뒤 · a/d 제자리 회전 · q/e/z/c 사선 (속도를 바꿔도 휘는 모양이 같다: ω = v / kArcRadius) · u/o 옆 · i/k 위아래
// 방향키 = w/x/a/d · s/space 정지 · = + 빠르게 · - _ 느리게. 키는 화면 스레드, command() 는 보내기 스레드가 부른다.
#include <mutex>
#include <string>

#include "srf_viz/core/key.hpp"
#include "core/teleop_command.hpp"
#include "core/teleop_limits.hpp"
#include "srf_viz/core/signal.hpp"

namespace srf_teleop::viz {

class TeleopModel {
 public:
  static constexpr double kArcRadius = 0.5;  // [m]
  explicit TeleopModel(const TeleopLimits& limits = {});

  // 처리한 키면 true (그 밖의 키는 화면이 쓴다)
  bool on_key(const srf_viz::core::Key& key);
  void stop();
  // 슬라이더 (Qt · 웹) — 범위로 자른다
  void set_speeds(double linear, double angular);

  [[nodiscard]] TeleopCommand command() const;
  [[nodiscard]] double linear_speed() const;
  [[nodiscard]] double angular_speed() const;
  [[nodiscard]] std::string last_key() const;
  [[nodiscard]] int key_count() const;
  [[nodiscard]] const TeleopLimits& limits() const { return limits_; }

  srf_viz::core::Signal<> changed;  // 화면 스레드에서 (키 · 속도)

 private:
  [[nodiscard]] bool apply(const std::string& key);  // mutex_ 잡은 채로

  const TeleopLimits limits_;
  mutable std::mutex mutex_;
  // 잡아 둔 방향 (래치 — 터미널은 키를 누르고 있는지 모른다). 각 축 -1 · 0 · +1
  struct Axes {
    int forward = 0;  // +1 앞
    int turn = 0;     // +1 왼쪽 (반시계)
    int side = 0;     // +1 왼쪽 옆
    int up = 0;       // +1 위
  } axes_;
  double linear_;
  double angular_;
  std::string last_key_ = "-";
  int key_count_ = 0;
};

}  // namespace srf_teleop::viz
