// 텔레옵 모델 · 보내기 스레드 (옛 CLI test_teleop_sender.py 를 옮김)
#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <mutex>
#include <thread>
#include <vector>

#include "srf_engine/context.hpp"
#include "srf_viz/core/services/topic_service.hpp"
#include "core/teleop_channel.hpp"
#include "core/teleop_dialog_model.hpp"
#include "srf_viz/core/queue_dispatcher.hpp"
#include "srf_viz/core/robots.hpp"
#include "core/teleop_model.hpp"
#include "core/teleop_sender.hpp"
#include "support/check.hpp"

using namespace srf_teleop::viz;
using namespace srf_viz::core;
using namespace std::chrono_literals;

TEST(teleop_keys_latch_and_arc) {
  TeleopModel m;
  CHECK(m.on_key(Key("w")));
  CHECK(m.command().linear == m.linear_speed() && m.command().angular == 0.0);
  m.on_key(Key("q"));  // 사선 = v / R
  CHECK(std::abs(m.command().angular - m.linear_speed() / TeleopModel::kArcRadius) < 1e-9);
  m.on_key(Key("z"));  // 뒤로 가는 사선 = 회전 부호 반대
  CHECK(m.command().linear < 0 && m.command().angular < 0);
  m.on_key(Key("left"));  // 제자리 회전 = 설정 각속도
  CHECK(m.command().linear == 0.0 && m.command().angular == m.angular_speed());
  m.on_key(Key("space"));
  CHECK(m.command().still());
  CHECK(m.last_key() == "space" && m.key_count() == 5);
  CHECK(!m.on_key(Key("y")));
}

TEST(teleop_side_and_up_latch_beside_the_rest) {
  TeleopModel m;
  m.on_key(Key("w"));
  m.on_key(Key("u"));
  m.on_key(Key("i"));
  auto c = m.command();
  CHECK(c.linear == m.linear_speed() && c.lateral == m.linear_speed() && c.vertical == m.linear_speed() && c.angular == 0.0);
  m.on_key(Key("a"));  // 돌아도 옆 · 위아래는 그대로
  m.on_key(Key("k"));
  c = m.command();
  CHECK(c.linear == 0.0 && c.angular == m.angular_speed() && c.lateral == m.linear_speed() && c.vertical == -m.linear_speed());
  m.on_key(Key("s"));
  CHECK(m.command().still());
}

TEST(teleop_speed_limits) {
  TeleopModel m;
  for (int i = 0; i < 20; ++i) m.on_key(Key("="));
  CHECK(m.linear_speed() == m.limits().max_linear && m.angular_speed() == m.limits().max_angular);
  for (int i = 0; i < 40; ++i) m.on_key(Key("-"));
  CHECK(m.linear_speed() == m.limits().min_linear && m.angular_speed() == m.limits().min_angular);
  m.set_speeds(9.0, -3.0);
  CHECK(m.linear_speed() == m.limits().max_linear && m.angular_speed() == m.limits().min_angular);
}

TEST(teleop_speed_limits_of_the_robot) {
  TeleopModel drone({.max_linear = 1.0});  // 안 준 것은 기본값
  for (int i = 0; i < 40; ++i) drone.on_key(Key("="));
  CHECK(drone.linear_speed() == 1.0 && drone.angular_speed() == TeleopLimits{}.max_angular);
  const TeleopModel slow({.min_linear = 0.02, .max_linear = 0.1, .min_angular = 0.1, .max_angular = 0.4});
  CHECK(slow.linear_speed() == 0.1 && slow.angular_speed() == 0.4);  // 처음 속도도 범위 안
  bool refused = false;
  try {
    TeleopModel({.min_linear = 0.5, .max_linear = 0.3});
  } catch (const std::invalid_argument&) {
    refused = true;
  }
  CHECK(refused);
}

namespace {
struct Recorder {
  std::mutex mutex;
  std::vector<std::pair<std::chrono::steady_clock::time_point, TeleopCommand>> sent;
  void add(const TeleopCommand& c) {
    std::lock_guard<std::mutex> lock(mutex);
    sent.emplace_back(std::chrono::steady_clock::now(), c);
  }
  std::vector<std::pair<std::chrono::steady_clock::time_point, TeleopCommand>> take() {
    std::lock_guard<std::mutex> lock(mutex);
    return std::exchange(sent, {});
  }
};
}  // namespace

// How often a plain loop of 50 ms comes round on this computer, as busy as it is now, when each round works for `work`. A loaded CI machine wakes threads late;
// the sender is held against this, not against a clock. Like the sender it waits on a condition and does not catch up on what it missed
class Pace {
 public:
  explicit Pace(std::chrono::milliseconds work = 0ms) : thread_([this, work] {
    std::unique_lock<std::mutex> lock(mutex_);
    auto due = std::chrono::steady_clock::now() + 50ms;
    while (!wake_.wait_until(lock, due, [this] { return stop_; })) {
      if (due += 50ms; due < std::chrono::steady_clock::now()) due = std::chrono::steady_clock::now() + 50ms;
      lock.unlock();
      if (work > 0ms) std::this_thread::sleep_for(work);
      ++count_;
      lock.lock();
    }
  }) {}
  ~Pace() {
    { std::lock_guard<std::mutex> lock(mutex_); stop_ = true; }
    wake_.notify_all(), thread_.join();
  }
  [[nodiscard]] double count() const { return count_; }

 private:
  std::mutex mutex_;
  std::condition_variable wake_;
  bool stop_ = false;
  std::atomic<int> count_{0};
  std::thread thread_;
};

// A failure says both numbers
bool keeps_pace(std::size_t sent, const Pace& pace) {
  const double count = pace.count();
  if (sent >= 0.75 * count) return true;
  std::printf("  sent %zu, a plain loop %g\n", sent, count);
  return false;
}

TEST(teleop_sender_rate_heartbeat_and_stop) {
  TeleopModel model;
  Recorder rec;
  model.on_key(Key("w"));  // 전진 래치
  {
    TeleopSender sender([&] { return model.command(); }, [&](const TeleopCommand& c) { rec.add(c); },
                        TeleopSender::Options{.hz = 20.0, .heartbeat_sec = 0.5, .stop_repeats = 3});
    // ① 화면이 0.3 s 마다만 돌아도 (무거운 그리기) 명령은 20 Hz 가까이
    const Pace pace;
    for (int i = 0; i < 4; ++i) {
      std::this_thread::sleep_for(300ms);
      sender.beat();
    }
    auto sent = rec.take();
    CHECK(keeps_pace(sent.size(), pace));  // 1.2 s × 20 Hz = 24, 한가한 컴퓨터에서
    // evenly, not in bursts with the screen (that would be a gap at each of its 4 turns). One gap may be the computer that did not wake the thread
    int gaps = 0;
    for (std::size_t i = 1; i < sent.size(); ++i) gaps += sent[i].first - sent[i - 1].first >= 200ms;
    CHECK(gaps <= 1);
    // ② 화면이 heartbeat 넘게 멈추면 정지 몇 번 뒤 조용히
    std::this_thread::sleep_for(900ms);
    sent = rec.take();
    CHECK(!sent.empty() && sent.back().second.still());
    int zeros = 0;
    for (const auto& s : sent) zeros += s.second.still() ? 1 : 0;
    CHECK(zeros == 3);
    // ③ 다시 돌면 재개
    sender.beat();
    std::this_thread::sleep_for(150ms);
    sent = rec.take();
    CHECK(!sent.empty() && sent.back().second.linear > 0);
    // ④ 멈춤 키 → 정지 3번 뒤 조용히
    model.on_key(Key("s"));
    sender.beat();
    std::this_thread::sleep_for(400ms);
    sent = rec.take();
    zeros = 0;
    for (const auto& s : sent) zeros += s.second.still() ? 1 : 0;
    CHECK(zeros == 3 && sent.back().second.still());  // 앞에 움직이는 명령 하나쯤은 키와 겹칠 수 있다
    model.on_key(Key("w"));
    sender.beat();
  }
  // ⑤ 사라질 때 마지막은 항상 정지
  auto sent = rec.take();
  CHECK(!sent.empty() && sent.back().second.still());
}

TEST(teleop_sender_keeps_its_rate_when_sending_is_slow) {
  Recorder rec;
  TeleopSender sender([] { return TeleopCommand{.linear = 0.1}; },
                      [&](const TeleopCommand& c) {
                        std::this_thread::sleep_for(30ms);
                        rec.add(c);
                      },
                      TeleopSender::Options{.hz = 20.0, .heartbeat_sec = 5.0, .stop_repeats = 3});
  const Pace pace(30ms);
  std::this_thread::sleep_for(1200ms);
  const auto sent = rec.take().size();
  CHECK(keeps_pace(sent, pace) && sent <= 25);  // 1.2 s × 20 Hz = 24, 보내는 30 ms 가 주기에 더해지면 15
}

TEST(teleop_sender_after_a_blocked_send_sends_no_backlog_and_stops_at_once) {
  Recorder rec;
  std::atomic<double> speed{0.1};
  std::atomic<bool> block{false};
  TeleopSender sender([&] { return TeleopCommand{.linear = speed}; },
                      [&](const TeleopCommand& c) {
                        if (block.exchange(false)) std::this_thread::sleep_for(300ms);
                        rec.add(c);
                      },
                      TeleopSender::Options{.hz = 20.0, .heartbeat_sec = 5.0, .stop_repeats = 3});
  // ① 보내기가 300 ms 막혔다 풀리면: 밀린 여섯을 몰아 보내지 않고 20 Hz 로 이어 간다
  std::this_thread::sleep_for(200ms);
  rec.take();
  block = true;
  const Pace pace;
  std::this_thread::sleep_for(800ms);
  auto sent = rec.take();
  CHECK(sent.size() >= 0.3 * pace.count());  // 16 가운데 막힌 여섯은 버린다
  for (std::size_t i = 2; i < sent.size(); ++i) CHECK(sent[i].first - sent[i - 2].first > 40ms);  // 붙어 나가는 것은 막혔던 것 + 지금 것 둘까지
  // ② 막힌 동안 놓으면: 막혔던 것 하나 뒤로는 옛 속도가 없고 정지가 바로 나간다
  block = true;
  std::this_thread::sleep_for(150ms);
  rec.take();
  speed = 0.0;
  std::this_thread::sleep_for(600ms);
  sent = rec.take();
  CHECK(sent.size() == 4 && !sent[0].second.still() && sent[1].second.still() && sent[3].second.still());
  CHECK(sent.size() > 1 && sent[1].first - sent[0].first < 100ms);
  // ③ 평소에 놓으면 다음 때 (50 ms) 에 정지
  speed = 0.1;
  std::this_thread::sleep_for(200ms);
  rec.take();
  const auto released = std::chrono::steady_clock::now();
  speed = 0.0;
  std::this_thread::sleep_for(300ms);
  sent = rec.take();
  const auto stop = std::find_if(sent.begin(), sent.end(), [](const auto& s) { return s.second.still(); });
  CHECK(stop != sent.end() && stop->first - released < 150ms);
}

TEST(teleop_goes_to_every_target_and_stops_dropped_ones) {
  srf_engine::Context context;
  QueueDispatcher dispatcher;
  Robots robots(context, dispatcher);
  Store store(context, dispatcher, robots);
  TopicService topics(store);
  for (const char* name : {"robot1", "robot2", "d1"}) robots.seen(name);
  dispatcher.drain();
  auto wheels = std::make_shared<TeleopChannel>(topics, robots);
  auto drone = std::make_shared<TeleopChannel>(topics, robots);
  CHECK(wheels->route_text() == "→ robot1");  // 처음 붙은 로봇 하나가 대상 + 기준
  robots.set_targeted("robot2", true);
  CHECK(wheels->route_text() == "→ robot1, robot2" && drone->route_text() == "→ robot1, robot2");  // 대상은 한 곳 (헤더) — 텔레옵마다 따로 없다
  robots.set_focus("d1");  // 기준 ★ 을 대상 밖 로봇으로: 대상에도 들어간다
  CHECK(wheels->route_text() == "→ d1, robot1, robot2");
  robots.select_none();  // 기준만 남는다
  CHECK(wheels->route_text() == "→ d1");
}

TEST(teleop_dialog_stops_when_the_targets_change) {
  srf_engine::Context context;
  QueueDispatcher dispatcher;
  Robots robots(context, dispatcher);
  Store store(context, dispatcher, robots);
  TopicService topics(store);
  auto model = std::make_shared<TeleopModel>();
  TeleopDialogModel dialog(model, std::make_shared<TeleopChannel>(topics, robots), {});
  const auto drives = [&] { return dialog.on_key(Key("w")), !model->command().still(); };
  CHECK(drives());
  robots.seen("robot1");  // the first one becomes the target by itself: it does not drive off
  dispatcher.drain();
  CHECK(model->command().still() && drives());
  robots.seen("robot2");  // no target: nothing changes for the one that drives
  dispatcher.drain();
  CHECK(!model->command().still());
  robots.set_targeted("robot2", true);
  CHECK(model->command().still());
}
