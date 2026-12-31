#include "core/teleop_channel.hpp"

#include <utility>

#include "srf_engine/msgs.hpp"
#include "srf_viz/core/i18n.hpp"
#include "srf_viz/core/robots.hpp"
#include "srf_viz/core/services/topic_service.hpp"

namespace srf_teleop::viz {

TeleopChannel::TeleopChannel(srf_viz::core::TopicService& topics, srf_viz::core::Robots& robots, std::string topic)
    : robots_(robots), robots_changed_(robots.changed.connect([this] { refresh(); })), drive_(topics.node(), robots, std::move(topic)) {
  refresh();
}

void TeleopChannel::refresh() {
  auto names = robots_.targets();
  std::string text = "→ ";
  for (std::size_t i = 0; i < names.size(); ++i) text += (i ? ", " : "") + robots_.label(names[i]);
  if (names.empty()) text += srf_viz::tr("srf-teleop.teleop_channel.this_app");
  {
    std::lock_guard<std::mutex> lock(mutex_);
    text_ = std::move(text);
  }
  if (names == names_) return;
  names_ = std::move(names);
  targets_changed.fire();
}

void TeleopChannel::send(const TeleopCommand& command) {
  srf_engine::msgs::Twist twist;
  twist.linear.x = command.linear;
  twist.linear.y = command.lateral;
  twist.linear.z = command.vertical;
  twist.angular.z = command.angular;
  drive_.send(twist);
}

std::string TeleopChannel::route_text() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return text_;
}

}  // namespace srf_teleop::viz
