#pragma once
// 키보드 주행 상태 (화면 셋 공용 · 방식은 TeleopProfile 이 정한다). 키 → 잡아 둔 방향 × 설정 속도 = 명령.
// 공통 키: 방향키 = w/x/a/d · s/space 정지 · = + 빠르게 · - _ 느리게. 키는 화면 스레드, command() 는 보내기 스레드가 부른다.
#include <memory>
#include <mutex>
#include <string>

#include "srf_viz/core/key.hpp"
#include "core/teleop_profile.hpp"
#include "srf_viz/core/signal.hpp"

namespace srf_teleop::viz {

class TeleopModel {
 public:
  explicit TeleopModel(std::unique_ptr<TeleopProfile> profile);

  // 처리한 키면 true (그 밖의 키는 화면이 쓴다)
  bool on_key(const srf_viz::core::Key& key);
  void stop();
  // 슬라이더 (Qt · 웹) — 범위로 자른다
  void set_speeds(double linear, double angular);

  [[nodiscard]] TeleopCommand command() const;
  [[nodiscard]] double linear_speed() const;
  [[nodiscard]] double angular_speed() const;
  [[nodiscard]] std::string last_key() const;
  [[nodiscard]] int key_count() const;
  [[nodiscard]] const TeleopProfile& profile() const { return *profile_; }

  srf_viz::core::Signal<> changed;  // 화면 스레드에서 (키 · 속도)

 private:
  [[nodiscard]] bool apply(const std::string& key);  // mutex_ 잡은 채로

  std::unique_ptr<TeleopProfile> profile_;
  mutable std::mutex mutex_;
  TeleopAxes axes_;
  double linear_;
  double angular_;
  std::string last_key_ = "-";
  int key_count_ = 0;
};

}  // namespace srf_teleop::viz
