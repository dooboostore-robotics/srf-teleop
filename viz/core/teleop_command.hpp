#pragma once
// 보낼 속도 한 묶음 (cmd_vel 의 linear.x · angular.z · linear.y · linear.z)


namespace srf_teleop::viz {

struct TeleopCommand {
  double linear = 0.0;
  double angular = 0.0;
  double lateral = 0.0;
  double vertical = 0.0;
  [[nodiscard]] bool still() const { return linear == 0.0 && angular == 0.0 && lateral == 0.0 && vertical == 0.0; }
};

}  // namespace srf_teleop::viz
