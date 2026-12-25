// 드론 teleop: 일반 teleop 패널에 속도 한계만 1.0 m/s 로
import { tr } from '../i18n.js';
import { buildTeleop } from './teleop.js';

export function init(host) {
  buildTeleop(host, tr('srf-teleop.common.teleop_drone'), true);
}
