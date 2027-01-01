#pragma once
// 기본 기능: 키보드 주행. 메인 메뉴에 항목 하나 (d) → TeleopDialog.
//   app.install(std::make_unique<TeleopTuiPlugin>());                                     // 기본 범위
//   app.install(std::make_unique<TeleopTuiPlugin>(TeleopLimits{.max_linear = 1.0}));   // 드론
#include <memory>

#include "core/teleop_channel.hpp"
#include "core/teleop_model.hpp"
#include "srf_viz/tui/plugin.hpp"

namespace srf_teleop::viz {

class TeleopTuiPlugin final : public srf_viz::tui::Plugin {
 public:
  explicit TeleopTuiPlugin(const TeleopLimits& limits = {});
  ~TeleopTuiPlugin() override;
  [[nodiscard]] srf_viz::tui::PluginInfo info() const override;
  void install(srf_viz::tui::App& app) override;

 private:
  // 창이 같이 쥔다 — 플러그인이 먼저 사라져도 창이 안전하게 닫힌다
  std::shared_ptr<TeleopModel> model_;
  std::shared_ptr<TeleopChannel> channel_;
};

}  // namespace srf_teleop::viz
