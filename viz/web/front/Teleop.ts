// <srf-teleop-panel>: two sliders and the direction buttons. It only says what the hands do: HeldDrive.ts sends the commands, repeats them and stops
import { elementDefine, eventClickDelegateLight, eventInputDelegateLight, eventPointercancel, eventPointerdown, eventPointerleave, eventPointerup, onConnectedAfter, onConnectedBody, property, query } from '@dooboostore/simple-web-component';
import { t } from 'srf-viz/i18n';
import type { Limits } from './Speed.ts';

export interface Teleop extends HTMLElement {
  /** the ends of the sliders. Set before the element is on the page */
  limits: Limits;
  /** a direction is held down: m/s, rad/s, m/s to the side, m/s up */
  press(linear: number, angular: number, lateral: number, vertical: number): void;
  /** the finger is up again, or has left the button */
  release(): void;
  stop(): void;
  /** every App, not only the targets */
  stopAll(): void;
  /** the sliders were moved */
  speed(linear: number, angular: number): void;
  /** puts the sliders at this speed */
  show(linear: number, angular: number): void;
  /** more than one App is there */
  several(on: boolean): void;
}

// data-go → the shares of the two sliders: forward (linear), turn (angular), side and up (linear)
const MOVES: Record<string, readonly [number, number, number, number]> = {
  forward: [1, 0, 0, 0], back: [-0.65, 0, 0, 0], left: [0, 1, 0, 0], right: [0, -1, 0, 0],
  strafe_left: [0, 0, 1, 0], strafe_right: [0, 0, -1, 0], up: [0, 0, 0, 1], down: [0, 0, 0, -1],
};

export default (w: Window) => {
  const tagName = 'srf-teleop-panel';
  if (w.customElements.get(tagName)) return tagName;

  @elementDefine(tagName, { window: w })
  class TeleopImpl extends w.HTMLElement implements Teleop {
    limits!: Limits;
    press!: Teleop['press'];
    release!: Teleop['release'];
    stop!: Teleop['stop'];
    stopAll!: Teleop['stopAll'];
    speed!: Teleop['speed'];
    private now = [0, 0];
    private many = false;
    @query('.linear') private linear!: HTMLInputElement | null;
    @query('.angular') private angular!: HTMLInputElement | null;

    @onConnectedBody
    render() {
      const { limits } = this;
      const go = (name: string, label: SrfViz.Said) => `<button type="button" data-go="${name}">${label}</button>`;
      return `
        <style>
          srf-teleop-panel { display: contents; }
          srf-teleop-panel .value { display: grid; grid-template-columns: minmax(0, 1fr) 62px; gap: 4px; }
          srf-teleop-panel .value input { width: 100%; }
        </style>
        <div class="field"><label>${t('srf-teleop.teleop.speed')}</label><div class="value">
          <input type="range" class="linear" min="${limits.min_linear}" max="${limits.max_linear}" step="0.01"><span class="muted"></span>
          <input type="range" class="angular" min="${limits.min_angular}" max="${limits.max_angular}" step="0.05"><span class="muted"></span>
        </div></div>
        <div class="btn-row"></div>
        ${go('forward', '↑')}
        <div class="btn-row">${go('left', '←')}<button type="button" class="stop danger">${t('srf-teleop.teleop.stop')}</button>${go('right', '→')}</div>
        ${go('back', '↓')}
        <div class="btn-row">${go('strafe_left', t('srf-teleop.teleop.left_u'))}${go('up', t('srf-teleop.teleop.up_i'))}${go('down', t('srf-teleop.teleop.down_k'))}${go('strafe_right', t('srf-teleop.teleop.right_o'))}</div>
        <div class="btn-row"><button type="button" class="stop-all danger">${t('srf-teleop.teleop.stop_all_every_connected_robot')}</button></div>
      `;
    }

    show(linear: number, angular: number) {
      this.now = [linear, angular];
      if (this.linear) this.draw();
    }

    /** also when it was shown before there was a body */
    @onConnectedAfter
    draw() {
      const [linear, angular] = this.now;
      this.linear!.value = String(linear);
      this.angular!.value = String(angular);
      this.write(linear, angular);
    }

    private write(linear: number, angular: number) {
      this.linear!.nextElementSibling!.textContent = `${linear.toFixed(2)} m/s`;
      this.angular!.nextElementSibling!.textContent = `${angular.toFixed(2)} rad/s`;
    }

    several(on: boolean) {
      this.many = on;
      this.hideAll();
    }

    @onConnectedAfter
    @property('.stop-all', 'hidden')
    hideAll() { return !this.many; }

    @eventInputDelegateLight('input')
    onSpeed() {
      const linear = Number(this.linear!.value), angular = Number(this.angular!.value);
      this.now = [linear, angular];
      this.write(linear, angular);
      this.speed(linear, angular);
    }

    // On the buttons themselves, without filter or before: SWC then calls these while the event is still under way, so down is always before up
    @eventPointerdown('[data-go]')
    onDown(event: PointerEvent) {
      if (event.button !== 0) return;  // 오른쪽 단추는 메뉴를 열어 떼는 것이 안 올 수 있다
      const button = event.currentTarget as HTMLElement;
      event.preventDefault();
      button.setPointerCapture(event.pointerId);
      const [forward, turn, side, up] = MOVES[button.dataset.go!], linear = Number(this.linear!.value), angular = Number(this.angular!.value);
      this.press(linear * forward, angular * turn, linear * side, linear * up);
    }

    @eventPointerup('[data-go]')
    onUp() { this.release(); }

    @eventPointercancel('[data-go]')
    onCancel() { this.release(); }

    @eventPointerleave('[data-go]')
    onLeave(event: PointerEvent) { if (event.buttons === 0) this.release(); }

    @eventClickDelegateLight('.stop')
    onStop() { this.stop(); }

    @eventClickDelegateLight('.stop-all')
    onStopAll() { this.stopAll(); }
  }

  return tagName;
};
