// Qt 텔레옵: 창 어디에서든 키 → cmd_vel_teleop, 놓거나 포커스 · 탭을 잃으면 정지. 플러그인이 없으면 키도 안내도 없다 (offscreen)
#include <QApplication>
#include <QKeyEvent>
#include <QLabel>
#include <QPushButton>
#include <QSettings>
#include <QStatusBar>
#include <QTabWidget>

#include <algorithm>
#include <cstdlib>
#include <functional>
#include <mutex>
#include <vector>

#include "srf_engine/context.hpp"
#include "srf_engine/msgs.hpp"
#include "srf_engine/node.hpp"
#include "srf_teleop_qt_plugins.hpp"
#include "srf_viz/qt/map_view.hpp"
#include "srf_viz/qt/viz_model.hpp"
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

  explicit Fixture(const std::vector<std::string>& plugins, const srf_teleop::viz::TeleopLimits& limits = {}) {
    srf_viz::qt::VizPluginRegistry registry;
    srf_teleop::viz::register_qt_plugins(registry, plugins, limits);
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
  for (const auto* hint : f.window.findChildren<QLabel*>("hint")) CHECK(hint->text().endsWith(QObject::tr("srf-teleop.teleop.wasd_teleop")));
}

TEST(qt_speeds_stay_within_the_limits_of_the_app) {
  Fixture f({"teleop"}, {.min_linear = 0.1, .max_linear = 0.5, .min_angular = 0.2, .max_angular = 1.0});
  const auto drive = [&](int faster, int key) {
    for (int i = 0; i < 20; ++i) f.key(f.window.scene(), QEvent::KeyPress, faster);
    f.key(f.window.scene(), QEvent::KeyPress, key);
    const auto got = f.run(200);
    f.key(f.window.scene(), QEvent::KeyRelease, key);
    f.run(100);
    return got.empty() ? Twist{} : got.back();
  };
  CHECK(drive(Qt::Key_Q, Qt::Key_W).linear.x == 0.5 && drive(Qt::Key_Q, Qt::Key_A).angular.z == 1.0);
  CHECK(drive(Qt::Key_Z, Qt::Key_W).linear.x == 0.1 && drive(Qt::Key_Z, Qt::Key_A).angular.z == 0.2);
}

TEST(qt_losing_focus_or_changing_tab_while_a_key_is_held_stops) {
  Fixture f({"teleop"});
  auto* tabs = f.window.findChild<QTabWidget*>("view-panel");
  const auto leave_focus = [&](QWidget& view) {
    QFocusEvent out(QEvent::FocusOut);
    QApplication::sendEvent(&view, &out);
  };
  for (int way = 0; way < 4; ++way) {
    f.key(f.window.scene(), QEvent::KeyPress, Qt::Key_A);
    CHECK(f.run(150).size() >= 1);
    if (way == 0) leave_focus(f.window.scene());
    if (way == 1) leave_focus(f.window.map_view());
    if (way == 3) emit qApp->focusChanged(f.window.centralWidget(), nullptr);  // to another window, from neither the views nor the panel
    if (way == 2) emit tabs->currentChanged(tabs->currentIndex());
    const auto got = f.run(250);
    CHECK(!got.empty() && still(got.back()));
    CHECK(f.run(150).empty());
  }
}

// Two robots attached over the network, the first is the target
TEST(qt_stop_or_another_target_lets_go_of_a_held_key) {
  const auto options = [](const std::string& name, const srf_engine::Context* server) {
    srf_engine::Context::Options o;
    o.network.name = name;
    o.network.security = false;
    o.network.announce = false;
    if (server == nullptr) o.network.host = "127.0.0.1";
    else o.network.add_server("127.0.0.1", server->peer_network()->port());
    return o;
  };
  QSettings("srf", "viz").clear();  // the targets an earlier run left there
  srf_engine::Context viewer(options("viewer", nullptr));
  srf_viz::qt::VizWindow window(viewer);
  srf_viz::qt::VizPluginRegistry registry;
  srf_teleop::viz::register_qt_plugins(registry, {"teleop"});
  window.load_plugins(registry, {"teleop"});
  window.show();
  std::mutex mutex;
  std::vector<Twist> got;  // of both robots
  const auto listen = [&](srf_engine::Node& node) {
    return node.subscribe<Twist>("cmd_vel_teleop", [&](const Twist& t) { std::lock_guard<std::mutex> lock(mutex); got.push_back(t); }, srf_engine::QOS_KEEP_ALL);
  };
  srf_engine::Context one(options("one", &viewer)), two(options("two", &viewer));
  srf_engine::Node base_one(one, "base"), base_two(two, "base");
  auto from_one = listen(base_one), from_two = listen(base_two);
  const auto run = [&](int ms) {
    for (int i = 0; i < ms / 10; ++i) { QApplication::processEvents(); std::this_thread::sleep_for(std::chrono::milliseconds(10)); }
    std::lock_guard<std::mutex> lock(mutex);
    return std::exchange(got, {});
  };
  const auto key = [&](QEvent::Type type) { QKeyEvent event(type, Qt::Key_W, Qt::NoModifier); QApplication::sendEvent(&window.scene(), &event); };
  for (int i = 0; i < 100 && window.model().robot_rows().size() < 2; ++i) run(100);
  CHECK(window.model().robot_rows().size() == 2);
  window.model().set_focus_robot("one"), window.model().select_no_targets();
  run(300);
  CHECK(window.model().targets() == std::vector<std::string>{"one"});

  const QString text = QObject::tr("srf-teleop.teleop.stop");
  const auto buttons = window.findChildren<QPushButton*>();
  const auto stop = std::find_if(buttons.begin(), buttons.end(), [&](const QPushButton* button) { return button->text() == text; });
  CHECK(stop != buttons.end());
  const std::vector<std::function<void()>> ways = {[&] { (*stop)->click(); }, [&] { window.model().set_targeted("two", true); }};
  for (const auto& way : ways) {
    key(QEvent::KeyPress);
    auto sent = run(300);
    CHECK(!sent.empty() && !still(sent.back()));
    way();
    for (int i = 0; i < 100; ++i) {  // until the stop is there: a busy computer hands over late what was under way
      sent = run(50);
      if (!sent.empty() && still(sent.back())) break;
    }
    CHECK(!sent.empty() && still(sent.back()));
    sent = run(300);  // the key is still down
    CHECK(std::all_of(sent.begin(), sent.end(), still));
    key(QEvent::KeyRelease);
    run(100);
  }
  key(QEvent::KeyPress);  // pressed anew it drives, both of them now
  const auto sent = run(300);
  CHECK(!sent.empty() && !still(sent.back()));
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
