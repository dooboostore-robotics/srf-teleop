// 텔레옵 패널의 요소 (<srf-teleop-panel>) 를 진짜 Chrome 으로: node test_teleop_web.mjs <srf_viz_web> <srf-viz>
// 화면의 슬라이더 · 단추 · 키보드가 같은 속도로 모는지, 요소가 떼였다 다시 붙은 뒤에도
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { pathToFileURL } from 'node:url';

const { hasChrome, open, sleep } = await import(pathToFileURL(process.argv[3] + '/tests/web/browser.mjs'));
const { gateway } = await import(pathToFileURL(process.argv[3] + '/tests/web/gateway.mjs'));
if (!hasChrome()) { console.log('skipped: no Chrome'); process.exit(77); }
const files = { '/plugins.json': '[{"name":"teleop","module":"/srf_teleop.js","options":{"min_linear":"0.040000","max_linear":"0.500000","min_angular":"0.200000","max_angular":"1.600000"}}]', '/srf_teleop.js': readFileSync(new URL('../../artifacts/viz/web/srf_teleop.js', import.meta.url), 'utf8') };
const server = await gateway(process.argv[2]);
const page = await open(server.url + '?lang=en&debug', { files });
const { evaluate, send } = page;
const wait = async (expression) => { for (let i = 0; i < 100; ++i) { if (await evaluate(expression).catch(() => false)) return; await sleep(100); } assert.fail('never: ' + expression); };
const SLIDERS = "[...document.querySelectorAll('srf-teleop-panel input')]";
const speeds = () => evaluate(SLIDERS + '.map((slider) => Number(slider.value))');
const take = () => evaluate('sent.splice(0)');
/** 놓은 뒤: 마지막에 나간 것, 그 뒤로 더 나간 수 */
const after = async () => { const last = (await take()).at(-1); await sleep(120); return [last, (await take()).length]; };
/** 누르고 있는 동안 나간 것과, 놓은 뒤의 것 */
const press = async (name) => {
  const [x, y] = await evaluate(`(() => { const box = document.querySelector('srf-teleop-panel [data-go=${name}]').getBoundingClientRect(); return [box.x + box.width / 2, box.y + box.height / 2]; })()`);
  const mouse = (type, buttons) => send('Input.dispatchMouseEvent', { type, x, y, button: 'left', buttons, clickCount: 1 });
  await mouse('mousePressed', 1); await sleep(120); const held = (await take()).at(-1);
  await mouse('mouseReleased', 0); return [held, await after()];
};
const key = async (name) => {
  await send('Input.dispatchKeyEvent', { type: 'keyDown', key: name }); await sleep(120); const held = (await take()).at(-1);
  await send('Input.dispatchKeyEvent', { type: 'keyUp', key: name }); return [held, await after()];
};
try {
  await wait("Boolean(srfViz.host.targets().length && document.querySelector('srf-teleop-panel input'))");  // 대상이 정해질 때 몰던 것을 세운다: 그 뒤부터 잰다
  await evaluate("globalThis.sent = []; srfViz.host.publishTwistToTargets = (topic, linear, angular) => sent.push([linear, angular]); 0");
  const same = async (linear, angular, when) => {
    assert.deepEqual(await speeds(), [linear, angular], when);
    for (const [hand, held] of [[() => press('forward'), [linear, 0]], [() => key('w'), [linear, 0]], [() => press('left'), [0, angular]], [() => key('a'), [0, angular]]]) assert.deepEqual(await hand(), [held, [[0, 0], 0]], when);
  };
  assert.deepEqual(await evaluate(SLIDERS + '.map((slider) => [Number(slider.min), Number(slider.max)])'), [[0.04, 0.5], [0.2, 1.6]], 'the limits of the App');
  await same(0.18, 0.8, 'at the start');
  await evaluate(`(() => { const [linear, angular] = ${SLIDERS}; linear.value = 0.25; angular.value = 1.5; for (const slider of [linear, angular]) slider.dispatchEvent(new Event('input', { bubbles: true })); })()`);
  await same(0.25, 1.5, 'after the sliders were moved');
  await evaluate("(() => { const panel = document.querySelector('srf-teleop-panel'), body = panel.parentNode; panel.remove(); body.append(panel); })()");
  await sleep(500);
  await wait("Boolean(document.querySelector('srf-teleop-panel input'))");
  await same(0.25, 1.5, 'after the element was taken off the page and put back');
  assert.deepEqual(page.troubles, []);
} finally {
  await page.close();
  await server.stop();
}
