import type { DriveKeys } from './DriveKeys.ts';
import { HeldDrive } from './HeldDrive.ts';
import type { Speed } from './Speed.ts';
import defineTeleop, { type Teleop } from './Teleop.ts';
import type { TeleopHost } from './TeleopHost.ts';

/** 앞뒤 (linear.x) · 회전 (angular.z) · 옆 (linear.y, U/O) · 위아래 (linear.z, I/K) 를 모는 패널. 바퀴 로봇은 옆 · 위아래를 무시하니 늘 둔다 */
export class TeleopPlugin implements SrfViz.PluginDefinition {
  private readonly panel: Teleop;
  private timer = 0;
  readonly menu: SrfViz.PluginMenu<Teleop>;

  /** max = 슬라이더의 끝, m/s */
  constructor(private readonly host: TeleopHost, title: SrfViz.Said, max: string, speed: Speed, keys: DriveKeys) {
    const { window } = host, drive = new HeldDrive(host);
    const panel = this.panel = window.document.createElement(defineTeleop(window)) as Teleop;
    panel.max = max;
    panel.speed = (linear, angular) => speed.set(linear, angular);
    panel.show(0.18, 0.8);
    speed.set(0.18, 0.8);
    speed.watch((linear, angular) => panel.show(linear, angular));  // 키보드 Q/Z
    panel.press = (...motion) => drive.start(...motion);
    panel.release = () => drive.release();
    panel.stop = () => { keys.release(); drive.stop(); };
    // 전체 정지: 대상과 상관없이 붙은 모든 로봇을 세운다 (로봇 여럿일 때만 보인다)
    panel.stopAll = () => { keys.release(); drive.release(); host.publishTwistToTargets('cmd_vel_teleop', 0, 0, 0, 0, host.apps().map((app) => app.origin)); };
    // 대상이 바뀌면 몰던 것을 먼저 세운다 (빠진 로봇은 host 가 세운다). 탭이 가려져 있어도
    host.targetChanges.subscribe(() => { drive.release(); this.showStopAll(); });
    this.menu = {
      // 대상 모두에게 (헤더 왼쪽 대상 고르기 — 이 패널이 따로 고르지 않는다). 로봇 한 대 ws 는 지금까지처럼
      title, route: 'targets',
      factory: panel,
      connected: () => {
        this.timer = window.setInterval(() => this.showStopAll(), 1000);
        this.showStopAll();
      },
      disconnected: () => { drive.release(); window.clearInterval(this.timer); },
    };
  }

  private showStopAll() { this.panel.several(this.host.apps().length >= 2); }
}
