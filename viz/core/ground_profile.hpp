#pragma once
// 바퀴 로봇 텔레옵 (옛 CLI TeleopDialog 규칙): w/x 앞뒤 · a/d 제자리 회전 · q/e/z/c 사선.
// 사선 = 설정 선속도 그대로 + 반경 arc_radius 원호 (ω = v / R → 속도를 바꿔도 휘는 모양이 같다). 뒤로 가는 사선은 회전 부호 반대.
#include "core/teleop_profile.hpp"
#include "srf_viz/core/i18n.hpp"

namespace srf_teleop::viz {

class GroundProfile final : public TeleopProfile {
 public:
  static constexpr double kArcRadius = 0.5;  // [m]
  // 기본 = Waffle Pi 사양
  explicit GroundProfile(TeleopLimits limits = {}) : TeleopProfile(limits) {}

  [[nodiscard]] std::string id() const override { return "teleop"; }
  [[nodiscard]] std::string title() const override { return srf_viz::tr("srf-teleop.ground_profile.drive_wheels"); }
  [[nodiscard]] std::string help() const override { return srf_viz::tr("srf-teleop.ground_profile.w_x_forward_back_a"); }
  [[nodiscard]] bool uses_side_and_up() const override { return false; }
  bool steer(const std::string& key, TeleopAxes& axes) const override;
  [[nodiscard]] TeleopCommand command(const TeleopAxes& axes, double linear, double angular) const override;
};

}  // namespace srf_teleop::viz
