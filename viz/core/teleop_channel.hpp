#pragma once
// 명령 → 토픽 (cmd_vel_teleop). 대상 = Robots 의 대상 모두 (헤더의 대상 고르기 하나 — 텔레옵이 따로 고르지 않는다), 로봇이 없으면 모두.
// 보내는 것 · 빠지는 로봇을 세우는 것은 core::DriveChannel (Qt 와 같은 것). 여기는 속도 → Twist 와 누구에게 가는지의 글. send 는 어느 스레드든.
#include <mutex>
#include <string>
#include <vector>

#include "core/teleop_command.hpp"
#include "srf_viz/core/connection.hpp"
#include "srf_viz/core/drive_channel.hpp"
#include "srf_viz/core/signal.hpp"

namespace srf_viz::core {
class Robots;
class TopicService;
}  // namespace srf_viz::core

namespace srf_teleop::viz {

class TeleopChannel {
 public:
  TeleopChannel(srf_viz::core::TopicService& topics, srf_viz::core::Robots& robots, std::string topic = "cmd_vel_teleop");
  TeleopChannel(const TeleopChannel&) = delete;
  TeleopChannel& operator=(const TeleopChannel&) = delete;

  void send(const TeleopCommand& command);
  [[nodiscard]] std::string route_text() const;  // "→ pak#00f7d6, pa23#…" · "→ 이 App"
  [[nodiscard]] const std::string& topic() const { return drive_.topic(); }

  srf_viz::core::Signal<> targets_changed;  // 명령을 받는 App 들이 바뀌었다 (화면 스레드). 새 대상에게 명령이 가기 전에 온다

 private:
  void refresh();

  srf_viz::core::Robots& robots_;
  std::vector<std::string> names_;  // 화면 스레드
  mutable std::mutex mutex_;
  std::string text_;  // mutex_
  srf_viz::core::Connection robots_changed_;  // drive_ 보다 먼저: 멈춘 다음에 drive_ 가 새 대상으로 바꾼다
  srf_viz::core::DriveChannel drive_;
};

}  // namespace srf_teleop::viz
