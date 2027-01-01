#include "core/teleop_dialog_model.hpp"

#include <cstdio>
#include <utility>
#include "srf_viz/core/i18n.hpp"

namespace srf_teleop::viz {

TeleopDialogModel::TeleopDialogModel(std::shared_ptr<TeleopModel> teleop, std::shared_ptr<TeleopChannel> channel,
                                     std::function<void()> pick_targets)
    : srf_viz::core::DialogModel(std::string(srf_viz::tr("srf-teleop.common.teleop")) + " → " + channel->topic()),
      teleop_(std::move(teleop)),
      channel_(std::move(channel)),
      pick_targets_(std::move(pick_targets)),
      targets_changed_(channel_->targets_changed.connect([this] { teleop_->stop(); })) {
  sender_.emplace([teleop = teleop_] { return teleop->command(); }, [channel = channel_](const TeleopCommand& c) { channel->send(c); });
}

TeleopDialogModel::~TeleopDialogModel() {
  teleop_->stop();  // 다음에 열 때 굴러가지 않게
  sender_.reset();
}

std::string TeleopDialogModel::key_status() const {
  const std::string keys = teleop_->key_count() > 0 ? srf_viz::i18n::text("srf-teleop.teleop_dialog_model.key", teleop_->last_key().c_str(), static_cast<int>(teleop_->key_count())) : srf_viz::tr("srf-teleop.teleop_dialog_model.press_a_key");
  return keys + srf_viz::i18n::text("srf-teleop.teleop_dialog_model.set_v_m_s_rad", teleop_->linear_speed(), teleop_->angular_speed());
}

std::string TeleopDialogModel::footer() const {
  return std::string(srf_viz::tr("srf-teleop.teleop.keys")) + srf_viz::tr("srf-teleop.teleop_dialog_model.arrows_s_space_stop_speed");
}

srf_viz::core::DialogModel::Outcome TeleopDialogModel::on_key(const srf_viz::core::Key& key) {
  sender_->beat();
  if (key == "esc") return Outcome::Close;
  if (key == "t") {
    teleop_->stop();  // 고르는 동안 굴러가지 않게
    if (pick_targets_) pick_targets_();
    return Outcome::Continue;
  }
  teleop_->on_key(key);
  return Outcome::Continue;
}

}  // namespace srf_teleop::viz
