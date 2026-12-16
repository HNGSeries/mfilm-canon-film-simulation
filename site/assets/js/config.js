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
    fallback: 'v0.2.7',
    films: 79,
  },

  /* Canon PowerShot (CHDK): one fixed pre-release, so its files are linked by name */
  chdk: {
    repo: 'HNGSeries/mfilm-canon-film-simulation-CHDK',
    tag: 'v0.1.0-alpha.1',
    files: {
      module: 'mfilm-chdk-0.1.0-alpha.1.zip',
      films: 'mfilm-chdk-0.1.0-alpha.1-films.zip',
    },
    chdkTrunk: 'https://mighty-hoernsche.de/trunk/',   // CHDK 1.7.0 (trunk) builds for each camera and firmware
    chdkBuild: '6358',
  },

  /* Darkrooms, the desktop app: the newest app-v* release */
  darkrooms: {
    repo: 'HNGSeries/Darkrooms-app',
    tag: /^app-v\d/,
    fallback: 'app-v0.3.4',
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
     To open the download: set public: true and download: '<url of the public release>'. */
  sony: {
    version: '0.1.3 Beta',
    public: false,
    download: null,
    repo: 'HNGSeries/mfilm-sony-film-simulation',   // private for now: not linked while public is false
    films: 'all',                     // the same 79 films as the EOS shelf ('all'), or a list of keys
    models: [
      { id: 'ILCE-5000', n: 'Sony a5000 (ILCE-5000)', st: 'beta',
        note: ['Beta: 0.1.0 beta ran on a real a5000 (firmware 1.10); 0.1.1 to 0.1.3 Beta not yet run on the camera.',
               'Beta: 0.1.0 beta รันบน a5000 จริงแล้ว (เฟิร์มแวร์ 1.10) ส่วน 0.1.1 ถึง 0.1.3 Beta ยังไม่ได้รันบนกล้องจริง'] },
      { id: 'ILCE-5100', n: 'Sony a5100 (ILCE-5100)', st: 'dev',
        note: ['In development: the build supports it and passes the tests on a PC; never run on the camera yet.',
               'กำลังพัฒนา: build รองรับและผ่านเทสต์บนคอมแล้ว ยังไม่เคยรันบนกล้องจริง'] },
      { id: 'ILCE-6000', n: 'Sony a6000 (ILCE-6000)', st: 'dev',
        note: ['In development: the build supports it and passes the tests on a PC; never run on the camera yet.',
               'กำลังพัฒนา: build รองรับและผ่านเทสต์บนคอมแล้ว ยังไม่เคยรันบนกล้องจริง'] },
      { id: 'ILCE-6300', n: 'Sony a6300 (ILCE-6300)', st: 'dev',
        note: ['In development: the build supports it and passes the tests on a PC; never run on the camera yet.',
               'กำลังพัฒนา: build รองรับและผ่านเทสต์บนคอมแล้ว ยังไม่เคยรันบนกล้องจริง'] },
      { id: 'ILCE-6500', n: 'Sony a6500 (ILCE-6500)', st: 'dev',
        note: ['In development: the build supports it and passes the tests on a PC; never run on the camera yet.',
               'กำลังพัฒนา: build รองรับและผ่านเทสต์บนคอมแล้ว ยังไม่เคยรันบนกล้องจริง'] },
    ],
    limits: ['Develops compressed RAW (ARW 2) only.', 'ล้างได้เฉพาะ RAW แบบ compressed (ARW 2)'],
  },

  /* files the page reads if they are there (made by scripts/develop-web-photos.py); without them it uses the built-in images */
  data: {
    photos: 'assets/data/photos.json',
    darkroomShots: 'assets/img/darkrooms/shots.json',
  },
};
