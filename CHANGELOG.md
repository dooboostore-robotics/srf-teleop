# Changelog

All notable changes to this project are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and this project adheres to
[Semantic Versioning](https://semver.org/spec/v2.0.0.html). No version has been released yet.

## [Unreleased]

### Changed

- The texts of the viewer plugins are in `configs/lang/` (were in `artifacts/lang/`). A plugin gives the folder to the viewer (`add_lang` of srf-viz), so they are read at start and not built in.
- One `teleop` for every robot, `teleop_drone` and the profiles are gone (web, terminal): what a robot cannot do it ignores. The lowest and highest speeds are given when the plugin is registered (`TeleopLimits`, web, Qt, terminal), by default 0.05 to 0.30 m/s and 0.3 to 1.8 rad/s. Terminal: `u/o` sideways and `i/k` up and down are beside `q/e/z/c`, and `a/d` turn in place, also while it flies ahead: to fly a curve use `q/e`. Qt: a slider of its own for the turning speed.
- Terminal: `TeleopChannel` takes the `TopicService` of the viewer (needs the srf-viz with `core/services/`).
- Terminal: `TeleopChannel` drives through `core::DriveChannel` of srf-viz, as the Qt viewer. A command that was under way when a robot is left out of the targets no longer comes after its stop. Needs the srf-viz that has it.
- Web: the panels are classes, one a file, given as `export default` (`SrfViz.PluginDefinition` of srf-viz), and the element is `<srf-teleop-panel>` (was `<srf-teleop>`). They look and send as before.
- Qt: no text "teleop x1.00" in the 3D view, it lay over the position of the robot. The speed is in the panel, as in the web.
- Qt: the keys `W A S D` are named in the line at the bottom of the views, as in the web, not in the status bar.
- The web plugins are written in TypeScript with SWC (`viz/web/front/*.ts`) and built into one file, `artifacts/viz/web/srf_teleop.js`, served as `/srf_teleop.js` (was `/plugins/teleop.js` and `/plugins/teleop_drone.js`). They look and work as before, and need a srf-viz that serves `/swc.js`.
- The texts of the viewer plugins are in `artifacts/lang/`, one file per language, and shown in the language of the viewer (see "Texts in other languages" of srf-engine).

### Fixed

- Terminal: what drives stops when the targets change, as in Qt and the web. Before, a robot that connected while a key was latched drove off at once.
- Web and Qt: what is held lets go in more cases, and it drives again only when it is pressed anew:
  - STOP and "Stop all" also end driving by keys. Before, a robot driven by `W` went on 50 ms after the press on STOP.
  - When the targets change while a key is held, the robot that was just chosen no longer drives off.
- Qt: leaving the window or going to a text field while a key is held stops, wherever the focus was.
- Web: a key counts as released also when the language was switched while it was down. Before, the robot went on until the window was left.
- Web: Space stops also while another key is held, a direction button that is held stops when its tab is left, and the right mouse button does not drive.

### Added

- `leader_follower` switches the arm and the base off when the E-STOP of its robot is on (`hardware/e_stop`), and refuses to switch them on until the reset.
- `LeaderFollowerNode` (`leader_follower`): a follower robot copies a leader robot moved by hand. Moved out of srf-examples' physical-ai-ws with its tests; node name, topics, services, parameters and behaviour are unchanged.
- Viewer plugins `teleop` and `teleop_drone` for srf-viz (web, Qt, terminal), moved out of [srf-viz](https://github.com/dooboostore-robotics/srf-viz) (were `srf_viz::web`, `srf_viz::qt`, `srf_viz::features` and `srf_viz::core`; now `srf_teleop::viz`, headers under `viz/`). Plugin ids, topic, keys and speeds are unchanged. The keyboard is now part of the plugin: a viewer without it has no driving keys and no hint about them.
