#pragma once

#include <QHash>
#include <QObject>
#include <QSet>

#include <string>
#include <vector>

#include "srf_viz/qt/viz_plugin.hpp"

class QDockWidget;
class QLabel;
class QPushButton;
class QSlider;
class QTimer;
class QWidget;

namespace srf_teleop::viz {

// 주행 텔레옵 플러그인: 방향 패드 + 속도 + W/A/S/D 키 (창 어디에 포커스가 있든). 드론용 옆 (U/O) · 위아래 (I/K) 도 같이 (바퀴 로봇은 무시).
// 코어 VizWindow는 이 도크도 조종 키도 모른다. 플러그인을 넣어야만 텔레옵이 켜진다.
class TeleopPlugin final : public QObject, public srf_viz::qt::VizPlugin {
  Q_OBJECT

 public:
  TeleopPlugin();
  ~TeleopPlugin() override;

  void initialize(srf_viz::qt::VizHost& host) override;
  void shutdown() override;

 protected:
  bool eventFilter(QObject* watched, QEvent* event) override;

 private:
  void set_scale(double scale);  // Q/Z · 슬라이더
  void publish_keys();
  void publish_pad();
  void let_go();  // 눌린 키 · 단추를 모두 놓은 것으로 치고, 몰던 중이면 0 을 보낸다

  srf_viz::qt::VizHost* host_ = nullptr;
  QDockWidget* dock_ = nullptr;
  QSlider* speed_ = nullptr;
  QLabel* speed_label_ = nullptr;
  QTimer* pad_timer_ = nullptr;
  QTimer* robots_timer_ = nullptr;
  QPushButton* stop_all_ = nullptr;
  std::vector<std::string> targets_;  // 지난번에 본 대상
  QSet<int> keys_;  // 누르고 있는 이동 키
  QHash<int, int> key_codes_;
  double scale_ = 1.0;
  double last_key_linear_ = 0.0;
  double last_key_angular_ = 0.0;
  int direction_ = 0;
  double last_linear_ = 0.0;
  double last_angular_ = 0.0;
  bool active_ = false;
};

}  // namespace srf_teleop::viz
