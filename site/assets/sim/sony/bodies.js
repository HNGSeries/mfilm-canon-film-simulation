// The Sony bodies M-Film Sony runs on, from the back: HNGSeries' photos with the LCD cut out
// (assets/img/sony-backs/<id>.webp), and where each of the buttons M-Film uses sits on them, in the pixels
// of view (the photo's size). screen: the LCD. wheel: the control wheel, its centre button and ring.
// Buttons M-Film doesn't use (Fn, AEL, C1-C3, the mode dial) are left as the photo shows them.
// lcd: 'full' for a 4:3 one (the app's layout is higher there), else 16:9. jpeg: a body without RAW.
// pad: four-way buttons that don't turn (the HX400's dial is at the thumb: DIAL_PREV, DIAL_NEXT).

const B = (id, model, name, screen, wheel, keys, shutter = null) => ({ id, model, name, view: [2720, 1530], screen, wheel, keys, shutter });
const N = (id, model, name, view, opts, screen, wheel, keys, shutter = null) => ({ ...B(id, model, name, screen, wheel, keys, shutter), view, ...opts });
/** Another body with the same back. */
const same = (model, name, as) => ({ ...as, model, name });
const FULL = { lcd: 'full' }, JPEG = { lcd: 'full', jpeg: true };

const A7 = N('a7', 'ILCE-7', 'Sony a7', [1600, 1140], FULL, [260, 510, 977, 1051], { x: 1224, y: 845, r: 101, c: 48 },
    [['MENU', 279, 352, 31, 121], ['PLAY', 1142, 1031, 47], ['TRASH', 1283, 1031, 47], ['MOVIE', 1526, 503, 34]]);
const A7M2 = N('a7m2', 'ILCE-7M2', 'Sony a7 II', [1600, 1123], FULL, [222, 495, 913, 1016], { x: 1205, y: 837, r: 102, c: 47 },
    [['MENU', 318, 373, 27, 118], ['PLAY', 1126, 1017, 46], ['TRASH', 1265, 1017, 46], ['MOVIE', 1507, 489, 37]]);
const RX100M3 = N('rx100m3', 'DSC-RX100M3', 'Sony RX100 III', [1600, 929], FULL, [137, 136, 1079, 845], { x: 1393, y: 631, r: 125, c: 60 },
    [['MENU', 1482, 449, 42], ['PLAY', 1303, 820, 42], ['TRASH', 1482, 820, 42], ['MOVIE', 1481, 191, 35]]);

export const SONY_BODIES = [
  B('a5000', 'ILCE-5000', 'Sony a5000', [375, 531, 1749, 1305], { x: 2203, y: 912, r: 180, c: 80 },
    [['MENU', 2057, 600, 66], ['PLAY', 2057, 1245, 66], ['TRASH', 2303, 1245, 66], ['MOVIE', 2290, 277, 52]], [2045, 172, 270, 70]),
  B('a5100', 'ILCE-5100', 'Sony a5100', [261, 495, 1785, 1373], { x: 2296, y: 946, r: 195, c: 97 },
    [['MENU', 2134, 577, 70], ['PLAY', 2134, 1308, 70], ['TRASH', 2412, 1308, 70], ['MOVIE', 2389, 206, 55]], [2117, 97, 300, 70]),
  B('a6000', 'ILCE-6000', 'Sony a6000', [472, 626, 1577, 1251], { x: 1989, y: 946, r: 146, c: 70 },
    [['MENU', 1605, 465, 80, 160], ['PLAY', 1870, 1205, 62], ['TRASH', 2073, 1205, 62], ['MOVIE', 2296, 473, 40]]),
  B('a6300', 'ILCE-6300', 'Sony a6300', [346, 591, 1650, 1334], { x: 2124, y: 974, r: 170, c: 83 },
    [['MENU', 1621, 397, 80, 160], ['PLAY', 1985, 1273, 65], ['TRASH', 2222, 1273, 65], ['MOVIE', 2465, 417, 40]]),
  B('a6500', 'ILCE-6500', 'Sony a6500', [366, 586, 1648, 1322], { x: 2115, y: 963, r: 167, c: 81 },
    [['MENU', 1619, 390, 80, 160], ['PLAY', 1985, 1266, 65], ['TRASH', 2218, 1266, 65], ['MOVIE', 2463, 410, 40]]),
  A7,
  same('ILCE-7R', 'Sony a7R', A7),
  same('ILCE-7S', 'Sony a7S', A7),
  A7M2,
  same('ILCE-7RM2', 'Sony a7R II', A7M2),
  same('ILCE-7SM2', 'Sony a7S II', A7M2),
  RX100M3,
  same('DSC-RX100M4', 'Sony RX100 IV', RX100M3),
  N('rx100m5', 'DSC-RX100M5', 'Sony RX100 V', [1600, 922], FULL, [147, 134, 1087, 838], { x: 1397, y: 625, r: 122, c: 61 },
    [['MENU', 1486, 444, 41], ['PLAY', 1309, 812, 41], ['TRASH', 1486, 812, 41], ['MOVIE', 1486, 189, 37]]),
  N('rx10m2', 'DSC-RX10M2', 'Sony RX10 II', [1600, 1061], FULL, [240, 449, 954, 983], { x: 1246, y: 756, r: 104, c: 48 },
    [['MENU', 260, 277, 37], ['PLAY', 1163, 942, 38], ['TRASH', 1305, 942, 38], ['MOVIE', 979, 280, 35]]),
  N('rx10m3', 'DSC-RX10M3', 'Sony RX10 III', [1600, 1117], FULL, [241, 481, 953, 1015], { x: 1251, y: 796, r: 102, c: 49 },
    [['MENU', 235, 307, 35], ['PLAY', 1170, 980, 37], ['TRASH', 1311, 980, 37], ['MOVIE', 968, 323, 35]]),
  N('rx1rm2', 'DSC-RX1RM2', 'Sony RX1R II', [1600, 1118], FULL, [235, 454, 1012, 1037], { x: 1298, y: 813, r: 115, c: 48 },
    [['MENU', 1211, 1006, 39], ['PLAY', 986, 336, 37, 129], ['TRASH', 1381, 1006, 39], ['MOVIE', 1501, 497, 31]], [1219, 245, 146, 48]),
  N('nex5r', 'NEX-5R', 'Sony NEX-5R', [1600, 835], {}, [178, 204, 1075, 709], { x: 1367, y: 456, r: 116, c: 56 },
    [['MENU', 1270, 239, 42], ['TRASH', 1270, 659, 42], ['MOVIE', 1240, 73, 31, 70]]),
  N('nex5t', 'NEX-5T', 'Sony NEX-5T', [1600, 837], {}, [184, 211, 1068, 706], { x: 1371, y: 459, r: 114, c: 56 },
    [['MENU', 1273, 238, 42], ['TRASH', 1273, 661, 42], ['MOVIE', 1239, 71, 30, 70]]),
  N('nex6', 'NEX-6', 'Sony NEX-6', [1600, 858], {}, [245, 326, 1055, 785], { x: 1272, y: 573, r: 104, c: 49 },
    [['PLAY', 992, 222, 27, 112], ['MENU', 1181, 379, 39], ['TRASH', 1181, 757, 39], ['MOVIE', 1492, 219, 33]]),
  N('hx60', 'DSC-HX60V', 'Sony HX60V', [1600, 963], JPEG, [218, 212, 1117, 868], { x: 1374, y: 647, r: 110, c: 34 },
    [['MENU', 1282, 843, 38], ['PLAY', 1288, 452, 43], ['TRASH', 1466, 843, 38], ['MOVIE', 1483, 226, 45]], [1242, 26, 163, 38]),
  N('hx90', 'DSC-HX90V', 'Sony HX90V', [1600, 970], JPEG, [170, 152, 1124, 856], { x: 1415, y: 628, r: 100, c: 37 },
    [['MENU', 1472, 441, 36], ['PLAY', 1351, 828, 36], ['TRASH', 1470, 828, 36], ['MOVIE', 1482, 211, 36]], [1228, 30, 187, 43]),
  N('hx400', 'DSC-HX400V', 'Sony HX400V', [1600, 1190], { ...JPEG, pad: true }, [167, 497, 932, 1063], { x: 1257, y: 845, r: 125, c: 44 },
    [['MENU', 1163, 1053, 40], ['PLAY', 1164, 636, 42], ['TRASH', 1349, 1053, 40], ['MOVIE', 1036, 314, 37], ['DIAL_PREV', 1428, 411, 20, 72], ['DIAL_NEXT', 1505, 411, 20, 72]]),
  N('wx500', 'DSC-WX500', 'Sony WX500', [1600, 958], JPEG, [169, 151, 1124, 848], { x: 1415, y: 617, r: 105, c: 37 },
    [['MENU', 1471, 433, 37], ['PLAY', 1348, 818, 37], ['TRASH', 1469, 818, 37], ['MOVIE', 1477, 205, 36]], [1235, 29, 185, 38]),
];

/** The body for a model id from config.js (ILCE-5000 ...), the a5000 if it is not one of these. */
export const sonyBody = (model) => SONY_BODIES.find((b) => b.model === model) || SONY_BODIES[0];
