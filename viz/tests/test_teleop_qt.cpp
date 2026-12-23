// Qt 텔레옵: 창 어디에서든 키 → cmd_vel_teleop, 놓거나 포커스 · 탭을 잃으면 정지. 플러그인이 없으면 키도 안내도 없다 (offscreen)
#include <QApplication>
#include <QKeyEvent>
#include <QLabel>
#include <QStatusBar>
#include <QTabWidget>

#include <cstdlib>
#include <mutex>
#include <vector>

#include "srf_engine/context.hpp"
#include "srf_engine/msgs.hpp"
#include "srf_engine/node.hpp"
#include "srf_teleop_qt_plugins.hpp"
#include "srf_viz/qt/map_view.hpp"
#include "srf_viz/qt/viz_window.hpp"
#include "support/check.hpp"

namespace {
using srf_engine::msgs::Twist;

struct Fixture {
  srf_engine::Context context;
  std::mutex mutex;
  std::vector<Twist> got;
  srf_engine::Node robot{context, "robot"};
  srf_engine::Subscription<Twist> subscription = robot.subscribe<Twist>("cmd_vel_teleop", [this](const Twist& t) {
    std::lock_guard<std::mutex> lock(mutex);
    got.push_back(t);
  }, srf_engine::QOS_KEEP_ALL);
  srf_viz::qt::VizWindow window{context};

  explicit Fixture(const std::vector<std::string>& plugins) {
    srf_viz::qt::VizPluginRegistry registry;
    srf_teleop::viz::register_qt_plugins(registry, plugins);
    window.load_plugins(registry, plugins);
    window.resize(1200, 800);
    window.show();
  }
  void key(QWidget& at, QEvent::Type type, int code) {
    QKeyEvent event(type, code, Qt::NoModifier);
    QApplication::sendEvent(&at, &event);
  }
  // ms 동안 돌리고 그동안 나간 명령
  std::vector<Twist> run(int ms) {
    for (int i = 0; i < ms / 10; ++i) {
      QApplication::processEvents();
      std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    std::lock_guard<std::mutex> lock(mutex);
    return std::exchange(got, {});
  }
};
bool still(const Twist& t) { return t.linear.x == 0.0 && t.linear.y == 0.0 && t.linear.z == 0.0 && t.angular.z == 0.0; }
}  // namespace

TEST(qt_keys_drive_from_both_views_and_stop_on_release) {
  Fixture f({"teleop"});
  for (QWidget* view : {static_cast<QWidget*>(&f.window.scene()), static_cast<QWidget*>(&f.window.map_view())}) {
    f.run(50);
    f.key(*view, QEvent::KeyPress, Qt::Key_W);
    f.key(*view, QEvent::KeyPress, Qt::Key_I);
    auto got = f.run(250);
    CHECK(got.size() >= 2 && got.back().linear.x == 0.26 && got.back().linear.z == 0.26);
    f.key(*view, QEvent::KeyRelease, Qt::Key_W);
    f.key(*view, QEvent::KeyRelease, Qt::Key_I);
    got = f.run(250);
    CHECK(!got.empty() && still(got.back()));
    CHECK(f.run(200).empty());  // 멈춘 뒤에는 조용하다 (0 이 주행을 막지 않게)
  }
  CHECK(f.window.statusBar()->currentMessage().startsWith("W/A/S/D: teleop"));
  CHECK(f.window.findChild<QLabel*>("keyHelp")->text().startsWith("W/A/S/D teleop"));
}

TEST(qt_losing_focus_or_changing_tab_while_a_key_is_held_stops) {
  Fixture f({"teleop"});
  auto* tabs = f.window.findChild<QTabWidget*>("view-panel");
  const auto leave_focus = [&](QWidget& view) {
    QFocusEvent out(QEvent::FocusOut);
    QApplication::sendEvent(&view, &out);
  };
  for (int way = 0; way < 3; ++way) {
    f.key(f.window.scene(), QEvent::KeyPress, Qt::Key_A);
    CHECK(f.run(150).size() >= 1);
    if (way == 0) leave_focus(f.window.scene());
    if (way == 1) leave_focus(f.window.map_view());
    if (way == 2) emit tabs->currentChanged(tabs->currentIndex());
    const auto got = f.run(250);
    CHECK(!got.empty() && still(got.back()));
    CHECK(f.run(150).empty());
  }
}

TEST(qt_without_the_plugin_there_are_no_keys_and_no_help) {
  Fixture f({});
  for (const int code : {Qt::Key_W, Qt::Key_Up, Qt::Key_I, Qt::Key_Q}) {
    f.key(f.window.scene(), QEvent::KeyPress, code);
    f.key(f.window.map_view(), QEvent::KeyPress, code);
  }
  CHECK(f.run(250).empty());
  CHECK(!f.window.statusBar()->currentMessage().contains("teleop"));
  for (const auto* label : f.window.findChildren<QLabel*>()) CHECK(!label->text().contains("teleop", Qt::CaseInsensitive));
}

int main(int argc, char** argv) {
  setenv("XDG_CONFIG_HOME", "/tmp/srf_teleop_viz_qt_tests_config", 1);  // 사용자 QSettings (~/.config/srf/viz.conf) 를 건드리지 않게
  setenv("QT_QPA_PLATFORM", "offscreen", 1);
  QApplication app(argc, argv);
  return srf_viz::testing::run_all(argc > 1 ? argv[1] : "") == 0 ? 0 : 1;
}
