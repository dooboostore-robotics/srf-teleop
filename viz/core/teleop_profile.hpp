#pragma once
// 텔레옵 방식 (Strategy): 어떤 키가 어느 축을 잡는지, 축 × 속도가 어떤 명령이 되는지. 바퀴 로봇 (GroundProfile) · 드론 (DroneProfile).
// 공통 키 (s/space 정지 · = + 빠르게 · - _ 느리게 · 방향키) 는 TeleopModel 이 처리한다.
#include <string>

#include "core/teleop_command.hpp"

namespace srf_teleop::viz {

// 속도 범위 (방식마다 다르다)
struct TeleopLimits {
  double linear = 0.15;  // 시작 선속도 [m/s]
  double angular = 0.8;  // 시작 각속도 [rad/s]
  double max_linear = 0.26;
  double max_angular = 1.82;
  double min_linear = 0.05;
  double min_angular = 0.2;
  double linear_step = 0.05;
  double angular_step = 0.3;
};

// 잡아 둔 방향 (래치 — 터미널은 키를 누르고 있는지 모른다). 각 축 -1 · 0 · +1
struct TeleopAxes {
  int forward = 0;  // +1 앞
  int turn = 0;     // +1 왼쪽 (반시계)
  int side = 0;     // +1 왼쪽 옆
  int up = 0;       // +1 위
};

class TeleopProfile {
 public:
  explicit TeleopProfile(TeleopLimits limits) : limits_(limits) {}
  virtual ~TeleopProfile() = default;
  TeleopProfile(const TeleopProfile&) = delete;
  TeleopProfile& operator=(const TeleopProfile&) = delete;

  [[nodiscard]] virtual std::string id() const = 0;
  [[nodiscard]] virtual std::string title() const = 0;
  // 이동 키 안내 (공통 키 제외)
  [[nodiscard]] virtual std::string help() const = 0;
  // 옆 · 위아래 축을 쓰나 (화면이 그 막대를 그릴지)
  [[nodiscard]] virtual bool uses_side_and_up() const = 0;
  // 이 방식의 이동 키면 axes 를 바꾸고 true
  virtual bool steer(const std::string& key, TeleopAxes& axes) const = 0;
  [[nodiscard]] virtual TeleopCommand command(const TeleopAxes& axes, double linear, double angular) const = 0;

  [[nodiscard]] const TeleopLimits& limits() const { return limits_; }

 private:
  TeleopLimits limits_;
};

}  // namespace srf_teleop::viz
