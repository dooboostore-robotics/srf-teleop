/** App 이 플러그인을 등록할 때 정한 범위 (TeleopLimits). m/s, rad/s */
export type Limits = { readonly min_linear: number; readonly max_linear: number; readonly min_angular: number; readonly max_angular: number };

const between = (min: number, value: number, max: number) => Math.min(max, Math.max(min, value));

/** 슬라이더와 키보드가 같이 쓰는 속도 (m/s, rad/s). 늘 범위 안이다 */
export class Speed {
  linear = 0;
  angular = 0;
  private readonly watchers: ((linear: number, angular: number) => void)[] = [];

  constructor(readonly limits: Limits) { this.set(0.18, 0.8); }

  set(linear: number, angular: number) {
    const { limits } = this;
    this.linear = between(limits.min_linear, linear, limits.max_linear);
    this.angular = between(limits.min_angular, angular, limits.max_angular);
  }

  /** 키보드 Q/Z: 패널의 슬라이더도 따라온다 */
  scale(factor: number) {
    this.set(this.linear * factor, this.angular * factor);
    for (const watcher of this.watchers) watcher(this.linear, this.angular);
  }

  /** scale 로 바뀔 때마다 */
  watch(watcher: (linear: number, angular: number) => void) { this.watchers.push(watcher); }
}
