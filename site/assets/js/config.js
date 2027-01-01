/* M-Film website: the one place for versions, repositories, download files and links.
   Change a release or a camera list here; the pages read it (app.js, downloads.js).
   Every path in the site is relative, so it runs from any domain or sub-folder:
   set `base` only if a page is ever served from somewhere other than the site's root folder. */

window.MF_CONFIG = {
  site: {
    base: '',                         // '' = the folder this page is in (relative paths)
    domain: 'mfilm.app',              // GitHub Pages custom domain (repo Settings > Pages; DNS at Cloudflare)
    instagram: 'https://www.instagram.com/mfilm.official/',
    threads: 'https://www.threads.com/@mfilm.official',
    x: 'https://x.com/mfilm_official',
    // an optional "buy the maker a coffee" link beside the free download (the same Stripe link as the camera's Support page)
    coffee: 'https://buy.stripe.com/7sY14p8d93QE5Ny5M58so02',
  },

  github: { api: 'https://api.github.com', web: 'https://github.com' },

  /* Canon EOS (Magic Lantern): the newest public release (tag v*, not a pre-release) is read from
     GitHub when the page opens; `fallback` is shown until it answers, or if it can't */
  eos: {
    repo: 'HNGSeries/mfilm-canon-film-simulation',
    tag: /^v\d/,
    fallback: 'v0.3.1',
    films: 79,
  },

  /* Canon PowerShot (CHDK): two fixed releases, so their files are linked by name (cameras.html and
     faq.html have the links written out: change them there too) */
  chdk: {
    repo: 'HNGSeries/mfilm-canon-film-simulation-CHDK',
    /* The same M-Film for ten PowerShots, one zip for each, named after the camera (`file` in app.js's PSHOT).
       full: those an owner has used it on. beta: the others, a pre-release */
    full: { version: '0.1.5 Full', tag: 'v0.1.5', file: cam => `MFilm-${cam}-0.1.5-Full.zip` },
    beta: { version: '0.1.5 Beta', tag: 'v0.1.5-beta', file: cam => `MFilm-${cam}-0.1.5-Beta.zip` },
    chdkTrunk: 'https://mighty-hoernsche.de/trunk/',   // CHDK 1.7.0 (trunk) builds for each camera and firmware
  },

  /* Darkrooms, the desktop app: the newest app-v* release */
  darkrooms: {
    repo: 'HNGSeries/Darkrooms-app',
    tag: /^app-v\d/,
    fallback: 'app-v0.4.0',
    freeRolls: 2,                     // rolls a day, free
    films: 79,
    files: {                          // asset names, by OS
      win: 'Darkrooms-windows-x64-setup.exe',
      winZip: 'Darkrooms-windows-x64.zip',
      macArm: 'Darkrooms-macos-apple-silicon.dmg',
      macIntel: 'Darkrooms-macos-intel.dmg',
    },
  },

  /* Sony (PlayMemories Camera Apps). Data from Sonny, 2026-12-15 (MFilm-Sony/web-data-sony-0.1.3-beta.md).
     Public since 2026-12-17 (0.1.0 Full since 2026-12-20, then 0.1.4 and 0.1.5 Full): one fixed release in this repo (made by .github/workflows/sony.yml from sony/),
     so its files are linked by name. The app's source stays private. */
  sony: {
    version: '0.1.5 Full',
    public: true,
    release: 'HNGSeries/mfilm-canon-film-simulation',   // where the files are published
    tag: 'sony-v0.1.5',
    files: {
      win: 'MFilm-Sony-Installer-Windows.zip',
      macArm: 'MFilm-Sony-Installer-Mac-Apple-Silicon.zip',
      macIntel: 'MFilm-Sony-Installer-Mac-Intel.zip',
      apk: 'mfilm-sony-0.1.5.apk',
      sums: 'SHA256SUMS.txt',
    },
    pmca: 'https://github.com/ma1co/Sony-PMCA-RE/releases/latest',   // pmca-console, for installing by hand
    films: 'all',                     // the same 79 films as the EOS shelf ('all'), or a list of keys
    models: [
      { id: 'ILCE-5000', n: 'Sony a5000 (ILCE-5000)', st: 'working',
        note: ['Full version: made and tested on a real a5000 (firmware 1.10), the one-click installer included.',
               'ตัวเต็ม: ทำและทดสอบบน a5000 จริง (เฟิร์มแวร์ 1.10) รวมถึงโปรแกรมติดตั้งคลิกเดียว'] },
      { id: 'ILCE-5100', n: 'Sony a5100 (ILCE-5100)', st: 'working',
        note: ['Two owners have shot with it on a real a5100 (firmware 3.10), and one developed in the camera.',
               'เจ้าของกล้องสองคนถ่ายบน a5100 จริงแล้ว (เฟิร์มแวร์ 3.10) และหนึ่งคนล้างในกล้องได้'] },
      { id: 'ILCE-6000', n: 'Sony a6000 (ILCE-6000)', st: 'working',
        note: ['Full version: tried on a real a6000 (screen, viewfinder, one frame per press). Two owners say it closes at or after a shot (<a href="https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/338">#338</a>, <a href="https://github.com/HNGSeries/mfilm-sony-film-simulation/issues/25">Sony #25</a>); we don\'t know why yet. 0.1.5 writes more about it to its log: if it happens to you, please send <code>MFILM/MFILM.LOG</code>.',
               'ตัวเต็ม: ลองบน a6000 จริงแล้ว (จอ ช่องมองภาพ กดหนึ่งครั้งได้หนึ่งเฟรม) มีเจ้าของกล้องสองคนบอกว่าแอปปิดตัวเองตอนถ่ายหรือหลังถ่าย (<a href="https://github.com/HNGSeries/mfilm-canon-film-simulation/issues/338">#338</a>, <a href="https://github.com/HNGSeries/mfilm-sony-film-simulation/issues/25">Sony #25</a>) ยังไม่รู้สาเหตุ 0.1.5 จดเรื่องนี้ลง log ละเอียดขึ้น ถ้าเจอแบบนี้ช่วยส่งไฟล์ <code>MFILM/MFILM.LOG</code> มาให้เรา'] },
      { id: 'ILCE-6300', n: 'Sony a6300 (ILCE-6300)', st: 'working',
        note: ['One owner uses it on a real a6300 (firmware 2.01). With 0.1.0 the counter needed photo names that start with DSC; since 0.1.4 other names are counted too.',
               'เจ้าของกล้องหนึ่งคนใช้บน a6300 จริงแล้ว (เฟิร์มแวร์ 2.01) ตอน 0.1.0 ตัวนับต้องใช้ชื่อไฟล์ที่ขึ้นต้นด้วย DSC ตั้งแต่ 0.1.4 นับชื่ออื่นด้วย'] },
      { id: 'ILCE-6500', n: 'Sony a6500 (ILCE-6500)', st: 'working',
        note: ['One owner has shot with it on a real a6500: frame counter, viewfinder, AEL button.',
               'เจ้าของกล้องหนึ่งคนถ่ายบน a6500 จริงแล้ว ทั้งตัวนับ ช่องมองภาพ และปุ่ม AEL'] },
      { id: 'ILCE-7M2', n: 'Sony a7 II (ILCE-7M2)', st: 'working',
        note: ['One owner has shot with it on a real a7 II (firmware 4.01).',
               'เจ้าของกล้องหนึ่งคนถ่ายบน a7 II จริงแล้ว (เฟิร์มแวร์ 4.01)'] },
      { id: 'ILCE-7', n: 'Sony a7, a7R, a7S, a7R II, a7S II', st: 'beta', k: 5,
        note: ['Each with its own colour (LibRaw); not yet run on a real camera. Please tell us how it goes.',
               'มีสีของแต่ละรุ่น (LibRaw) แต่ยังไม่เคยรันบนกล้องจริง ลองแล้วช่วยบอกผลด้วย'] },
      { id: 'DSC-RX100M4', n: 'Sony RX100 IV (DSC-RX100M4)', st: 'working',
        note: ['One owner has shot with it on a real RX100 IV (firmware 2.00). Developing in the camera: not reported yet.',
               'เจ้าของกล้องหนึ่งคนถ่ายบน RX100 IV จริงแล้ว (เฟิร์มแวร์ 2.00) ส่วนการล้างในกล้องยังไม่มีใครบอกผล'] },
      { id: 'DSC-RX100M3', n: 'Sony RX100 III, V · RX10 II, III · RX1R II', st: 'beta', k: 5,
        note: ['Each with its own colour (LibRaw); not yet run on a real camera. Not the RX100 VA.',
               'มีสีของแต่ละรุ่น (LibRaw) แต่ยังไม่เคยรันบนกล้องจริง ไม่รวม RX100 VA'] },
      { id: 'NEX-5R', n: 'Sony NEX-5R', st: 'working',
        note: ['One owner has shot a whole roll of 36 and developed it in the camera, on a real NEX-5R.',
               'เจ้าของกล้องหนึ่งคนถ่ายครบ 36 รูปและล้างในกล้องได้ บน NEX-5R จริง'] },
      { id: 'NEX-5T', n: 'Sony NEX-5T', st: 'issues',
        note: ['Shoots and counts on a real NEX-5T, but 0.1.0 drew the film shelf wrong. 0.1.4 draws it another way, not yet confirmed on the camera. Still wrong? An empty file <code>MFILM/JAVAUI.TXT</code> on the card puts it right.',
               'ถ่ายและนับเฟรมได้บน NEX-5T จริง แต่ 0.1.0 วาดชั้นฟิล์มเพี้ยน ใน 0.1.4 แก้วิธีวาดแล้ว แต่ยังไม่มีใครยืนยันบนกล้อง ถ้ายังเพี้ยน ให้สร้างไฟล์เปล่าชื่อ <code>MFILM/JAVAUI.TXT</code> ไว้ในการ์ด'] },
      { id: 'NEX-6', n: 'Sony NEX-6', st: 'beta',
        note: ['Older app system; not yet run on a real camera. Please tell us how it goes.',
               'ระบบแอปรุ่นเก่า ยังไม่เคยรันบนกล้องจริง ลองแล้วช่วยบอกผลด้วย'] },
      { id: 'DSC-HX90V', n: 'Sony HX90V (DSC-HX90V)', st: 'working',
        note: ['One owner has shot and developed with it on a real HX90V. JPEG only (no RAW): the darkroom develops the JPEG. The zoom lever is new in 0.1.5 and not yet tried on a camera.',
               'เจ้าของกล้องหนึ่งคนถ่ายและล้างบน HX90V จริงแล้ว ถ่ายได้แค่ JPEG (ไม่มี RAW) ห้องมืดจะล้างจาก JPEG แทน คันซูมเพิ่งใช้ได้ใน 0.1.5 และยังไม่ได้ลองบนกล้อง'] },
      { id: 'DSC-HX60', n: 'Sony HX60, HX90, HX400, WX500', st: 'beta', k: 3,
        note: ['JPEG only (no RAW): the darkroom develops the JPEG. Not yet run on a real camera.',
               'ถ่ายได้แค่ JPEG (ไม่มี RAW) ห้องมืดจะล้างจาก JPEG แทน ยังไม่เคยรันบนกล้องจริง'] },
    ],
    limits: ['Develops compressed RAW (ARW 2), or the JPEG on the HX and WX.', 'ล้างได้เฉพาะ RAW แบบ compressed (ARW 2) หรือ JPEG บนรุ่น HX และ WX'],
  },

  /* files the page reads if they are there (made by scripts/develop-web-photos.py); without them it uses the built-in images */
  data: {
    photos: 'assets/data/photos.json',
    darkroomShots: 'assets/img/darkrooms/shots.json',
  },
};
