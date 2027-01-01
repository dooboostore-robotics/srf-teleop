#include "srf_teleop_web_plugins.hpp"

#include <map>
#include <memory>
#include "srf_viz/core/i18n.hpp"

namespace srf_teleop::viz {

namespace {
std::map<std::string, std::string> js_options(const TeleopLimits& l) {
  return {{"min_linear", std::to_string(l.min_linear)}, {"max_linear", std::to_string(l.max_linear)}, {"min_angular", std::to_string(l.min_angular)}, {"max_angular", std::to_string(l.max_angular)}};
}
}  // namespace

TeleopWebPlugin::TeleopWebPlugin(const TeleopLimits& limits) : VizWebPlugin({"teleop", srf_viz::i18n::english("srf-teleop.common.teleop"), "/srf_teleop.js", js_options(checked(limits))}) {}

void TeleopWebPlugin::configure(srf_viz::web::VizWebHost& host) { host.add_www(SRF_TELEOP_VIZ_WEB_WWW); }

void register_web_plugins(srf_viz::web::VizWebPluginRegistry& registry, const std::vector<std::string>& ids, const TeleopLimits& limits) {
  for (const auto& id : ids) {
    if (id == "teleop") registry.add(id, [limits] { return std::make_unique<TeleopWebPlugin>(limits); });
  }
}

}  // namespace srf_teleop::viz
