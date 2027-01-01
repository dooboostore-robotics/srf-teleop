#pragma once
// 텔레옵의 속도 범위: 플러그인을 등록할 때 로봇에 맞게 준다 (웹 · Qt · 터미널 공용). 옆 · 위아래도 linear 를 따른다
#include <stdexcept>

namespace srf_teleop::viz {

struct TeleopLimits {
  double min_linear = 0.05;  // m/s
  double max_linear = 0.30;
  double min_angular = 0.3;  // rad/s
  double max_angular = 1.8;
};

inline const TeleopLimits& checked(const TeleopLimits& l) {
  if (!(l.min_linear > 0.0 && l.min_linear <= l.max_linear && l.min_angular > 0.0 && l.min_angular <= l.max_angular)) throw std::invalid_argument("teleop limits: 0 < min <= max");
  return l;
}

}  // namespace srf_teleop::viz
