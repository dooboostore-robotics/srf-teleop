English · [한국어](plan_KO.md)

# srf-teleop plan

2026-12-23. Candidates for what comes after the present parts (viewer teleop · `leader_follower`). To be decided together with the user.

- [ ] **Drive through the twin**: the simulated robot is the leader and the real one the follower (and the other way round). The node stays `leader_follower`; the twin side is `mirror` of [srf-twin](https://github.com/dooboostore-robotics/srf-twin)
- [ ] Move only while a button is held (deadman)
- [ ] Stop when leader and follower drift apart by more than a set amount
- [ ] Try it on two real robots (so far only in the simulator)

To decide together: the limit for drifting apart, and the speed limit for the first run on real robots.
