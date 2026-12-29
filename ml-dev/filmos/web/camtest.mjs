// Do the PowerShots and the Sonys on mfilm.app's Try page work? (the EOS: pagetest.mjs)
//
// Every body in the page's own lists (app.js: PSHOT, SONY_SIM) is opened as a visitor would, in a headless browser:
//   - its photo is there, the buttons lie on it, and a Sony's picture has the LCD's shape (a PowerShot stretches
//     its 720 x 480 over the LCD, a 4:3 one too);
//   - a roll loads and the shutter takes pictures, without an error on the page;
//   - on the PowerShots in FULL the whole roll is shot and every frame comes out of the darkroom.
//
//   node ml-dev/filmos/web/camtest.mjs [site dir] [model ...]      default: site, every body
//
// Run after ml-dev/filmos/web/build.sh. Needs Playwright (pageserve.mjs).

import { readFile } from 'node:fs/promises';
import { join, resolve } from 'node:path';
import { serve, browser } from './pageserve.mjs';

const ROOT = resolve(process.argv[2] || 'site'), ONLY = process.argv.slice(3);
const FULL = ['g7x2', 's95'];       // the camera with its own film OS build (touch, four looks), and one of the smallest
const AT_ONCE = 6;
const SET = 7;                      // assets/sim/camera.js: KEY

const app = await readFile(join(ROOT, 'assets/js/app.js'), 'utf8');
const list = (name) => {
  const m = app.match(new RegExp(`const ${name} = \\[\\n([\\s\\S]*?)\\n\\];`));
  if (!m) throw new Error(`app.js has no ${name}`);
  return m[1];
};
const bodies = [
  ...[...list('PSHOT').matchAll(/\bid: '([^']+)'[^\n]*?\bk: '([^']+)'|\bk: '([^']+)'[^\n]*?\bid: '([^']+)'/g)].map((m) => ({ fam: 'pshot', id: m[1] || m[4], k: m[2] || m[3] })),
  ...[...list('SONY_SIM').matchAll(/^ {2}\['([^']+)'/gm)].map((m) => ({ fam: 'sony', id: m[1] })),
].filter((x) => !ONLY.length || ONLY.includes(x.id) || ONLY.includes(x.k));
if (!bodies.length) throw new Error('no bodies to try');

const server = await serve(ROOT);
const base = `http://127.0.0.1:${server.address().port}/`;
const b = await browser();

// the photo, and what lies on it
const LAYOUT = async (sony) => {
  const out = [], cam = document.querySelector('.sonycam'), img = cam.querySelector('img.body');
  await img.decode().catch(() => out.push('no photo of its back'));
  const c = cam.getBoundingClientRect(), s = cam.querySelector('.sscreen').getBoundingClientRect(), ui = cam.querySelector('canvas:last-of-type');
  if (Math.abs(img.naturalWidth / img.naturalHeight / (c.width / c.height) - 1) > 0.01) out.push('the photo is stretched');
  if (sony && Math.abs(ui.width / ui.height / (s.width / s.height) - 1) > 0.06) out.push(`the picture (${ui.width} x ${ui.height}) is not of the LCD's shape (${s.width.toFixed()} x ${s.height.toFixed()})`);
  for (const k of cam.querySelectorAll('button')) {
    const r = k.getBoundingClientRect(), x = r.x + r.width / 2, y = r.y + r.height / 2;
    if (x < c.left || x > c.right || y < c.top || y > c.bottom) out.push(`${k.getAttribute('aria-label')} is off the camera`);
  }
  return out;
};

const PSHOT = async ({ SET, full }) => {
  const m = window.mfilm, sleep = (ms) => new Promise((r) => setTimeout(r, ms));
  const until = async (what, ok, ms) => { for (const t0 = performance.now(); !ok(); await sleep(100)) if (performance.now() - t0 > ms) throw new Error(`${what}: not within ${ms / 1000} s`); };
  const tap = async (k) => { m.press(k); await sleep(80); m.release(k); await sleep(400); };
  let crash = null, done = 0;
  m.debug = true;
  m.addEventListener('crash', (e) => { crash = String(e.detail); });
  m.addEventListener('developing', (e) => { if (!e.detail.a) done++; });
  await sleep(4500);                                  // the boot animation
  // some open on HOME, where SET goes to the shelf, some on the shelf
  for (let i = 0; i < 4 && !m.roll; i++) { await tap(SET); await sleep(2500); }
  if (!m.roll) throw new Error('no roll was loaded');
  const frames = full ? m.roll.exposures : 2;
  let shots = 0;
  for (let tries = 0; shots < frames; tries++) {
    if (crash || tries > frames * 3 + 40) throw new Error(`shooting: ${shots} shots ${crash || ''}`);
    const r = await m.fire();
    if (r === 'shot') shots++; else await sleep(200);
    if (m.ex.web_roll_wind()) { m.press(SET); m.release(SET); }      // Full mode: SET winds on
    await sleep(60);
  }
  if (!full) return { shots };
  await sleep(3000);
  await tap(SET);                                      // "Develop now"
  await until('developing', () => done && !m.busy, 240000);
  if (crash) throw new Error(crash);
  return { shots };
};

const SONY = async () => {
  const sleep = (ms) => new Promise((r) => setTimeout(r, ms)), a = window.mfilmSony;
  await sleep(3000);                                   // the boot animation
  a.press('enter');
  await sleep(2600);                                   // the film goes in
  const r = a.st.activeRoll;
  if (!r) throw new Error('no roll was loaded');
  for (let i = 0; i < 2; i++) { a.shutter(); await sleep(1500); }
  return { shots: r.frames.length };
};

const problems = [];
async function look({ fam, id, k }) {
  const context = await b.newContext({ viewport: { width: 1280, height: 900 } });      // a card of its own
  const page = await context.newPage(), wrong = [], lines = [], full = FULL.includes(k);
  page.on('pageerror', (e) => wrong.push(`page error: ${e.message}`));
  page.on('response', (r) => { if (r.status() >= 400) wrong.push(`${r.status()} ${new URL(r.url()).pathname}`); });
  page.on('console', (m) => { if (m.text().startsWith('[fos]')) lines.push(m.text().slice(6)); });
  let said = '';
  try {
    await page.goto(`${base}try.html?cam=${fam}&model=${encodeURIComponent(id)}`);
    await page.waitForSelector('.loading.gone', { state: 'attached', timeout: 60000 });
    wrong.push(...await page.evaluate(LAYOUT, fam === 'sony'));
    const { shots } = await page.evaluate(fam === 'sony' ? SONY : PSHOT, { SET, full });
    said = `${shots} shots`;
    if (shots < 2) wrong.push(`${shots} of 2 shots`);
    if (full) {
      await page.waitForTimeout(500);
      const n = lines.filter((l) => /^darkroom: roll \d+ frame \d+ developed in /.test(l)).length;
      said += `, ${n} developed`;
      if (n !== shots) wrong.push(`${n} of ${shots} frames developed`, ...lines.slice(-4));
    }
  } catch (e) {
    wrong.push(e.message, ...lines.slice(-4));
  } finally {
    await context.close();
  }
  console.log(`${wrong.length ? 'FAIL' : 'ok  '} ${id}: ${wrong.length ? wrong.join('; ') : said}`);
  problems.push(...wrong.map((w) => `${id}: ${w}`));
}

try {
  const todo = [...bodies].sort((x, y) => FULL.includes(y.k) - FULL.includes(x.k));    // the long ones first
  await Promise.all(Array.from({ length: AT_ONCE }, async () => { while (todo.length) await look(todo.shift()); }));
} finally {
  await b.close();
  server.close();
}
if (problems.length) { console.log(`camtest: FAILED (${problems.length})`); process.exit(1); }
console.log(`camtest: ${bodies.length} cameras, all passed`);
