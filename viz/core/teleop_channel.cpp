#include "core/teleop_channel.hpp"

#include <algorithm>
#include <utility>

#include "srf_engine/msgs.hpp"
#include "srf_viz/core/i18n.hpp"
#include "srf_viz/core/bus.hpp"
#include "srf_viz/core/robots.hpp"

namespace srf_teleop::viz {

TeleopChannel::TeleopChannel(srf_viz::core::Bus& bus, srf_viz::core::Robots& robots, std::string topic)
    : bus_(bus), robots_(robots), topic_(std::move(topic)), robots_changed_(robots.changed.connect([this] { refresh(); })) {
  refresh();
}

void TeleopChannel::refresh() {
  auto names = robots_.targets();
  std::string text = "→ ";
  for (std::size_t i = 0; i < names.size(); ++i) text += (i ? ", " : "") + robots_.label(names[i]);
  if (names.empty()) text += srf_viz::tr("srf-teleop.teleop_channel.this_app");
  std::vector<std::string> dropped;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    for (const auto& name : names_) if (std::find(names.begin(), names.end(), name) == names.end()) dropped.push_back(name);
    names_ = std::move(names);
    text_ = std::move(text);
  }
  if (!dropped.empty()) bus_.publish_to(dropped, topic_, srf_engine::msgs::Twist{}, srf_engine::QOS_CMD_VEL);  // 빠진 로봇은 세운다
}

void TeleopChannel::send(const TeleopCommand& command) {
  std::vector<std::string> names;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    names = names_;
  }
  srf_engine::msgs::Twist twist;
  twist.linear.x = command.linear;
  twist.linear.y = command.lateral;
  twist.linear.z = command.vertical;
  twist.angular.z = command.angular;
  bus_.publish_to(names, topic_, twist, srf_engine::QOS_CMD_VEL);  // 비면 Bus 기본 (로봇 없음 = 모두)
}

std::string TeleopChannel::route_text() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return text_;
}

}  // namespace srf_teleop::viz
