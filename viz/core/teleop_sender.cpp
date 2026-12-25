#include "core/teleop_sender.hpp"

namespace srf_teleop::viz {

TeleopSender::TeleopSender(Source source, Sink sink, Options options)
    : source_(std::move(source)),
      sink_(std::move(sink)),
      options_(options),
      beat_at_(std::chrono::steady_clock::now()),
      thread_([this] { loop(); }) {}

TeleopSender::~TeleopSender() {
  {
    std::lock_guard<std::mutex> lock(mutex_);
    stopping_ = true;
  }
  wake_.notify_all();
  thread_.join();
  sink_(TeleopCommand{});  // 어떻게 끝나든 정지
}

void TeleopSender::beat() {
  std::lock_guard<std::mutex> lock(mutex_);
  beat_at_ = std::chrono::steady_clock::now();
}

void TeleopSender::loop() {
  using namespace std::chrono;
  const auto period = duration_cast<steady_clock::duration>(duration<double>(1.0 / options_.hz));
  const auto heartbeat = duration_cast<steady_clock::duration>(duration<double>(options_.heartbeat_sec));
  int stops_left = 0;
  std::unique_lock<std::mutex> lock(mutex_);
  auto due = steady_clock::now() + period;  // 때를 정해 두고 기다린다: 보내는 시간 · 늦게 깬 시간이 주기에 쌓이지 않는다
  while (!wake_.wait_until(lock, due, [this] { return stopping_; })) {
    if (due += period; due < steady_clock::now()) due = steady_clock::now() + period;  // 한참 막혔으면 밀린 때는 버린다: 몰아 보내지 않는다
    const bool alive = steady_clock::now() - beat_at_ < heartbeat;
    lock.unlock();
    const TeleopCommand command = alive ? source_() : TeleopCommand{};
    if (!command.still()) {
      sink_(command);
      stops_left = options_.stop_repeats;
    } else if (stops_left > 0) {
      sink_(command);
      --stops_left;
    }
    lock.lock();
  }
}

}  // namespace srf_teleop::viz
