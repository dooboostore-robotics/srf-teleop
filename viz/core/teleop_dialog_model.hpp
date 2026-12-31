#pragma once
// 텔레옵 창의 모델: 키는 TeleopModel (방식 = TeleopProfile) 에, 보내기는 창이 떠 있는 동안 TeleopSender 가 한다.
// on_tick 이 곧 화면 심장 박동 — 화면이 멈추면 보내기 스레드가 정지를 보낸다. 모델이 사라지면 (창이 어떻게 닫혀도) 정지.
// 대상이 바뀌면 멈춘다 (Qt · 웹과 같게): 새 대상은 키를 다시 눌러야 움직인다.
// t = 대상 고르기 창 (헤더의 대상 고르기와 같은 것 — 고르는 동안 멈춘다) · Esc 끝. 화면의 TeleopDialog 는 미터 · 글을 그리기만 한다.
#include <functional>
#include <memory>
#include <optional>
#include <string>

#include "core/teleop_channel.hpp"
#include "core/teleop_model.hpp"
#include "core/teleop_sender.hpp"
#include "srf_viz/core/connection.hpp"
#include "srf_viz/core/presentation/dialogs/dialog_model.hpp"

namespace srf_teleop::viz {

class TeleopDialogModel final : public srf_viz::core::DialogModel {
 public:
  TeleopDialogModel(std::shared_ptr<TeleopModel> teleop, std::shared_ptr<TeleopChannel> channel, std::function<void()> pick_targets);
  ~TeleopDialogModel() override;

  [[nodiscard]] TeleopModel& teleop() { return *teleop_; }
  [[nodiscard]] const TeleopModel& teleop() const { return *teleop_; }
  [[nodiscard]] const TeleopChannel& channel() const { return *channel_; }
  // "키 w ×3 · 설정 v 0.20 m/s · ω 0.80 rad/s" — 터미널은 키를 누르고 있는지 모르므로 키가 들어왔는지 보이게 (래치 방식)
  [[nodiscard]] std::string key_status() const;

  Outcome on_key(const srf_viz::core::Key& key) override;
  void on_tick() override { sender_->beat(); }
  [[nodiscard]] std::string footer() const override;
  [[nodiscard]] int preferred_width() const override { return 66; }

 private:
  std::shared_ptr<TeleopModel> teleop_;
  std::shared_ptr<TeleopChannel> channel_;
  std::function<void()> pick_targets_;
  srf_viz::core::Connection targets_changed_;
  std::optional<TeleopSender> sender_;  // 마지막에 — 먼저 사라지며 정지를 보낸다
};

}  // namespace srf_teleop::viz
