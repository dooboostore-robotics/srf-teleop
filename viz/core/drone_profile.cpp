#include "core/drone_profile.hpp"

namespace srf_teleop::viz {

bool DroneProfile::steer(const std::string& key, TeleopAxes& axes) const {
  if (key == "w" || key == "x") axes.forward = key == "w" ? 1 : -1;
  else if (key == "a" || key == "d") axes.turn = key == "a" ? 1 : -1;
  else if (key == "u" || key == "o") axes.side = key == "u" ? 1 : -1;
  else if (key == "i" || key == "k") axes.up = key == "i" ? 1 : -1;
  else return false;
  return true;
}

TeleopCommand DroneProfile::command(const TeleopAxes& axes, double linear, double angular) const {
  return {axes.forward * linear, axes.turn * angular, axes.side * linear, axes.up * linear};
}

}  // namespace srf_teleop::viz
