# Changelog

All notable changes to this project are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and this project adheres to
[Semantic Versioning](https://semver.org/spec/v2.0.0.html). No version has been released yet.

## [Unreleased]

### Changed

- Qt: no text "teleop x1.00" in the 3D view, it lay over the position of the robot. The speed is in the panel, as in the web.
- Qt: the keys `W A S D` are named in the line at the bottom of the views, as in the web, not in the status bar.
- The web plugins are written in TypeScript with SWC (`viz/web/front/*.ts`) and built into one file, `artifacts/viz/web/srf_teleop.js`, served as `/srf_teleop.js` (was `/plugins/teleop.js` and `/plugins/teleop_drone.js`). They look and work as before, and need a srf-viz that serves `/swc.js`.
- The texts of the viewer plugins are in `artifacts/lang/`, one file per language, and shown in the language of the viewer (see "Texts in other languages" of srf-engine).

### Added

- `leader_follower` switches the arm and the base off when the E-STOP of its robot is on (`hardware/e_stop`), and refuses to switch them on until the reset.
- `LeaderFollowerNode` (`leader_follower`): a follower robot copies a leader robot moved by hand. Moved out of srf-examples' physical-ai-ws with its tests; node name, topics, services, parameters and behaviour are unchanged.
- Viewer plugins `teleop` and `teleop_drone` for srf-viz (web, Qt, terminal), moved out of [srf-viz](https://github.com/dooboostore-robotics/srf-viz) (were `srf_viz::web`, `srf_viz::qt`, `srf_viz::features` and `srf_viz::core`; now `srf_teleop::viz`, headers under `viz/`). Plugin ids, topic, keys and speeds are unchanged. The keyboard is now part of the plugin: a viewer without it has no driving keys and no hint about them.
