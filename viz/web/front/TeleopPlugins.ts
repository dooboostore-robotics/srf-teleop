import { DriveKeys } from './DriveKeys.ts';
import { Speed, type Limits } from './Speed.ts';
import type { TeleopHost } from './TeleopHost.ts';
import { TeleopPlugin } from './TeleopPlugin.ts';

/** 이 파일의 플러그인 */
export class TeleopPlugins {
  readonly teleop = (host: TeleopHost, entry: { options: Record<keyof Limits, string> }) => {
    const { options } = entry, speed = new Speed({ min_linear: Number(options.min_linear), max_linear: Number(options.max_linear), min_angular: Number(options.min_angular), max_angular: Number(options.max_angular) });
    return new TeleopPlugin(host, speed, new DriveKeys(host, speed));
  };
}
