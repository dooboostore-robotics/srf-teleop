export type TeleopHost = {
  /** to = 꼬리표들, 없으면 대상 모두에게 */
  publishTwistToTargets(topic: 'cmd_vel_teleop', linear: number, angular: number, lateral?: number, vertical?: number, to?: string[]): boolean;
  addHint(text: SrfViz.Said): void;
} & SrfViz.Host;
