import type { TeleopHost } from './TeleopHost.ts';

type Motion = [linear: number, angular: number, lateral: number, vertical: number];

/** 단추로 몰기: 누르고 있는 동안 50 ms 마다 같은 명령을 보낸다. 손을 떼는 길은 패널의 단추 말고도 여기서 모두 듣는다 */
export class HeldDrive {
  private timer: number | null = null;

  constructor(private readonly host: TeleopHost) {
    const { window } = host, { document } = window, release = () => this.release();
    // 포인터 업이 버튼 밖에서 발생해도 반드시 정지한다. (버튼이 눌린 채
    // timer가 계속 도는 것을 막는 안전장치)
    window.addEventListener('pointerup', release, true);
    window.addEventListener('pointercancel', release, true);
    window.addEventListener('blur', release);
    document.addEventListener('visibilitychange', () => { if (document.hidden) release(); });
  }

  start(...motion: Motion) {
    const { window } = this.host, send = () => this.host.publishTwistToTargets('cmd_vel_teleop', ...motion);
    if (this.timer) window.clearInterval(this.timer);
    send();
    this.timer = window.setInterval(send, 50);
  }

  /** 몰던 중이 아니어도 0 을 보낸다 */
  stop() {
    if (this.timer) this.host.window.clearInterval(this.timer);
    this.timer = null;
    this.host.publishTwistToTargets('cmd_vel_teleop', 0, 0);
  }

  /** 누르고 있던 게 아니면 0 을 보내지 않는다: 아무 데나 클릭할 때마다 teleop(twist_mux 우선순위 100) 0 이 나가 주행이 0.5 s 씩 멈췄다 */
  release() { if (this.timer) this.stop(); }
}
