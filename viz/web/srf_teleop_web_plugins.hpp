#pragma once

#include <string>
#include <vector>

#include "core/teleop_limits.hpp"
#include "srf_viz/web/viz_web_plugins.hpp"

namespace srf_teleop::viz {

// Teleop 패널 (/srf_teleop.js, 소스는 front/*.ts): 속도 슬라이더 · 방향 버튼 · 키보드 → cmd_vel_teleop (linear x · y · z, angular z: 로봇이 못 하는 방향은 로봇이 무시한다). 브라우저 쪽만 있고, 여기서는 그 파일의 폴더만 붙인다.
class TeleopWebPlugin final : public srf_viz::web::VizWebPlugin {
 public:
  explicit TeleopWebPlugin(const TeleopLimits& limits = {});
  void configure(srf_viz::web::VizWebHost& host) override;
};

// Adds the plugins named in ids ("teleop") — like srf_viz::web::register_web_plugins. limits: the speeds of the sliders and the keys, for the robot.
void register_web_plugins(srf_viz::web::VizWebPluginRegistry& registry, const std::vector<std::string>& ids, const TeleopLimits& limits = {});

}  // namespace srf_teleop::viz
