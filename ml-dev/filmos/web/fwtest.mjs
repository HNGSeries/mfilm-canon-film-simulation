// Does the install page tell a PowerShot and its firmware from a photo (site/assets/js/photofw.js, app.js fwCheck)?
//
// Made-up photos, EXIF as the cameras write it (Canon's maker note, tag 0x001e), are chosen on
// install.html?cam=pshot: every camera and firmware of app.js's PSHOT leads to its own steps, with the folder of
// its zip; a photo of another camera, of a firmware without M-Film, without EXIF or cut off gets its answer; and
// the page asks the network for nothing while it reads one: the photo stays with the visitor.
//
//   node ml-dev/filmos/web/fwtest.mjs [site dir]      default: site
//   FWTEST_KEEP=<dir>  also writes the made-up photos there, to compare with ExifTool
//
// Needs Playwright (pageserve.mjs). Not the film OS.

import { mkdir, writeFile } from 'node:fs/promises';
import { join, resolve } from 'node:path';
import { serve, browser } from './pageserve.mjs';

const ROOT = resolve(process.argv[2] || 'site'), KEEP = process.env.FWTEST_KEEP;

// 1.01b -> 0x01010200
const revision = (fw) => parseInt(`0${fw[0]}${fw.slice(2, 4)}${(fw.charCodeAt(4) - 96).toString(16).padStart(2, '0')}00`, 16);

// the EXIF: a TIFF with make, model, the Exif directory and in it the maker note. `le`: its byte order (the
// maker note's own is always little-endian, as in the camera)
function tiff({ make = 'Canon', model, rev }, le = true) {
  const b = Buffer.alloc(512);
  const u16 = (v, p, l = le) => (l ? b.writeUInt16LE(v, p) : b.writeUInt16BE(v, p));
  const u32 = (v, p, l = le) => (l ? b.writeUInt32LE(v, p) : b.writeUInt32BE(v, p));
  const entry = (p, tag, type, n, v, l = le) => { u16(tag, p, l); u16(type, p + 2, l); u32(n, p + 4, l); u32(v, p + 8, l); };
  b.write(le ? 'II' : 'MM', 0, 'latin1'); u16(42, 2); u32(8, 4);
  u16(3, 8);
  entry(10, 0x010f, 2, make.length + 1, 64); b.write(make, 64, 'latin1');
  entry(22, 0x0110, 2, model.length + 1, 96); b.write(model, 96, 'latin1');
  entry(34, 0x8769, 4, 1, 192);
  u16(1, 192); entry(194, 0x927c, 7, 42, 256);
  u16(rev === undefined ? 1 : 2, 256, true);
  entry(258, 0x0010, 4, 1, 0x3950000, true);                     // the model's number: not the firmware
  if (rev !== undefined) entry(270, 0x001e, 4, 1, rev, true);
  return b;
}
function jpeg(exif) {
  const seg = (kind, body) => { const h = Buffer.from([0xff, kind, 0, 0]); h.writeUInt16BE(body.length + 2, 2); return Buffer.concat([h, body]); };
  return Buffer.concat([Buffer.from([0xff, 0xd8]), seg(0xe0, Buffer.from('JFIF\0\x01\x01\0\0\x01\0\x01\0\0', 'latin1')),
    ...(exif ? [seg(0xe1, Buffer.concat([Buffer.from('Exif\0\0', 'latin1'), exif]))] : []), Buffer.from([0xff, 0xd9])]);
}

const server = await serve(ROOT);
const base = `http://127.0.0.1:${server.address().port}/install.html`;
const b = await browser();
const problems = [];
const check = (what, ok, got = '') => { console.log(`${ok ? 'ok  ' : 'FAIL'} ${what}${ok ? '' : ': ' + got}`); if (!ok) problems.push(what); };
if (KEEP) await mkdir(KEEP, { recursive: true });

try {
  const page = await (await b.newContext({ locale: 'en-US' })).newPage();
  page.on('pageerror', (e) => problems.push(`page error: ${e.message}`));
  await page.goto(base + '?cam=pshot');
  await page.waitForLoadState('networkidle', { timeout: 20000 }).catch(() => {});
  const cams = await page.evaluate(() => PSHOT.map((c) => ({ k: c.k, n: c.n, fw: c.fw.split(', '), full: !!c.full, fi2: c.fi2 !== false,
    build: Object.fromEntries(c.fw.split(', ').map((f) => [f, psBuild(c, f)])) })));
  const asked = [];
  page.on('request', (r) => asked.push(r.url()));

  const answer = async (name, buffer) => {
    if (KEEP) await writeFile(join(KEEP, name), buffer);
    await page.evaluate(() => { document.querySelector('.fwc-out').innerHTML = ''; });
    await page.setInputFiles('#fwc input', { name, mimeType: name.endsWith('.JPG') ? 'image/jpeg' : 'application/octet-stream', buffer });
    await page.waitForSelector('.fwc-say', { timeout: 5000 });
    return page.evaluate(() => ({ ok: !!document.querySelector('.fwc-say.ok'), text: document.querySelector('.fwc-say').innerText.replace(/\s+/g, ' '),
      body: document.querySelector('.fwc-say [data-body]')?.dataset.body, links: [...document.querySelectorAll('.fwc-say a')].filter((a) => a.getClientRects().length).map((a) => a.getAttribute('href')) }));
  };
  const step = (q) => page.evaluate((u) => { history.replaceState(null, '', u); PAGE.install(); }, '?cam=pshot' + q);

  // every camera, every firmware: its own steps, and the folder of its zip
  for (const c of cams) for (const fw of c.fw) {
    await step('');
    const a = await answer(`${c.k}-${fw}.JPG`, jpeg(tiff({ model: 'Canon ' + c.n, rev: revision(fw) })));
    let ok = a.ok && a.body === c.k && a.text.includes(`Firmware ${fw}`), got = JSON.stringify(a);
    if (ok) {
      await page.click('.fwc-say [data-body]');
      const q = new URL(page.url()).searchParams;
      ok = q.get('body') === c.k && q.get('fw') === fw && q.get('step') === '2'; got = page.url();
      if (ok && !c.full) {
        await step(`&body=${c.k}&step=5&fw=${fw}`);
        const text = await page.evaluate(() => document.querySelector('.ig-step').innerText);
        ok = text.includes(`Firmware ${c.build[fw]}`) && c.build[fw].split(' ').includes(fw); got = text;
        await step(`&body=${c.k}&step=4&fw=${fw}`);
        const boot = await page.evaluate(() => document.querySelector('.ig-step').innerText);
        ok = ok && boot.includes(c.build[fw].slice(0, 5).replace('.', '')); got = boot;
      }
    }
    check(`${c.n}, firmware ${fw}`, ok, got);
  }

  // on the camera's own firmware step
  await step('&body=g7x2&step=2');
  let a = await answer('own.JPG', jpeg(tiff({ model: 'Canon PowerShot G7 X Mark II', rev: revision('1.01b') })));
  check('on the camera’s own steps: go on, no way elsewhere', a.ok && !a.body && /next step/.test(a.text), a.text);
  a = await answer('other.JPG', jpeg(tiff({ model: 'Canon PowerShot G15', rev: revision('1.00e') })));
  check('on another camera’s steps: the way to its own', a.ok && a.body === 'g15', a.text);
  check('… and the address keeps no firmware of the other camera', !new URL(page.url()).searchParams.has('fw'), page.url());

  // what can't be used
  await step('');
  const G7X2 = 'Canon PowerShot G7 X Mark II', good = tiff({ model: G7X2, rev: revision('1.01a') });
  const no = async (what, name, buffer, want, more = () => true) => { const r = await answer(name, buffer); check(what, !r.ok && !r.body && want.test(r.text) && more(r), JSON.stringify(r)); };
  await no('G7 X Mark II 1.10b: only the old Beta', 'g7x2-110b.JPG', jpeg(tiff({ model: G7X2, rev: revision('1.10b') })), /1\.10b.*0\.1\.2 Beta/, (r) => r.links.some((l) => l.endsWith('v0.1.2-beta')));
  await no('G15 with an unknown firmware', 'g15-101a.JPG', jpeg(tiff({ model: 'Canon PowerShot G15', rev: revision('1.01a') })), /1\.01a.*no M-Film.*1\.00b, 1\.00e/);
  await no('a camera, no firmware in the photo', 'nofw.JPG', jpeg(tiff({ model: G7X2 })), /doesn’t say the firmware/);
  await no('Canon’s test firmware is no firmware', 'alpha.JPG', jpeg(tiff({ model: G7X2, rev: 0xa1010100 })), /doesn’t say the firmware/);
  await no('G7 X Mark III is not a G7 X', 'g7x3.JPG', jpeg(tiff({ model: 'Canon PowerShot G7 X Mark III', rev: revision('1.01a') })), /can’t run on the PowerShot G7 X Mark III/);
  await no('an EOS: its own guide', 'eos.JPG', jpeg(tiff({ model: 'Canon EOS M' })), /EOS M/, (r) => r.links[0] === 'install.html?cam=eos');
  await no('a Sony: its own steps', 'sony.JPG', jpeg(tiff({ make: 'SONY', model: 'ILCE-5000' })), /ILCE-5000/, (r) => r.links[0] === 'install.html?cam=sony');
  await no('a phone’s photo of the camera', 'phone.JPG', jpeg(tiff({ make: 'Apple', model: 'iPhone 15' })), /iPhone 15.*PowerShot itself/);
  await no('a name with HTML in it stays text', 'html.JPG', jpeg(tiff({ make: 'X', model: '<img src=x onerror=1>' })), /<img src=x/);
  await no('a JPEG without EXIF', 'noexif.JPG', jpeg(null), /doesn’t say which camera/);
  await no('a file that is no photo', 'text.JPG', Buffer.from('not a photo, but long enough to look at'), /can’t be read/);
  await no('an empty file', 'empty.JPG', Buffer.alloc(0), /can’t be read/);

  // the same EXIF, other ways round
  a = await answer('raw.CR2', good); check('a CR2', a.ok && a.body === 'g7x2', a.text);
  a = await answer('big-endian.JPG', jpeg(tiff({ model: G7X2, rev: revision('1.01b') }, false)));
  check('EXIF written again big-endian around Canon’s maker note', a.ok && /1\.01b/.test(a.text), a.text);
  let cut = '';                      // cut off anywhere: an answer, never an error, and never a wrong firmware
  for (let n = 0; n <= good.length; n++) {
    const r = await page.evaluate(async (bytes) => { try { return await MF_photoFirmware(new Blob([new Uint8Array(bytes)])); } catch (e) { return { fw: 'threw ' + e.message }; } }, [...good.subarray(0, n)]);
    if (r && r.fw && r.fw !== '1.01a') cut ||= `${n} bytes: ${r.fw}`;
  }
  check('a file cut off at any byte', !cut, cut);

  check('nothing asked of the network while reading', !asked.length, asked.slice(0, 5).join(' '));
} finally {
  await b.close();
  server.close();
}
if (problems.length) { console.log(`fwtest: FAILED\n${problems.map((p) => `  ${p}`).join('\n')}`); process.exit(1); }
console.log('fwtest: all passed');
