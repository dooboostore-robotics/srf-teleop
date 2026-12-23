#include "core/ground_profile.hpp"

#include <map>
#include <utility>

namespace srf_teleop::viz {

bool GroundProfile::steer(const std::string& key, TeleopAxes& axes) const {
  // (전후, 회전). 사선 = 둘 다 0 아님 (teleop_twist_keyboard 와 같은 배치)
  static const std::map<std::string, std::pair<int, int>> kMoves = {
      {"w", {1, 0}}, {"x", {-1, 0}}, {"a", {0, 1}}, {"d", {0, -1}}, {"q", {1, 1}}, {"e", {1, -1}}, {"z", {-1, -1}}, {"c", {-1, 1}}};
  const auto move = kMoves.find(key);
  if (move == kMoves.end()) return false;
  axes.forward = move->second.first;
  axes.turn = move->second.second;
  return true;
}

TeleopCommand GroundProfile::command(const TeleopAxes& axes, double linear, double angular) const {
  TeleopCommand c;
  c.linear = axes.forward * linear;
  c.angular = axes.turn * (axes.forward != 0 ? linear / kArcRadius : angular);
  return c;
}

}  // namespace srf_teleop::viz
