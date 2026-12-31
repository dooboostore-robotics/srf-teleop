import { t } from 'srf-viz/i18n';
import { DriveKeys } from './DriveKeys.ts';
import { Speed } from './Speed.ts';
import type { TeleopHost } from './TeleopHost.ts';
import { TeleopPlugin } from './TeleopPlugin.ts';

/** 이 파일의 두 플러그인. 함께 넣어도 키보드는 한 번만 묶이고 속도는 하나다 (두 배로 보내지 않게. C++ 의 주소가 같아야 한다) */
export class TeleopPlugins {
  private readonly speed = new Speed();
  private keys: DriveKeys | null = null;

  readonly teleop = (host: TeleopHost) => this.make(host, t('srf-teleop.common.teleop'), '0.30');
  /** 같은 패널에 속도 한계만 1.0 m/s 로 올린다 */
  readonly teleop_drone = (host: TeleopHost) => {
    this.speed.raiseLimit(1.0);
    return this.make(host, t('srf-teleop.common.teleop_drone'), '1.00');
  };

  private make(host: TeleopHost, title: SrfViz.Said, max: string) {
    this.keys ??= new DriveKeys(host, this.speed);
    return new TeleopPlugin(host, title, max, this.speed, this.keys);
  }
}
