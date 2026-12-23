#pragma once

#include <memory>
#include <string>
#include <vector>

#include "srf_viz/qt/viz_plugin.hpp"
#include "teleop_plugin.hpp"

namespace srf_teleop::viz {

// Adds the Qt viewer panels named in ids — like srf_viz::qt::register_qt_plugins:
//   "teleop" — direction pad, speed and W/A/S/D · U/O · I/K keys → cmd_vel_teleop
inline void register_qt_plugins(srf_viz::qt::VizPluginRegistry& registry, const std::vector<std::string>& ids) {
  for (const auto& id : ids) {
    if (id == "teleop") registry.add(id, [] { return std::make_unique<TeleopPlugin>(); });
  }
}

}  // namespace srf_teleop::viz
