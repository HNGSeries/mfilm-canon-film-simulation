/* M-Film website: the page script (plain JS, no build step).
   Versions, repositories and download files come from config.js (window.MF_CONFIG);
   films and EOS cameras from data.js. The Canon EOS simulator is assets/sim/embed.js (an ES module,
   loaded when a camera is shown); the download buttons are assets/js/downloads.js. */

const T = (en, th) => `<span class="en">${en}</span><span class="th">${th ?? en}</span>`;
const $ = (s, r = document) => r.querySelector(s);
const $$ = (s, r = document) => [...r.querySelectorAll(s)];
/* localStorage throws when storage is off (some private windows, blocked cookies): the page works without it */
const store = {
  get: k => { try { return localStorage.getItem(k); } catch { return null; } },
  set: (k, v) => { try { localStorage.setItem(k, v); } catch {} },
};
const IMG = 'assets/img/';
const FILMS = window.MF_FILMS || [];
const EOS = window.MF_EOS || [];
const CFG = window.MF_CONFIG;
const GH = r => `${CFG.github.web}/${r}`;
const asset = (repo, tag, name) => `${CFG.github.web}/${repo}/releases/download/${tag}/${name}`;
/* ๆ keeps to the word before it (Thai headings): a no-break space, so it never starts a line by itself */
const MAI = s => s.replace(/ ๆ/g, ' ๆ');
/* A page drawn from ?f= or ?cam= gets its own title, description and address, for search engines (they run
   this script) and for links shared from the page: the HTML's own are the page's in general. */
function setMeta(title, desc, path) {
  const url = 'https://mfilm.app/' + path;
  const set = (attr, key, v) => {
    let m = document.head.querySelector(`meta[${attr}="${key}"]`);
    if (!m) { m = document.createElement('meta'); m.setAttribute(attr, key); document.head.appendChild(m); }
    m.setAttribute('content', v);
  };
  document.title = title;
  set('name', 'description', desc); set('property', 'og:title', title); set('property', 'og:description', desc);
  set('property', 'og:url', url);
  let c = document.head.querySelector('link[rel="canonical"]');
  if (!c) { c = document.createElement('link'); c.rel = 'canonical'; document.head.appendChild(c); }
  c.href = url;
}

const SONY = CFG.sony.models;
const SONY_N = SONY.reduce((a, m) => a + (m.k || 1), 0);   // bodies: one entry can list a family (k bodies)
const SONY_OK = SONY.reduce((a, m) => a + (m.st === 'working' ? m.k || 1 : 0), 0);   // those somebody uses it on

/* ---------- the three families (one entry per repo; add a fourth here) ---------- */
const FAMILIES = {
  eos: {
    key: 'eos', name: 'Canon EOS', sys: 'Magic Lantern', status: 'stable',
    statusText: T('Stable', 'พร้อมใช้'), release: CFG.eos.fallback, releaseKind: T('release', 'release'),
    repo: GH(CFG.eos.repo), public: true,
    sim: 'wasm',
    blurb: T('DSLRs and the EOS M that run Magic Lantern. The film OS runs in your browser, the same code as on the camera.',
             'DSLR และ EOS M ที่รัน Magic Lantern ได้ มีตัวจำลองกล้องเล่นบนเบราว์เซอร์ ใช้โค้ดเดียวกับในกล้อง'),
  },
  pshot: {
    key: 'pshot', name: 'Canon PowerShot', sys: 'CHDK', status: 'stable',
    statusText: T('Ready on G7 X Mark II, G7 X, G16, G15', 'G7 X Mark II, G7 X, G16, G15 พร้อมใช้'), release: CFG.chdk.full.version,
    releaseKind: T('other PowerShots: Beta', 'PowerShot รุ่นอื่นเป็น Beta'),
    repo: GH(CFG.chdk.repo), public: true,
    sim: 'pshot',
    blurb: T('Turn the camera on, press one button, and M-Film is there, with all 79 films. The G7 X Mark II is ready, with touch and four looks; the G7 X, G16 and G15 work too, with their buttons. Six other PowerShots have the same M-Film as a beta, for testers.',
             'เปิดกล้อง กดปุ่มเดียวก็เข้า M-Film มีฟิล์มครบ 79 แบบ G7 X Mark II พร้อมใช้แล้ว ใช้ทัชสกรีนได้และมีหน้าตา 4 แบบ G7 X, G16 และ G15 ก็ใช้ได้แล้วด้วยปุ่มกด ส่วน PowerShot อีก 6 รุ่นได้ M-Film ตัวเดียวกันเป็น Beta สำหรับผู้ทดสอบ'),
  },
  sony: {
    key: 'sony', name: 'Sony', sys: 'PlayMemories Camera Apps', status: 'stable',
    statusText: T(`Ready on ${SONY_OK} bodies`, `พร้อมใช้ ${SONY_OK} รุ่น`), release: CFG.sony.version,
    releaseKind: T('release', 'release'),
    repo: GH(CFG.sony.release) + '/releases/tag/' + CFG.sony.tag, public: true,
    sim: 'sony',
    blurb: T(`An in-camera app for ${SONY_N} Sony bodies, with all 79 films. One-click installer for Windows and Mac. Used on a real a5000, a5100, a6000, a6300, a6500, a7 II, RX100 IV, NEX-5R and HX90V; the others are in beta.`,
             `แอปในกล้องสำหรับ Sony ${SONY_N} รุ่น ฟิล์มครบ 79 แบบ มีโปรแกรมติดตั้งคลิกเดียวทั้ง Windows และ Mac ใช้บนกล้องจริงแล้วทั้ง a5000, a5100, a6000, a6300, a6500, a7 II, RX100 IV, NEX-5R และ HX90V ส่วนรุ่นอื่นเป็น Beta`),
  },
};

/* PowerShot cameras: a zip for each, from CFG.chdk.full (full: true) or CFG.chdk.beta (psRel). As in the
   CHDK repo's docs/POWERSHOTS.md.
   k      CHDK's name of it, and the install page's &body=         file   its name in the zip's
   ok     the firmware somebody has loaded, shot and developed a roll with on a real one
   bad    tried on a real one, and what went wrong
   open   the button that opens M-Film                             alt    the one that opens CHDK's menu
   fi2    false: CHDK has no PS.FI2 (Firm Update) for it           fat16  starts from cards up to 2 GB only
   one    firmwares that share one build: the folder in the zip has all their names, CHDK's package the first */
const PSHOT = [
  { id: 'G7X2', k: 'g7x2', n: 'PowerShot G7 X Mark II', file: 'G7X-Mark-II', full: true, fw: '1.01a, 1.01b', one: ['1.01a 1.01b'], open: 'Wi-Fi', looks: ['Touchable', 'Classic', 'Dial', 'MLite'] },
  { id: 'G7X', k: 'g7x', n: 'PowerShot G7 X', file: 'G7X', full: true, ok: '1.00d', fw: '1.00b, 1.00c, 1.00d', open: 'Wi-Fi', fi2: false, looks: ['Classic', 'MLite'] },
  { id: 'G5X', k: 'g5x', n: 'PowerShot G5 X', file: 'G5X', fw: '1.00c, 1.01a, 1.01b, 1.01c, 1.01d, 1.01e, 1.10a', one: ['1.01b 1.01c', '1.01d 1.01e 1.10a'], open: 'Wi-Fi', alt: 'Wi-Fi', looks: ['Classic', 'MLite'] },
  { id: 'G16', k: 'g16', n: 'PowerShot G16', file: 'G16', full: true, ok: '1.01c', fw: '1.00h, 1.01a, 1.01b, 1.01c', open: 'S', fi2: false, looks: ['Classic', 'MLite'] },
  { id: 'G15', k: 'g15', n: 'PowerShot G15', file: 'G15', full: true, ok: '1.00b', fw: '1.00b, 1.00e', open: 'S', alt: 'S', looks: ['MLite', 'Classic'] },
  { id: 'S110', k: 's110', n: 'PowerShot S110', file: 'S110', bad: T('On one S110, 0.1.3 opened but the develop stopped with “Not enough memory”. Since 0.1.4 M-Film gets by with less memory, which no real S110 has confirmed yet. The RAW files stay as they are.', '0.1.3 เปิดบน S110 เครื่องหนึ่งได้ แต่ล้างรูปแล้วขึ้น “Not enough memory” (แรมไม่พอ) ตั้งแต่ 0.1.4 ใช้แรมน้อยลง แต่ยังไม่มีใครยืนยันบน S110 จริง ไฟล์ RAW ไม่เสียหาย'), fw: '1.01b, 1.02b, 1.03a', open: 'RING FUNC.', alt: 'Playback', looks: ['MLite', 'Classic'] },
  { id: 'G1X', k: 'g1x', n: 'PowerShot G1 X', file: 'G1X', fw: '1.00e, 1.00f, 1.00g, 1.01a', open: 'S', alt: 'S', looks: ['MLite', 'Classic'] },
  { id: 'SX50', k: 'sx50hs', n: 'PowerShot SX50 HS', file: 'SX50-HS', fw: '1.00b, 1.00c', open: 'S', alt: 'S', looks: ['MLite', 'Classic'] },
  { id: 'G12', k: 'g12', n: 'PowerShot G12', file: 'G12', fw: '1.00c, 1.00e, 1.00f, 1.00g', open: 'S', alt: 'S', fat16: true, looks: ['MLite', 'Classic'] },
  { id: 'S95', k: 's95', n: 'PowerShot S95', file: 'S95', fw: '1.00e, 1.00h, 1.00i, 1.00k', open: 'S', alt: 'S', fat16: true, looks: ['MLite', 'Classic'] },
];
const psRel = c => c.full ? CFG.chdk.full : CFG.chdk.beta;
const psSt = c => c.full ? 'stable' : c.bad ? 'issues' : 'beta';
const psShort = c => c.n.replace('PowerShot ', '');
const psBuild = (c, fw) => (c.one || []).find(l => l.split(' ').includes(fw)) || fw;
const SONY_FILMS = CFG.sony.films === 'all' ? FILMS.length : CFG.sony.films.length;
const SHELF_TH = { 'Colour negative': 'ฟิล์มสีเนกาทีฟ', 'Slide and cross-processed': 'สไลด์และ cross-process', 'Black and white': 'ขาวดำ', 'Cinema': 'ฟิล์มภาพยนตร์' };
/* Bangkok set: Mark's photos developed through the real M-Film v0.2.7 colour tables
   (mfilm-photo-library/v027-developed-4x3). Order alternates day and night. The fallback when
   assets/data/photos.json (all 79 films) does not load. */
const BKK = ['c200', 'xtra400', 'e100', 'vision500t', 'vision250d', 'portra800p2', 'ultramax400', 'vision50d', 'verita200d', 'portra800p1'];
/* assets/data/photos.json (scripts/develop-web-photos.py), when it is there: a Bangkok frame for each
   film it lists, developed through the real colour tables, and the compare-slider set. Loaded before the page draws. */
let PHOTOS = null;
const isBkk = k => !!(PHOTOS && PHOTOS.films && PHOTOS.films[k]) || BKK.includes(k);
const photo = (k, small) => {
  const p = PHOTOS && PHOTOS.films && PHOTOS.films[k];
  if (p) return small ? p.small : p.src;
  return `${IMG}bkk/${k}${small ? '-s' : ''}.jpg`;   // where the script writes every film
};
const ICON = {
  menu: '<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" aria-hidden="true"><path d="M4 7h16M4 12h16M4 17h16"/></svg>',
  close: '<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" aria-hidden="true"><path d="M6 6l12 12M18 6L6 18"/></svg>',
  pause: '<svg viewBox="0 0 24 24" fill="currentColor" aria-hidden="true"><rect x="6" y="5" width="4" height="14" rx="1"/><rect x="14" y="5" width="4" height="14" rx="1"/></svg>',
  play: '<svg viewBox="0 0 24 24" fill="currentColor" aria-hidden="true"><path d="M7 5v14l12-7z"/></svg>',
};

/* Back photos of the EOS bodies (view and screen glass in px, from site/js/bodies.js) */
const BACKS = {
  eosm: [[1400, 905], [178, 238, 795, 531]], '100d': [[1400, 1202], [118, 572, 775, 522]],
  '1100d': [[1400, 1172], [149, 583, 628, 452]], '500d': [[1400, 1200], [113, 612, 680, 514]],
  '550d': [[1400, 1162], [116, 579, 698, 469]], '600d': [[1400, 1110], [195, 513, 702, 484]],
  '650d': [[1400, 1130], [217, 527, 697, 453]], '700d': [[1400, 1126], [219, 525, 694, 454]],
  '60d': [[1400, 1124], [177, 552, 639, 436]], '70d': [[1400, 1138], [199, 543, 669, 458]],
  '6d': [[1400, 1155], [185, 532, 659, 463]], '5d3': [[1400, 1191], [207, 586, 629, 430]],
  '1200d': [[1400, 1092], [182, 484, 662, 489]], '1300d': [[1400, 1100], [150, 493, 665, 490]],
  '5d2': [[1400, 1126], [213, 547, 550, 410]], '50d': [[1400, 1179], [129, 542, 613, 450]],
};
/* the EOS M2 is shown on the EOS M's photo: the bodies are alike */
const backOf = id => { const k = id.split('.')[0].toLowerCase().replace('eosm2', 'eosm'); return BACKS[k] ? k : null; };
/* Back photos of the PowerShots (view and screen, from assets/sim/ps/bodies.js) */
const PSHOT_BACKS = {
  g7x2: [[1400, 871], [182, 247, 810, 542]], g7x: [[1400, 884], [198, 261, 811, 545]],
  g5x: [[1400, 1019], [237, 446, 742, 495]], g16: [[1400, 1074], [121, 400, 774, 576]],
  g15: [[1400, 1084], [137, 408, 790, 581]], s110: [[1400, 946], [79, 194, 892, 689]],
  g1x: [[1400, 995], [214, 393, 734, 531]], sx50hs: [[1400, 1101], [205, 519, 670, 500]],
  g12: [[1400, 1043], [216, 447, 716, 525]], s95: [[1400, 902], [91, 192, 847, 637]],
};
/* The Sony bodies on the Try page (from assets/sim/sony/bodies.js): model, name, its line in config.js's models,
   the back photo, its size and where the LCD is on it */
const SONY_SIM = [
  ['ILCE-5000', 'a5000', 'ILCE-5000', 'a5000', [2720, 1530], [375, 531, 1374, 774]],
  ['ILCE-5100', 'a5100', 'ILCE-5100', 'a5100', [2720, 1530], [261, 495, 1524, 878]],
  ['ILCE-6000', 'a6000', 'ILCE-6000', 'a6000', [2720, 1530], [472, 626, 1105, 625]],
  ['ILCE-6300', 'a6300', 'ILCE-6300', 'a6300', [2720, 1530], [346, 591, 1304, 743]],
  ['ILCE-6500', 'a6500', 'ILCE-6500', 'a6500', [2720, 1530], [366, 586, 1282, 736]],
  ['ILCE-7', 'a7', 'ILCE-7', 'a7', [1600, 1140], [260, 510, 717, 541]],
  ['ILCE-7R', 'a7R', 'ILCE-7', 'a7', [1600, 1140], [260, 510, 717, 541]],
  ['ILCE-7S', 'a7S', 'ILCE-7', 'a7', [1600, 1140], [260, 510, 717, 541]],
  ['ILCE-7M2', 'a7 II', 'ILCE-7M2', 'a7m2', [1600, 1123], [222, 495, 691, 521]],
  ['ILCE-7RM2', 'a7R II', 'ILCE-7', 'a7m2', [1600, 1123], [222, 495, 691, 521]],
  ['ILCE-7SM2', 'a7S II', 'ILCE-7', 'a7m2', [1600, 1123], [222, 495, 691, 521]],
  ['DSC-RX100M3', 'RX100 III', 'DSC-RX100M3', 'rx100m3', [1600, 929], [137, 136, 942, 709]],
  ['DSC-RX100M4', 'RX100 IV', 'DSC-RX100M4', 'rx100m3', [1600, 929], [137, 136, 942, 709]],
  ['DSC-RX100M5', 'RX100 V', 'DSC-RX100M3', 'rx100m5', [1600, 922], [147, 134, 940, 704]],
  ['DSC-RX10M2', 'RX10 II', 'DSC-RX100M3', 'rx10m2', [1600, 1061], [240, 449, 714, 534]],
  ['DSC-RX10M3', 'RX10 III', 'DSC-RX100M3', 'rx10m3', [1600, 1117], [241, 481, 712, 534]],
  ['DSC-RX1RM2', 'RX1R II', 'DSC-RX100M3', 'rx1rm2', [1600, 1118], [235, 454, 777, 583]],
  ['NEX-5R', 'NEX-5R', 'NEX-5R', 'nex5r', [1600, 835], [178, 204, 897, 505]],
  ['NEX-5T', 'NEX-5T', 'NEX-5T', 'nex5t', [1600, 837], [184, 211, 884, 495]],
  ['NEX-6', 'NEX-6', 'NEX-6', 'nex6', [1600, 858], [245, 326, 810, 459]],
  ['DSC-HX60V', 'HX60V', 'DSC-HX60', 'hx60', [1600, 963], [218, 212, 899, 656]],
  ['DSC-HX90V', 'HX90V', 'DSC-HX90V', 'hx90', [1600, 970], [170, 152, 954, 704]],
  ['DSC-HX400V', 'HX400V', 'DSC-HX60', 'hx400', [1600, 1190], [167, 497, 765, 566]],
  ['DSC-WX500', 'WX500', 'DSC-HX60', 'wx500', [1600, 958], [169, 151, 955, 697]],
];

const ST = {
  working: ['stable', T('Working', 'ใช้ได้')], issues: ['issues', T('Issues', 'มีปัญหาที่รู้')],
  testing: ['alpha', T('Testing', 'รอทดสอบ')], alpha: ['alpha', T('Alpha', 'Alpha')],
  stable: ['stable', T('Stable', 'พร้อมใช้')], dev: ['dev', T('In development', 'กำลังพัฒนา')],
  beta: ['alpha', T('Beta', 'Beta')],
};
const stMark = (k, text) => `<span class="st ${ST[k][0]}"><i></i>${text ?? ST[k][1]}</span>`;
const famMark = f => `<span class="st ${f.status}"><i></i>${f.statusText}</span>`;

/* ---------- language ---------- */
function setLang(l) {
  document.documentElement.dataset.lang = l;
  document.documentElement.lang = l;
  store.set('mf-lang', l);
  const b = $('.lang'); if (b) b.textContent = l === 'th' ? 'EN' : 'TH';
}

/* ---------- header / footer ---------- */
const PAGES = [
  ['index.html', 'home', T('Home', 'หน้าแรก')],
  ['try.html', 'try', T('Try a camera', 'ลองเล่นกล้อง')],
  ['films.html', 'films', T('Films', 'ฟิล์ม')],
  ['cameras.html', 'cameras', T('Cameras', 'กล้อง')],
  ['install.html', 'install', T('Install', 'ติดตั้ง')],
  ['darkrooms.html', 'darkrooms', 'Darkrooms'],
  ['faq.html', 'faq', T('FAQ & Download', 'คำถาม & ดาวน์โหลด')],
];
function chrome() {
  const page = document.body.dataset.page;
  const idx = PAGES.findIndex(p => p[1] === page || (page === 'film' && p[1] === 'films'));
  const n = String(idx + 1).padStart(2, '0');
  const hdr = document.createElement('header');
  hdr.className = 'top';
  hdr.innerHTML = `<div class="wrap">
    <a class="brand" href="index.html"><img src="${IMG}mfilm.png" alt=""> M·FILM</a>
    <span class="counter tnum" title="Frame"><b>${n}</b> / ${String(PAGES.length).padStart(2, '0')}</span>
    <nav class="nav" id="nav">
      ${PAGES.slice(1).map(p => `<a href="${p[0]}" ${p[1] === page || (page === 'film' && p[1] === 'films') ? 'aria-current="page"' : ''}>${p[2]}</a>`).join('')}
      <button class="lang" type="button" aria-label="ภาษาไทย / English">TH</button>
      <a class="btn sm" href="faq.html#download">${T('Download', 'ดาวน์โหลด')}</a>
    </nav>
    <button class="menu-btn" type="button" aria-label="Menu" aria-controls="nav" aria-expanded="false">${ICON.menu}</button>
  </div>`;
  document.body.prepend(hdr);
  /* skip link: first stop for keyboard users */
  const main = $('main'); if (main) { main.id = main.id || 'main'; main.tabIndex = -1; }
  hdr.insertAdjacentHTML('beforebegin', `<a class="skip" href="#${main ? main.id : 'main'}">${T('Skip to content', 'ข้ามไปที่เนื้อหา')}</a>`);
  const mb = $('.menu-btn'), nav = $('#nav');
  const setMenu = open => { nav.classList.toggle('open', open); mb.setAttribute('aria-expanded', open); mb.innerHTML = open ? ICON.close : ICON.menu; };
  mb.onclick = () => setMenu(!nav.classList.contains('open'));
  addEventListener('keydown', e => { if (e.key === 'Escape' && nav.classList.contains('open')) { setMenu(false); mb.focus(); } });

  const ft = document.createElement('footer');
  ft.innerHTML = `<div class="wrap"><div class="foot">
    <div><a class="brand" href="index.html"><img src="${IMG}mfilm.png" alt="" style="width:24px;height:24px"> M·FILM</a>
      <p style="margin-top:12px">${T('Your camera, shot like film.', 'กล้องของคุณ ถ่ายแบบฟิล์ม')}</p></div>
    <div><b>${T('Cameras', 'กล้อง')}</b>${Object.values(FAMILIES).map(f => `<a href="cameras.html#${f.key}">${f.name}</a>`).join('')}</div>
    <div><b>${T('Project', 'โปรเจกต์')}</b>
      <a href="${FAMILIES.eos.repo}">GitHub · EOS</a><a href="${FAMILIES.pshot.repo}">GitHub · PowerShot</a>
      <a href="${GH(CFG.darkrooms.repo)}">GitHub · Darkrooms</a>
      <a href="${FAMILIES.eos.repo}/blob/main/TESTING.md">${T('Test a camera', 'ช่วยทดสอบกล้อง')}</a></div>
    <div><b>${T('Follow', 'ติดตาม')}</b><a href="${CFG.site.instagram}">Instagram</a>
      <a href="${CFG.site.threads}">Threads</a><a href="${CFG.site.x}">X</a></div>
  </div>
  <p class="foot-small">M-Film by HNGSeries · GPL · ${T('Built on Magic Lantern and CHDK. Not affiliated with Canon or Sony.', 'สร้างบน Magic Lantern และ CHDK ไม่มีส่วนเกี่ยวข้องกับ Canon หรือ Sony')}</p></div>`;
  document.body.append(ft);

  $('.lang').onclick = () => setLang(document.documentElement.dataset.lang === 'th' ? 'en' : 'th');
}

/* ---------- develop + reveal on scroll ---------- */
function watch() {
  const io = new IntersectionObserver(es => es.forEach(e => {
    if (e.isIntersecting) { e.target.classList.add('in'); io.unobserve(e.target); }
  }), { threshold: .15 });
  $$('.rv, .develop').forEach(el => io.observe(el));
}
function redevelop(img, src) {
  img.classList.remove('in'); img.classList.add('develop');
  img.onload = () => requestAnimationFrame(() => requestAnimationFrame(() => img.classList.add('in')));
  img.src = src;
}

/* ---------- film strip (hero) ---------- */
function strip(el) {
  const item = (f, dup) => `<a href="film.html?f=${f.k}" ${dup ? 'tabindex="-1" aria-hidden="true"' : ''}><img src="${photo(f.k, true)}" alt="" loading="lazy"><span>${f.n}</span></a>`;
  const fs = BKK.map(k => FILMS.find(f => f.k === k));
  el.innerHTML = `<div class="strip-track">${fs.map(f => item(f)).join('')}${fs.map(f => item(f, true)).join('')}</div>
    <button class="strip-ctl" type="button" aria-label="${document.documentElement.lang === 'en' ? 'Pause the film strip' : 'หยุดแถบฟิล์ม'}">${ICON.pause}</button>`;
  const b = $('.strip-ctl', el);
  b.onclick = () => { const p = el.classList.toggle('paused'); b.innerHTML = p ? ICON.play : ICON.pause; b.setAttribute('aria-label', p ? 'Play / เล่นต่อ' : 'Pause / หยุด'); };
  b.setAttribute('aria-label', 'Pause / หยุด');
  if (matchMedia('(prefers-reduced-motion: reduce)').matches) b.hidden = true;
}

/* ---------- the stage: one camera, its screen, and what the screen can honestly show ---------- */
function modelsOf(fam) {
  if (fam === 'eos') return EOS.map(c => ({ id: c.id, n: c.n.replace(/^Canon /, ''), st: c.st, fw: c.fw }));
  if (fam === 'pshot') return PSHOT.map(c => ({ id: c.id, n: c.n, st: psSt(c) }));
  return SONY_SIM.map(([id, n, of]) => ({ id, n, st: SONY.find(c => c.id === of).st }));
}

/* the playable cameras: the real film OS of the Canon EOS cameras (assets/sim/embed.js) and of the PowerShots
   (assets/sim/ps/embed.js), and the M-Film Sony app's screens (assets/sim/sony/embed.js). One per stage, put in when the stage is on screen (lazy) or at
   once, and taken out when the visitor picks another body or family */
const SIMS = { wasm: '../sim/embed.js?v=35', pshot: '../sim/ps/embed.js?v=35', sony: '../sim/sony/embed.js?v=37' };
const simModules = {};
const loadSim = kind => simModules[kind] || (simModules[kind] = import(SIMS[kind]));
function unmountSim(host) {
  host._simToken = null;
  if (host._io) { host._io.disconnect(); host._io = null; }
  if (host._sim) { host._sim.destroy(); host._sim = null; }
}
function mountSim(host, kind, platform, opts) {
  if (host._sim && host._sim.platform === platform) return true;
  if (host._simToken && host._simPlatform === platform) return true;   // already on its way
  unmountSim(host);
  const token = host._simToken = {};
  host._simPlatform = platform;
  const under = host.nextElementSibling && host.nextElementSibling.classList.contains('cam-under') ? host.nextElementSibling : null;
  const go = () => loadSim(kind).then(m => {
    if (host._simToken !== token) return;
    host._sim = m.mount(host, { platform, under, onStep: opts.onStep });
    host._sim.platform = platform;
  }).catch(e => {
    console.error(e);
    const note = under && $('.mode-note', under);
    if (note) note.innerHTML = `<span class="dot-still"></span>${T('The camera could not load here. Try a newer browser.', 'โหลดกล้องไม่ได้ ลองเบราว์เซอร์ที่ใหม่กว่า')}`;
  });
  if (opts.lazy && 'IntersectionObserver' in window) {
    host._io = new IntersectionObserver(es => { if (es.some(e => e.isIntersecting)) { host._io.disconnect(); host._io = null; go(); } }, { rootMargin: '200px 0px' });
    host._io.observe(host);
    return false;
  }
  go();
  return false;
}

function renderStage(host, fam, modelId, opts = {}) {
  const F = FAMILIES[fam];
  const ps = fam === 'pshot' && PSHOT.find(c => c.id === modelId).k;
  if (mountSim(host, F.sim, ps || modelId, opts)) return;   // this body is already there
  // until the camera module is in (or the stage scrolls into view), the back photo stands in for it
  const [src, [W, H], [sx, sy, sw, sh]] = ps ? [`pshot-backs/${ps}`, ...PSHOT_BACKS[ps]]
    : fam === 'sony' ? (([, , , back, size, lcd]) => [`sony-backs/${back}`, size, lcd])(SONY_SIM.find(c => c[0] === modelId))
    : [`backs/${backOf(modelId)}`, ...BACKS[backOf(modelId)]];
  const pos = `left:${sx / W * 100}%;top:${sy / H * 100}%;width:${sw / W * 100}%;height:${sh / H * 100}%`;
  host.innerHTML = `<div class="cam-frame swap" style="--ar:${W}/${H};--arn:${(W / H).toFixed(3)}"><img class="body" src="${IMG}${src}.webp" alt="">
    <div class="cam-screen boot" style="${pos}"><div style="color:var(--muted);font-size:14px">${fam === 'eos' ? T('Loading the film OS…', 'กำลังโหลด film OS…') : T('Loading M-Film…', 'กำลังโหลด M-Film…')}</div></div></div>`;
  const under = host.nextElementSibling;
  if (under && under.classList.contains('cam-under')) {
    under.querySelector('.mode-note').innerHTML = `<span class="dot-live"></span>${fam === 'sony' ? T('Playable: the app’s own screens', 'เล่นได้จริง: หน้าจอเดียวกับแอปในกล้อง') : T('Playable: the same code as on the camera', 'เล่นได้จริง: โค้ดเดียวกับในกล้อง')}`;
  }
}

/* ---------- home teaser + Try page share this controller ---------- */
function stageController(root, opts = {}) {
  const state = { fam: 'eos', model: store.get('mf-eos') || 'EOSM.202' };
  if (!EOS.some(c => c.id === state.model)) state.model = 'EOSM.202';
  const q = new URLSearchParams(location.search);
  if (opts.url && Object.hasOwn(FAMILIES, q.get('cam') || '')) {
    state.fam = q.get('cam');
    const ms = modelsOf(state.fam);
    state.model = ms.some(m => m.id === q.get('model')) ? q.get('model') : state.fam === 'eos' ? state.model : ms[0].id;
  }
  const tabs = $('.brand-tabs', root), stage = $('.stage-host', root), list = $('.model-list', root);
  tabs.innerHTML = Object.values(FAMILIES).map(f => `<button role="tab" data-fam="${f.key}">${f.name}${famMark(f)}</button>`).join('');
  function draw() {
    $$('button', tabs).forEach(b => b.setAttribute('aria-selected', b.dataset.fam === state.fam));
    if (state.fam === 'eos') store.set('mf-eos', state.model);
    renderStage(stage, state.fam, state.model, { lazy: !!opts.lazy, onStep: opts.onStep });
    if (list) list.innerHTML = modelsOf(state.fam).map(m => `<li><button data-id="${m.id}" aria-pressed="${m.id === state.model}"><span>${m.n}</span>${stMark(m.st, '')}</button></li>`).join('');
    const sel = $('select.model-select', root);
    if (sel) sel.innerHTML = modelsOf(state.fam).map(m => `<option value="${m.id}" ${m.id === state.model ? 'selected' : ''}>${m.n}</option>`).join('');
    if (opts.onChange) opts.onChange(state);
    if (opts.url) history.replaceState(null, '', `?cam=${state.fam}&model=${encodeURIComponent(state.model)}`);
  }
  const firstModel = fam => fam === 'eos' ? (EOS.some(c => c.id === store.get('mf-eos')) ? store.get('mf-eos') : 'EOSM.202') : modelsOf(fam)[0].id;
  tabs.onclick = e => { const b = e.target.closest('button'); if (!b || b.dataset.fam === state.fam) return; state.fam = b.dataset.fam; state.model = firstModel(state.fam); draw(); };
  if (list) list.onclick = e => { const b = e.target.closest('button'); if (!b) return; state.model = b.dataset.id; draw(); };
  const sel = $('select.model-select', root); if (sel) sel.onchange = () => { state.model = sel.value; draw(); };
  draw();
  return state;
}

/* ---------- PAGES ---------- */
const PAGE = {
  home() {
    strip($('#strip'));
    $('#mounts').innerHTML = Object.values(FAMILIES).map(f => `<a href="cameras.html#${f.key}"><span class="label">${f.sys}</span><b>${f.name}</b>${famMark(f)}</a>`).join('');
    stageController($('#teaser'), { lazy: true });
    // showcase
    const frame = $('#sc-img'), cap = $('#sc-cap');
    const list = $('#sc-list');
    const show = k => {
      const f = FILMS.find(x => x.k === k);
      redevelop(frame, photo(k));
      frame.alt = `${f.n}: Bangkok`;
      cap.innerHTML = `<b>${f.n}</b><span class="faint tnum">ISO ${f.iso} · ${f.p}</span>`;
      $$('button', list).forEach(b => b.setAttribute('aria-pressed', b.dataset.k === k));
    };
    list.innerHTML = BKK.map(k => { const f = FILMS.find(x => x.k === k); return `<li><button data-k="${k}"><img src="${photo(k, true)}" alt=""><span>${f.n}</span><span class="iso">${f.iso}</span></button></li>`; }).join('');
    /* auto-advance (WCAG 2.2.2): stops for good on any choice, pauses on hover/focus, and has its own button */
    const pb = $('#sc-play');
    let i = 0, auto = 0, stopped = matchMedia('(prefers-reduced-motion: reduce)').matches, held = false;
    const tick = () => { if (!held) show(BKK[i = (i + 1) % BKK.length]); };
    const run = on => { clearInterval(auto); auto = on ? setInterval(tick, 4200) : 0; pb.innerHTML = (on ? ICON.pause : ICON.play) + (on ? T('Pause', 'หยุดเลื่อน') : T('Play', 'เลื่อนอัตโนมัติ')); pb.setAttribute('aria-pressed', !on); };
    pb.onclick = () => { stopped = !!auto; run(!auto); };
    list.onclick = e => { const b = e.target.closest('button'); if (b) { i = BKK.indexOf(b.dataset.k); show(b.dataset.k); stopped = true; run(false); } };
    const sc = $('.showcase');
    sc.addEventListener('pointerenter', () => held = true); sc.addEventListener('pointerleave', () => held = false);
    sc.addEventListener('focusin', () => held = true); sc.addEventListener('focusout', () => held = false);
    show(BKK[0]); run(!stopped);
    $$('.n-films').forEach(e => e.textContent = FILMS.length);
    $('#fams').innerHTML = famCols();
    if ($('#new027')) $('#new027').innerHTML = whatsNew();
  },

  try() {
    const guide = $('#guide'), callout = $('#callout');
    /* the guide follows the camera: load → shoot → develop → prints */
    const STEP = { load: 0, shoot: 1, develop: 2, prints: 3, done: 3 };
    const onStep = s => { if (!(s in STEP)) return; $$('li', guide).forEach((li, j) => { li.classList.toggle('on', j === STEP[s]); li.classList.toggle('done', j < STEP[s] || s === 'done'); }); };
    stageController($('#try'), { url: true, onStep, onChange: s => {
      const F = FAMILIES[s.fam];
      $('#fam-name').textContent = F.name; $('#fam-sys').textContent = F.sys;
      $('#fam-st').innerHTML = famMark(F);
      $$('.sim-keys [data-keys]').forEach(e => { e.hidden = e.dataset.keys !== F.sim; });
      const ps = s.fam === 'pshot' && PSHOT.find(c => c.id === s.model);
      if (F.sim === 'wasm') guide.innerHTML = `
        <li class="on"><b>${T('Load a roll', 'ใส่ฟิล์ม')}</b>${T('Turn the dial along the shelf, SET to load.', 'หมุนปุ่มเลือกฟิล์มบนชั้น กด SET เพื่อใส่')}</li>
        <li><b>${T('Shoot the roll', 'ถ่ายให้หมดม้วน')}</b>${T('Shutter or Space. No picture comes up: that’s the point.', 'กดชัตเตอร์หรือ Space ไม่มีภาพขึ้นให้ดู นั่นคือความตั้งใจ')}</li>
        <li><b>${T('Develop it', 'ล้างฟิล์ม')}</b>${T('When the roll ends the camera asks. Watch the darkroom work.', 'หมดม้วนแล้วกล้องจะถาม ดูห้องมืดทำงาน')}</li>
        <li><b>${T('See the prints', 'ดูภาพที่ได้')}</b>${T('PLAY shows the contact sheet.', 'กด PLAY ดู contact sheet และทุกภาพ')}</li>`;
      else if (ps) guide.innerHTML = `
        <li class="on"><b>${T('Load a roll', 'ใส่ฟิล์ม')}</b>${ps.k === 'g7x2' ? T('Swipe or tap on the screen, or turn the dial; SET loads.', 'ปัดหรือแตะที่จอ หรือหมุนวงแหวน กด SET เพื่อใส่') : T('◄ ► or the dial picks a film, SET loads it.', 'กด ◄ ► หรือหมุนวงแหวนเลือกฟิล์ม กด SET เพื่อใส่')}</li>
        <li><b>${T('Shoot the roll', 'ถ่ายให้หมดม้วน')}</b>${T(`Shutter or Space, then SET winds on. ${ps.open} opens M-Film.`, `กดชัตเตอร์หรือ Space แล้วกด SET เพื่อขึ้นฟิล์ม ปุ่ม ${ps.open} เปิด M-Film`)}</li>
        <li><b>${T('Develop it', 'ล้างฟิล์ม')}</b>${T('When the roll ends the camera asks. Watch the darkroom work.', 'หมดม้วนแล้วกล้องจะถาม ดูห้องมืดทำงาน')}</li>
        <li><b>${T('See the prints', 'ดูภาพที่ได้')}</b>${T('PLAY shows the contact sheet.', 'กด PLAY ดู contact sheet และทุกภาพ')}</li>`;
      else guide.innerHTML = `
        <li class="on"><b>${T('Load a roll', 'ใส่ฟิล์ม')}</b>${T('◄ ► or the wheel picks a film on the shelf, ENTER loads it.', 'กด ◄ ► หรือหมุนวงล้อเลือกฟิล์มบนชั้น กด ENTER เพื่อใส่')}</li>
        <li><b>${T('Shoot the roll', 'ถ่ายให้หมดม้วน')}</b>${T('Shutter or Space. MOVIE changes the mode, MENU opens M-Film.', 'กดชัตเตอร์หรือ Space ปุ่ม MOVIE เปลี่ยนโหมด ปุ่ม MENU เปิด M-Film')}</li>
        <li><b>${T('Develop it', 'ล้างฟิล์ม')}</b>${T('Rewind the roll, then Darkroom on HOME. Watch the trays work.', 'กรอฟิล์มกลับ แล้วเข้า Darkroom ในหน้า HOME ดูห้องมืดทำงาน')}</li>
        <li><b>${T('See the prints', 'ดูภาพที่ได้')}</b>${T('Each frame in the film’s real colours. ENTER zooms.', 'ดูทุกภาพด้วยสีฟิล์มจริง กด ENTER เพื่อซูม')}</li>`;
      const raw = /^DSC-(HX|WX)/.test(s.model) ? 'JPEG' : 'RAW';       // bodies without RAW
      callout.innerHTML = `<b>${T('Playable now.', 'เล่นได้แล้ว')}</b> ` + (F.sim === 'wasm'
        ? T(`This is the real film OS (M-Film ${CFG.eos.fallback}) compiled to WebAssembly, running in your browser. Switch bodies to see where each camera keeps its buttons.`, `นี่คือ film OS ตัวจริง (M-Film ${CFG.eos.fallback}) ที่คอมไพล์เป็น WebAssembly ทำงานอยู่ในเบราว์เซอร์ของคุณ สลับรุ่นเพื่อดูตำแหน่งปุ่มของแต่ละกล้อง`)
        : ps
          ? T(`The real M-Film for the ${psShort(ps)}, compiled to WebAssembly and running in your browser, with the camera’s own looks: ${ps.looks.join(', ')} (Settings › Look).`, `นี่คือ M-Film ตัวจริงของ ${psShort(ps)} ที่คอมไพล์เป็น WebAssembly ทำงานอยู่ในเบราว์เซอร์ของคุณ มีหน้าตาให้เลือกเหมือนในกล้อง: ${ps.looks.join(', ')} (Settings › Look)`)
          : T(`The screens of M-Film Sony ${CFG.sony.version}, redrawn in your browser, on the back of each body. The prints use the films’ real colour tables on sample photos; the camera develops your own ${raw} files.`, `หน้าจอของ M-Film Sony ${CFG.sony.version} วาดใหม่ในเบราว์เซอร์ บนด้านหลังของกล้องแต่ละรุ่น รูปที่ล้างใช้ตารางสีฟิล์มจริงกับภาพตัวอย่าง ส่วนในกล้องจะล้าง ${raw} ของคุณเอง`))
        + ` <a class="link" href="install.html?cam=${F.key}${ps ? `&body=${ps.k}` : ''}">${T('Install →', 'ติดตั้ง →')}</a>`;
    } });
  },

  films() {
    const shelves = [...new Set(FILMS.map(f => f.s))];
    const tabs = $('#shelf-tabs'), grid = $('#lt'), q = $('#q');
    const th = SHELF_TH;
    let shelf = 'all';
    tabs.innerHTML = [`<button role="tab" data-s="all">${T('All', 'ทั้งหมด')}<span>${FILMS.length}</span></button>`]
      .concat(shelves.map(s => `<button role="tab" data-s="${s}">${T(s, th[s])}<span>${FILMS.filter(f => f.s === s).length}</span></button>`)).join('');
    const draw = () => {
      $$('button', tabs).forEach(b => b.setAttribute('aria-selected', b.dataset.s === shelf));
      const t = q.value.trim().toLowerCase();
      const list = FILMS.filter(f => (shelf === 'all' || f.s === shelf) && (!t || (f.n + f.d + f.iso + f.p).toLowerCase().includes(t)));
      grid.innerHTML = list.map(f => `<a href="film.html?f=${f.k}"><div class="ph"><img src="${photo(f.k, true)}" alt="" loading="lazy">${isBkk(f.k) ? `<span class="ph-tag">${T('Bangkok · v0.2.7', 'กรุงเทพฯ · v0.2.7')}</span>` : ''}</div>
        <div class="meta"><b>${f.n}</b><span class="iso">ISO ${f.iso}</span></div><div class="d">${f.p} · ${f.d}</div></a>`).join('') || `<p class="muted">${T('No film matches.', 'ไม่พบฟิล์มที่ค้นหา')}</p>`;
      $('#count').textContent = list.length;
    };
    tabs.onclick = e => { const b = e.target.closest('button'); if (b) { shelf = b.dataset.s; draw(); } };
    q.oninput = draw;
    $$('.n-films').forEach(e => e.textContent = FILMS.length);
    draw();
  },

  film() {
    const k = new URLSearchParams(location.search).get('f') || 'portra400';
    const i = Math.max(0, FILMS.findIndex(f => f.k === k)), f = FILMS[i];
    setMeta(`${f.n} film look · M-Film`,
      `${f.n}, ISO ${f.iso}, ${f.p}: ${f.d}. One of ${FILMS.length} film looks in M-Film for Canon and Sony cameras.`, `film.html?f=${f.k}`);
    $('#f-shelf').innerHTML = T(f.s, SHELF_TH[f.s]);
    $('#f-name').textContent = f.n; $('#f-desc').textContent = f.d;
    const other = f.s === 'Black and white' ? (f.k === 'trix400' ? 'hp5' : 'trix400') : (f.k === 'portra400' ? 'ektar100' : 'portra400');
    const a = $('#cmp-a'), b = $('#cmp-b'), sel = $('#cmp-sel');
    /* compare set (photos.json → compare): one RAW per scene, developed through every film, plus the
       plain digital version. Without it, each film's own frame. */
    const C = PHOTOS && PHOTOS.compare;
    const scenes = C ? Object.keys(C).filter(s => C[s] && C[s].films && C[s].films[f.k]) : [];
    const night = /\d+t$/.test(f.k) || ((PHOTOS && PHOTOS.films && PHOTOS.films[f.k]) || {}).time === 'night';
    let scene = scenes.includes(night ? 'night' : 'day') ? (night ? 'night' : 'day') : scenes[0];
    const nameOf = key => key === 'digital' ? (document.documentElement.lang === 'en' ? 'Digital (no film)' : 'ดิจิทัล (ไม่ใส่ฟิล์ม)') : FILMS.find(x => x.k === key).n;
    const srcOf = key => scene ? (key === 'digital' ? C[scene].digital : C[scene].films[key]) : photo(key);
    const fillSel = keep => {
      const keys = scene ? ['digital', ...FILMS.map(x => x.k).filter(x => x !== f.k && C[scene].films[x])] : FILMS.map(x => x.k).filter(x => x !== f.k);
      const pick = keys.includes(keep) ? keep : keys[0];
      sel.innerHTML = keys.map(x => `<option value="${x}" ${x === pick ? 'selected' : ''}>${nameOf(x)}</option>`).join('');
      a.src = srcOf(pick); b.src = srcOf(f.k);
    };
    $('#cmp').classList.toggle('c43', !!scene);
    fillSel(scene ? 'digital' : other);
    const sw = $('#cmp-scene');
    if (sw) {
      sw.hidden = scenes.length < 2;
      sw.innerHTML = scenes.map(s => `<button type="button" class="chip" data-scene="${s}" aria-pressed="${s === scene}">${s === 'night' ? T('Night', 'กลางคืน') : T('Day', 'กลางวัน')}</button>`).join('');
      sw.onclick = e => { const bt = e.target.closest('button'); if (!bt) return; scene = bt.dataset.scene; $$('button', sw).forEach(x => x.setAttribute('aria-pressed', x === bt)); fillSel(sel.value); setTags(); };
    }
    /* the film's own Bangkok frame sits above; the slider shows one shared scene so both sides match */
    const fp = $('#f-photo');
    if (fp) fp.innerHTML = isBkk(f.k)
      ? `<img src="${photo(f.k)}" alt="${f.n}: Bangkok" width="1600" height="1200"><figcaption>${T('Bangkok, developed through the real M-Film colour table for this film.', 'กรุงเทพฯ ล้างผ่านตารางสีจริงของฟิล์มนี้ใน M-Film')}</figcaption>`
      : '';
    if (fp) fp.hidden = !isBkk(f.k);
    $('#cmp-cap').innerHTML = scene
      ? T('One RAW frame from Bangkok, developed through each film’s real M-Film colour table. “Digital” is the same RAW with no film.', 'ภาพ RAW เดียวกันจากกรุงเทพฯ ล้างผ่านตารางสีจริงของแต่ละฟิล์มใน M-Film ส่วน “ดิจิทัล” คือ RAW เดียวกันที่ไม่ใส่ฟิล์ม')
      : T('Two films, each on its own Bangkok frame.', 'ฟิล์มสองแบบ แต่ละแบบบนภาพกรุงเทพฯ ของตัวเอง');
    const cmp = $('#cmp');
    const setTags = () => { $('#tag-a').textContent = nameOf(sel.value); $('#tag-b').textContent = f.n; const v = parseFloat(cmp.style.getPropertyValue('--x')) || 50; cmp.setAttribute('aria-valuenow', Math.round(v)); cmp.setAttribute('aria-valuetext', `${Math.round(v)}% ${f.n}`); };
    sel.onchange = () => { a.src = srcOf(sel.value); setTags(); }; setTags();
    /* slider: drag, or keyboard (arrows, Home/End); announced as a slider */
    const setX = x => { x = Math.min(100, Math.max(0, x)); cmp.style.setProperty('--x', x + '%'); cmp.setAttribute('aria-valuenow', Math.round(x)); cmp.setAttribute('aria-valuetext', `${Math.round(x)}% ${f.n}`); };
    const move = e => { const r = cmp.getBoundingClientRect(); setX((e.clientX - r.left) / r.width * 100); };
    cmp.onpointerdown = e => { cmp.setPointerCapture(e.pointerId); move(e); cmp.onpointermove = move; };
    cmp.onpointerup = cmp.onpointercancel = () => { cmp.onpointermove = null; };
    Object.assign(cmp, { tabIndex: 0 });
    cmp.setAttribute('role', 'slider'); cmp.setAttribute('aria-valuemin', 0); cmp.setAttribute('aria-valuemax', 100);
    cmp.setAttribute('aria-label', document.documentElement.lang === 'en' ? 'Compare two films' : 'เลื่อนเทียบฟิล์มสองแบบ');
    cmp.onkeydown = e => { const cur = parseFloat(cmp.style.getPropertyValue('--x')) || 50;
      const k = { ArrowLeft: cur - 5, ArrowDown: cur - 5, ArrowRight: cur + 5, ArrowUp: cur + 5, Home: 0, End: 100 }[e.key];
      if (k !== undefined) { e.preventDefault(); setX(k); } };
    setX(50);
    const yes = T('Yes', 'มี'), tbc = T('To be confirmed', 'รอยืนยัน');
    $('#spec').innerHTML = [
      ['ISO', f.iso], [T('Process', 'กระบวนการล้าง'), f.p], [T('Shelf', 'ชั้น'), T(f.s, SHELF_TH[f.s])], [T('Look', 'ที่มาของโทน'), f.st || '—'],
      ['Canon EOS', yes], ['Canon PowerShot', yes],
      ['Sony', CFG.sony.films === 'all' || CFG.sony.films.includes(f.k)
        ? T(`Yes · ${CFG.sony.version}`, `มี · ${CFG.sony.version}`) : tbc],
    ].map(([d, v]) => `<div><dt>${d}</dt><dd>${v}</dd></div>`).join('');
    const prev = FILMS[(i - 1 + FILMS.length) % FILMS.length], next = FILMS[(i + 1) % FILMS.length];
    $('#pn').innerHTML = `<a href="film.html?f=${prev.k}">← ${prev.n}</a><span class="faint tnum">${i + 1} / ${FILMS.length}</span><a href="film.html?f=${next.k}">${next.n} →</a>`;
    $('#more').innerHTML = FILMS.filter(x => x.s === f.s && x.k !== f.k).slice(0, 4).map(x => `<a href="film.html?f=${x.k}"><div class="ph"><img src="${photo(x.k, true)}" alt="" loading="lazy">${isBkk(x.k) ? `<span class="ph-tag">${T('Bangkok · v0.2.7', 'กรุงเทพฯ · v0.2.7')}</span>` : ''}</div><div class="meta"><b>${x.n}</b><span class="iso">ISO ${x.iso}</span></div></a>`).join('');
  },

  cameras() {
    const counts = s => EOS.filter(c => c.st === s).length;
    $('#eos-sum').innerHTML = `${stMark('working')} <span class="tnum faint">${counts('working')}</span> &nbsp; ${stMark('issues')} <span class="tnum faint">${counts('issues')}</span> &nbsp; ${stMark('testing')} <span class="tnum faint">${counts('testing')}</span>`;
    $('#eos-rows').innerHTML = EOS.map(c => {
      const b = backOf(c.id);
      return `<tr><td>${b ? `<img class="thumb" src="${IMG}backs/${b}.webp" alt="" loading="lazy">` : ''}</td><td><b>${c.n.replace(/^Canon /, '')}</b></td>
        <td class="fw hide-s">${c.fw}</td><td>${stMark(c.st)}</td>
        <td><details class="nd"><summary>${T('Notes', 'หมายเหตุ')}</summary><p><span class="en">${md(c.note)}</span><span class="th">${md(c.noteth || c.note)}</span></p></details></td>
        <td><a class="link" href="try.html?cam=eos&model=${encodeURIComponent(c.id)}">${T('Try', 'ลอง')}</a></td></tr>`;
    }).join('');
    $('#eos-later').innerHTML = `${T('Not yet (Magic Lantern itself is experimental there):', 'ยังไม่รองรับ (Magic Lantern บนรุ่นเหล่านี้ยังเป็นรุ่นทดลอง):')} ${(window.MF_EOS_LATER || []).map(n => n.replace(/^Canon /, '')).join(' · ')}`;
    $('#ps-rows').innerHTML = PSHOT.map(c => `<tr><td><b>${c.n}</b></td><td class="fw hide-s">${c.fw}</td><td>${psRel(c).version}</td>
      <td>${stMark(psSt(c))}<br><span class="faint small">${c.looks.join(', ')}</span></td>
      <td><a class="link" href="try.html?cam=pshot&model=${c.id}">${T('Try', 'ลอง')}</a> · <a class="link" href="install.html?cam=pshot&body=${c.k}">${T('Install', 'ติดตั้ง')}</a></td></tr>`).join('');
    $('#sony-rows').innerHTML = SONY.map(m => `<tr><td><b>${m.n}</b></td><td class="muted">${T(m.note[0], m.note[1])}</td><td>${stMark(m.st)}</td></tr>`).join('');
    $('#fams').innerHTML = famCols(true);
    if ($('#eos-new')) $('#eos-new').innerHTML = whatsNew();
    // sticky family nav follows the scroll
    const links = $$('.fam-nav a');
    const io = new IntersectionObserver(es => es.forEach(e => { if (e.isIntersecting) links.forEach(a => a.classList.toggle('on', a.hash === '#' + e.target.id)); }), { rootMargin: '-40% 0px -55% 0px' });
    $$('.fam-sec').forEach(s => io.observe(s));
  },

  install() {
    const pick = $('#pick3'), out = $('#wizard'), eosGuide = $('#eos-guide');
    const q = new URLSearchParams(location.search);
    /* ?cam=<family>; ?camera=<EOS body> is the old install page's link: the Canon EOS guide (#eos-guide,
       assets/eos/install.js, which keeps its step in #s1 … #s7). The PowerShot step is &step=<n>, of the steps
       of the camera &body=<PSHOT's k>; without one it asks which. &fw=1.01b is the firmware a photo told (fwCheck). */
    let fam = Object.hasOwn(FAMILIES, q.get('cam') || '') ? q.get('cam') : q.get('camera') ? 'eos' : null;
    let body = PSHOT.some(c => c.k === q.get('body')) ? q.get('body') : null;
    let step = Math.max(0, (parseInt(q.get('step'), 10) || (body ? 2 : 1)) - 1);
    /* what the last photo said: { make, model, fw }, null for a file that is no photo, undefined for none yet */
    let photo = psHas(body, q.get('fw')) ? { make: 'Canon', model: 'Canon ' + PSHOT.find(c => c.k === body).n, fw: q.get('fw') } : undefined;
    const photoFw = () => { const c = photo && psOf(photo); return c && c.k === body && psHas(c.k, photo.fw) ? photo.fw : null; };
    const url = () => {
      const p = new URLSearchParams(location.search);
      p.set('cam', fam);
      if (fam === 'pshot' || fam === 'sony') p.set('step', step + 1); else p.delete('step');
      if (fam === 'pshot' && body) p.set('body', body); else p.delete('body');
      if (fam === 'pshot' && photoFw()) p.set('fw', photoFw()); else p.delete('fw');
      if (fam !== 'eos') p.delete('camera');
      history.replaceState(null, '', '?' + p + (fam === 'eos' ? location.hash : ''));
    };
    pick.innerHTML = Object.values(FAMILIES).map(f => `<button data-fam="${f.key}" aria-pressed="${f.key === fam}">
      <span class="label">${f.sys}</span><b>${f.name}</b>${famMark(f)}<span class="meta tnum">${f.release} · ${f.releaseKind}</span></button>`).join('');
    pick.onclick = e => {
      const b = e.target.closest('button'); if (!b) return;
      fam = b.dataset.fam; step = 0; url(); draw(true);
      (fam === 'eos' ? eosGuide : out).scrollIntoView({ behavior: matchMedia('(prefers-reduced-motion: reduce)').matches ? 'auto' : 'smooth', block: 'start' });
    };
    function draw(anim) {
      $$('button', pick).forEach(b => b.setAttribute('aria-pressed', b.dataset.fam === fam));
      if (fam) setMeta(`Install M-Film on ${fam === 'sony' ? 'Sony a5000, a6000 and more' : FAMILIES[fam].name} · M-Film`,
        `How to install M-Film, the film camera interface, on ${fam === 'sony' ? 'the Sony a5000, a6000, a5100, a6300, a6500, a7, RX100 and more' : FAMILIES[fam].name} (${FAMILIES[fam].sys}), step by step.`,
        `install.html?cam=${fam}`);
      eosGuide.hidden = fam !== 'eos';
      out.hidden = fam === 'eos';
      if (fam === 'eos') { out.innerHTML = ''; return; }
      if (!fam) { out.innerHTML = `<p class="muted" style="padding:40px 0">${T('Choose your camera family above: each has its own steps.', 'เลือกตระกูลกล้องด้านบนก่อน แต่ละแบบมีขั้นตอนของตัวเอง')}</p>`; return; }
      const steps = fam === 'sony' ? sonySteps() : psSteps(body, photoFw()), ask = fam === 'pshot' && !body;
      step = Math.min(step, steps.length - 1);
      out.innerHTML = `<div class="ig">
        <div class="ig-bar"><span class="tnum faint">${T('Step', 'ขั้นที่')} <b style="color:var(--ink)">${step + 1}</b>${ask ? '' : ` / ${steps.length}`}</span>
          <div class="ig-segs">${ask ? '' : steps.map((_, j) => `<i class="${j <= step ? 'on' : ''}"></i>`).join('')}</div>
          <div style="display:flex;gap:8px"><button class="btn ghost sm" data-go="-1" ${step === 0 ? 'disabled' : ''}>←</button><button class="btn sm" data-go="1" ${step === steps.length - 1 ? 'disabled' : ''} id="next">${T('Next', 'ถัดไป')} →</button></div></div>
        <section class="ig-step ${anim ? 'anim' : ''}"><div class="n">${step + 1}</div>${steps[step]}</section></div>`;
      $$('[data-go]', out).forEach(b => b.onclick = () => { step += +b.dataset.go; url(); draw(true); });
      const choose = r => $$('[data-body]', r).forEach(b => b.onclick = () => { body = b.dataset.body; step = 1; url(); draw(true); });
      choose(out);
      const box = $('#fwc', out);
      if (box) {
        const say = $('.fwc-out', box), input = $('input', box);
        const tell = () => { say.innerHTML = photo === undefined ? '' : fwSays(photo, body); choose(say); };
        const look = async file => {
          if (!file) return;
          try { photo = await window.MF_photoFirmware(file); } catch { photo = null; }
          input.value = '';                         // the same file can be chosen again
          url(); tell();
        };
        input.onchange = () => look(input.files[0]);
        box.ondragover = e => { e.preventDefault(); box.classList.add('over'); };
        box.ondragleave = e => { if (!box.contains(e.relatedTarget)) box.classList.remove('over'); };
        box.ondrop = e => { e.preventDefault(); box.classList.remove('over'); look(e.dataTransfer.files[0]); };
        /* a photo of another camera than the one now chosen by hand is no news on its steps */
        if (photo && (!body || step === 0 || photoFw())) tell();
      }
      const gate = $('#gate', out); if (gate) { $('#next').disabled = !gate.checked; gate.onchange = () => { $('#next').disabled = !gate.checked; }; }
    }
    if (fam) url();
    draw(false);
  },

  darkrooms() {},
  faq() {},
};

/* Darkrooms screenshots (assets/img/darkrooms/shots.json, scripts/develop-web-photos.py --darkrooms):
   each <img data-shot="slot"> gets the real app capture when there is one, and loses its mockup tag.
   A figure marked data-shot-only stays hidden until its capture exists. */
function darkroomShots(shots) {
  $$('img[data-shot]').forEach(img => {
    const s = shots && shots[img.dataset.shot];
    const fig = img.closest('figure');
    if (!s) { if (fig && fig.hasAttribute('data-shot-only')) fig.hidden = true; return; }
    img.src = s.src; if (s.w) { img.width = s.w; img.height = s.h; }
    if (s.alt) img.alt = s.alt;
    if (fig) { fig.hidden = false; fig.classList.remove('mock'); const tag = $('.mock-tag', fig); if (tag) tag.remove(); }
    const cap = fig && $('figcaption .src', fig); if (cap) cap.innerHTML = T(`Darkrooms ${s.version || ''} screenshot`, `ภาพหน้าจอ Darkrooms ${s.version || ''}`);
  });
}

/* cameras.txt notes: `code`, **bold**, *emphasis*, [text](TESTING.md#…) and #issue numbers (same idea as site/js/sections.js) */
function md(s) {
  if (!s) return '—';
  const esc = s.replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/"/g, '&quot;');
  const repo = FAMILIES.eos.repo;
  return esc.replace(/`([^`]+)`/g, '<code>$1</code>')
    .replace(/\*\*([^*]+)\*\*/g, '<b>$1</b>').replace(/\*([^*]+)\*/g, '<em>$1</em>')
    .replace(/\[([^\]]+)\]\(([^)]+)\)/g, (_, t, u) => `<a class="link" href="${/^https?:/.test(u) ? u : repo + '/blob/main/' + u}">${t}</a>`)
    .replace(/(^|[\s(,])#(\d+)/g, (_, p, n) => `${p}<a class="link" href="${repo}/issues/${n}">#${n}</a>`);
}

/* M-Film EOS v0.3.1: what a user gets (from the v0.2.6 to v0.3.1 release notes; "not tried on a camera" is their wording) */
function whatsNew() {
  const untried = `<span class="st alpha"><i></i>${T('Not tried on a camera yet', 'ยังไม่ได้ลองบนกล้องจริง')}</span>`;
  const items = [
    [T('A red band at the end of a roll', 'แถบแดงเมื่อหมดม้วน'), 'v0.3.1', T('The picture says END OF ROLL at the last frame, and NOT ON THE ROLL for each one past it. In 25 languages.', 'ขึ้น “หมดม้วน” กลางภาพที่เฟรมสุดท้าย และ “ไม่อยู่ในม้วน” เมื่อถ่ายเลยไป มีครบ 25 ภาษา'), untried],
    [T('Develop again is safer', 'ล้างใหม่ได้ปลอดภัยขึ้น'), 'v0.3.1', T('A roll whose RAW files are not all on the card keeps its prints: they could not be made again.', 'ม้วนที่ไฟล์ RAW ไม่อยู่ครบในการ์ดจะเก็บรูปเดิมไว้ เพราะทำใหม่ไม่ได้'), untried],
    [T('The shelf keeps its canisters', 'กลักฟิล์มไม่หายจากชั้น'), 'v0.3.1', T('After a quick run along the shelf, a camera short of memory no longer shows names without canisters.', 'เลื่อนชั้นเร็ว ๆ บนกล้องที่หน่วยความจำเหลือน้อย กลักไม่หายเหลือแต่ชื่อแล้ว'), untried],
    [T('Fixes for six cameras', 'ตัวแก้ของกล้อง 6 รุ่น'), 'v0.3.1', T('5D Mark III, 6D, 70D: M-Film opens whatever the movie setting says. 700D: less flicker. 50D: the top plate comes back sooner. 1300D: its own button names. Only the 700D’s has been tried, on one tester’s camera.', '5D Mark III, 6D, 70D: เปิด M-Film ได้แม้กล้องบอกว่าตั้งโหมดวิดีโอ 700D: จอกะพริบน้อยลง 50D: ภาพฝาบนกล้องกลับมาเร็วขึ้น 1300D: ชื่อปุ่มตรงกับบนกล้อง ลองบนกล้องจริงแล้วแค่ของ 700D หนึ่งเครื่อง'), ''],
    [T('A warning before developing', 'เตือนก่อนล้าง'), 'v0.3.1', T('It says when Continuous AF is on, and warns of a low battery from about 30%.', 'บอกเมื่อ Continuous AF เปิดอยู่ และเตือนแบตอ่อนตั้งแต่ราว 30%'), untried],
    [T('M-Film Core on the EOS M', 'M-Film Core บน EOS M'), 'v0.3.0', T('The EOS M starts straight into M-Film, with no Magic Lantern menu. Shelf 13.5 → 20-28 frames a second, a Medium print 72-89 s → 48-50 s a frame.', 'EOS M เปิดแล้วเข้า M-Film เลย ไม่มีเมนู Magic Lantern ชั้นฟิล์ม 13.5 → 20-28 เฟรมต่อวินาที ล้างรูป Medium 72-89 → 48-50 วินาทีต่อเฟรม'), ''],
    [T('25 languages', '25 ภาษา'), 'v0.3.0', T('Settings → Language: the EOS M’s menu languages, Thai, Chinese, Japanese, Korean and Arabic included.', 'Settings → Language: ตามภาษาเมนูของ EOS M รวมไทย จีน ญี่ปุ่น เกาหลี และอาหรับ'), ''],
    [T('Rewind from the Darkroom', 'กรอฟิล์มจากหน้า Darkroom'), 'v0.3.0', T('SET on the roll in the camera rewinds it; it then waits in the list to be developed.', 'กด SET ที่ม้วนในกล้องเพื่อกรอ แล้วม้วนนั้นรอล้างในรายการ'), ''],
    [T('Settings → Flash', 'Settings → Flash'), 'v0.3.0', T('Turns Canon’s flash firing on and off, on a camera that can.', 'เปิดปิดการยิงแฟลชของ Canon บนกล้องที่ทำได้'), untried],
    [T('A faster film shelf', 'ชั้นฟิล์มเร็วขึ้น'), 'v0.2.8', T('A new shelf and a roll’s loading start sooner. A camera that can’t keep up spins the shelf with simpler canisters, sharp again when it stops. The frame rate on a camera has not been measured yet.', 'เปลี่ยนชั้นและใส่ฟิล์มเริ่มเร็วขึ้น กล้องที่ช้าจะหมุนชั้นด้วยกลักแบบวาดเร็ว หยุดแล้วกลับมาคมเท่าเดิม ยังไม่ได้วัดความเร็วบนกล้องจริง'), ''],
    [T('An interrupted develop recovers', 'ล้างฟิล์มที่ค้างต่อได้'), 'v0.2.8', T('A develop cut off by a flat battery is found and finished, and a frame stopped halfway leaves no half picture behind.', 'ถ้าแบตหมดตอนกำลังล้าง Darkroom จะหาเฟรมที่ไม่ครบแล้วล้างใหม่ และเฟรมที่หยุดกลางคันจะไม่ทิ้งรูปครึ่งเดียวไว้'), ''],
    [T('79 films, four shelves', 'ฟิล์ม 79 แบบ ใน 4 ชั้น'), 'v0.2.6', T('COLOUR 30 · SLIDE 20 · B&W 22 · CINE 7, plus RECENT and FAVORITES tabs.', 'สี 30 · สไลด์ 20 · ขาวดำ 22 · ภาพยนตร์ 7 และแท็บ RECENT กับ FAVORITES'), ''],
    [T('Real canister art', 'ภาพกลักฟิล์มจริง'), 'v0.2.6', T('Each film shows its own canister on the shelf (FOSCANS.BIN).', 'ทุกฟิล์มมีภาพกลักของตัวเองบนชั้น (FOSCANS.BIN)'), untried],
    [T('FAVORITES', 'ฟิล์มโปรด (FAVORITES)'), 'v0.2.6', T('Star up to 5 films with TRASH (AV on the 1100D, two fingers on touch screens); they get their own tab.', 'กด TRASH เพื่อติดดาวได้ถึง 5 ฟิล์ม (1100D ใช้ AV จอสัมผัสใช้สองนิ้ว) แล้วขึ้นในแท็บของตัวเอง'), untried],
    [T('ISO lock', 'ล็อก ISO ตามฟิล์ม'), 'v0.2.7', T('Settings → Film ISO: Free or Locked. Locked snaps the dial back to the film’s ISO.', 'Settings → Film ISO: Free หรือ Locked ถ้าล็อก หมุนปุ่มแล้วจะเด้งกลับเป็น ISO ของฟิล์ม'), untried],
    [T('Develop again', 'ล้างใหม่อีกครั้ง'), 'v0.2.7', T('In the Darkroom, RIGHT on a developed roll, then SET: it is developed again from the RAWs.', 'ในห้องมืด กด RIGHT บนม้วนที่ล้างแล้ว แล้วกด SET จะล้างใหม่จากไฟล์ RAW'), ''],
    [T('Date stamp colour', 'สีของตัวเลขวันที่'), 'v0.2.7', T('White on black-and-white films, orange on colour.', 'ฟิล์มขาวดำเป็นสีขาว ฟิล์มสีเป็นสีส้ม'), ''],
    [T('Support page', 'หน้า Support'), 'v0.2.7', T('The last item in Settings: a QR code to buy the maker a coffee, and the socials.', 'เมนูสุดท้ายใน Settings: QR code เลี้ยงกาแฟผู้พัฒนา และช่องทางโซเชียล'), ''],
  ];
  return `<ul class="feats">${items.map(([h, v, p, s]) => `<li><span class="v">${v}</span><b>${h}</b><p>${p}</p>${s ? `<div style="margin-top:8px">${s}</div>` : ''}</li>`).join('')}</ul>`;
}

function famCols(withLinks) {
  return Object.values(FAMILIES).map((f, i) => `<a class="fam" href="${withLinks ? '#' + f.key : 'cameras.html#' + f.key}">
    <span class="num">0${i + 1} · ${f.sys}</span><h3>${f.name}</h3>${famMark(f)}<p>${f.blurb}</p>
    <dl><dt>${T('Release', 'เวอร์ชัน')}</dt><dd>${f.release} <span class="faint">(${f.releaseKind})</span></dd>
    <dt>${T('Cameras', 'กล้อง')}</dt><dd>${f.key === 'eos' ? EOS.length + T(' entries', ' รายการ') : f.key === 'pshot' ? PSHOT.length + T(' (3 tested)', ' (ทดสอบแล้ว 3 รุ่น)') : SONY_N + T(` (${SONY_OK} tested)`, ` (ทดสอบแล้ว ${SONY_OK} รุ่น)`)}</dd>
    <dt>${T('Films', 'ฟิล์ม')}</dt><dd>${f.key === 'eos' ? FILMS.length : f.key === 'pshot' ? FILMS.length : SONY_FILMS}</dd>
    <dt>${T('Try in browser', 'ลองบนเว็บ')}</dt><dd>${T('Playable', 'เล่นได้จริง')}</dd></dl>
    <span class="go">${T('Details →', 'ดูรายละเอียด →')}</span></a>`).join('');
}

/* ---------- install steps ---------- */
function path(...p) { return `<div class="path">${p.map(x => `<span>${x}</span>`).join('<i>→</i>')}</div>`; }
/* the PowerShot steps: which camera first, then the steps of the G7 X Mark II or of one of the others */
function psSteps(body, fw) {
  const c = PSHOT.find(c => c.k === body);
  return [psWhich(body), ...(!c ? [] : c.k === 'g7x2' ? g7x2Steps() : psOtherSteps(c, fw))];
}
function psWhich(body) {
  const { full, beta } = CFG.chdk;
  const card = c => `<button data-body="${c.k}" aria-pressed="${c.k === body}"><b>${psShort(c)}</b><span class="meta">Firmware ${c.fw}</span></button>`;
  const cards = l => `<div class="pick3 ps">${l.map(card).join('')}</div>`;
  return `<h2>${T('Which PowerShot is it?', 'PowerShot รุ่นไหน')}</h2>
    <p>${T('Each has a file of its own, and it starts on that camera only.', 'แต่ละรุ่นมีไฟล์ของตัวเอง ใช้ข้ามรุ่นไม่ได้')}</p>
    ${fwCheck(T('Not sure? Let a photo tell you', 'ไม่แน่ใจ? ให้รูปบอก'), T('Choose a JPEG taken with the PowerShot. This page reads the camera and its firmware from it, and shows you the right file.', 'เลือกรูป JPEG ที่ถ่ายด้วยกล้องตัวนั้น หน้านี้จะอ่านรุ่นกับ firmware จากรูป แล้วบอกว่าต้องใช้ไฟล์ไหน'))}
    <h3 class="ps-h">${stMark('stable')} ${full.version}</h3>${cards(PSHOT.filter(c => c.full))}
    <h3 class="ps-h">${stMark('beta', T('Beta, for testers', 'Beta สำหรับผู้ทดสอบ'))} ${beta.version}</h3>${cards(PSHOT.filter(c => !c.full))}
    <p class="tip" style="margin-top:22px">${T('Other PowerShots can’t run M-Film.', 'PowerShot รุ่นอื่นยังใช้ไม่ได้')} ${T(`A G7 X Mark II with firmware 1.10 or 1.20 can only try <a class="link" href="${GH(CFG.chdk.repo)}/releases/tag/v0.1.2-beta">0.1.2 Beta</a>, a small module in CHDK’s menu, and no such camera has yet.`, `ส่วน G7 X Mark II ที่เป็น firmware 1.10 หรือ 1.20 ลองได้เฉพาะ <a class="link" href="${GH(CFG.chdk.repo)}/releases/tag/v0.1.2-beta">0.1.2 Beta</a> ซึ่งเป็นโมดูลตัวเล็กในเมนู CHDK และยังไม่มีใครลองบนกล้องนั้น`)}</p>`;
}
/* The photo check: a JPEG from the camera says which PowerShot it is and its firmware. photofw.js reads it here,
   in the browser; install() wires the box, and fwSays() is what it answers. */
const psOf = photo => PSHOT.find(c => photo.model.toLowerCase() === ('Canon ' + c.n).toLowerCase());
const psHas = (k, fw) => PSHOT.some(c => c.k === k && c.fw.split(', ').includes(fw));
function fwCheck(title, text) {
  return `<div class="fwc" id="fwc"><b class="fwc-t">${title}</b><p>${text}</p>
    <label class="btn">${T('Choose a photo', 'เลือกรูป')}<input type="file" accept="image/jpeg,.jpg,.jpeg,.cr2"></label>
    <p class="fwc-own">${T('The photo stays on your device: it is not uploaded, and we don’t keep it.', 'รูปอยู่ในเครื่องของคุณเท่านั้น ไม่มีการอัปโหลด และเราไม่เก็บรูป')}</p>
    <div class="fwc-out" role="status" aria-live="polite"></div></div>`;
}
/* under the photo check, for who would rather look it up. ExifTool writes the letter as a number, in hexadecimal */
function fwByHand(c) {
  const revs = c.fw.split(', ').map(f => `${f.slice(0, 4)} rev ${(f.charCodeAt(4) - 96).toString(16)}.00 = ${f}`).join(' · ');
  return `<details class="fwc-hand"><summary>${T('Or read it yourself with ExifTool', 'หรือดูเองด้วย ExifTool')}</summary>
    <p>${T('Take a JPEG, copy it to a computer unedited and look for “Firmware Revision”.', 'ถ่าย JPEG หนึ่งรูป คัดลอกลงคอมโดยไม่แต่ง แล้วดูช่อง “Firmware Revision”')}<br>${revs}</p></details>`;
}
const fwStep = c => fwCheck(T('Check the firmware', 'เช็ก firmware'), T(`Take a JPEG with the ${psShort(c)}, put the card in this device and choose the photo.`, `ถ่าย JPEG หนึ่งรูปด้วย ${psShort(c)} เสียบการ์ดเข้าเครื่องนี้ แล้วเลือกรูปนั้น`)) + fwByHand(c);
/* photo: what MF_photoFirmware said; body: the camera whose steps are open, if any */
function fwSays(photo, body) {
  const { repo, full } = CFG.chdk;
  const say = (ok, head, text, more = '') => `<div class="fwc-say ${ok ? 'ok' : 'no'}"><b>${head}</b><p>${text}</p>${more}</div>`;
  const fresh = T('Take a new JPEG with the PowerShot and copy it straight from the card: photo editors and chat apps remove this.', 'ถ่าย JPEG ใหม่ด้วยกล้อง แล้วคัดลอกจากการ์ดโดยตรง เพราะแอปแต่งรูปและแอปแชทมักลบข้อมูลนี้');
  if (!photo) return say(false, T('This file can’t be read', 'อ่านไฟล์นี้ไม่ได้'), T('Choose a JPEG (or a CR2) straight from the camera’s card.', 'เลือกไฟล์ JPEG (หรือ CR2) จากการ์ดของกล้องโดยตรง'));
  if (!photo.model) return say(false, T('This photo doesn’t say which camera took it', 'รูปนี้ไม่มีข้อมูลว่าถ่ายด้วยกล้องอะไร'), fresh);
  const c = psOf(photo), name = photo.model.replace(/^Canon /i, '').replace(/&/g, '&amp;').replace(/</g, '&lt;');
  if (!c) {
    const fam = /^canon eos/i.test(photo.model) ? 'eos' : /^sony/i.test(photo.make) ? 'sony' : null;
    if (fam) return say(false, T(`This photo was taken with ${name}`, `รูปนี้ถ่ายด้วย ${name}`), T('That is another camera family, with steps of its own.', 'เป็นกล้องอีกตระกูล มีขั้นตอนของตัวเอง'),
      `<a class="btn sm" href="install.html?cam=${fam}">${T(`Steps for ${FAMILIES[fam].name}`, `ดูขั้นตอนของ ${FAMILIES[fam].name}`)} →</a>`);
    if (/^canon powershot/i.test(photo.model)) return say(false, T(`M-Film can’t run on the ${name}`, `M-Film ยังใช้กับ ${name} ไม่ได้`), T('Only the ten PowerShots on this page can.', 'ใช้ได้เฉพาะ PowerShot 10 รุ่นในหน้านี้'));
    return say(false, T(`This photo was taken with ${name}`, `รูปนี้ถ่ายด้วย ${name}`), T('Choose one taken with the PowerShot itself.', 'ต้องใช้รูปที่ถ่ายด้วยกล้อง PowerShot ตัวที่จะลง'));
  }
  const go = c.k === body ? '' : `<button class="btn sm" data-body="${c.k}">${T(`Steps for the ${psShort(c)}`, `ไปขั้นตอนของ ${psShort(c)}`)} →</button>`;
  if (!photo.fw) return say(false, T(`${psShort(c)}, but the photo doesn’t say the firmware`, `เป็น ${psShort(c)} แต่รูปไม่มีเลข firmware`), `${fresh} ${T('A print made by M-Film doesn’t have it either.', 'ภาพที่ล้างจาก M-Film ก็ไม่มีข้อมูลนี้')}`);
  const head = `${psShort(c)} · Firmware ${photo.fw}`, v = psRel(c);
  if (psHas(c.k, photo.fw)) return say(true, head, c.k === body ? T(`This firmware works with M-Film ${v.version}. Go on to the next step.`, `firmware นี้ใช้กับ M-Film ${v.version} ได้ ไปขั้นถัดไปได้เลย`)
    : T(`M-Film ${v.version} is made for it.`, `มี M-Film ${v.version} สำหรับตัวนี้`), go);
  if (c.k === 'g7x2' && /^1\.[12]0/.test(photo.fw)) return say(false, head, T(`${full.version} does not start on this firmware. It can only try <a class="link" href="${GH(repo)}/releases/tag/v0.1.2-beta">0.1.2 Beta</a>, which no such camera has run yet.`, `${full.version} เปิดบน firmware นี้ไม่ได้ ลองได้เฉพาะ <a class="link" href="${GH(repo)}/releases/tag/v0.1.2-beta">0.1.2 Beta</a> ซึ่งยังไม่มีใครลองบนกล้องนี้`));
  return say(false, head, T(`There is no M-Film for this firmware. It has to be one of these: ${c.fw}.`, `ยังไม่มี M-Film สำหรับ firmware นี้ ใช้ได้เฉพาะ ${c.fw}`));
}
const chdkBtn = text => `<a class="btn ghost" href="${CFG.chdk.chdkTrunk}" target="_blank" rel="noopener">${text}</a>`;
function g7x2Steps() {
  const c = PSHOT.find(c => c.k === 'g7x2'), { repo, full } = CFG.chdk, u = n => asset(repo, full.tag, n), file = full.file(c.file), guide = `${GH(repo)}/blob/${full.tag}/docs/G7XMARKII-TEST.md`;
  return [
    `<h2>${T('The card and the firmware', 'เตรียมการ์ดและเช็ก firmware')}</h2>
     <ol class="ig-list">
       <li>${T('Copy your pictures off the card, then format it in the camera. It has to be <b>32 GB or smaller</b>: the camera does not start from a larger one.', 'คัดลอกรูปออกจากการ์ดก่อน แล้วฟอร์แมตในกล้อง การ์ดต้อง<b>ไม่เกิน 32 GB</b> ถ้าใหญ่กว่านี้กล้องจะไม่เปิดจากการ์ด')}</li>
       <li>${T('The camera’s firmware has to be <b>1.01a</b> or <b>1.01b</b>. Check it with a photo:', 'firmware ของกล้องต้องเป็น <b>1.01a</b> หรือ <b>1.01b</b> เช็กได้จากรูปถ่าย:')}</li>
     </ol>
     ${fwStep(c)}
     <div class="warn"><b>${T('Do not update Canon’s firmware.', 'อย่าอัปเดต firmware ของ Canon')}</b>
     <p>${T('This version does not start on 1.10 or 1.20, and nobody is known to have gone back to 1.01.', 'เวอร์ชันนี้เปิดไม่ได้บน 1.10 และ 1.20 และยังไม่พบว่ามีใครย้อนกลับมาเป็น 1.01 ได้')}</p></div>`,
    `<h2>${T('Let the card start the camera (once)', 'ทำให้กล้องเปิดจากการ์ดได้ (ทำครั้งเดียว)')}</h2>
     <ol class="ig-list">
       <li>${T('Get the CHDK 1.7.0 “full” package for <b>g7x2</b>, <b>101a</b>. Copy only its file <b>PS.FI2</b> to the top level of the card. Card unlocked.', 'โหลด CHDK 1.7.0 แบบ “full” ของ <b>g7x2</b> รุ่น <b>101a</b> แล้วคัดลอกเฉพาะไฟล์ <b>PS.FI2</b> ไปไว้หน้าแรกของการ์ด การ์ดยังไม่ต้องล็อก')}</li>
       <li>${T('Turn the camera on with the <b>Playback</b> button and choose Firm Update. “MISSING MODULES” does not matter.', 'เปิดกล้องด้วยปุ่ม <b>Playback</b> แล้วเลือก Firm Update ถ้าขึ้น “MISSING MODULES” ไม่ต้องสนใจ')}${path('MENU', 'Firm Update…', 'OK')}</li>
       <li>${T('Press <b>Wi-Fi</b>, then go here, and wait for “Finished”. Turn the camera off.', 'กดปุ่ม <b>Wi-Fi</b> แล้วเข้าเมนูตามนี้ รอจนขึ้น “Finished” แล้วปิดกล้อง')}${path('MENU', 'Miscellaneous Stuff', 'SD Card', 'Make Card Bootable…')}</li>
     </ol>
     ${chdkBtn(T('CHDK 1.7.0 for g7x2 101a ↗', 'ดาวน์โหลด CHDK 1.7.0 (g7x2 101a) ↗'))}
     <p class="tip" style="margin-top:18px">${T('Needed again only after the card is formatted.', 'ต้องทำใหม่เฉพาะเมื่อฟอร์แมตการ์ด')}</p>`,
    `<h2>${T('Copy M-Film to the card', 'คัดลอก M-Film ลงการ์ด')}</h2>
     <p>${T('One file. Unzip it and copy <b>everything in it</b> to the top level of the card, so that DISKBOOT.BIN and the MFILM folder lie there.', 'มีไฟล์เดียว แตก zip แล้วคัดลอก<b>ทุกอย่างข้างใน</b>ไปไว้หน้าแรกของการ์ด ให้เห็น DISKBOOT.BIN กับโฟลเดอร์ MFILM อยู่ตรงนั้น')}</p>
     <a class="btn" href="${u(file)}">${T('Download', 'ดาวน์โหลด')} ${file}</a>
     <p class="small" style="margin-top:14px"><a class="link" href="${u(file + '.sha256')}">${file}.sha256</a> · <a class="link" href="${GH(repo)}/releases/tag/${full.tag}">${T('Release page ↗', 'หน้า release ↗')}</a></p>
     <p class="tip">${T('To update, do the same and replace the files. Rolls and prints stay.', 'ถ้าจะอัปเดต ทำเหมือนกันแล้วเขียนทับไฟล์เดิม ม้วนและภาพที่ล้างแล้วไม่หาย')}</p>`,
    `<h2>${T('Lock the card and turn the camera on', 'ล็อกการ์ดแล้วเปิดกล้อง')}</h2>
     <ol class="ig-list">
       <li>${T('Slide the card’s lock switch to <b>LOCK</b>. That makes the camera start from it. M-Film and Canon can still save.', 'เลื่อนสวิตช์ข้างการ์ดไปที่ <b>LOCK</b> กล้องจะเปิดจากการ์ด โดย M-Film และกล้องยังบันทึกรูปได้ปกติ')}</li>
       <li>${T('In Canon’s menu set image quality to RAW or RAW + JPEG, File Numbering to Continuous and Touch Operation on.', 'ในเมนู Canon ตั้งคุณภาพภาพเป็น RAW หรือ RAW + JPEG ตั้ง File Numbering เป็น Continuous และเปิด Touch Operation')}</li>
       <li>${T('Turn the camera on. “M·FILM WI-FI” shows for three seconds. Press <b>Wi-Fi</b>.', 'เปิดกล้อง จะขึ้น “M·FILM WI-FI” 3 วินาที แล้วกดปุ่ม <b>Wi-Fi</b>')}</li>
     </ol>
     <p class="tip">${T('It starts as a plain Canon? Then the card is larger than 32 GB, or “Make Card Bootable” did not finish.', 'ถ้าเปิดมาเป็นกล้อง Canon ปกติ แปลว่าการ์ดใหญ่กว่า 32 GB หรือขั้น “Make Card Bootable” ยังไม่เสร็จ')}</p>`,
    `<h2>${T('Shoot a roll', 'ถ่ายม้วนแรก')}</h2>
     <ol class="ig-list">
       <li>${T('Load a film, shoot, press <b>SET</b> to wind on, then develop it in the Darkroom. Prints are JPEG files in MFILM/PRINTS; your RAW files are only read.', 'ใส่ฟิล์ม ถ่าย กด <b>SET</b> เพื่อขึ้นฟิล์ม แล้วล้างใน Darkroom ภาพที่ล้างเป็น JPEG อยู่ใน MFILM/PRINTS ส่วนไฟล์ RAW ถูกอ่านอย่างเดียว')}</li>
       <li>${T('Settings > <b>Look</b>: Touchable, Classic, Dial or MLite. Settings > <b>Print size</b>: Small takes about 15 seconds a frame, Medium and Large longer.', 'Settings > <b>Look</b> เลือกหน้าตา Touchable, Classic, Dial หรือ MLite และ Settings > <b>Print size</b> เลือกขนาดภาพ Small ใช้ราว 15 วินาทีต่อภาพ Medium กับ Large นานกว่า')}</li>
       <li>${T('A plain Canon again: unlock the card. For good: copy your pictures to a computer and format the card in the camera.', 'อยากกลับเป็นกล้อง Canon ปกติ: ปลดล็อกการ์ด ถ้าจะเอาออกถาวร: คัดลอกรูปลงคอมแล้วฟอร์แมตการ์ดในกล้อง')}</li>
     </ol>
     <p class="tip">${T('If the camera hangs, take the battery out.', 'ถ้ากล้องค้าง ให้ถอดแบต')}</p>
     <div style="display:flex;gap:12px;flex-wrap:wrap;margin-top:18px"><a class="btn ghost" href="${guide}">${T('All keys and gestures ↗', 'ปุ่มและท่าทัชทั้งหมด ↗')}</a><a class="btn ghost" href="${GH(repo)}/issues/new/choose">${T('Something wrong? Tell us ↗', 'มีปัญหา? แจ้งเรา ↗')}</a></div>`,
  ];
}
/* the nine others, Full or Beta. The files have fixed names on the release, so plain links (no API call needed) */
function psOtherSteps(c, fw) {
  const { repo } = CFG.chdk, rel = psRel(c), u = n => asset(repo, rel.tag, n), file = rel.file(c.file), name = psShort(c);
  const guide = `${GH(repo)}/blob/${rel.tag}/docs/POWERSHOTS.md`, gb = c.fat16 ? '2 GB' : '32 GB';
  /* with the firmware from the photo, the steps name the package and the folder; without it, "yours" */
  const build = fw && psBuild(c, fw), pack = build && build.slice(0, 5).replace('.', '');
  return [
    c.ok ? `<h2>${T(`M-Film on the ${name}`, `M-Film บน ${name}`)}</h2>
     <p>${T(`An owner of a ${name} with firmware ${c.ok} has loaded films, shot and developed with it, up to the size Large, and found the roll again after turning the camera off and on.`, `เจ้าของ ${name} firmware ${c.ok} ใส่ฟิล์ม ถ่าย และล้างรูปในกล้องได้ถึงขนาด Large ปิดแล้วเปิดกล้องใหม่ ม้วนเดิมยังอยู่`)}${c.k === 'g7x' ? ' ' + T('The touch screen does nothing in M-Film yet: use the buttons.', 'ทัชสกรีนยังใช้ใน M-Film ไม่ได้ ให้ใช้ปุ่มกด') : ''}</p>
     <p>${T(`You get all ${FILMS.length} films, three print sizes and two looks: ${c.looks.join(' at first, and ')}. Nothing is written into the camera.`, `มีฟิล์มครบ ${FILMS.length} แบบ ล้างรูปได้ 3 ขนาด และหน้าตา 2 แบบ เปิดมาเป็น ${c.looks[0]} สลับเป็น ${c.looks[1]} ได้ ไม่มีการเขียนอะไรลงตัวกล้อง`)}</p>
     <div class="warn"><b>${T('Copy your pictures off the card first.', 'คัดลอกรูปออกจากการ์ดก่อน')}</b>
     <p>${T(`Only a few owners have tried it, each with one firmware; the rest has been tested on a computer. If the camera hangs, take the battery out.`, `ตอนนี้มีเจ้าของกล้องยืนยันแค่ไม่กี่คน คนละ firmware ที่เหลือทดสอบบนคอมเท่านั้น ถ้ากล้องค้างให้ถอดแบต`)}</p></div>
     <label class="gate"><input type="checkbox" id="gate"> ${T('I understand, and my pictures are copied.', 'เข้าใจแล้ว และคัดลอกรูปออกแล้ว')}</label>`
    : `<h2>${T(`Read this first: a beta for the ${name}`, `อ่านก่อน: นี่คือ Beta สำหรับ ${name}`)}</h2>
     <div class="warn"><b>${c.bad || T(`Nobody has told us yet that it works on a real ${name}.`, `ยังไม่มีใครยืนยันว่าใช้ได้บน ${name} จริง`)}</b>
     <p>${T('It is the M-Film of the G7 X Mark II, tested on a computer that plays the part of your camera. Use a spare card with nothing on it you need. If the camera hangs, take the battery out.', 'เป็น M-Film ตัวเดียวกับ G7 X Mark II ทดสอบกับกล้องจำลองบนคอมเท่านั้น ใช้การ์ดสำรองที่ไม่มีข้อมูลสำคัญ ถ้ากล้องค้างให้ถอดแบต')}</p></div>
     <p>${T(`You get all ${FILMS.length} films, three print sizes and two looks: ${c.looks.join(' at first, and ')}. Nothing is written into the camera.`, `มีฟิล์มครบ ${FILMS.length} แบบ ล้างรูปได้ 3 ขนาด และหน้าตา 2 แบบ เปิดมาเป็น ${c.looks[0]} สลับเป็น ${c.looks[1]} ได้ ไม่มีการเขียนอะไรลงตัวกล้อง`)}</p>
     <label class="gate"><input type="checkbox" id="gate"> ${T('I understand, and I have a spare card.', 'เข้าใจแล้ว และมีการ์ดสำรอง')}</label>`,
    `<h2>${T('The card and the firmware', 'เตรียมการ์ดและเช็ก firmware')}</h2>
     <ol class="ig-list">
       <li>${T(`Copy your pictures off the card, then format it in the camera. It has to be <b>${gb} or smaller</b>: the camera does not start from a larger one.`, `คัดลอกรูปออกจากการ์ดก่อน แล้วฟอร์แมตในกล้อง การ์ดต้อง<b>ไม่เกิน ${gb}</b> ถ้าใหญ่กว่านี้กล้องจะไม่เปิดจากการ์ด`)}</li>
       <li>${T(`The camera’s firmware has to be one of these: <b>${c.fw}</b>. Check it with a photo:`, `firmware ของกล้องต้องเป็นตัวใดตัวหนึ่งในนี้: <b>${c.fw}</b> เช็กได้จากรูปถ่าย:`)}</li>
     </ol>
     ${fwStep(c)}
     <p class="tip">${T('Do not update Canon’s firmware for this.', 'ไม่ต้องอัปเดต firmware ของ Canon เพื่อลงตัวนี้')}</p>`,
    `<h2>${T('Let the card start the camera (once)', 'ทำให้กล้องเปิดจากการ์ดได้ (ทำครั้งเดียว)')}</h2>
     ${c.fi2 === false ? `<p>${T(`CHDK has no “Firm Update” file for the ${name}, so a computer does this. Card unlocked.`, `CHDK ไม่มีไฟล์ “Firm Update” สำหรับ ${name} จึงต้องทำบนคอม การ์ดยังไม่ต้องล็อก`)}</p>
     <ol class="ig-list">
       <li>${T(`Windows: get <b>CHIMP</b> and put CHDK for your camera and firmware${pack ? ` (<b>${pack}</b>)` : ''} on the card with it. That makes the card start the camera, too.`, `Windows: โหลดโปรแกรม <b>CHIMP</b> แล้วใช้ลง CHDK ให้ตรงรุ่นและ firmware${pack ? ` (<b>${pack}</b>)` : ''} ลงการ์ด โปรแกรมจะทำให้การ์ดเปิดกล้องได้ให้ด้วย`)}</li>
       <li>${T('Mac and Linux: follow the CHDK wiki, “bootable SD card”, FAT32.', 'Mac และ Linux: ทำตาม CHDK wiki หัวข้อ “bootable SD card” แบบ FAT32')}</li>
     </ol>
     <div style="display:flex;gap:12px;flex-wrap:wrap"><a class="btn ghost" href="https://github.com/CHDKUtil/CHIMP/releases/" target="_blank" rel="noopener">CHIMP ↗</a><a class="btn ghost" href="https://chdk.fandom.com/wiki/Prepare_your_SD_card" target="_blank" rel="noopener">CHDK wiki ↗</a></div>` : `<ol class="ig-list">
       <li>${T(`Get the CHDK 1.7.0 “full” package for <b>${c.k}</b>${pack ? `, <b>${pack}</b>` : ' and your firmware'}. Copy only its file <b>PS.FI2</b> to the top level of the card. Card unlocked.`, `โหลด CHDK 1.7.0 แบบ “full” ของ <b>${c.k}</b> ${pack ? `รุ่น <b>${pack}</b>` : 'ให้ตรงกับ firmware'} แล้วคัดลอกเฉพาะไฟล์ <b>PS.FI2</b> ไปไว้หน้าแรกของการ์ด การ์ดยังไม่ต้องล็อก`)}</li>
       <li>${T('Turn the camera on with the <b>Playback</b> button and choose Firm Update. “MISSING MODULES” does not matter.', 'เปิดกล้องด้วยปุ่ม <b>Playback</b> แล้วเลือก Firm Update ถ้าขึ้น “MISSING MODULES” ไม่ต้องสนใจ')}${path('MENU', 'Firm Update…', 'OK')}</li>
       <li>${T(`Press <b>${c.alt}</b>, then go here, and wait for “Finished”. Turn the camera off.`, `กดปุ่ม <b>${c.alt}</b> แล้วเข้าเมนูตามนี้ รอจนขึ้น “Finished” แล้วปิดกล้อง`)}${path('MENU', 'Miscellaneous Stuff', 'SD Card', 'Make Card Bootable…')}</li>
     </ol>
     ${chdkBtn(T(`CHDK 1.7.0 for ${c.k} ↗`, `ดาวน์โหลด CHDK 1.7.0 (${c.k}) ↗`))}`}
     <p class="tip" style="margin-top:18px">${T('Needed again only after the card is formatted.', 'ต้องทำใหม่เฉพาะเมื่อฟอร์แมตการ์ด')}</p>`,
    `<h2>${T('Copy M-Film to the card', 'คัดลอก M-Film ลงการ์ด')}</h2>
     <a class="btn" href="${u(file)}">${T('Download', 'ดาวน์โหลด')} ${file}</a>
     <p class="small" style="margin-top:14px"><a class="link" href="${u(file + '.sha256')}">${file}.sha256</a> · <a class="link" href="${GH(repo)}/releases/tag/${rel.tag}">${T('Release page ↗', 'หน้า release ↗')}</a></p>
     <ol class="ig-list">
       <li>${T('Unzip it. Copy the <b>MFILM</b> folder to the top level of the card.', 'แตก zip แล้วคัดลอกโฟลเดอร์ <b>MFILM</b> ไปไว้หน้าแรกของการ์ด')}</li>
       <li>${T(`Open the ${build ? `folder <b>Firmware ${build}</b>` : '“Firmware …” folder with <b>your firmware</b> in its name'} and copy the <b>DISKBOOT.BIN</b> in it to the top level, too. Replace the one that is there.`, `เปิดโฟลเดอร์ ${build ? `<b>Firmware ${build}</b>` : '“Firmware …” ที่มี<b>เลข firmware ของคุณ</b>'} แล้วคัดลอก <b>DISKBOOT.BIN</b> ข้างในไปไว้หน้าแรกเหมือนกัน เขียนทับของเดิมได้เลย`)}</li>
     </ol>
     <p class="tip">${T('To update, do the same and replace the files. Rolls and prints stay.', 'ถ้าจะอัปเดต ทำเหมือนกันแล้วเขียนทับไฟล์เดิม ม้วนและภาพที่ล้างแล้วไม่หาย')}</p>`,
    `<h2>${T('Lock the card and turn the camera on', 'ล็อกการ์ดแล้วเปิดกล้อง')}</h2>
     <ol class="ig-list">
       <li>${T('Slide the card’s lock switch to <b>LOCK</b>. That makes the camera start from it. M-Film and Canon can still save.', 'เลื่อนสวิตช์ข้างการ์ดไปที่ <b>LOCK</b> กล้องจะเปิดจากการ์ด โดย M-Film และกล้องยังบันทึกรูปได้ปกติ')}</li>
       <li>${T('In Canon’s menu set image quality to RAW or RAW + JPEG, and File Numbering to Continuous.', 'ในเมนู Canon ตั้งคุณภาพภาพเป็น RAW หรือ RAW + JPEG และตั้ง File Numbering เป็น Continuous')}</li>
       <li>${T(`Turn the camera on. “M·FILM” shows for three seconds. Press <b>${c.open}</b>${c.open === 'S' ? ' (the shortcut button)' : c.k === 's110' ? ' while the camera is ready to shoot, not in playback' : ''}.`, `เปิดกล้อง จะขึ้น “M·FILM” 3 วินาที แล้วกดปุ่ม <b>${c.open}</b>${c.open === 'S' ? ' (ปุ่ม shortcut)' : c.k === 's110' ? ' ตอนกล้องพร้อมถ่าย ไม่ใช่ตอนดูรูป' : ''}`)}</li>
     </ol>
     <p class="tip">${T(`Only a lamp blinks? It is the DISKBOOT.BIN of another firmware: take the battery out, unlock the card and copy the right one. It starts as a plain Canon? Then the card is larger than ${gb}, or it was not made bootable.`, `ถ้ามีแค่ไฟกะพริบ แปลว่าเป็น DISKBOOT.BIN ของ firmware อื่น: ถอดแบต ปลดล็อกการ์ด แล้วคัดลอกตัวที่ตรง ถ้าเปิดมาเป็นกล้อง Canon ปกติ แปลว่าการ์ดใหญ่กว่า ${gb} หรือขั้นทำการ์ดบูตยังไม่เสร็จ`)}</p>`,
    `<h2>${T('Shoot a roll, and tell us', 'ถ่ายม้วนแรก แล้วบอกเรา')}</h2>
     <ol class="ig-list">
       <li>${T('Load a film, shoot, press <b>SET</b> to wind on, then develop it in the Darkroom. Prints are JPEG files in MFILM/PRINTS; your RAW files are only read.', 'ใส่ฟิล์ม ถ่าย กด <b>SET</b> เพื่อขึ้นฟิล์ม แล้วล้างใน Darkroom ภาพที่ล้างเป็น JPEG อยู่ใน MFILM/PRINTS ส่วนไฟล์ RAW ถูกอ่านอย่างเดียว')}</li>
       ${['g7x', 'g5x'].includes(c.k) ? `<li>${T('M-Film can’t feel this camera’s touch screen yet. You can help: open M-Film, draw a finger slowly from the top left to the bottom right corner three times, and close it.', 'M-Film ยังอ่านทัชสกรีนของรุ่นนี้ไม่ได้ ช่วยเราได้โดยเปิด M-Film แล้วลากนิ้วช้า ๆ จากมุมซ้ายบนไปมุมขวาล่าง 3 ครั้ง แล้วปิด')}</li>` : ''}
       <li>${T('Send us <b>MFILM/MFILM.LOG</b> from the card, whether it worked or not.', 'ส่งไฟล์ <b>MFILM/MFILM.LOG</b> จากการ์ดมาให้เรา ไม่ว่าจะใช้ได้หรือไม่ได้')}</li>
       <li>${T('A plain Canon again: unlock the card. For good: copy your pictures to a computer and format the card in the camera.', 'อยากกลับเป็นกล้อง Canon ปกติ: ปลดล็อกการ์ด ถ้าจะเอาออกถาวร: คัดลอกรูปลงคอมแล้วฟอร์แมตการ์ดในกล้อง')}</li>
     </ol>
     <div style="display:flex;gap:12px;flex-wrap:wrap;margin-top:18px"><a class="btn" href="${GH(repo)}/issues/new/choose">${T('Send a test report ↗', 'ส่งรายงานผลทดสอบ ↗')}</a><a class="btn ghost" href="${guide}">${T('All keys, and what to try ↗', 'ปุ่มทั้งหมดและสิ่งที่ควรลอง ↗')}</a></div>`,
  ];
}
/* Sony: fixed names on the release (CFG.sony), so plain links. One installer for every body. */
function sonyOS() {
  const p = (navigator.userAgentData && navigator.userAgentData.platform) || navigator.platform || navigator.userAgent;
  return /win/i.test(p) ? 'win' : /mac/i.test(p) ? 'mac' : 'other';
}
function sonySteps() {
  const S = CFG.sony, u = n => asset(S.release, S.tag, n), os = sonyOS();
  const code = c => `<pre class="code" style="white-space:pre-wrap;overflow-wrap:anywhere;margin:10px 0">${c}</pre>`;
  const win = `<a class="btn${os === 'win' ? '' : ' ghost'}" href="${u(S.files.win)}">Windows 10/11</a>`;
  const macs = `<a class="btn${os === 'mac' ? '' : ' ghost'}" href="${u(S.files.macArm)}">${T('Mac, Apple chip (M1–M4)', 'Mac ชิป Apple (M1–M4)')}</a>
      <a class="btn ghost" href="${u(S.files.macIntel)}">${T('Mac, Intel chip', 'Mac ชิป Intel')}</a>`;
  return [
    `<h2>${T('Is your camera on the list?', 'กล้องของคุณอยู่ในรายการไหม')}</h2>
     <p class="muted">${T(`M-Film Sony ${S.version} is an in-camera app (PlayMemories Camera Apps) with all ${SONY_FILMS} films, film shelf, rolls and an in-camera darkroom. One app, one installer, for all ${SONY_N} bodies.`, `M-Film Sony ${S.version} เป็นแอปในกล้อง (PlayMemories Camera Apps) ฟิล์มครบ ${SONY_FILMS} แบบ มีชั้นฟิล์ม ม้วนฟิล์ม และห้องมืดในกล้อง แอปเดียว โปรแกรมติดตั้งเดียว ใช้ได้ทั้ง ${SONY_N} รุ่น`)}</p>
     <ul class="sony-models" style="margin:20px 0 0;padding:0;list-style:none;display:grid;gap:10px;max-width:70ch">
      ${SONY.map(m => `<li style="display:flex;gap:12px;align-items:baseline;flex-wrap:wrap"><b style="min-width:12ch">${m.n}</b>${stMark(m.st)}<span class="muted small">${T(m.note[0], m.note[1])}</span></li>`).join('')}</ul>
     <p class="tip" style="margin-top:18px">${T(S.limits[0], S.limits[1])} ${T('The a6100, a6400 and newer, the a7 III and newer, ZV and RX100 VA and newer cannot install apps at all.', 'a6100, a6400 ขึ้นไป, a7 III ขึ้นไป, ZV และ RX100 VA ขึ้นไป ลงแอปไม่ได้เลย')}</p>
     <div class="warn"><b>${T('Set the camera to RAW+JPEG.', 'ตั้งกล้องเป็น RAW+JPEG')}</b><p>${T('With RAW alone M-Film switches to RAW+JPEG while it runs, and back when you leave. ', 'ถ้าตั้งเป็น RAW อย่างเดียว M-Film จะสลับเป็น RAW+JPEG ให้ตอนเปิดแอป และคืนค่าเดิมตอนออก ')}${T('If the camera hangs, take the battery out and put it back. Use a card with nothing on it you need.', 'ถ้ากล้องค้าง ให้ถอดแบตแล้วใส่ใหม่ และใช้การ์ดที่ไม่มีข้อมูลสำคัญ')}</p></div>`,

    `<h2>${T('Download the installer', 'ดาวน์โหลดโปรแกรมติดตั้ง')}</h2>
     <p>${T('A portable program with the app built in: nothing to install on the computer. Pick your computer, then unzip the file.', 'โปรแกรมพกพาที่มีแอปอยู่ในตัวแล้ว ไม่ต้องติดตั้งลงคอม เลือกตามเครื่องของคุณ แล้วแตกไฟล์ zip')}</p>
     <div style="display:flex;gap:12px;flex-wrap:wrap">${os === 'mac' ? macs + win : win + macs}</div>
     <p class="small" style="margin-top:14px">${T('Not sure which Mac? Apple menu › About This Mac: “Chip: Apple M…” is Apple, “Processor: Intel” is Intel.', 'ไม่แน่ใจว่า Mac แบบไหน? เมนู Apple › About This Mac ถ้าเขียน “Chip: Apple M…” คือชิป Apple ถ้าเขียน “Processor: Intel” คือ Intel')}</p>
     <p class="small"><a class="link" href="${u(S.files.sums)}">SHA256SUMS.txt</a> · <a class="link" href="${GH(S.release)}/releases/tag/${S.tag}">${T('Release page ↗', 'หน้า release ↗')}</a></p>`,

    `<h2>${T('Install with one click', 'ติดตั้งแบบคลิกเดียว')}</h2>
     <ol class="steps-list" style="display:grid;gap:12px;padding-left:1.2em">
      <li>${T('On the camera:', 'ที่กล้อง:')} ${path('MENU', 'Setup', 'USB Connection', 'MTP')}</li>
      <li>${T('Open the installer.', 'เปิดโปรแกรมติดตั้ง')}
        <p class="small muted">${T('<b>Windows</b>, the first time: “Windows protected your PC” › <b>More info</b> › <b>Run anyway</b>.', '<b>Windows</b> ครั้งแรก: ถ้าขึ้น “Windows protected your PC” กด <b>More info</b> › <b>Run anyway</b>')}<br>
        ${T('<b>Mac</b>, the first time: if it can’t be opened, System Settings › Privacy &amp; Security › <b>Open Anyway</b>, then open it again. Quit Photos and Image Capture first.', '<b>Mac</b> ครั้งแรก: ถ้าเปิดไม่ได้ ไปที่ System Settings › Privacy &amp; Security › กด <b>Open Anyway</b> แล้วเปิดอีกครั้ง ปิดแอป Photos และ Image Capture ก่อน')}</p></li>
      <li>${T('Connect the camera with a USB cable that carries data, straight into the computer.', 'เสียบสาย USB จากกล้องเข้าคอมตรงๆ (ใช้สายที่ส่งข้อมูลได้ ไม่ผ่าน hub)')}</li>
      <li>${T('Wait about a minute, until it says <b>Done!</b> in green. Then unplug the camera.', 'รอราว 1 นาที จนขึ้น <b>Done!</b> สีเขียว แล้วถอดสาย')}</li></ol>
     <p class="tip">${T('The installer names your camera. On a beta camera it says the app is not yet tested on that body and installs anyway. On a PlayMemories camera that is not on the list (such as the QX1) it stops and asks: press “Install anyway” only if you want to try.', 'โปรแกรมจะบอกว่าเสียบกล้องรุ่นไหน ถ้าเป็นรุ่น Beta จะบอกว่ายังไม่เคยทดสอบบนรุ่นนี้แล้วลงต่อเลย ถ้าเป็นกล้อง PlayMemories ที่ไม่อยู่ในรายการ (เช่น QX1) จะหยุดถามก่อน กด “Install anyway” เฉพาะถ้าอยากลอง')}</p>
     <p class="small">${T('Not found? Check the camera is on and set to MTP (Mass Storage works on Windows too), unplug and plug in again, press “Try again”. Still stuck: press “Copy log” and send it to us.', 'ไม่เจอกล้อง? เช็กว่ากล้องเปิดอยู่และตั้งเป็น MTP (บน Windows ใช้ Mass Storage ก็ได้) ถอดสายแล้วเสียบใหม่ กด “Try again” ถ้ายังไม่ได้ กด “Copy log” แล้วส่งมาให้เรา')}</p>`,

    `<h2>${T('Or install it yourself', 'หรือติดตั้งเอง')}</h2>
     <p>${T('If the one-click installer doesn’t work for you, install the app file with Sony-PMCA-RE by ma1co, the free tool the installer is built on.', 'ถ้าโปรแกรมคลิกเดียวใช้ไม่ได้ ติดตั้งไฟล์แอปเองด้วย Sony-PMCA-RE ของ ma1co ซึ่งเป็นเครื่องมือฟรีตัวเดียวกับที่โปรแกรมคลิกเดียวใช้อยู่ข้างใน')}</p>
     <div style="display:flex;gap:12px;flex-wrap:wrap"><a class="btn" href="${u(S.files.apk)}">${T('Download', 'ดาวน์โหลด')} ${S.files.apk}</a><a class="btn ghost" href="${S.pmca}" target="_blank" rel="noopener">Sony-PMCA-RE ↗</a></div>
     <h3 style="margin-top:22px">${T('With a window (pmca-gui)', 'แบบมีหน้าต่าง (pmca-gui)')}</h3>
     <ol style="display:grid;gap:8px;padding-left:1.2em">
      <li>${T('From the Sony-PMCA-RE release page, download <b>pmca-gui</b> for Windows (<code>-win.exe</code>) or Mac (<code>-osx</code>).', 'จากหน้า release ของ Sony-PMCA-RE ดาวน์โหลด <b>pmca-gui</b> ของ Windows (<code>-win.exe</code>) หรือ Mac (<code>-osx</code>)')}</li>
      <li>${T('On the camera:', 'ที่กล้อง:')} ${path('MENU', 'Setup', 'USB Connection', 'MTP')} ${T('Connect it with USB.', 'แล้วเสียบสาย USB')}</li>
      <li>${T('Open pmca-gui, tab <b>Install app</b> › <b>Select an apk</b> › <b>Open apk…</b> › pick', 'เปิด pmca-gui ไปแท็บ <b>Install app</b> › เลือก <b>Select an apk</b> › กด <b>Open apk…</b> › เลือกไฟล์')} <code>${S.files.apk}</code></li>
      <li>${T('Press <b>Install selected app</b> and wait until it says the task completed.', 'กด <b>Install selected app</b> แล้วรอจนขึ้นว่าเสร็จ (Task completed)')}</li></ol>
     <h3 style="margin-top:22px">${T('From the command line (pmca-console)', 'แบบพิมพ์คำสั่ง (pmca-console)')}</h3>
     <p class="small">${T('Put pmca-console and the app file in one folder, open a terminal there, and run:', 'วาง pmca-console กับไฟล์แอปไว้โฟลเดอร์เดียวกัน เปิด terminal ที่โฟลเดอร์นั้น แล้วพิมพ์:')}</p>
     <p class="label">Windows (PowerShell)</p>${code(`Get-FileHash .\\${S.files.apk}\n.\\pmca-console-v0.18-win.exe install -f .\\${S.files.apk}`)}
     <p class="label">Mac (Terminal)</p>${code(`shasum -a 256 ${S.files.apk}\nchmod +x pmca-console-v0.18-osx\nxattr -d com.apple.quarantine pmca-console-v0.18-osx\n./pmca-console-v0.18-osx install -f ${S.files.apk}`)}
     <p class="tip">${T('Check the SHA256 against SHA256SUMS.txt first. Use only the <code>install</code> command: the tool can do other things to a camera that you don’t want. On a Mac, quit Photos and Image Capture; if the camera still isn’t found, run <code>killall PTPCamera ptpcamerad</code> and try again.', 'เช็กค่า SHA256 ให้ตรงกับ SHA256SUMS.txt ก่อน ใช้แค่คำสั่ง <code>install</code> เท่านั้น เครื่องมือนี้ทำอย่างอื่นกับกล้องได้อีกซึ่งเราไม่ต้องการ บน Mac ให้ปิด Photos และ Image Capture ถ้ายังไม่เจอกล้อง พิมพ์ <code>killall PTPCamera ptpcamerad</code> แล้วลองใหม่')}</p>`,

    `<h2>${T('Shoot your first roll', 'ถ่ายม้วนแรก')}</h2>
     ${path('MENU', 'Application List', 'M-Film')}
     <p>${T('Set the camera’s Quality to RAW+JPEG (compressed RAW): the darkroom develops the RAW files. Load a film from the shelf and shoot from inside the app; pictures taken outside M-Film are not on the roll.', 'ตั้ง Quality ของกล้องเป็น RAW+JPEG (RAW แบบบีบอัด) เพราะห้องมืดล้างจากไฟล์ RAW เลือกฟิล์มจากชั้นแล้วถ่ายจากในแอป รูปที่ถ่ายนอก M-Film จะไม่อยู่ในม้วน')}</p>
     <p class="small muted">${T('New version later: run the new installer the same way; your rolls and settings stay. Removing it: MENU › Application List › Application Management.', 'มีเวอร์ชันใหม่: ใช้โปรแกรมติดตั้งตัวใหม่แบบเดิม ม้วนและค่าที่ตั้งไว้ยังอยู่ครบ ถ้าจะลบแอป: MENU › Application List › Application Management')}</p>`,

    `<h2>${T('Tell us how it went', 'บอกผลให้เรารู้')}</h2>
     <p>${T('Especially on a beta camera: send the file <code>MFILM/MFILM.LOG</code> from the card, worked or not. It says which camera and firmware it ran on.', 'โดยเฉพาะรุ่น Beta: ส่งไฟล์ <code>MFILM/MFILM.LOG</code> จากการ์ดมาให้เรา ได้หรือไม่ได้ก็ตาม ในไฟล์บอกรุ่นกล้องและเฟิร์มแวร์ที่ใช้')}</p>
     <div style="display:flex;gap:12px;flex-wrap:wrap"><a class="btn" href="${FAMILIES.eos.repo}/issues/new/choose">${T('Send a report ↗', 'ส่งรายงาน ↗')}</a><a class="btn ghost" href="${CFG.site.instagram}">Instagram ↗</a></div>`,
  ];
}

/* ---------- boot ---------- */
/* the visitor's choice (mf-lang; mfilm.lang on the old site), else Thai for a Thai browser and English for the rest */
const savedLang = store.get('mf-lang') || store.get('mfilm.lang');
setLang(savedLang === 'th' || savedLang === 'en' ? savedLang : /^th\b/i.test(navigator.language || '') ? 'th' : 'en');
chrome();
setLang(document.documentElement.dataset.lang);
/* the photo and screenshot lists are optional: without them the page uses the images it ships with */
const getJson = u => fetch(u, { cache: 'no-cache' }).then(r => r.ok ? r.json() : null).catch(() => null);
const page = document.body.dataset.page;
const needShots = !!$('img[data-shot]');
Promise.all([getJson(CFG.data.photos), needShots ? getJson(CFG.data.darkroomShots) : null]).then(([p, shots]) => {
  PHOTOS = p;
  if (needShots) darkroomShots(shots);
  (PAGE[page] || (() => {}))();
  $$('.n-films').forEach(e => e.textContent = FILMS.length);
  $$('h1 .th, h2 .th, h3 .th').forEach(e => { if (e.innerHTML.includes(' ๆ')) e.innerHTML = MAI(e.innerHTML); });
  watch();
  import('./downloads.js?v=29').catch(e => console.error(e));
});
