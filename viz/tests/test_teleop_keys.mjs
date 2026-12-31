// 웹 텔레옵 (web/front/index.ts → artifacts/viz/web/srf_teleop.js) 의 키 → 명령: node test_teleop_keys.mjs <srf-viz>/artifacts/web/plugins/util.js
import assert from 'node:assert/strict';
import { mkdirSync, mkdtempSync, readFileSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { dirname, join } from 'node:path';
import { pathToFileURL } from 'node:url';

// 브라우저처럼 한 뿌리 아래 있다 ('/i18n.js' 처럼 부른다: node 에는 사이트 뿌리가 없어 이 폴더의 주소로 바꾼다)
const www = mkdtempSync(join(tmpdir(), 'teleop-'));
const folder = join(www, 'plugins');
mkdirSync(folder);
const put = (from, to) => writeFileSync(to, readFileSync(from, 'utf8').replaceAll('from"/', `from"${pathToFileURL(www)}/`));
put(join(dirname(process.argv[2]), '../i18n.js'), join(www, 'i18n.js'));
writeFileSync(join(www, 'package.json'), '{"type":"module"}');
put(process.argv[2], join(folder, 'util.js'));
const built = new URL('../../artifacts/viz/web/srf_teleop.js', import.meta.url);
put(built, join(www, 'srf_teleop.js'));
// 요소 (<srf-teleop>) 는 여기서 흉내 낸다: SWC 는 부르지 않으니 이름만 있으면 된다. 진짜 요소는 브라우저에서 본다
const names = readFileSync(built, 'utf8').match(/import\{([^}]*)\}from"\/swc\.js"/)[1].split(',').map((name) => name.split(' as ')[0].trim());
writeFileSync(join(www, 'swc.js'), names.map((name) => `export const ${name} = null;`).join('\n'));

const texts = readFileSync(new URL('../../artifacts/lang/default.yaml', import.meta.url), 'utf8').matchAll(/^  (".*?"): (".*")$/gm);  // 게이트웨이가 주는 글
const english = new Map([...texts].map((row) => [JSON.parse(row[1]), JSON.parse(row[2])]));
const tr = (what) => what.in?.en ?? english.get(what) ?? what;
const languageService = { t: (what) => ({ in: { en: typeof what === 'function' ? what(tr) : tr(what) } }), tr, say: (node) => node };  // the LanguageService of the page

class Element extends EventTarget {
  style = {};
  children = [];
  append(...nodes) { this.children.push(...nodes); }
  show(...speed) { this.shown = speed; }
  several() {}
}
globalThis.HTMLInputElement = class extends Element {};
globalThis.HTMLSelectElement = class extends Element {};
globalThis.HTMLTextAreaElement = class extends Element {};
globalThis.window = Object.assign(new EventTarget(), { customElements: { get: () => Element } });
globalThis.document = Object.assign(new EventTarget(), { hidden: false, querySelector: () => ({ simpleApplication: { sim: () => languageService } }), createElement: (tag) => (tag === 'input' ? new HTMLInputElement() : new Element()) });

const sent = [];
const hints = [];
const panels = [];
const host = {
  addPanel() { panels.push(new Element()); return panels.at(-1); },
  addHint: (text) => hints.push(text.in.en)  /* a text of the viewer: one sentence per language */,
  toast() {},
  apps: () => [],
  sendTwist: (topic, linear, angular, lateral = 0, vertical = 0) => sent.push({ topic, linear, angular, lateral, vertical }),
};
const key = (type, name, target = window) => {
  const event = new Event(type, { cancelable: true });
  Object.defineProperty(event, 'target', { value: target });
  window.dispatchEvent(Object.assign(event, { key: name }));
};
const wait = (ms) => new Promise((resolve) => { setTimeout(resolve, ms); });
const take = () => sent.splice(0);
const still = { topic: 'cmd_vel_teleop', linear: 0, angular: 0, lateral: 0, vertical: 0 };

const { plugins } = await import(join(www, 'srf_teleop.js'));
plugins.teleop(host);
assert.deepEqual(hints, ['WASD teleop']);

// 누르는 동안 되풀이해 보내고, 놓으면 0 을 한 번 보내고 조용하다
key('keydown', 'w');
await wait(180);
let got = take();
assert.ok(got.length >= 2 && got.every((t) => t.topic === 'cmd_vel_teleop' && t.linear === 0.18 && t.angular === 0), JSON.stringify(got));
key('keyup', 'w');
assert.deepEqual(take(), [still]);
await wait(120);
assert.deepEqual(take(), []);

// 누른 채 창이 포커스를 잃거나 탭이 가려지면 선다
for (const leave of [() => window.dispatchEvent(new Event('blur')), () => { document.hidden = true; document.dispatchEvent(new Event('visibilitychange')); document.hidden = false; }]) {
  key('keydown', 'd');
  await wait(80);
  assert.equal(take().at(-1).angular, -0.8);
  leave();
  assert.deepEqual(take(), [still]);
  await wait(120);
  assert.deepEqual(take(), []);
}

// 글을 쓰는 중에는 몰지 않는다
key('keydown', 'w', new HTMLInputElement());
await wait(80);
assert.deepEqual(take(), []);

// 드론: 옆 · 위아래. 드론 패널을 함께 넣어도 키는 한 번만 묶인다 (두 배로 보내지 않는다)
plugins.teleop_drone(host);
assert.deepEqual(hints, ['WASD teleop']);
key('keydown', 'u');
key('keydown', 'k');
await wait(280);
got = take();
assert.ok(got.length >= 2 && got.length <= 6, `${got.length} 번`);
assert.deepEqual(got.at(-1), { ...still, lateral: 0.18, vertical: -0.18 });
key('keyup', 'u');
key('keyup', 'k');
take();

// Q: 빠르게 — 패널의 슬라이더도 따라온다. 드론의 한계는 1.0 m/s
for (let i = 0; i < 20; ++i) key('keydown', 'q');
key('keydown', 'w');
await wait(80);
assert.equal(take().at(-1).linear, 1.0);
key('keyup', 'w');
assert.deepEqual(panels[1].children[0].shown, [1, 1.8]);
take();

// 단추: 누르는 동안 되풀이하고, 떼거나 · 밖에서 떼거나 · 창을 떠나거나 · 대상이 바뀌면 선다. 누르지 않았으면 아무것도 안 보낸다
const [panel] = panels[0].children;
const leaving = { blur: () => window.dispatchEvent(new Event('blur')), up: () => window.dispatchEvent(new Event('pointerup')), cancel: () => window.dispatchEvent(new Event('pointercancel')), targets: () => window.dispatchEvent(new Event('app-targets')), release: () => panel.release(), stop: () => panel.stop() };
for (const [name, leave] of Object.entries(leaving)) {
  panel.press(0.1, 0.2, 0.3, 0.4);
  await wait(130);
  got = take();
  assert.ok(got.length >= 2 && got.every((t) => t.linear === 0.1 && t.angular === 0.2 && t.lateral === 0.3 && t.vertical === 0.4), name);
  leave();
  assert.deepEqual(take(), [still], name);
  await wait(120);
  assert.deepEqual(take(), [], name);
}
panel.release();
assert.deepEqual(take(), []);
rmSync(www, { recursive: true });
process.exit();  // 패널의 1 초 타이머가 node 를 붙든다
