#include "tui/teleop_plugin.hpp"

#include <utility>

#include "tui/teleop_dialog.hpp"
#include "srf_viz/core/i18n.hpp"
#include "srf_viz/tui/app.hpp"
#include "srf_viz/tui/menus/action_item.hpp"

namespace srf_teleop::viz {

TeleopTuiPlugin::TeleopTuiPlugin(std::unique_ptr<TeleopProfile> profile, std::string menu_key)
    : menu_key_(std::move(menu_key)), model_(std::make_shared<TeleopModel>(std::move(profile))) {}

TeleopTuiPlugin::~TeleopTuiPlugin() = default;

srf_viz::tui::PluginInfo TeleopTuiPlugin::info() const { return {model_->profile().id(), model_->profile().title()}; }

void TeleopTuiPlugin::install(srf_viz::tui::App& app) {
  channel_ = std::make_shared<TeleopChannel>(app.topics(), app.robots());
  app.window().main_menu().add<srf_viz::tui::ActionItem>(menu_key_, srf_viz::tui::LabelFn([this] { return srf_viz::i18n::text("srf-teleop.teleop.keyboard", model_->profile().title().c_str()); }), [this, &app] {
    app.window().open(std::make_unique<TeleopDialog>(model_, channel_, [&app] { app.open_targets(); }));
  });
}

}  // namespace srf_teleop::viz
