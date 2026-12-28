import { t } from 'srf-viz/i18n';
import { button, buttonRow, row } from 'srf-viz/util';

// 앞뒤 (linear.x) · 회전 (angular.z) · 옆 (linear.y, U/O) · 위아래 (linear.z, I/K) — 바퀴 로봇은 옆 · 위아래를 무시하니 늘 둔다.
// 드론 (teleop_drone) 은 같은 패널에 속도 한계만 1.0 m/s 로 올린다
type TeleopHost = {
  /** to = 꼬리표들, 없으면 대상 모두에게 */
  sendTwist(topic: 'cmd_vel_teleop', linear: number, angular: number, lateral?: number, vertical?: number, to?: string[]): boolean;
  addHint(text: SrfViz.Said): void;
} & SrfViz.Host;

// 슬라이더와 키보드 WASD가 같은 속도를 쓰도록 공유한다 (teleop 과 teleop_drone 을 함께 넣어도 모듈은 하나다: C++ 의 주소가 같아야 한다).
const speeds = { linear: 0.18, angular: 0.8 };
let maxLinear = 0.30;  // 터틀봇 한계 — 드론은 1.0 m/s 까지
const speedListeners: ((linear: number, angular: number) => void)[] = [];  // 키보드 Q/Z 로 속도가 바뀌면 부른다 (패널이 슬라이더를 맞춘다)
let keyboardReady = false;

function setSpeed(linear: number, angular: number) {
  speeds.linear = Math.min(maxLinear, Math.max(0.03, linear));
  speeds.angular = Math.min(1.8, Math.max(0.2, angular));
}

function bindKeyboard(host: TeleopHost) {
  if (keyboardReady) return;
  keyboardReady = true;
  host.addHint(t('srf-teleop.teleop.wasd_teleop'));
  const keys = new Set<string>();
  let timer: number | null = null;
  function send() {
    let linear = 0;
    let angular = 0;
    if (keys.has('w') || keys.has('arrowup')) linear += speeds.linear;
    if (keys.has('s') || keys.has('arrowdown')) linear -= speeds.linear * 0.65;
    if (keys.has('a') || keys.has('arrowleft')) angular += speeds.angular;
    if (keys.has('d') || keys.has('arrowright')) angular -= speeds.angular;
    let lateral = 0;
    let vertical = 0;
    // 드론: U/O 옆 · I/K 위아래 (바퀴 로봇은 무시한다)
    if (keys.has('u')) lateral += speeds.linear;
    if (keys.has('o')) lateral -= speeds.linear;
    if (keys.has('i')) vertical += speeds.linear;
    if (keys.has('k')) vertical -= speeds.linear;
    host.sendTwist('cmd_vel_teleop', linear, angular, lateral, vertical);
  }
  function stop() {
    if (!timer) return;  // 키로 몰던 중이 아니면 0 을 보내지 않는다 (teleop 0 이 0.5 s 동안 주행을 막는다)
    clearInterval(timer);
    timer = null;
    host.sendTwist('cmd_vel_teleop', 0, 0);
  }
  window.addEventListener('keydown', (event) => {
    if (event.target instanceof HTMLInputElement || event.target instanceof HTMLSelectElement ||
        event.target instanceof HTMLTextAreaElement) {
      return;
    }
    const key = event.key.toLowerCase();
    if ((key === 'q' || key === 'z') && !event.ctrlKey && !event.metaKey && !event.altKey) {  // Q 빠르게 · Z 느리게 (×1.25, 시뮬레이터 창과 같다)
      const factor = key === 'q' ? 1.25 : 1 / 1.25;
      setSpeed(speeds.linear * factor, speeds.angular * factor);
      for (const callback of speedListeners) callback(speeds.linear, speeds.angular);
      host.toast(t('srf-teleop.teleop.speed_m_s_rad_s', speeds.linear.toFixed(2), speeds.angular.toFixed(2)));
      return;
    }
    if (['w', 'a', 's', 'd', 'arrowup', 'arrowdown', 'arrowleft', 'arrowright', ' ', 'u', 'o', 'i', 'k'].includes(key)) {
      event.preventDefault();
      keys.add(key);
      if (!timer) timer = setInterval(send, 50);
    }
  });
  window.addEventListener('keyup', (event) => {
    keys.delete(event.key.toLowerCase());
    if (keys.size === 0) stop();
  });
  const release = () => { keys.clear(); stop(); };
  window.addEventListener('blur', release);
  document.addEventListener('visibilitychange', () => { if (document.hidden) release(); });  // 가려진 탭이 키를 누른 채 남아 로봇을 계속 몰지 않게
}

function buildTeleop(host: TeleopHost, title: SrfViz.Said, drone: boolean) {
  if (drone) maxLinear = 1.0;
  bindKeyboard(host);
  // 대상 모두에게 (헤더 왼쪽 대상 고르기 — 이 패널이 따로 고르지 않는다). 로봇 한 대 ws 는 지금까지처럼
  const body = host.addPanel(title, { route: 'targets' });
  const speed = row(body, t('srf-teleop.teleop.speed'));
  const linearInput = document.createElement('input');
  linearInput.type = 'range';
  linearInput.min = '0.05';
  linearInput.max = drone ? '1.00' : '0.30';  // 드론은 1.0 m/s 까지 (터틀봇 한계 0.30)
  linearInput.step = '0.01';
  linearInput.value = '0.18';
  const angularInput = document.createElement('input');
  angularInput.type = 'range';
  angularInput.min = '0.3';
  angularInput.max = '1.8';
  angularInput.step = '0.05';
  angularInput.value = '0.8';
  const linearValue = document.createElement('span');
  const angularValue = document.createElement('span');
  linearValue.className = 'muted';
  angularValue.className = 'muted';
  linearInput.style.width = '100%';
  angularInput.style.width = '100%';
  speed.style.display = 'grid';
  speed.style.gridTemplateColumns = 'minmax(0, 1fr) 62px';
  speed.style.gap = '4px';
  speed.replaceChildren(linearInput, linearValue, angularInput, angularValue);
  const syncSpeed = () => {
    const linear = Number(linearInput.value);
    const angular = Number(angularInput.value);
    linearValue.textContent = `${linear.toFixed(2)} m/s`;
    angularValue.textContent = `${angular.toFixed(2)} rad/s`;
    setSpeed(linear, angular);
  };
  speedListeners.push((linear, angular) => {  // 키보드 Q/Z
    linearInput.value = String(linear);
    angularInput.value = String(angular);
    linearValue.textContent = `${linear.toFixed(2)} m/s`;
    angularValue.textContent = `${angular.toFixed(2)} rad/s`;
  });
  linearInput.addEventListener('input', syncSpeed);
  angularInput.addEventListener('input', syncSpeed);
  syncSpeed();

  const buttons = buttonRow(body);
  let timer: number | null = null;
  let linear = 0;
  let angular = 0;
  let lateral = 0;
  let vertical = 0;

  function send() { host.sendTwist('cmd_vel_teleop', linear, angular, lateral, vertical); }
  function start(nextLinear: number, nextAngular: number, nextLateral = 0, nextVertical = 0) {
    linear = nextLinear;
    angular = nextAngular;
    lateral = nextLateral;
    vertical = nextVertical;
    if (timer) clearInterval(timer);
    send();
    timer = setInterval(send, 50);
  }
  function stop() {
    if (timer) clearInterval(timer);
    timer = null;
    linear = 0;
    angular = 0;
    lateral = 0;
    vertical = 0;
    host.sendTwist('cmd_vel_teleop', 0, 0);
  }
  // 누르고 있던 게 아니면 0 을 보내지 않는다: 아무 데나 클릭할 때마다 teleop(twist_mux 우선순위 100) 0 이 나가 주행이 0.5 s 씩 멈췄다
  function release() { if (timer) stop(); }

  const forward = button(buttons, '↑', () => {});
  const left = button(buttons, '←', () => {});
  const stopButton = button(buttons, t('srf-teleop.teleop.stop'), stop, 'danger');
  const right = button(buttons, '→', () => {});
  const back = button(buttons, '↓', () => {});
  const layout = document.createElement('div');
  layout.className = 'btn-row';
  layout.append(left, stopButton, right);
  forward.remove();
  back.remove();
  body.append(forward, layout, back);

  function bind(node: HTMLElement, linearValue: () => number, angularValue: () => number, lateralValue = () => 0, verticalValue = () => 0) {
    node.addEventListener('pointerdown', (event) => {
      event.preventDefault();
      node.setPointerCapture(event.pointerId);
      start(linearValue(), angularValue(), lateralValue(), verticalValue());
    });
    node.addEventListener('pointerup', release);
    node.addEventListener('pointercancel', release);
    node.addEventListener('pointerleave', (event) => {
      if (event.buttons === 0) release();
    });
  }

  bind(forward, () => Number(linearInput.value), () => 0);
  bind(back, () => -Number(linearInput.value) * 0.65, () => 0);
  bind(left, () => 0, () => Number(angularInput.value));
  bind(right, () => 0, () => -Number(angularInput.value));
  {
    // 옆 (U/O) · 위아래 (I/K): 키보드와 같은 글자를 버튼에 적는다
    const extra = document.createElement('div');
    extra.className = 'btn-row';
    const strafeLeft = button(extra, t('srf-teleop.teleop.left_u'), () => {});
    const up = button(extra, t('srf-teleop.teleop.up_i'), () => {});
    const down = button(extra, t('srf-teleop.teleop.down_k'), () => {});
    const strafeRight = button(extra, t('srf-teleop.teleop.right_o'), () => {});
    body.append(extra);
    const speed = () => Number(linearInput.value);
    bind(strafeLeft, () => 0, () => 0, speed, () => 0);
    bind(strafeRight, () => 0, () => 0, () => -speed(), () => 0);
    bind(up, () => 0, () => 0, () => 0, speed);
    bind(down, () => 0, () => 0, () => 0, () => -speed());
  }

  // 전체 정지: 대상과 상관없이 붙은 모든 로봇을 세운다 (로봇 여럿일 때만 보인다)
  const allStop = button(buttonRow(body), t('srf-teleop.teleop.stop_all_every_connected_robot'), () => {
    host.sendTwist('cmd_vel_teleop', 0, 0, 0, 0, (host.apps?.() ?? []).map((app) => app.origin));
  }, 'danger');
  const syncAllStop = () => { allStop.hidden = (host.apps?.() ?? []).length < 2; };
  // 대상이 바뀌면 몰던 것을 먼저 세운다 (빠진 로봇은 host 가 세운다)
  window.addEventListener('app-targets', () => { release(); syncAllStop(); });
  setInterval(syncAllStop, 1000);
  syncAllStop();

  // 포인터 업이 버튼 밖에서 발생해도 반드시 정지한다. (버튼이 눌린 채
  // timer가 계속 도는 것을 막는 안전장치)
  window.addEventListener('pointerup', release, true);
  window.addEventListener('pointercancel', release, true);
  window.addEventListener('blur', release);
  document.addEventListener('visibilitychange', () => {
    if (document.hidden) release();
  });
}

export const plugins = {
  teleop(host: TeleopHost) { buildTeleop(host, t('srf-teleop.common.teleop'), false); },
  teleop_drone(host: TeleopHost) { buildTeleop(host, t('srf-teleop.common.teleop_drone'), true); },
};
