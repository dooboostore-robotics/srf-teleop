#pragma once

#include <memory>
#include <string>
#include <vector>

#include "srf_viz/qt/viz_plugin.hpp"
#include "teleop_plugin.hpp"

namespace srf_teleop::viz {

// Adds the Qt viewer panels named in ids — like srf_viz::qt::register_qt_plugins:
//   "teleop" — direction pad, speed and W/A/S/D · U/O · I/K keys → cmd_vel_teleop. limits: of the speeds, for the robot
inline void register_qt_plugins(srf_viz::qt::VizPluginRegistry& registry, const std::vector<std::string>& ids, const TeleopLimits& limits = {}) {
  for (const auto& id : ids) {
    if (id == "teleop") registry.add(id, [limits] { return std::make_unique<TeleopPlugin>(limits); });
  }
}

}  // namespace srf_teleop::viz
