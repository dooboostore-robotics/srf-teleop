#include "tui/teleop_plugin.hpp"

#include "tui/teleop_dialog.hpp"
#include "srf_viz/core/i18n.hpp"
#include "srf_viz/tui/app.hpp"
#include "srf_viz/tui/menus/action_item.hpp"

namespace srf_teleop::viz {

TeleopTuiPlugin::TeleopTuiPlugin(const TeleopLimits& limits) : model_(std::make_shared<TeleopModel>(limits)) {}

TeleopTuiPlugin::~TeleopTuiPlugin() = default;

srf_viz::tui::PluginInfo TeleopTuiPlugin::info() const { return {"teleop", srf_viz::tr("srf-teleop.common.teleop")}; }

void TeleopTuiPlugin::install(srf_viz::tui::App& app) {
  app.add_lang(SRF_TELEOP_LANG);
  channel_ = std::make_shared<TeleopChannel>(app.topics(), app.robots());
  app.window().main_menu().add<srf_viz::tui::ActionItem>("d", srf_viz::tui::LabelFn([] { return srf_viz::i18n::text("srf-teleop.teleop.keyboard", srf_viz::tr("srf-teleop.common.teleop")); }), [this, &app] {
    app.window().open(std::make_unique<TeleopDialog>(model_, channel_, [&app] { app.open_targets(); }));
  });
}

}  // namespace srf_teleop::viz
