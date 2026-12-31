#pragma once

#include <string>
#include <vector>

#include "srf_viz/web/viz_web_plugins.hpp"

namespace srf_teleop::viz {

// Teleop 패널 (/srf_teleop.js, 소스는 front/*.ts): 속도 슬라이더 · 방향 버튼 · 키보드 → cmd_vel_teleop. 브라우저 쪽만 있고, 여기서는 그 파일의 폴더만 붙인다.
class TeleopWebPlugin final : public srf_viz::web::VizWebPlugin {
 public:
  TeleopWebPlugin();
  void configure(srf_viz::web::VizWebHost& host) override;
};

// 드론 Teleop 패널 (같은 /srf_teleop.js: 자판을 한 번만 묶는다): teleop 의 패널 그대로, 속도 한계만 1.0 m/s → cmd_vel_teleop (linear x · y · z, angular z).
class TeleopDroneWebPlugin final : public srf_viz::web::VizWebPlugin {
 public:
  TeleopDroneWebPlugin();
  void configure(srf_viz::web::VizWebHost& host) override;
};

// Adds the plugins named in ids ("teleop", "teleop_drone") — like srf_viz::web::register_web_plugins.
void register_web_plugins(srf_viz::web::VizWebPluginRegistry& registry, const std::vector<std::string>& ids);

}  // namespace srf_teleop::viz
