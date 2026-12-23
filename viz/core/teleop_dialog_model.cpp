#include "core/teleop_dialog_model.hpp"

#include <cstdio>
#include <utility>

namespace srf_teleop::viz {

TeleopDialogModel::TeleopDialogModel(std::shared_ptr<TeleopModel> teleop, std::shared_ptr<TeleopChannel> channel,
                                     std::function<void()> pick_targets)
    : srf_viz::core::DialogModel(teleop->profile().title() + " → " + channel->topic()),
      teleop_(std::move(teleop)),
      channel_(std::move(channel)),
      pick_targets_(std::move(pick_targets)) {
  sender_.emplace([teleop = teleop_] { return teleop->command(); }, [channel = channel_](const TeleopCommand& c) { channel->send(c); });
}

TeleopDialogModel::~TeleopDialogModel() {
  teleop_->stop();  // 다음에 열 때 굴러가지 않게
  sender_.reset();
}

std::string TeleopDialogModel::key_status() const {
  const std::string keys = teleop_->key_count() > 0 ? "키 " + teleop_->last_key() + " ×" + std::to_string(teleop_->key_count()) : "키 입력 대기 중";
  char speeds[80];
  std::snprintf(speeds, sizeof(speeds), " · 설정 v %.2f m/s · ω %.2f rad/s", teleop_->linear_speed(), teleop_->angular_speed());
  return keys + speeds;
}

std::string TeleopDialogModel::footer() const {
  return teleop_->profile().help() + " · 방향키 · s/space 정지 · -/= 속도 · t 대상 고르기 · Esc 끝";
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
