#include "teleop_plugin.hpp"

#include <QAbstractSlider>
#include <QAbstractSpinBox>
#include <QCheckBox>
#include <QApplication>
#include <QComboBox>
#include <QDockWidget>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSlider>
#include <QTabWidget>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>

#include <algorithm>
#include <cmath>
#include <tuple>
#include <utility>

#include "srf_viz/core/i18n.hpp"
#include "srf_viz/qt/key_bindings.hpp"
#include "srf_viz/qt/map_view.hpp"
#include "srf_viz/qt/scene_view.hpp"
#include "srf_viz/qt/viz_model.hpp"
#include "srf_viz/qt/translator.hpp"

namespace srf_teleop::viz {

using srf_viz::qt::physical_key;
using srf_viz::qt::qwerty_key;

namespace {
bool is_move_key(int key) {
  return key == Qt::Key_W || key == Qt::Key_A || key == Qt::Key_S || key == Qt::Key_D ||
         key == Qt::Key_Up || key == Qt::Key_Down || key == Qt::Key_Left || key == Qt::Key_Right ||
         key == Qt::Key_U || key == Qt::Key_O || key == Qt::Key_I || key == Qt::Key_K;  // 드론: U/O 옆 · I/K 위아래
}
}  // namespace

TeleopPlugin::TeleopPlugin(const TeleopLimits& limits)
    : VizPlugin({"teleop", "srf-teleop.common.teleop", "1.0", {}}),
      limits_(checked(limits)),
      linear_(std::clamp(0.26, limits.min_linear, limits.max_linear)),
      angular_(std::clamp(1.5, limits.min_angular, limits.max_angular)) {}

TeleopPlugin::~TeleopPlugin() { shutdown(); }

void TeleopPlugin::initialize(srf_viz::qt::VizHost& host) {
  if (active_) {
    return;
  }
  host_ = &host;
  host.add_lang(SRF_TELEOP_LANG);
  host.add_hint(srf_viz::i18n::tr_later("srf-teleop.teleop.wasd_teleop"));

  dock_ = new QDockWidget("Teleop", &host.window());
  dock_->setObjectName("teleopDock");
  dock_->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea | Qt::BottomDockWidgetArea);
  dock_->setFeatures(QDockWidget::DockWidgetMovable | QDockWidget::DockWidgetFloatable |
                     QDockWidget::DockWidgetClosable);
  auto* panel = new QWidget(dock_);
  auto* layout = new QVBoxLayout(panel);
  layout->setContentsMargins(8, 8, 8, 8);
  layout->setSpacing(6);

  auto* pad = new QGridLayout();
  auto* forward = new QPushButton("↑", panel);
  auto* backward = new QPushButton("↓", panel);
  auto* left = new QPushButton("←", panel);
  auto* right = new QPushButton("→", panel);
  auto* stop = srf_viz::qt::say(new QPushButton(panel), "srf-teleop.teleop.stop");
  const auto bind = [this](QPushButton* button, int bit) {
    button->setMinimumSize(46, 34);
    connect(button, &QPushButton::pressed, this, [this, bit] { direction_ |= bit; });
    connect(button, &QPushButton::released, this, [this, bit] { direction_ &= ~bit; });
  };
  bind(forward, 1);
  bind(backward, 2);
  bind(left, 4);
  bind(right, 8);
  pad->addWidget(forward, 0, 1);
  pad->addWidget(left, 1, 0);
  pad->addWidget(stop, 1, 1);
  pad->addWidget(right, 1, 2);
  pad->addWidget(backward, 2, 1);
  // 드론: 옆 (linear.y) · 위아래 (linear.z). 바퀴 로봇은 무시하니 늘 둔다 — 키보드 U/O · I/K 와 같은 글자
  const auto add_extra = [&](const char* text, int bit, int row, int column) {
    auto* button = srf_viz::qt::say(new QPushButton(panel), text);
    bind(button, bit);
    pad->addWidget(button, row, column);
  };
  add_extra(srf_viz::i18n::tr_later("srf-teleop.teleop.left_u"), 16, 3, 0);
  add_extra(srf_viz::i18n::tr_later("srf-teleop.teleop.up_i"), 64, 3, 1);
  add_extra(srf_viz::i18n::tr_later("srf-teleop.teleop.right_o"), 32, 3, 2);
  add_extra(srf_viz::i18n::tr_later("srf-teleop.teleop.down_k"), 128, 4, 1);
  layout->addLayout(pad);
  connect(stop, &QPushButton::clicked, this, [this] {
    let_go();
    host_->model().publish_cmd_vel(0.0, 0.0);  // 몰던 중이 아니어도 (웹과 같다)
  });

  layout->addWidget(srf_viz::qt::say(new QLabel(panel), "srf-teleop.teleop.speed"));
  const auto slider = [&](double min, double max) {
    auto* row = new QHBoxLayout();
    auto* made = new QSlider(Qt::Horizontal, panel);
    made->setRange(static_cast<int>(std::lround(min * 100.0)), static_cast<int>(std::lround(max * 100.0)));
    auto* label = new QLabel(panel);
    row->addWidget(made, 1);
    row->addWidget(label);
    layout->addLayout(row);
    return std::pair{made, label};
  };
  std::tie(linear_slider_, linear_label_) = slider(limits_.min_linear, limits_.max_linear);
  std::tie(angular_slider_, angular_label_) = slider(limits_.min_angular, limits_.max_angular);
  set_speeds(linear_, angular_);
  connect(linear_slider_, &QSlider::valueChanged, this, [this](int value) { set_speeds(value / 100.0, angular_); });
  connect(angular_slider_, &QSlider::valueChanged, this, [this](int value) { set_speeds(linear_, value / 100.0); });

  // 명령은 헤더에서 고른 대상 모두에게 (VizModel::publish_cmd_vel) — 이 패널이 따로 고르지 않는다.
  // 전체 정지: 대상과 상관없이 붙은 모든 로봇을 세운다 (로봇 여럿일 때만 보인다)
  stop_all_ = srf_viz::qt::say(new QPushButton(panel), "srf-teleop.teleop.stop_all_every_connected_robot");
  stop_all_->setFocusPolicy(Qt::NoFocus);
  stop_all_->setStyleSheet("QPushButton { background: #4a1d22; border-color: #8a3a42; }");
  layout->addWidget(stop_all_);
  connect(stop_all_, &QPushButton::clicked, this, [this] {
    let_go();
    for (const auto& row : host_->model().robot_rows()) {
      host_->model().node().publish("cmd_vel_teleop", srf_engine::msgs::Twist{}, srf_engine::QOS_CMD_VEL, srf_engine::net::app_named(row.name));
    }
  });
  layout->addStretch(1);  // 패드 · 속도를 위로 붙인다
  stop_all_->hide();
  robots_timer_ = new QTimer(this);
  connect(robots_timer_, &QTimer::timeout, this, [this] { stop_all_->setVisible(host_->model().robot_rows().size() >= 2); });
  robots_timer_->start(1000);
  dock_->setProperty("srfRoute", "targets");  // 패널 머리 줄 "→ ★ … +1"

  dock_->setAttribute(Qt::WA_InputMethodEnabled, false);
  panel->setAttribute(Qt::WA_InputMethodEnabled, false);
  for (QWidget* child : panel->findChildren<QWidget*>()) {
    child->setAttribute(Qt::WA_InputMethodEnabled, false);
  }
  dock_->setWidget(panel);
  host.add_dock(dock_, Qt::RightDockWidgetArea);

  connect(dock_, &QDockWidget::visibilityChanged, this, [this](bool visible) {
    if (!visible) let_go();
  });
  // 가운데 탭 (3D · Map · 플러그인 탭) 을 바꾸면 누르던 키를 놓은 것으로 친다
  if (auto* tabs = host.window().findChild<QTabWidget*>("view-panel")) connect(tabs, &QTabWidget::currentChanged, this, [this] { keys_.clear(); });
  connect(qApp, &QApplication::focusChanged, this, [this](QWidget* old_focus, QWidget* new_focus) {
    if (dock_ == nullptr) {
      return;
    }
    const bool new_in_dock = new_focus != nullptr && (new_focus == dock_ || dock_->isAncestorOf(new_focus));
    if (old_focus != nullptr && !new_in_dock) let_go();  // 다른 창 · 글 칸으로 가면 어디에 있었든 키 놓음이 안 올 수 있다
  });

  pad_timer_ = new QTimer(this);
  targets_ = host.model().targets();
  connect(pad_timer_, &QTimer::timeout, this, [this] {
    if (auto now = host_->model().targets(); now != targets_) {  // 새 로봇이 누르고 있던 키로 곧바로 출발하지 않게. 새로 눌러야 간다
      targets_ = std::move(now);
      let_go();
    }
    publish_keys();
    publish_pad();
  });
  pad_timer_->start(50);
  qApp->installEventFilter(this);
  active_ = true;
}

void TeleopPlugin::shutdown() {
  if (!active_) {
    return;
  }
  active_ = false;
  qApp->removeEventFilter(this);
  if (pad_timer_ != nullptr) {
    pad_timer_->stop();
  }
  if (host_ != nullptr) {
    keys_.clear();
    host_->model().publish_cmd_vel(0.0, 0.0);
  }
  if (dock_ != nullptr) {
    dock_->deleteLater();
    dock_ = nullptr;
  }
}

void TeleopPlugin::set_speeds(double linear, double angular) {
  linear_ = std::clamp(linear, limits_.min_linear, limits_.max_linear);
  angular_ = std::clamp(angular, limits_.min_angular, limits_.max_angular);
  const QSignalBlocker no_linear(linear_slider_), no_angular(angular_slider_);
  linear_slider_->setValue(static_cast<int>(std::lround(linear_ * 100.0)));
  angular_slider_->setValue(static_cast<int>(std::lround(angular_ * 100.0)));
  linear_label_->setText(QString("%1 m/s").arg(linear_, 0, 'f', 2));
  angular_label_->setText(QString("%1 rad/s").arg(angular_, 0, 'f', 2));
}

void TeleopPlugin::let_go() {
  if (host_ == nullptr) return;
  keys_.clear();
  key_codes_.clear();
  direction_ = 0;
  publish_keys();
  publish_pad();
}

void TeleopPlugin::publish_keys() {
  const auto held = [this](std::initializer_list<int> keys) {
    return std::any_of(keys.begin(), keys.end(), [this](int key) { return keys_.contains(key); });
  };
  const double forward = (held({Qt::Key_W, Qt::Key_Up}) ? 1.0 : 0.0) - (held({Qt::Key_S, Qt::Key_Down}) ? 1.0 : 0.0);
  const double left = (held({Qt::Key_A, Qt::Key_Left}) ? 1.0 : 0.0) - (held({Qt::Key_D, Qt::Key_Right}) ? 1.0 : 0.0);
  const double linear = linear_ * forward;
  const double angular = angular_ * left;
  // 드론: U/O 옆 (linear.y) · I/K 위아래 (linear.z). 바퀴 로봇은 무시한다
  const double lateral = linear_ * ((held({Qt::Key_U}) ? 1.0 : 0.0) - (held({Qt::Key_O}) ? 1.0 : 0.0));
  const double vertical = linear_ * ((held({Qt::Key_I}) ? 1.0 : 0.0) - (held({Qt::Key_K}) ? 1.0 : 0.0));
  // 키를 누르고 있는 동안에는 계속 보낸다. 한 번만 보내면 twist_mux/OpenCR의
  // 0.5초 명령 타임아웃에 걸려 로봇이 가다가 멈춘다.
  if (linear != 0.0 || angular != 0.0 || lateral != 0.0 || vertical != 0.0) {
    host_->model().publish_cmd_vel(linear, angular, lateral, vertical);
    last_key_linear_ = linear + std::abs(lateral) + std::abs(vertical);  // 놓을 때 0 을 한 번 보내게 0 이 아닌 값으로 남긴다
    last_key_angular_ = angular;
    return;
  }
  // 키를 모두 뗀 순간에는 0을 한 번 보내 즉시 정지시킨다.
  if (last_key_linear_ != 0.0 || last_key_angular_ != 0.0) {
    host_->model().publish_cmd_vel(0.0, 0.0);
    last_key_linear_ = 0.0;
    last_key_angular_ = 0.0;
  }
}

void TeleopPlugin::publish_pad() {
  if (host_ == nullptr) {
    return;
  }
  // 뒤로는 0.65 배 (웹 Teleop 패널과 같다)
  const double linear = linear_ * (((direction_ & 1) != 0 ? 1.0 : 0.0) -
                                        ((direction_ & 2) != 0 ? 0.65 : 0.0));
  const double angular = angular_ * (((direction_ & 4) != 0 ? 1.0 : 0.0) -
                                        ((direction_ & 8) != 0 ? 1.0 : 0.0));
  const double lateral = linear_ * (((direction_ & 16) != 0 ? 1.0 : 0.0) - ((direction_ & 32) != 0 ? 1.0 : 0.0));
  const double vertical = linear_ * (((direction_ & 64) != 0 ? 1.0 : 0.0) - ((direction_ & 128) != 0 ? 1.0 : 0.0));
  // 버튼을 누르고 있는 동안에는 매 tick 다시 보낸다. 한 번만 보내면
  // twist_mux/OpenCR의 0.5초 명령 타임아웃에 걸려 곧 멈춘다.
  if (linear != 0.0 || angular != 0.0 || lateral != 0.0 || vertical != 0.0) {
    host_->model().publish_cmd_vel(linear, angular, lateral, vertical);
    last_linear_ = linear + std::abs(lateral) + std::abs(vertical);  // 놓을 때 0 을 한 번 보내게 0 이 아닌 값으로 남긴다
    last_angular_ = angular;
    return;
  }
  if (last_linear_ != 0.0 || last_angular_ != 0.0) {
    host_->model().publish_cmd_vel(0.0, 0.0);
    last_linear_ = 0.0;
    last_angular_ = 0.0;
  }
}

bool TeleopPlugin::eventFilter(QObject* watched, QEvent* event) {
  if (!active_ || dock_ == nullptr || host_ == nullptr) {
    return false;
  }
  if (event->type() == QEvent::FocusOut && (watched == &host_->scene() || watched == &host_->map_view())) {
    keys_.clear();  // 포커스를 잃으면 키 놓음이 안 올 수 있다
    return false;
  }
  if (event->type() != QEvent::KeyPress && event->type() != QEvent::KeyRelease) {
    return false;
  }
  QWidget* focus = QApplication::focusWidget();
  const bool typing = qobject_cast<QLineEdit*>(focus) != nullptr ||
                      qobject_cast<QAbstractSpinBox*>(focus) != nullptr ||
                      qobject_cast<QComboBox*>(focus) != nullptr;
  if (typing) {
    return false;
  }
  auto* key = static_cast<QKeyEvent*>(event);
  const bool press = event->type() == QEvent::KeyPress;
  const int physical = physical_key(key);
  int code = qwerty_key(key);
  if (!press) {
    const auto found = key_codes_.find(physical);
    if (found != key_codes_.end()) {
      code = found.value();
      key_codes_.erase(found);
    }
  }
  if (is_move_key(code)) {
    if (qobject_cast<QAbstractSlider*>(focus) != nullptr &&
        (code == Qt::Key_Up || code == Qt::Key_Down || code == Qt::Key_Left || code == Qt::Key_Right)) {
      return false;
    }
    if (key->isAutoRepeat()) {
      return true;
    }
    if (press) {
      key_codes_[physical] = code;
    }
    if (press) {
      keys_.insert(code);
    } else {
      keys_.remove(code);
    }
    return true;
  }
  if (press) {
    if (code == Qt::Key_Q) {
      set_speeds(linear_ * 1.25, angular_ * 1.25);
      return true;
    }
    if (code == Qt::Key_Z) {
      set_speeds(linear_ / 1.25, angular_ / 1.25);
      return true;
    }
    if (code == Qt::Key_F) {
      host_->scene().set_follow(!host_->scene().follow());
      return true;
    }
    if (code == Qt::Key_C || code == Qt::Key_R) {
      host_->scene().reset_camera();
      return true;
    }
  }
  return false;
}

}  // namespace srf_teleop::viz
