#include "srf_teleop_web_plugins.hpp"

#include <memory>

namespace srf_teleop::viz {

TeleopWebPlugin::TeleopWebPlugin() : VizWebPlugin({"teleop", "Teleop", "/plugins/teleop.js"}) {}

void TeleopWebPlugin::configure(srf_viz::web::VizWebHost& host) { host.add_www(SRF_TELEOP_VIZ_WEB_WWW); }

TeleopDroneWebPlugin::TeleopDroneWebPlugin() : VizWebPlugin({"teleop_drone", "Teleop (drone)", "/plugins/teleop_drone.js"}) {}

void TeleopDroneWebPlugin::configure(srf_viz::web::VizWebHost& host) { host.add_www(SRF_TELEOP_VIZ_WEB_WWW); }

void register_web_plugins(srf_viz::web::VizWebPluginRegistry& registry, const std::vector<std::string>& ids) {
  for (const auto& id : ids) {
    if (id == "teleop") {
      registry.add(id, [] { return std::make_unique<TeleopWebPlugin>(); });
    } else if (id == "teleop_drone") {
      registry.add(id, [] { return std::make_unique<TeleopDroneWebPlugin>(); });
    }
  }
}

}  // namespace srf_teleop::viz
