#include "core/teleop_model.hpp"

#include <algorithm>
#include <map>
#include <utility>

namespace srf_teleop::viz {

namespace {
constexpr double kLinear = 0.15, kAngular = 0.8;         // 처음 속도 (범위 안으로 자른다) [m/s] [rad/s]
constexpr double kLinearStep = 0.05, kAngularStep = 0.3;  // = + · - _
}  // namespace

TeleopModel::TeleopModel(const TeleopLimits& limits)
    : limits_(checked(limits)),
      linear_(std::clamp(kLinear, limits.min_linear, limits.max_linear)),
      angular_(std::clamp(kAngular, limits.min_angular, limits.max_angular)) {}

bool TeleopModel::apply(const std::string& k) {
  // (전후, 회전). 사선 = 둘 다 0 아님 (teleop_twist_keyboard 와 같은 배치)
  static const std::map<std::string, std::pair<int, int>> kMoves = {
      {"w", {1, 0}}, {"x", {-1, 0}}, {"a", {0, 1}}, {"d", {0, -1}}, {"q", {1, 1}}, {"e", {1, -1}}, {"z", {-1, -1}}, {"c", {-1, 1}}};
  const TeleopLimits& l = limits_;
  if (k == "s") {
    axes_ = {};
  } else if (k == "=" || k == "+") {
    linear_ = std::min(linear_ + kLinearStep, l.max_linear);
    angular_ = std::min(angular_ + kAngularStep, l.max_angular);
  } else if (k == "-" || k == "_") {
    linear_ = std::max(linear_ - kLinearStep, l.min_linear);
    angular_ = std::max(angular_ - kAngularStep, l.min_angular);
  } else if (const auto move = kMoves.find(k); move != kMoves.end()) {
    axes_.forward = move->second.first, axes_.turn = move->second.second;
  } else if (k == "u" || k == "o") {
    axes_.side = k == "u" ? 1 : -1;
  } else if (k == "i" || k == "k") {
    axes_.up = k == "i" ? 1 : -1;
  } else {
    return false;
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
  changed.fire();
  return true;
}

void TeleopModel::stop() {
  {
    std::lock_guard<std::mutex> lock(mutex_);
    axes_ = {};
  }
  changed.fire();
}

void TeleopModel::set_speeds(double linear, double angular) {
  const TeleopLimits& l = limits_;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    linear_ = std::clamp(linear, l.min_linear, l.max_linear);
    angular_ = std::clamp(angular, l.min_angular, l.max_angular);
  }
  changed.fire();
}

TeleopCommand TeleopModel::command() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return {axes_.forward * linear_, axes_.turn * (axes_.forward != 0 ? linear_ / kArcRadius : angular_), axes_.side * linear_, axes_.up * linear_};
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
