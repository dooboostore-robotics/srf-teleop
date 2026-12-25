#pragma once
// 드론 텔레옵: w/x 앞뒤 · a/d 요 · u/o 옆 · i/k 위아래 (축마다 따로 잡아 둔다 · 사선 원호 없음)
#include "core/teleop_profile.hpp"
#include "srf_viz/core/i18n.hpp"

namespace srf_teleop::viz {

class DroneProfile final : public TeleopProfile {
 public:
  static TeleopLimits default_limits() {
    TeleopLimits l;
    l.linear = 0.3;
    l.max_linear = 1.0;
    l.linear_step = 0.1;
    l.max_angular = 1.8;
    return l;
  }
  explicit DroneProfile(TeleopLimits limits = default_limits()) : TeleopProfile(limits) {}

  [[nodiscard]] std::string id() const override { return "teleop_drone"; }
  [[nodiscard]] std::string title() const override { return srf_viz::tr("srf-teleop.drone_profile.drive_drone"); }
  [[nodiscard]] std::string help() const override { return srf_viz::tr("srf-teleop.drone_profile.w_x_forward_back_a"); }
  [[nodiscard]] bool uses_side_and_up() const override { return true; }
  bool steer(const std::string& key, TeleopAxes& axes) const override;
  [[nodiscard]] TeleopCommand command(const TeleopAxes& axes, double linear, double angular) const override;
};

}  // namespace srf_teleop::viz
