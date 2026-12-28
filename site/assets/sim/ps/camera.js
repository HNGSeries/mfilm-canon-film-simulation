// M-Film for the PowerShots, running in the page: site/fos/ps/<camera>.wasm (ml-dev/filmos/web/ps.sh), the film OS
// of M-Film's CHDK repository built for one camera. The card, the darkroom's tables and the rest are as on the EOS
// cameras (../camera.js); what differs is in ml-dev/filmos/web/ps.c:
//   - the picture comes as RGBA, with nothing to look up
//   - the film OS asks for a file it is about to open and the card has not got yet (need)
//   - a finger on the screen, on the camera whose touch screen M-Film can read

import { Camera, EVENT } from '../camera.js';
import { Wasi } from '../wasi.js';

const W = 720, H = 480;
const FOS = new URL('../../../fos/', import.meta.url);      // site/fos/
const PS = new URL('ps/', FOS);
const sleep = (ms) => new Promise((r) => setTimeout(r, ms));
const frame = () => new Promise((r) => requestAnimationFrame(r));
export const TOUCH = { DOWN: 0, MOVE: 1, UP: 2, LOST: 3 };

// a frame's size: about a quarter of the sensor each way (mkcr2.c: --sensor WIDTH,HEIGHT,LEFT,TOP), 3:2 or 4:3
const FRAMES = {
  '3:2': { sensor: '1316,880,20,16', w: 864, h: 576 },
  '4:3': { sensor: '1316,988,20,16', w: 864, h: 648 },
};

const bytes = (url) => fetch(url).then((r) => { if (!r.ok) throw new Error(`${url}: ${r.status}`); return r.arrayBuffer(); }).then((b) => new Uint8Array(b));

export class PowerShot extends Camera {
  // body: bodies.js
  async start(body) {
    this.body = body;
    // what these cameras have of their own, where the EOS cameras' has moved on (ps.sh)
    const own = await fetch(new URL('OWN.json', PS)).then((r) => r.json());
    const data = (name) => bytes(new URL(name, own.includes(name) ? PS : FOS));
    const [mfilm, mkcr2, font, films, cans, covers] = await Promise.all([
      WebAssembly.compileStreaming(fetch(new URL(`${body.k}.wasm`, PS))),
      WebAssembly.compileStreaming(fetch(new URL('mkcr2.wasm', PS))),
      data('FOSFONT.BIN'),
      data('FOSFILMS.BIN'),
      // the canister labels and the covers: without them M-Film draws its own
      data('FOSCANS.BIN').catch(() => null),
      bytes(new URL('FOSCOVER.BIN', PS)).catch(() => null),
    ]);
    if (this.stopped) return;
    this.mkcr2 = mkcr2;
    this.card.mkdirs('card/DCIM/100CANON');
    this.card.mkdirs('card/ML/DATA/LANG');
    this.card.write('card/ML/DATA/FOSFONT.BIN', font);
    this.card.write('card/ML/DATA/FOSFILMS.BIN', films);
    if (cans) this.card.write('card/ML/DATA/FOSCANS.BIN', cans);
    if (covers) this.card.write('card/ML/DATA/FOSCOVER.BIN', covers);

    const wasi = new Wasi(this.card, { onOut: (s) => this.log(s) });
    const cam = this;
    let rewinding = false, wake = null;
    // an import that waits: the film OS is unwound here, and wound up again once `until` is done
    const wait = (until) => {
      if (rewinding) { cam.ex.asyncify_stop_rewind(); rewinding = false; return; }
      cam.ex.asyncify_start_unwind(cam.asyncPtr);
      wake = until();
    };
    const web = {
      sleep: (ms, presented) => wait(() => (presented ? (ms > 20 ? sleep(ms - 16).then(frame) : frame()) : sleep(Math.max(ms, 1)))),
      need: (path) => wait(() => cam.need(cam.cstr(path))),
      now: () => Math.floor(performance.now()),
      present() { cam.dirty = true; },
      mode(ui) {
        cam.ui = !!ui;
        cam.dispatchEvent(new CustomEvent('mode', { detail: { ui: cam.ui } }));
      },
      log(ptr) { cam.log(cam.cstr(ptr)); },
      clock(buf, size, withDate) {
        const d = new Date(), p = (n) => String(n).padStart(2, '0');
        const s = (withDate ? `${d.getFullYear()}-${p(d.getMonth() + 1)}-${p(d.getDate())} ` : '') + `${p(d.getHours())}:${p(d.getMinutes())}`;
        const b = new TextEncoder().encode(s).subarray(0, size - 1);
        const u8 = new Uint8Array(cam.memory.buffer);
        u8.set(b, buf); u8[buf + b.length] = 0;
      },
      event(what, a, b) {
        if (what === 0) cam.need(`/card/ML/DARKROOM/LOOK${String(a).padStart(2, '0')}.LUT`);    // a roll is loaded: its film's colours, ahead of time
        if (what === 4) cam.busy = !!a;
        cam.dispatchEvent(new CustomEvent(EVENT[what] || 'event', { detail: { a, b } }));
      },
    };
    const inst = await WebAssembly.instantiate(mfilm, { wasi_snapshot_preview1: wasi.imports(), web });
    this.ex = inst.exports;
    this.memory = this.ex.memory;
    wasi.bind(this.memory);
    this.ex._initialize();
    this.asyncPtr = this.ex.web_async();
    this.touches = !!this.ex.web_touches();

    this.render = this.render.bind(this);
    requestAnimationFrame(this.render);

    (async () => {
      this.ex.web_main();
      while (this.ex.asyncify_get_state() === 1 && !this.stopped) {
        this.ex.asyncify_stop_unwind();
        await wake;
        if (this.stopped) break;
        rewinding = true;
        this.ex.asyncify_start_rewind(this.asyncPtr);
        this.ex.web_main();
      }
    })().catch((e) => { console.error(e); this.dispatchEvent(new CustomEvent('crash', { detail: e })); });
  }

  // A file the camera's card would have, fetched once M-Film wants it: a film's colour table (100 KB each) or a
  // language. One that couldn't be fetched is asked for again the next time.
  need(path) {
    const p = path.replace(/^\/+/, '').replace(/\/+/g, '/'), name = p.slice(p.lastIndexOf('/') + 1);
    if (!this.tables.has(p)) {
      const url = p.includes('/LANG/') ? new URL(`lang/${name}`, PS) : new URL(`tables/${name}`, FOS);
      this.tables.set(p, bytes(url).then((b) => { this.card.write(p, b); })
        .catch((e) => { this.tables.delete(p); console.error('not on the card:', e); }));
    }
    return this.tables.get(p);
  }

  render() {
    if (this.stopped) return;
    if (this.dirty) {
      this.dirty = false;
      this.rgba.set(new Uint32Array(this.memory.buffer, this.ex.web_rgba(), W * H));
      this.ctx.putImageData(this.image, 0, 0);
    }
    requestAnimationFrame(this.render);
  }

  // a finger, in the screen's 720 x 480
  touch(what, x, y) { if (this.touches) this.ex.web_touch(what, Math.round(x), Math.round(y)); }

  get lvOn() { return true; }
  setLv() {}

  // what the shutter writes: the frame as this PowerShot's RAW file
  get frameSize() { return FRAMES[this.body.sensor]; }
  rawArgs(name, n) {
    return ['mkcr2', name, '--powershot', this.body.raw, '--sensor', this.frameSize.sensor, '--image', '/tmp/shot.pfm', '--seed', String(n)];
  }
}
