/* Which camera took a photo, and with which firmware: read from the photo's own data (EXIF), in the browser.
   Nothing is sent anywhere: the page reads the start of the file from the visitor's disk and forgets it.

     await MF_photoFirmware(file)  ->  null                     not a JPEG or a Canon CR2
                                       { make, model, fw }      '' for what the photo does not say

   fw is as CHDK and the PowerShot list in app.js write it, 1.01b. A PowerShot keeps it in its maker note, tag
   0x001e, a number: 0x01010200 is 1.01 rev 2.00 (ExifTool's "Firmware Revision"), and rev 2 is b. */
(() => {
  const HEAD = 1 << 20;            // EXIF is at the start: within 64 KB of a JPEG, and of a CR2 the same

  /* where the TIFF part (the EXIF) starts, or -1 */
  function tiffAt(d) {
    const order = d.getUint16(0);
    if (order === 0x4949 || order === 0x4d4d) return d.getUint16(2, order === 0x4949) === 42 ? 0 : -1;   // a CR2 is a TIFF
    if (order !== 0xffd8) return -1;
    for (let p = 2; p + 10 <= d.byteLength && d.getUint8(p) === 0xff;) {
      const kind = d.getUint8(p + 1);
      if (kind === 0xff) { p++; continue; }                     // fill byte
      if (kind === 0xda || kind === 0xd9) break;                // the picture itself: no EXIF before it
      if (kind === 0xe1 && d.getUint32(p + 4) === 0x45786966) return p + 10;   // APP1, "Exif\0\0"
      p += 2 + d.getUint16(p + 2);
    }
    return -2;                     // a JPEG without EXIF
  }

  /* a directory's entries: tag -> { n, at }, `at` where the value or its offset is */
  function entries(d, at, le) {
    const all = new Map();
    for (let i = 0, n = d.getUint16(at, le); i < n; i++) {
      const e = at + 2 + i * 12;
      if (e + 12 > d.byteLength) break;
      all.set(d.getUint16(e, le), { n: d.getUint32(e + 4, le), at: e + 8 });
    }
    return all;
  }

  function read(d) {
    const t = tiffAt(d), out = { make: '', model: '', fw: '' };
    if (t === -1) return null;
    if (t < 0) return out;
    try {
      const le = d.getUint16(t) === 0x4949;
      const text = e => {
        if (!e) return '';
        let s = '';
        for (let i = 0, p = e.n > 4 ? t + d.getUint32(e.at, le) : e.at; i < Math.min(e.n, 64); i++) {
          const c = d.getUint8(p + i);
          if (!c) break;
          s += String.fromCharCode(c);
        }
        return s.trim();
      };
      const main = entries(d, t + d.getUint32(t + 4, le), le);
      out.make = text(main.get(0x010f));
      out.model = text(main.get(0x0110));
      const exif = main.get(0x8769);
      const note = exif && entries(d, t + d.getUint32(exif.at, le), le).get(0x927c);
      if (!note || !/^canon/i.test(out.make)) return out;
      /* Canon's maker note is a directory too. Its byte order is the camera's (little-endian), also after a
         program has written the EXIF around it again in the other one: a count of entries over 255 is the wrong one */
      const at = t + d.getUint32(note.at, le), own = d.getUint16(at, true) < 256;
      const rev = entries(d, at, own).get(0x001e);
      if (rev) out.fw = written(d.getUint32(rev.at, own));
    } catch (e) {
      if (!(e instanceof RangeError)) throw e;                  // cut off or damaged: what was read so far
    }
    return out;
  }

  /* 0x01010200 -> 1.01b. '' for none, and for Canon's own test firmware (the first digit) */
  function written(v) {
    const hex = v.toString(16).padStart(8, '0'), letter = parseInt(hex.slice(4, 6), 16);
    return hex[0] === '0' && letter >= 1 && letter <= 26 ? `${hex[1]}.${hex.slice(2, 4)}${String.fromCharCode(96 + letter)}` : '';
  }

  window.MF_photoFirmware = async file => {
    const buf = await file.slice(0, HEAD).arrayBuffer();
    return buf.byteLength < 16 ? null : read(new DataView(buf));
  };
})();
