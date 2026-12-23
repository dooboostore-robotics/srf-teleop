#include "core/teleop_model.hpp"

#include <algorithm>
#include <map>
#include <utility>

namespace srf_teleop::viz {

TeleopModel::TeleopModel(std::unique_ptr<TeleopProfile> profile)
    : profile_(std::move(profile)),
      linear_(std::clamp(profile_->limits().linear, profile_->limits().min_linear, profile_->limits().max_linear)),
      angular_(std::clamp(profile_->limits().angular, profile_->limits().min_angular, profile_->limits().max_angular)) {}

bool TeleopModel::apply(const std::string& k) {
  const TeleopLimits& l = profile_->limits();
  if (k == "s") {
    axes_ = {};
  } else if (k == "=" || k == "+") {
    linear_ = std::min(linear_ + l.linear_step, l.max_linear);
    angular_ = std::min(angular_ + l.angular_step, l.max_angular);
  } else if (k == "-" || k == "_") {
    linear_ = std::max(linear_ - l.linear_step, l.min_linear);
    angular_ = std::max(angular_ - l.angular_step, l.min_angular);
  } else {
    return profile_->steer(k, axes_);
  }
  return true;
}

bool TeleopModel::on_key(const srf_viz::core::Key& key) {
  static const std::map<std::string, std::string> kAlias = {{"up", "w"}, {"down", "x"}, {"left", "a"}, {"right", "d"}, {"space", "s"}};
  std::string k = key.name();
  if (const auto alias = kAlias.find(k); alias != kAlias.end()) k = alias->second;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!apply(k)) return false;
    last_key_ = k == "s" ? "space" : k;
    ++key_count_;
  }
  changed.emit();
  return true;
}

void TeleopModel::stop() {
  {
    std::lock_guard<std::mutex> lock(mutex_);
    axes_ = {};
  }
  changed.emit();
}

void TeleopModel::set_speeds(double linear, double angular) {
  const TeleopLimits& l = profile_->limits();
  {
    std::lock_guard<std::mutex> lock(mutex_);
    linear_ = std::clamp(linear, l.min_linear, l.max_linear);
    angular_ = std::clamp(angular, l.min_angular, l.max_angular);
  }
  changed.emit();
}

TeleopCommand TeleopModel::command() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return profile_->command(axes_, linear_, angular_);
}

double TeleopModel::linear_speed() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return linear_;
}
double TeleopModel::angular_speed() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return angular_;
}
std::string TeleopModel::last_key() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return last_key_;
}
int TeleopModel::key_count() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return key_count_;
}

}  // namespace srf_teleop::viz
