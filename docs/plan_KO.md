[English](plan.md) · 한국어

# srf-teleop 계획

2026-12-23. 지금 있는 것 (뷰어 텔레옵 · `leader_follower`) 다음에 할 것의 후보. 사용자와 같이 보면서 정한다.

- [ ] **트윈으로 조종**: 시뮬 로봇이 리더, 진짜 로봇이 팔로워 (거꾸로도). 노드는 `leader_follower` 를 그대로 쓰고, 트윈 쪽은 [srf-twin](https://github.com/dooboostore-robotics/srf-twin) 의 `mirror`
- [ ] 누르고 있을 때만 움직이기 (deadman)
- [ ] 리더와 팔로워가 정한 만큼 벌어지면 멈추기
- [ ] 진짜 로봇 두 대로 확인 (지금까지는 시뮬에서만)

같이 정할 것: 벌어짐의 한도, 진짜 로봇을 처음 켤 때의 속도 한도.
