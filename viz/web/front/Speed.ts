/** 슬라이더와 키보드가 같이 쓰는 속도 (m/s, rad/s) 와 그 한계 */
export class Speed {
  linear = 0.18;
  angular = 0.8;
  private limit = 0.30;  // 터틀봇 한계 — 드론은 1.0 m/s 까지
  private readonly watchers: ((linear: number, angular: number) => void)[] = [];

  set(linear: number, angular: number) {
    this.linear = Math.min(this.limit, Math.max(0.03, linear));
    this.angular = Math.min(1.8, Math.max(0.2, angular));
  }

  /** 키보드 Q/Z: 패널의 슬라이더도 따라온다 */
  scale(factor: number) {
    this.set(this.linear * factor, this.angular * factor);
    for (const watcher of this.watchers) watcher(this.linear, this.angular);
  }

  /** scale 로 바뀔 때마다 */
  watch(watcher: (linear: number, angular: number) => void) { this.watchers.push(watcher); }

  raiseLimit(limit: number) { this.limit = limit; }
}
