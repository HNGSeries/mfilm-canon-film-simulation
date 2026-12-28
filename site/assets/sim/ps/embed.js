// A PowerShot with M-Film in it, on the page: the camera's back (bodies.js), M-Film itself (camera.js) and LiveView.
// The same mount() as the EOS cameras' (../embed.js) and the Sony ones' (../sony/embed.js); the look is theirs, too:
// the photo over the screen, and pressable spots on its buttons (.sonycam in assets/css/sim.css).

import { KEY, OPEN } from '../camera.js';
import { LiveView } from '../liveview.js';
import { PowerShot, TOUCH } from './camera.js';
import { psBody } from './bodies.js';

const T = (en, th) => `<span class="en">${en}</span><span class="th">${th ?? en}</span>`;

// what the camera is doing, under it; b: the body
const SAY = {
  boot: () => T('Starting…', 'กำลังเปิดกล้อง…'),
  menu: (b) => b.k === 'g7x2' ? T('M-Film is open: pick a film with the buttons, or tap the screen', 'M-Film เปิดอยู่: เลือกฟิล์มด้วยปุ่ม หรือแตะที่จอ')
                              : T('M-Film is open: pick a film', 'M-Film เปิดอยู่: เลือกฟิล์ม'),
  open: () => T('M-Film is open: half-press the shutter to go back', 'M-Film เปิดอยู่: แตะชัตเตอร์ครึ่งทางเพื่อกลับไปถ่าย'),
  noroll: () => T('No film in the camera: load a roll first', 'ยังไม่มีฟิล์มในกล้อง ใส่ม้วนก่อน'),
  roll: (b, n, of) => T(`${n} of ${of} frames shot`, `ถ่ายไปแล้ว ${n} จาก ${of} รูป`),
  wind: () => T('Press SET to wind on', 'กด SET เพื่อขึ้นฟิล์ม'),
  finished: () => T('Roll finished: press SET to develop it', 'ฟิล์มหมดม้วนแล้ว กด SET เพื่อล้าง'),
  developing: () => T('Developing in the camera…', 'กำลังล้างฟิล์มในกล้อง…'),
  developed: (b) => T(`Developed: ${playName(b)} shows the prints`, `ล้างเสร็จแล้ว กด ${playName(b)} เพื่อดูรูป`),
  canonkey: (b) => T(`On the camera this button is Canon’s own. To open M-Film, press ${b.open} (here: ⌫ or Delete)`,
                     `บนกล้องปุ่มนี้เป็นของ Canon ถ้าจะเปิด M-Film ให้กด ${b.open} (ในหน้านี้: ⌫ หรือ Delete)`),
  crash: () => T('The camera stopped. Reload the page to start again.', 'กล้องหยุดทำงาน รีโหลดหน้าเพื่อเริ่มใหม่'),
  nowasm: () => T('This browser can’t run the camera (it needs WebAssembly). Try a newer one.', 'เบราว์เซอร์นี้รันกล้องไม่ได้ (ต้องรองรับ WebAssembly) ลองเบราว์เซอร์ที่ใหม่กว่า'),
};
const hasStar = (b) => b.keys.some(([k]) => k === 'STAR');
const playName = (b) => (hasStar(b) ? '✱' : 'PLAY');

const HERE = (p) => new URL(p, import.meta.url).href;
const STILLS = ['portra400', 'gold200', 'ektar100', 'superia400'].map((k) => HERE(`../../img/samples/${k}.jpg`));

const KEYMAP = {
  ArrowLeft: 'LEFT', ArrowRight: 'RIGHT', ArrowUp: 'UP', ArrowDown: 'DOWN',
  Enter: 'SET', m: 'MENU', i: 'INFO', p: 'PLAY', Backspace: 'HOME', Delete: 'HOME', '[': 'WHEEL_L', ']': 'WHEEL_R',
};
const PAD = (b) => [['LEFT', '◄'], ['UP', '▲'], ['DOWN', '▼'], ['RIGHT', '►'], ['SET', 'SET'], ['HOME', b.open],
  ...(b.info ? [['INFO', b.info]] : []), ['PLAY', playName(b)], ['MENU', 'MENU']];

/**
 * Put a working PowerShot in host. platform: CHDK's name of it (g7x2 ...). under: the .cam-under row (its .mode-note
 * gets the status, and the helpers are added to it). onStep(name): load, shoot, develop, prints, done.
 */
export function mount(host, { platform = 'g7x2', under = null, onStep = null } = {}) {
  const body = psBody(platform);
  const [VW, VH] = body.view;
  const px = (v) => `${(v / VW * 100).toFixed(3)}%`, py = (v) => `${(v / VH * 100).toFixed(3)}%`;
  const box = (x, y, w, h) => `left:${px(x - w / 2)};top:${py(y - h / 2)};width:${px(w)};height:${py(h)}`;
  const ac = new AbortController();
  const on = (el, type, fn, opts = {}) => el.addEventListener(type, fn, { ...opts, signal: ac.signal });

  const label = { HOME: `${body.open}: opens M-Film`, INFO: body.info || 'INFO', PLAY: 'Playback', MENU: 'MENU', STAR: '✱: PLAY in M-Film' };
  if (!body.info) label.INFO = label.HOME;             // the S110: one button for both
  const [sx, sy, sw, sh] = body.screen, dl = body.dial, [tx, ty, tw] = body.shutter;
  const lvH = body.sensor === '4:3' ? 540 : 480;
  host.innerHTML = `<div class="sim-frame swap" style="--arn:${(VW / VH).toFixed(3)}">
    <div class="sonycam pscam" data-model="${body.k}" style="aspect-ratio:${VW}/${VH}">
      <div class="sscreen" style="left:${px(sx)};top:${py(sy)};width:${px(sw)};height:${py(sh)}">
        <canvas class="lv" width="720" height="${lvH}"></canvas><canvas class="ui" width="720" height="480"></canvas>
        <div class="blackout"></div><div class="loading"><span>${T('Loading M-Film…', 'กำลังโหลด M-Film…')}</span></div>
      </div>
      <img class="body" src="${HERE(`../../img/pshot-backs/${body.k}.webp`)}" alt="${body.name}, from the back" draggable="false">
      ${body.keys.map(([k, x, y, r, wide]) => `<button type="button" class="sk ${wide ? 'pill' : ''}" data-k="${k}" aria-label="${label[k]}" style="${box(x, y, 2 * r, wide ? 1.2 * r : 2 * r)}"></button>`).join('')}
      ${body.wifi ? `<button type="button" class="sk wifi" data-k="HOME" aria-label="${label.HOME}" style="${box(body.wifi[0], body.wifi[1], 34, 104)}"><span>WI-FI</span></button>` : ''}
      <div class="swheel" style="${box(dl.x, dl.y, 2 * dl.r, 2 * dl.r)}" role="group" aria-label="Control dial">
        <button type="button" class="sk ring" aria-label="Control dial: press its edge for ▲ ▼ ◄ ►, turn it to step"></button>
        <button type="button" class="sk center" data-k="SET" aria-label="SET" style="--c:${(dl.c / dl.r * 100).toFixed(1)}%"></button>
      </div>
      <button type="button" class="sk shutter ${body.cap ? 'cap' : ''}" aria-label="Shutter button (hold to half-press)" style="${box(tx, ty, tw, tw * .42)}"></button>
    </div></div>`;
  const cam = host.querySelector('.pscam'), screen = cam.querySelector('.sscreen'), shutter = cam.querySelector('.sk.shutter');

  // ------------------------------------------------------------ status, under the camera
  const note = under && under.querySelector('.mode-note');
  let tools = null;
  if (note) {
    note.innerHTML = `<span class="dot-sim"></span><span class="sim-text"></span>`;
    note.classList.remove('live', 'work');
    tools = document.createElement('span');
    tools.className = 'sim-tools';
    tools.innerHTML = `<button type="button" class="mini" data-dial="-1" aria-label="Turn the dial left">⟲</button>
      <button type="button" class="mini" data-dial="1" aria-label="Turn the dial right">⟳</button>
      <button type="button" class="mini" data-shutter>${T('Shutter', 'ชัตเตอร์')}</button>
      <span class="sony-pad" role="group" aria-label="Camera buttons">${PAD(body).map(([k, l]) => `<button type="button" class="mini" data-pad="${k}" aria-label="${k}">${l}</button>`).join('')}</span>`;
    note.after(tools);
  }
  const text = note && note.querySelector('.sim-text');
  const say = (id, ...args) => { if (text) text.innerHTML = SAY[id](body, ...args); };
  const flag = (cls, v) => { if (note) note.classList.toggle(cls, v); };
  say('boot');

  const live = new LiveView(screen.querySelector('.lv'), { stills: STILLS });
  const camera = new PowerShot(screen.querySelector('.ui'), live);
  // for the console and ml-dev/filmos/web/pagetest.mjs: the camera on the page now
  window.mfilm = camera;

  // ------------------------------------------------------------ the guide's steps
  let developed = false, lastKey = 0;
  const step = (s) => { if (onStep) onStep(s); };
  step('load');
  function rollStatus() {
    const r = camera.roll;
    if (!r) return say('noroll');
    if (r.shot >= r.exposures) return say('finished');
    if (camera.ex.web_roll_wind()) return say('wind');
    say('roll', r.shot, r.exposures);
  }
  on(camera, 'mode', (e) => {
    flag('live', !e.detail.ui);
    screen.classList.toggle('touch', e.detail.ui && camera.touches);
    if (!e.detail.ui) return rollStatus();
    if (developed && lastKey === KEY.PLAY) step('done');
    const r = camera.roll;
    say(camera.busy ? 'developing' : r && r.shot >= r.exposures ? 'finished' : r ? 'open' : 'menu');
  });
  on(camera, 'loaded', () => step('shoot'));
  on(camera, 'shot', () => { cam.classList.add('shot-once'); rollStatus(); });
  on(camera, 'wind', rollStatus);
  on(camera, 'finished', () => { step('develop'); say('finished'); });
  on(camera, 'developing', (e) => {
    flag('work', !!e.detail.a);
    if (e.detail.a) say('developing');
    else { step('prints'); say('developed'); developed = true; }
  });
  on(camera, 'canonmenu', () => say('canonkey'));
  on(camera, 'crash', () => say('crash'));

  // ------------------------------------------------------------ the buttons
  // on the G12 Playback is always Canon's, and M-Film's PLAY is ✱ while M-Film is open
  const keyOf = (name) => {
    if (name === 'HOME' && !body.info) return KEY.INFO;
    if (hasStar(body) && (name === 'STAR' ? !camera.ui : name === 'PLAY')) return null;
    return KEY[name === 'STAR' ? 'PLAY' : name];
  };
  const press = (name) => {
    const k = keyOf(name);
    if (k === null) { if (!camera.ui) say('canonkey'); return; }
    lastKey = k;
    camera.press(k);
  };
  const release = (name) => { const k = keyOf(name); if (k !== null) camera.release(k); };
  const button = (el, name) => {
    let down = false;
    const start = () => { down = true; el.classList.add('down'); press(name); };
    const end = () => { if (!down) return; down = false; el.classList.remove('down'); release(name); };
    on(el, 'pointerdown', (e) => { e.preventDefault(); el.setPointerCapture(e.pointerId); start(); });
    on(el, 'pointerup', end);
    on(el, 'pointercancel', end);
    on(el, 'keydown', (e) => { if (e.key === 'Enter' || e.key === ' ') { e.preventDefault(); e.stopPropagation(); if (!e.repeat) start(); } });
    on(el, 'keyup', (e) => { if (e.key === 'Enter' || e.key === ' ') { e.stopPropagation(); end(); } });
  };
  for (const el of cam.querySelectorAll('.sk[data-k]')) button(el, el.dataset.k);
  if (tools) for (const el of tools.querySelectorAll('[data-pad]')) button(el, el.dataset.pad === 'PLAY' && hasStar(body) ? 'STAR' : el.dataset.pad);

  // the dial: press its edge for the four keys (held, they repeat), drag it round or turn the mouse wheel over it
  const wheel = cam.querySelector('.swheel'), ring = wheel.querySelector('.ring');
  const click = (dir) => { press(dir > 0 ? 'WHEEL_R' : 'WHEEL_L'); };
  const angleOf = (e) => { const r = wheel.getBoundingClientRect(); return Math.atan2(e.clientY - (r.top + r.height / 2), e.clientX - (r.left + r.width / 2)) * 180 / Math.PI; };
  let drag = null;
  const letGo = () => { if (drag && drag.key) { release(drag.key); drag.key = null; delete wheel.dataset.press; } };
  on(ring, 'pointerdown', (e) => {
    e.preventDefault();
    ring.setPointerCapture(e.pointerId);
    drag = { a: angleOf(e), acc: 0, moved: 0, key: null, start: angleOf(e) };
    drag.t = setTimeout(edge, 160);             // held still: the key goes down
  });
  function edge() {
    const a = drag.start;                       // -90 top, 0 right, 90 bottom, 180 left
    drag.key = a >= -135 && a < -45 ? 'UP' : a >= -45 && a < 45 ? 'RIGHT' : a >= 45 && a < 135 ? 'DOWN' : 'LEFT';
    wheel.dataset.press = drag.key.toLowerCase();
    press(drag.key);
  }
  on(ring, 'pointermove', (e) => {
    if (!drag || drag.key) return;
    const a = angleOf(e);
    let d = a - drag.a;
    if (d > 180) d -= 360;
    if (d < -180) d += 360;
    drag.a = a; drag.acc += d; drag.moved += Math.abs(d);
    if (drag.moved < 10) return;
    clearTimeout(drag.t);
    wheel.classList.add('turning');
    wheel.style.setProperty('--grip', `${a + 90}deg`);
    while (drag.acc >= 22) { click(1); drag.acc -= 22; }
    while (drag.acc <= -22) { click(-1); drag.acc += 22; }
  });
  const endDrag = (tap) => {
    wheel.classList.remove('turning');
    if (!drag) return;
    clearTimeout(drag.t);
    if (tap && !drag.key && drag.moved < 10) { edge(); const d = drag; setTimeout(() => { release(d.key); delete wheel.dataset.press; }, 90); }
    else letGo();
    drag = null;
  };
  on(ring, 'pointerup', () => endDrag(true));
  on(ring, 'pointercancel', () => endDrag(false));
  on(ring, 'keydown', (e) => {
    const k = e.key.startsWith('Arrow') && KEYMAP[e.key];
    if (k) { e.preventDefault(); e.stopPropagation(); if (!e.repeat) press(k); }
  });
  on(ring, 'keyup', (e) => { const k = e.key.startsWith('Arrow') && KEYMAP[e.key]; if (k) { e.stopPropagation(); release(k); } });
  let wheelAcc = 0;
  on(wheel, 'wheel', (e) => {
    e.preventDefault();
    wheelAcc += e.deltaY;
    while (wheelAcc >= 40) { click(1); wheelAcc -= 40; }
    while (wheelAcc <= -40) { click(-1); wheelAcc += 40; }
  }, { passive: false });
  if (tools) for (const b of tools.querySelectorAll('[data-dial]')) on(b, 'click', () => click(+b.dataset.dial));

  // ------------------------------------------------------------ a finger on the screen (the G7 X Mark II)
  const at = (e) => { const r = screen.getBoundingClientRect(); return [(e.clientX - r.left) / r.width * 720, (e.clientY - r.top) / r.height * 480]; };
  let finger = null;
  on(screen, 'pointerdown', (e) => {
    if (!camera.touches || !camera.ui || finger !== null) return;
    e.preventDefault();
    finger = e.pointerId;
    screen.setPointerCapture(finger);
    camera.touch(TOUCH.DOWN, ...at(e));
  });
  on(screen, 'pointermove', (e) => { if (e.pointerId === finger) camera.touch(TOUCH.MOVE, ...at(e)); });
  for (const [type, what] of [['pointerup', TOUCH.UP], ['pointercancel', TOUCH.LOST]])
    on(screen, type, (e) => { if (e.pointerId === finger) { finger = null; camera.touch(what, ...at(e)); } });

  // ------------------------------------------------------------ the shutter: down is a half-press, up takes the picture; held, it keeps firing
  const blackout = screen.querySelector('.blackout');
  let held = null;
  on(camera, 'shutter', () => { blackout.classList.remove('on'); void blackout.offsetWidth; blackout.classList.add('on'); });
  async function fire() {
    const r = await camera.fire();
    if (r === 'noroll') { say('noroll'); camera.open(OPEN.SHELF); }
    else if (r === 'locked' && !camera.ui) rollStatus();
    return r;
  }
  function shutterDown() {
    if (held) return;
    shutter.classList.add('down');
    camera.half(true);
    held = { burst: false, t: setTimeout(function burst() {
      held.burst = true;
      fire().then((r) => { if (held && r === 'shot') held.t = setTimeout(burst, 280); });
    }, 650) };
  }
  function shutterUp() {
    if (!held) return;
    const wasBurst = held.burst;
    clearTimeout(held.t);
    held = null;
    setTimeout(() => shutter.classList.remove('down'), 120);
    camera.half(false);
    if (!wasBurst) fire();
  }
  for (const el of [shutter, tools && tools.querySelector('[data-shutter]')]) {
    if (!el) continue;
    on(el, 'pointerdown', (e) => { e.preventDefault(); el.setPointerCapture(e.pointerId); shutterDown(); });
    on(el, 'pointerup', shutterUp);
    on(el, 'pointercancel', shutterUp);
    on(el, 'keydown', (e) => { if (e.key === 'Enter' || e.key === ' ') { e.preventDefault(); e.stopPropagation(); if (!e.repeat) shutterDown(); } });
    on(el, 'keyup', (e) => { if (e.key === 'Enter' || e.key === ' ') { e.stopPropagation(); shutterUp(); } });
  }

  // ------------------------------------------------------------ the keyboard, while the camera is on screen
  const inView = () => { const r = cam.getBoundingClientRect(); return r.bottom > 80 && r.top < innerHeight - 80; };
  const nameOf = (e) => { const k = KEYMAP[e.key] || KEYMAP[e.key.toLowerCase()]; return k === 'PLAY' && hasStar(body) ? 'STAR' : k; };
  on(window, 'keydown', (e) => {
    if (e.metaKey || e.ctrlKey || e.altKey || !inView()) return;
    if (e.target.closest('input, textarea, select, summary, a, .top, dialog, .model-list, .brand-tabs, .film-chips, .sim-tools') || document.querySelector('dialog[open]')) return;
    if (e.key === ' ') { e.preventDefault(); if (!e.repeat) shutterDown(); return; }
    const k = nameOf(e);
    if (!k) return;
    e.preventDefault();
    if (k === 'WHEEL_L' || k === 'WHEEL_R' || !e.repeat) press(k);
  });
  on(window, 'keyup', (e) => {
    if (e.key === ' ') return shutterUp();
    const k = nameOf(e);
    if (k && k !== 'WHEEL_L' && k !== 'WHEEL_R') release(k);
  });

  // ------------------------------------------------------------ go
  const loading = screen.querySelector('.loading');
  if (typeof WebAssembly !== 'object') {
    loading.querySelector('span').innerHTML = SAY.nowasm();
    say('nowasm');
  } else camera.start(body).then(() => {
    if (ac.signal.aborted) return;
    loading.classList.add('gone');
    say('menu');
  }).catch((e) => {
    console.error(e);
    loading.querySelector('span').innerHTML = SAY.crash();
    say('crash');
  });

  return {
    body, camera,
    destroy() {
      ac.abort();
      clearTimeout(held && held.t);
      clearTimeout(drag && drag.t);
      camera.stop();
      if (window.mfilm === camera) window.mfilm = null;
      live.stop();
      if (tools) tools.remove();
      if (note) note.classList.remove('live', 'work');
      host.innerHTML = '';
    },
  };
}
