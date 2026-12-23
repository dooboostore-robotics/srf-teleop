#pragma once
// 명령을 화면과 따로 다시 보낸다 (옛 CLI: 그리기가 무거워 명령이 1.6 Hz 로 나가 0.5 s 만료 정지가 끼던 문제).
// 움직이는 동안만 보내고, 멈추면 정지를 몇 번 보낸 뒤 조용히 (teleop 0 이 내비게이션을 막지 않게).
// 화면이 heartbeat 넘게 beat() 를 안 부르면 (멈춘 UI) 정지로 본다. 사라질 때 스레드를 멈추고 정지를 한 번 더.
#include <chrono>
#include <condition_variable>
#include <functional>
#include <mutex>
#include <thread>
#include <utility>

#include "core/teleop_command.hpp"

namespace srf_teleop::viz {

class TeleopSender {
 public:
  using Source = std::function<TeleopCommand()>;
  using Sink = std::function<void(const TeleopCommand&)>;
  struct Options {
    double hz = 20.0;
    double heartbeat_sec = 1.0;
    int stop_repeats = 3;
  };

  TeleopSender(Source source, Sink sink, Options options);
  TeleopSender(Source source, Sink sink) : TeleopSender(std::move(source), std::move(sink), Options{}) {}
  ~TeleopSender();
  TeleopSender(const TeleopSender&) = delete;
  TeleopSender& operator=(const TeleopSender&) = delete;

  // 화면이 살아 있다 (tick · 키마다)
  void beat();

 private:
  void loop();

  Source source_;
  Sink sink_;
  Options options_;
  std::mutex mutex_;
  std::condition_variable wake_;
  bool stopping_ = false;                          // mutex_
  std::chrono::steady_clock::time_point beat_at_;  // mutex_
  std::thread thread_;                             // 마지막에 — 위가 다 준비된 뒤 돈다
};

}  // namespace srf_teleop::viz
