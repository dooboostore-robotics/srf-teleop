// 텔레옵 시나리오 (TUI): 실제 토픽으로 나가는지까지 본다
#include <atomic>
#include <chrono>
#include <mutex>
#include <optional>
#include <thread>
#include <vector>

#include "tui/teleop_plugin.hpp"
#include "core/drone_profile.hpp"
#include "core/ground_profile.hpp"
#include "srf_engine/context.hpp"
#include "srf_engine/msgs.hpp"
#include "srf_engine/node.hpp"
#include "srf_viz/tui/app.hpp"
#include "srf_viz/tui/testing/tui_driver.hpp"
#include "support/check.hpp"

using namespace srf_viz;
using namespace srf_teleop::viz;
using namespace std::chrono_literals;

namespace {
struct TwistLog {
  std::mutex mutex;
  std::vector<srf_engine::msgs::Twist> got;
  void add(const srf_engine::msgs::Twist& t) {
    std::lock_guard<std::mutex> lock(mutex);
    got.push_back(t);
  }
  std::vector<srf_engine::msgs::Twist> snapshot() {
    std::lock_guard<std::mutex> lock(mutex);
    return got;
  }
};
}  // namespace

TEST(tui_teleop_dialog_drives_and_stops_on_close) {
  srf_engine::Context context;
  TwistLog log;
  srf_engine::Node robot(context, "robot", {{"node_diagnostics_period", 0.0}});
  auto sub = robot.subscribe<srf_engine::msgs::Twist>("cmd_vel_teleop", [&](const srf_engine::msgs::Twist& t) { log.add(t); },
                                                     srf_engine::QOS_COMMAND);
  {
    tui::App app(context, {.title = "t"});
    app.install(std::make_unique<TeleopTuiPlugin>(std::make_unique<GroundProfile>(), "d"));
    app.install(std::make_unique<TeleopTuiPlugin>(std::make_unique<DroneProfile>(), "u"));
    tui::TuiDriver drive(app, 100, 30);
    CHECK(drive.shows("d Drive (wheels)"));
    CHECK(drive.shows("u Drive (drone)"));
    drive.press("d");  // 탭 글자 = 바로 창
    CHECK(drive.shows("Drive (wheels) → cmd_vel_teleop"));
    CHECK(!drive.shows("up"));
    CHECK(drive.shows("→ this app"));
    drive.press("w");
    CHECK(drive.shows("+0.15 m/s"));
    CHECK(drive.shows("key w ×1"));
    for (int i = 0; i < 6; ++i) {
      std::this_thread::sleep_for(50ms);
      drive.draw();  // 화면 tick = 심장 박동
    }
    auto got = log.snapshot();
    CHECK(got.size() >= 3 && got.back().linear.x > 0.14);
    CHECK(sub.base()->last_had_lifespan());  // 늦은 속도 명령은 버린다 (QOS_CMD_VEL)
    drive.press("q");  // 창 안에서 q 는 사선 (끝내기 X)
    CHECK(!app.window().quit_requested());
    drive.press("esc");
    CHECK(!drive.shows("Drive (wheels) → cmd_vel_teleop"));
    std::this_thread::sleep_for(50ms);
    got = log.snapshot();
    CHECK(!got.empty() && got.back().linear.x == 0.0 && got.back().angular.z == 0.0);
  }
}

TEST(tui_teleop_drone_sends_all_axes) {
  srf_engine::Context context;
  TwistLog log;
  srf_engine::Node robot(context, "robot", {{"node_diagnostics_period", 0.0}});
  auto sub = robot.subscribe<srf_engine::msgs::Twist>("cmd_vel_teleop", [&](const srf_engine::msgs::Twist& t) { log.add(t); },
                                                     srf_engine::QOS_COMMAND);
  tui::App app(context, {.title = "t"});
  app.install(std::make_unique<TeleopTuiPlugin>(std::make_unique<DroneProfile>(), "u"));
  tui::TuiDriver drive(app, 100, 30);
  drive.press("u");
  CHECK(drive.shows("Drive (drone) → cmd_vel_teleop"));
  CHECK(drive.shows("up"));
  drive.press("w").press("u").press("i");
  for (int i = 0; i < 6; ++i) {
    std::this_thread::sleep_for(50ms);
    drive.draw();
  }
  const auto got = log.snapshot();
  CHECK(!got.empty() && got.back().linear.x > 0 && got.back().linear.y > 0 && got.back().linear.z > 0);
  drive.press("esc");
}
