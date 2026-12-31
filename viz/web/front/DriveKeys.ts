import { t } from 'srf-viz/i18n';
import type { Speed } from './Speed.ts';
import type { TeleopHost } from './TeleopHost.ts';

const KEYS = ['w', 'a', 's', 'd', 'arrowup', 'arrowdown', 'arrowleft', 'arrowright', ' ', 'u', 'o', 'i', 'k'];

/** 키보드로 몰기: 누르고 있는 동안 50 ms 마다 보내고, 떼거나 · 창을 떠나거나 · 대상이 바뀌면 0 을 한 번 보낸다. 그 뒤로는 새로 눌러야 다시 간다. 어느 탭이 보이든 듣는다 */
export class DriveKeys {
  private readonly held = new Map<string, string>();  // 글쇠 자리 (event.code) → 누를 때의 글자. 누른 채 한/영을 바꾸면 뗄 때는 다른 글자로 온다
  private timer: number | null = null;

  constructor(private readonly host: TeleopHost, private readonly speed: Speed) {
    const { window } = host, { document } = window;
    host.addHint(t('srf-teleop.teleop.wasd_teleop'));
    window.addEventListener('keydown', (event) => this.down(event));
    window.addEventListener('keyup', (event) => {
      this.held.delete(event.code);
      if (this.held.size === 0) this.stop();
    });
    window.addEventListener('blur', () => this.release());
    host.targetChanges.subscribe(() => this.release());  // 새 로봇이 누르고 있던 키로 곧바로 출발하지 않게
    document.addEventListener('visibilitychange', () => { if (document.hidden) this.release(); });  // 가려진 탭이 키를 누른 채 남아 로봇을 계속 몰지 않게
  }

  private down(event: KeyboardEvent) {
    const { window } = this.host, { target } = event;
    if (target instanceof window.HTMLInputElement || target instanceof window.HTMLSelectElement || target instanceof window.HTMLTextAreaElement) return;
    const key = event.key.toLowerCase();
    if ((key === 'q' || key === 'z') && !event.ctrlKey && !event.metaKey && !event.altKey) {  // Q 빠르게 · Z 느리게 (×1.25, 시뮬레이터 창과 같다)
      this.speed.scale(key === 'q' ? 1.25 : 1 / 1.25);
      this.host.toast(t('srf-teleop.teleop.speed_m_s_rad_s', this.speed.linear.toFixed(2), this.speed.angular.toFixed(2)));
      return;
    }
    if (KEYS.includes(key)) {
      event.preventDefault();
      if (event.repeat) return;  // 누르고 있는 키의 되풀이가 세운 것을 다시 몰지 않게
      if (key === ' ') this.held.clear();  // Space 는 다른 키를 누른 채로도 세운다
      this.held.set(event.code, key);
      if (!this.timer) this.timer = window.setInterval(() => this.send(), 50);
    }
  }

  private send() {
    const held = new Set(this.held.values()), { speed } = this;
    let linear = 0;
    let angular = 0;
    if (held.has('w') || held.has('arrowup')) linear += speed.linear;
    if (held.has('s') || held.has('arrowdown')) linear -= speed.linear * 0.65;
    if (held.has('a') || held.has('arrowleft')) angular += speed.angular;
    if (held.has('d') || held.has('arrowright')) angular -= speed.angular;
    let lateral = 0;
    let vertical = 0;
    // 드론: U/O 옆 · I/K 위아래 (바퀴 로봇은 무시한다)
    if (held.has('u')) lateral += speed.linear;
    if (held.has('o')) lateral -= speed.linear;
    if (held.has('i')) vertical += speed.linear;
    if (held.has('k')) vertical -= speed.linear;
    this.host.publishTwistToTargets('cmd_vel_teleop', linear, angular, lateral, vertical);
  }

  private stop() {
    if (!this.timer) return;  // 키로 몰던 중이 아니면 0 을 보내지 않는다 (teleop 0 이 0.5 s 동안 주행을 막는다)
    this.host.window.clearInterval(this.timer);
    this.timer = null;
    this.host.publishTwistToTargets('cmd_vel_teleop', 0, 0);
  }

  /** 눌린 키를 모두 놓은 것으로 친다 */
  release() {
    this.held.clear();
    this.stop();
  }
}
