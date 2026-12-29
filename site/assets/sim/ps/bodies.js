// The ten PowerShots M-Film runs on, from the back: photos (assets/img/pshot-backs/<k>.webp, the LCD cut out), and
// where each button that M-Film uses sits on them, in the photo's pixels.
//
//   k        CHDK's name of the camera, and of its program (site/fos/ps/<k>.wasm)
//   raw      its name for mkcr2; sensor: the shape of its pictures
//   open     what is written on the button that opens M-Film; info: on the one that M-Film calls INFO
//   shutter  x, y, width. cap: the photo doesn't show the button (it is on the grip), so the page draws one
//   wifi     the Wi-Fi button is on the camera's right side: the page draws a tab there
//   dial     the four presses and the ring round them; c: SET's radius
//   keys     [key, x, y, radius, 'wide']. HOME is the open button. STAR: M-Film's PLAY on the G12, whose own
//            Playback button is always Canon's (mf_camera.h: MF_KEY_PLAY)
export const PS_BODIES = [
  { k: 'g7x2', name: 'PowerShot G7 X Mark II', raw: 'G7 X Mark II', sensor: '3:2', open: 'Wi-Fi', info: 'RING FUNC.',
    view: [1400, 871], screen: [182, 247, 810, 542], shutter: [975, 83, 141], wifi: [1366, 333],
    dial: { x: 1213, y: 592, r: 102, c: 38 },
    keys: [['PLAY', 1156, 767, 43], ['MENU', 1271, 767, 43], ['INFO', 1156, 420, 44]] },
  { k: 'g7x', name: 'PowerShot G7 X', raw: 'G7 X', sensor: '3:2', open: 'Wi-Fi', info: 'RING FUNC.',
    view: [1400, 884], screen: [198, 261, 811, 545], shutter: [968, 84, 144], wifi: [1365, 338],
    dial: { x: 1212, y: 605, r: 99, c: 37 },
    keys: [['PLAY', 1154, 778, 43], ['MENU', 1270, 778, 43], ['INFO', 1154, 429, 44]] },
  { k: 'g5x', name: 'PowerShot G5 X', raw: 'G5 X', sensor: '3:2', open: 'Wi-Fi', info: 'DISP.',
    view: [1400, 1019], screen: [237, 446, 742, 495], shutter: [988, 300, 136], wifi: [1359, 391],
    dial: { x: 1215, y: 757, r: 91, c: 33 },
    keys: [['PLAY', 1163, 914, 39], ['MENU', 1267, 914, 39], ['INFO', 1267, 598, 38]] },
  { k: 'g16', name: 'PowerShot G16', raw: 'G16', sensor: '4:3', open: 'S', info: '✱',
    view: [1400, 1074], screen: [121, 400, 774, 576], shutter: [1140, 172, 144],
    dial: { x: 1185, y: 733, r: 124, c: 42 },
    keys: [['HOME', 1281, 419, 37], ['PLAY', 819, 284, 55, 'wide'], ['INFO', 1252, 555, 47], ['MENU', 1252, 916, 47]] },
  { k: 'g15', name: 'PowerShot G15', raw: 'G15', sensor: '4:3', open: 'S', info: '✱',
    view: [1400, 1084], screen: [137, 408, 790, 581], shutter: [1128, 185, 145],
    dial: { x: 1192, y: 743, r: 123, c: 40 },
    keys: [['HOME', 166, 273, 56, 'wide'], ['PLAY', 822, 272, 56, 'wide'], ['INFO', 1260, 560, 45], ['MENU', 1260, 923, 45]] },
  { k: 's110', name: 'PowerShot S110', raw: 'S110', sensor: '4:3', open: 'RING FUNC.', info: '',
    view: [1400, 946], screen: [79, 194, 892, 689], shutter: [981, 95, 167],
    dial: { x: 1219, y: 644, r: 119, c: 47 },
    keys: [['INFO', 1152, 462, 51], ['PLAY', 1152, 826, 49], ['MENU', 1283, 826, 49]] },
  { k: 'g1x', name: 'PowerShot G1 X', raw: 'G1 X', sensor: '4:3', open: 'S', info: '✱',
    view: [1400, 995], screen: [214, 393, 734, 531], shutter: [1112, 153, 133],
    dial: { x: 1241, y: 691, r: 114, c: 40 },
    keys: [['HOME', 204, 254, 60, 'wide'], ['PLAY', 912, 248, 60, 'wide'], ['INFO', 1299, 523, 43], ['MENU', 1303, 863, 43]] },
  { k: 'sx50hs', name: 'PowerShot SX50 HS', raw: 'SX50 HS', sensor: '4:3', open: 'S', info: 'DISP.',
    view: [1400, 1101], screen: [205, 519, 670, 500], shutter: [1260, 280, 100], cap: true,
    dial: { x: 1202, y: 758, r: 127, c: 41 },
    keys: [['HOME', 190, 383, 48], ['PLAY', 859, 373, 49], ['INFO', 1132, 950, 47], ['MENU', 1267, 949, 47]] },
  { k: 'g12', name: 'PowerShot G12', raw: 'G12', sensor: '4:3', open: 'S', info: 'DISP.',
    view: [1400, 1043], screen: [216, 447, 716, 525], shutter: [1096, 143, 137],
    dial: { x: 1224, y: 702, r: 113, c: 37 },
    keys: [['HOME', 159, 284, 38], ['PLAY', 910, 283, 55, 'wide'], ['INFO', 1150, 889, 45], ['MENU', 1298, 889, 45], ['STAR', 1290, 312, 47]] },
  { k: 's95', name: 'PowerShot S95', raw: 'S95', sensor: '4:3', open: 'S', info: 'DISP.',
    view: [1400, 902], screen: [91, 192, 847, 637], shutter: [964, 77, 161],
    dial: { x: 1185, y: 600, r: 119, c: 46 },
    keys: [['HOME', 1116, 414, 51], ['PLAY', 1251, 414, 51], ['INFO', 1116, 787, 51], ['MENU', 1251, 787, 51]] },
];

/** The body for CHDK's name of a camera, the G7 X Mark II if it is not one of these. */
export const psBody = (k) => PS_BODIES.find((b) => b.k === k) || PS_BODIES[0];
