#pragma once
// 텔레옵 창 그리기 (TUI View): 보낼 곳 · 축마다 미터 · 키 상태. 키 · 보내기 · 정지 규칙은 TeleopDialogModel.
#include <functional>
#include <memory>
#include <vector>

#include "core/teleop_channel.hpp"
#include "core/teleop_dialog_model.hpp"
#include "core/teleop_model.hpp"
#include "srf_viz/tui/dialog/dialog.hpp"

namespace srf_teleop::viz {

class TeleopDialog final : public srf_viz::tui::Dialog {
 public:
  TeleopDialog(std::shared_ptr<TeleopModel> model, std::shared_ptr<TeleopChannel> channel,
               std::function<void()> pick_targets);

 protected:
  std::vector<ftxui::Element> content(int width) override;

 private:
  TeleopDialogModel model_;
};

}  // namespace srf_teleop::viz
