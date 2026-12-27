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
    fallback: 'v0.3.0',
    films: 79,
  },

  /* Canon PowerShot (CHDK): two fixed releases, so their files are linked by name (cameras.html and
     faq.html have the links written out: change them there too) */
  chdk: {
    repo: 'HNGSeries/mfilm-canon-film-simulation-CHDK',
    /* the G7 X Mark II: M-Film starts from the card. One zip */
    full: { version: '0.1.2 Full', tag: 'v0.1.2', file: 'MFilm-G7X-Mark-II-0.1.2-Full.zip' },
    /* the other PowerShots: a pre-release, the module in CHDK's menu */
    beta: {
      version: '0.1.2 Beta',
      tag: 'v0.1.2-beta',
      files: {
        module: 'mfilm-chdk-0.1.2-beta.zip',
        films: 'mfilm-chdk-0.1.2-beta-films.zip',
      },
    },
    chdkTrunk: 'https://mighty-hoernsche.de/trunk/',   // CHDK 1.7.0 (trunk) builds for each camera and firmware
    chdkBuild: '6358',
  },

  /* Darkrooms, the desktop app: the newest app-v* release */
  darkrooms: {
    repo: 'HNGSeries/Darkrooms-app',
    tag: /^app-v\d/,
    fallback: 'app-v0.3.8',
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
     Public since 2026-12-17 (0.1.0 Full since 2026-12-20): one fixed release in this repo (made by .github/workflows/sony.yml from sony/),
     so its files are linked by name. The app's source stays private. */
  sony: {
    version: '0.1.0 Full',
    public: true,
    release: 'HNGSeries/mfilm-canon-film-simulation',   // where the files are published
    tag: 'sony-v0.1.0',
    files: {
      win: 'MFilm-Sony-Installer-Windows.zip',
      macArm: 'MFilm-Sony-Installer-Mac-Apple-Silicon.zip',
      macIntel: 'MFilm-Sony-Installer-Mac-Intel.zip',
      apk: 'mfilm-sony-0.1.0.apk',
      sums: 'SHA256SUMS.txt',
    },
    pmca: 'https://github.com/ma1co/Sony-PMCA-RE/releases/latest',   // pmca-console, for installing by hand
    films: 'all',                     // the same 79 films as the EOS shelf ('all'), or a list of keys
    models: [
      { id: 'ILCE-5000', n: 'Sony a5000 (ILCE-5000)', st: 'working',
        note: ['Full version: made and tested on a real a5000 (firmware 1.10), the one-click installer included.',
               'ตัวเต็ม: ทำและทดสอบบน a5000 จริง (เฟิร์มแวร์ 1.10) รวมถึงโปรแกรมติดตั้งคลิกเดียว'] },
      { id: 'ILCE-5100', n: 'Sony a5100 (ILCE-5100)', st: 'beta',
        note: ['Supported by this build and tested on a PC with its RAW files; not yet run on a real camera. Please tell us how it goes.',
               'build นี้รองรับ และทดสอบกับไฟล์ RAW ของรุ่นนี้บนคอมแล้ว แต่ยังไม่เคยรันบนกล้องจริง ลองแล้วช่วยบอกผลด้วย'] },
      { id: 'ILCE-6000', n: 'Sony a6000 (ILCE-6000)', st: 'working',
        note: ['Full version: tried on a real a6000 (screen, viewfinder, one frame per press).',
               'ตัวเต็ม: ลองบน a6000 จริงแล้ว (จอ ช่องมองภาพ กดหนึ่งครั้งได้หนึ่งเฟรม)'] },
      { id: 'ILCE-6300', n: 'Sony a6300 (ILCE-6300)', st: 'beta',
        note: ['Supported by this build and tested on a PC with its RAW files; not yet run on a real camera. Please tell us how it goes.',
               'build นี้รองรับ และทดสอบกับไฟล์ RAW ของรุ่นนี้บนคอมแล้ว แต่ยังไม่เคยรันบนกล้องจริง ลองแล้วช่วยบอกผลด้วย'] },
      { id: 'ILCE-6500', n: 'Sony a6500 (ILCE-6500)', st: 'beta',
        note: ['Supported by this build and tested on a PC with its RAW files; not yet run on a real camera. Please tell us how it goes.',
               'build นี้รองรับ และทดสอบกับไฟล์ RAW ของรุ่นนี้บนคอมแล้ว แต่ยังไม่เคยรันบนกล้องจริง ลองแล้วช่วยบอกผลด้วย'] },
      { id: 'ILCE-7', n: 'Sony a7, a7R, a7S, a7 II, a7R II, a7S II', st: 'beta', k: 6,
        note: ['Each with its own colour (LibRaw); not yet run on a real camera. Please tell us how it goes.',
               'มีสีของแต่ละรุ่น (LibRaw) แต่ยังไม่เคยรันบนกล้องจริง ลองแล้วช่วยบอกผลด้วย'] },
      { id: 'DSC-RX100M3', n: 'Sony RX100 III, IV, V · RX10 II, III · RX1R II', st: 'beta', k: 6,
        note: ['Each with its own colour (LibRaw); not yet run on a real camera. Not the RX100 VA.',
               'มีสีของแต่ละรุ่น (LibRaw) แต่ยังไม่เคยรันบนกล้องจริง ไม่รวม RX100 VA'] },
      { id: 'NEX-6', n: 'Sony NEX-5R, NEX-5T, NEX-6', st: 'beta', k: 3,
        note: ['Older app system; not yet run on a real camera. Please tell us how it goes.',
               'ระบบแอปรุ่นเก่า ยังไม่เคยรันบนกล้องจริง ลองแล้วช่วยบอกผลด้วย'] },
      { id: 'DSC-HX90V', n: 'Sony HX60, HX90, HX400, WX500', st: 'beta', k: 4,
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
