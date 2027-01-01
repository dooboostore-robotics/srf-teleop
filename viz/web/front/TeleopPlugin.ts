import { t } from 'srf-viz/i18n';
import type { DriveKeys } from './DriveKeys.ts';
import { HeldDrive } from './HeldDrive.ts';
import type { Speed } from './Speed.ts';
import defineTeleop, { type Teleop } from './Teleop.ts';
import type { TeleopHost } from './TeleopHost.ts';

/** 앞뒤 (linear.x) · 회전 (angular.z) · 옆 (linear.y, U/O) · 위아래 (linear.z, I/K) 를 모는 패널. 어느 로봇이나 이것 하나로 몬다: 못 하는 방향은 로봇이 무시한다 */
export class TeleopPlugin implements SrfViz.PluginDefinition {
  private readonly panel: Teleop;
  private timer = 0;
  readonly menu: SrfViz.PluginMenu<Teleop>;

  constructor(private readonly host: TeleopHost, speed: Speed, keys: DriveKeys) {
    const { window } = host, drive = new HeldDrive(host);
    const panel = this.panel = window.document.createElement(defineTeleop(window)) as Teleop;
    panel.speed = (linear, angular) => speed.set(linear, angular);
    panel.limits = speed.limits;
    panel.show(speed.linear, speed.angular);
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
      title: t('srf-teleop.common.teleop'), route: 'targets',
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
