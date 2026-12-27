// The sunken belfry: one plan for everything. The stone is cut from it (tools/belfry), the game places doors, traps, foes and lights from it, the map is drawn from it. docs/BELFRY.md
// Metres, y up. The centre of the shaft is (0, 0); in the world the whole place stands at x + OX, far away from the abbey.
export const OX = 600;
export const FY = [36, 28, 20, 12, 0]; // floor heights: 1 threshold, 2 hanging gallery, 3 ossuary, 4 flooded choir, 5 bottom of the bell
export const WATER = 12.5, SH = { ap: 6, wall: 6.9, out: 10 }; // shaft: octagon (distance centre - side), arcade wall, gallery
export const GIB = { min: [-21, -.9, -21], n: [70, 78, 70], c: .6 }; // grid of the baked light (tools/belfry/gi.mjs)
export const FLOORS = ['문턱', '매달린 회랑', '납골당', '잠긴 성가대', '종의 바닥'];
// rooms: f floor, r [x0, x1, z0, z1], h height of the vault, sp where it springs, bays [along x, along z], columns stand where bays meet: no door, window or recess may lie on the edge of a bay (tools/belfry/reach.mjs looks); y other than the floor
export const ROOMS = [
  { id: 'a1', f: 0, n: '종루의 문턱', r: [-8, 8, 11, 20], h: 5.6, sp: 2.9, bays: [3, 3] },
  { id: 'b1', f: 0, n: '작은 종의 방', r: [-20, -10, 11, 20], h: 5.6, sp: 2.6, bays: [1, 1] },
  { id: 'c1', f: 0, n: '끊긴 회랑', r: [-20, -11, -9, 9], h: 5.4, sp: 2.4, bays: [1, 4] },
  { id: 'd1', f: 0, n: '추모실', r: [-20, -11, -20, -11], h: 5.4, sp: 2.6, bays: [3, 3] },
  { id: 'e1', f: 0, n: '순례자의 홀', r: [-9, 9, -20, -11], h: 5.8, sp: 3, bays: [5, 3] },
  { id: 'h1', f: 0, n: '승강기 위', r: [11, 20, -20, -11], h: 5.4, sp: 2.6, bays: [1, 1] },
  { id: 'g1', f: 0, n: '종지기의 창고', r: [11, 20, -9, 9], h: 5.2, sp: 2.4, bays: [1, 4] },
  { id: 'a2', f: 1, n: '종지기들의 침소', r: [-9, 9, 11, 20], h: 5.4, sp: 2.7, bays: [3, 3] },
  { id: 'b2', f: 1, n: '무너진 성물실', r: [-20, -11, 11, 20], h: 5.4, sp: 2.6, bays: [1, 1] },
  { id: 'c2', f: 1, n: '낡은 종들의 회랑', r: [-20, -11, -9, 9], h: 4.7, sp: 2.2, bays: [1, 3] },
  { id: 'e2', f: 1, n: '종탑지기의 연무장', r: [-9, 9, -20, -11], h: 5.6, sp: 2.8, bays: [3, 1] },
  { id: 'g2', f: 1, n: '첫째 종', r: [11, 20, -9, 9], h: 5.6, sp: 2.7, bays: [1, 3] },
  { id: 'c3', f: 2, n: '뼈의 회랑', r: [-20, -11, -9, 9], h: 5, sp: 2.4, bays: [1, 5] },
  { id: 'b3', f: 2, n: '숨은 기도실', r: [-20, -11, 11, 20], h: 5.2, sp: 2.5, bays: [1, 1] },
  { id: 'e3', f: 2, n: '가라앉은 예배당', r: [-9, 12.6, -20, -11], h: 6.2, sp: 3, bays: [4, 1] },
  { id: 'g3', f: 2, n: '무덤지기의 방', r: [11, 20, -9, 9], h: 6.6, sp: 4, bays: [1, 3] },
  { id: 'a3', f: 2, n: '둘째 종', r: [-9, 9, 11, 20], h: 5.6, sp: 2.9, bays: [3, 1] },
  { id: 'e4', f: 3, n: '성가대석', r: [-9, 9, -20, -11], h: 5.2, sp: 2.8, bays: [3, 1] },
  { id: 'c4', f: 3, n: '셋째 종', r: [-20, -11, -9, 9], h: 5.6, sp: 2.7, bays: [1, 3] },
  { id: 'g4', f: 3, n: '익사자의 방', r: [11, 20, -9, 9], h: 5.2, sp: 2.5, bays: [3, 3] },
  { id: 'h4', f: 3, n: '승강기 아래', r: [11, 20, -20, -11], h: 5.2, sp: 2.5, bays: [1, 1] },
  { id: 'a4', f: 3, n: '종의 문', r: [-9, 9, 11, 20], h: 5.4, sp: 2.7, bays: [3, 2] },
  { id: 'd4', f: 3, n: '벽 너머의 방', r: [-20, -11, -20, -11], h: 4.6, sp: 2.2, bays: [1, 1] },
];
// stair towers, 9 x 9 m inside: from y0 down to y1. rot 0: landing along the north side, down along east, south, west, north; the foot is the north-east corner. rot 2: turned by 180 degrees
export const TOWERS = [
  { id: 't1', c: [15.5, 15.5], y0: 36, y1: 28, rot: 0, f: 1, n: '남동 계단탑' }, { id: 't2', c: [-15.5, -15.5], y0: 28, y1: 20, rot: 2, f: 1, n: '북서 계단탑' },
  { id: 't3', c: [15.5, 15.5], y0: 20, y1: 12, rot: 0, f: 2, n: '남동 계단탑' }, { id: 't4', c: [-15.5, 15.5], y0: 12.6, y1: 3.1, rot: 0, f: 3, n: '바닥으로 가는 계단' },
];
// passages: ax the way one walks, c centre of the passage, len its length, w width, y floor. plain: no frame around it (hidden ones)
export const DOORS = [
  { id: 'a1b1', ax: 'x', c: [-9, 15.5], y: 36, len: 2, w: 2.2 }, { id: 'b1c1', ax: 'z', c: [-15.5, 10], y: 36, len: 2, w: 2.2 }, { id: 'c1d1', ax: 'z', c: [-15.5, -10], y: 36, len: 2, w: 2.2 }, { id: 'd1e1', ax: 'x', c: [-10, -15.5], y: 36, len: 2, w: 2.4 },
  { id: 'e1r1', ax: 'z', c: [0, -10.5], y: 36, len: 1.4, w: 2.6 }, { id: 'e1h1', ax: 'x', c: [10, -15.5], y: 36, len: 2, w: 2.4 }, { id: 'r1g1', ax: 'x', c: [10.5, 2.7], y: 36, len: 1.4, w: 2 }, { id: 'g1f1', ax: 'z', c: [15.5, 10], y: 36, len: 2, w: 2.2 }, { id: 'a1f1', ax: 'x', c: [9.5, 12.4], y: 36, len: 3, w: 2 },
  { id: 'c1r1', ax: 'x', c: [-10.5, -2.6], y: 36, len: 1.4, w: 1.8 },
  { id: 'f2a2', ax: 'x', c: [10, 18.8], y: 28, len: 2, w: 2 }, { id: 'f2g2', ax: 'z', c: [18.8, 10], y: 28, len: 2, w: 2 }, { id: 'a2b2', ax: 'x', c: [-10, 15.5], y: 28, len: 2, w: 2.2 }, { id: 'a2r2', ax: 'z', c: [0, 10.5], y: 28, len: 1.4, w: 2.4 }, { id: 'b2c2', ax: 'z', c: [-15.5, 10], y: 28, len: 2, w: 2.2 },
  { id: 'c2r2', ax: 'x', c: [-10.5, 0], y: 28, len: 1.4, w: 2.4 }, { id: 'c2d2', ax: 'z', c: [-15.5, -10], y: 28, len: 2, w: 2.2 }, { id: 'd2e2', ax: 'x', c: [-10, -12.4], y: 28, len: 2, w: 2 }, { id: 'e2r2', ax: 'z', c: [-1, -10.5], y: 28, len: 1.4, w: 2.4 }, { id: 'r2g2', ax: 'x', c: [10.5, -1], y: 28, len: 1.4, w: 2.2 },
  { id: 'd3c3', ax: 'z', c: [-18.8, -10], y: 20, len: 2.4, w: 2 }, { id: 'd3e3', ax: 'x', c: [-10, -18.8], y: 20, len: 2.4, w: 2 }, { id: 'c3b3', ax: 'z', c: [-15.5, 10], y: 20, len: 2.4, w: 2, plain: 1 }, { id: 'c3r3', ax: 'x', c: [-10.8, 0], y: 20, len: 2, w: 2.4 }, { id: 'e3r3', ax: 'z', c: [0.2, -10.5], y: 20, len: 1.4, w: 2 }, { id: 'e3q3', ax: 'z', c: [8.4, -8.2], y: 20, len: 6, w: 1.7 },
  { id: 'r3g3', ax: 'x', c: [10.5, 0], y: 20, len: 1.4, w: 2.4 }, { id: 'g3f3', ax: 'z', c: [15.5, 10], y: 20, len: 2, w: 2.2 }, { id: 'f3a3', ax: 'x', c: [10, 12.4], y: 20, len: 2, w: 2 }, { id: 'a3b3', ax: 'x', c: [-10, 15.5], y: 20, len: 2, w: 2 }, { id: 'a3r3', ax: 'z', c: [0, 10.5], y: 20, len: 1.4, w: 2.2 },
  { id: 'f4a4', ax: 'x', c: [10, 18.8], y: 12, len: 2, w: 2 }, { id: 'f4g4', ax: 'z', c: [18.8, 10], y: 12, len: 2, w: 2 }, { id: 'a4r4', ax: 'z', c: [0, 10.5], y: 12, len: 1.4, w: 3 }, { id: 'c4r4', ax: 'x', c: [-10.5, 0], y: 12, len: 1.4, w: 3 }, { id: 'e4r4', ax: 'z', c: [0, -10.5], y: 12, len: 1.4, w: 3 }, { id: 'r4g4', ax: 'x', c: [10.5, 0], y: 12, len: 1.4, w: 3 },
  { id: 'g4h4', ax: 'z', c: [15.5, -10], y: 12.6, len: 2, w: 2.4 }, { id: 'e4d4', ax: 'x', c: [-10, -15], y: 12, len: 2, w: 2, plain: 1 }, { id: 'a4t4', ax: 'x', c: [-10, 12.4], y: 12.6, len: 2, w: 2 },
];
export const LIFT = { r: [14, 17, -17, -14], y0: 12.6, y1: 36 };
// blocks one stands on or walks around: [x0, x1, z0, z1, y0, y1, kind]
export const BLOCKS = [
  [-20, -16.6, -20, -16.6, 36, 37.2, 'ledge'], // memorial room, shard on top
  [13.4, 15.4, 5.6, 7.2, 20, 21.2, 'tomb'], [16.6, 18.6, 5.8, 7.8, 20, 22.4, 'tomb'], [17.4, 20, -9, 3.9, 20, 23.6, 'ledge'], // keeper of the graves: up and up
  [-5.3, -3.3, -17.2, -13.6, 12, 20, 'pier'], [-1, 1.4, -17.2, -13, 12, 20, 'pier'], [3.9, 5.8, -17, -13.8, 12, 20, 'pier'], // islands of the sunken chapel, standing in the choir below
  [-9, 9, -20, -18.3, 12, 14.3, 'stall'], [-9, 9, -18.3, -17.2, 12, 13.2, 'stall'], [11, 20, -9, -4.4, 12, 12.6, 'apron'], [11, 20, -20, -11, 12, 12.6, 'apron'],
  [-9, -7.7, 11.2, 13.6, 12, 12.3, 'dais'], [-19.6, -16.6, -2.4, 2.4, 12, 13, 'dais'], [13, 18, -8.6, -5.4, 28, 28.5, 'dais'], [-2.6, 2.6, 16.2, 20, 20, 20.6, 'dais'],
  [-7, -4.6, -4.4, -2.6, 12, 12.95, 'slab'], [-4, -1.8, 6.9, 8.6, 12, 12.95, 'slab'], [2.4, 4.6, -8.2, -6.4, 12, 12.95, 'slab'], [6.2, 8.2, 3, 4.8, 12, 12.95, 'slab'], // dry stones in the black water
  [-7, -4.4, 13.2, 15, 12, 12.95, 'slab'], [3.6, 6.2, 15.8, 17.6, 12, 12.95, 'slab'], [12.4, 14.2, 3, 5.4, 12, 12.95, 'slab'],
];
// holes: [x0, x1, z0, z1, y0, y1, rough]
export const HOLES = [
  [-20, -11, 1.2, 3.8, 33.7, 36.3, 0], // the first gap
  [-19, -16.2, 16.2, 19, 24, 28.3, 0], // cracked floor of the relic room, above the hidden chapel
  [-7.4, 8, -19.4, -12.4, 14.9, 20.3, 1], // sunken chapel
  [6.4, 10.1, -4.05, -2.35, 15.2, 20.3, 0], // cracked slab of the third gallery
];
// broken gallery: what is missing of the ring at each floor, polygons in x, z
export const BREAKS = [
  [[[-10.6, -6.2], [-5.4, -6.2], [-5.4, 4.4], [-3.4, 5.4], [-3.4, 10.4], [-10.6, 10.4]], [[5.4, -2.6], [10.1, -2.6], [10.1, .8], [5.4, .8]]],
  [[[3.2, 5.2], [5.2, 3], [10.4, 3], [10.4, 10.4], [3.2, 10.4]], [[3.4, -10.4], [10.4, -10.4], [10.4, -4.7], [5.4, -4.7], [3.4, -5.6]]],
  [[[-10.4, 4.3], [-5.2, 4.3], [-3, 5.6], [-3, 10.1], [-10.4, 10.1]], [[3, 10.1], [3, 5.6], [5.2, 4.3], [10.4, 4.3], [10.4, 10.1]]],
];
// faces of the shaft (0 east, then clockwise seen from above: south-east, south, ...): rail 1, open passage 0
export const RAILS = [[1, 1, 1, 0, 0, 0, 1, 1], [0, 0, 1, 1, 0, 1, 1, 0], [1, 0, 0, 0, 1, 1, 1, 1]];
export const PLINTHS = [0, 1, 2, 3, 4, 5].map((k) => { const a = (30 + 60 * k) * Math.PI / 180; return [+(Math.cos(a) * 8.4).toFixed(2), +(Math.sin(a) * 8.4).toFixed(2)]; });
export const ARENA = { ap: 13, sp: 4, h: 10, hole: 3.4, balcony: [-8.6, 8.6, 3.1] };
// recesses in a wall behind which somebody waits (plastered over): ax the way out of the wall, sign, centre of the opening, floor
export const NICHES = [{ id: 'n1', ax: 'z', s: 1, c: [5.6, 20], y: 28 }, { id: 'n2', ax: 'x', s: -1, c: [-20, -3.6], y: 20 }, { id: 'n3', ax: 'x', s: 1, c: [-11, 3.6], y: 20 }];
// barred windows: ax the way one looks, centre, sill, width
export const WINDOWS = [{ ax: 'z', c: [0, 10.5], y: 36.95, w: 4.4, sp: 1, h: 1.7 }, { ax: 'z', c: [5, 10.5], y: 28.95, w: 1.5, sp: 1.1, h: 1.1 }, { ax: 'x', c: [-10.5, -5.2], y: 28.95, w: 1.5, sp: 1, h: 1.1 }, { ax: 'x', c: [10.5, -6.2], y: 28.95, w: 1.5, sp: 1, h: 1.1 }, { ax: 'z', c: [-3.6, -10.5], y: 36.95, w: 1.5, sp: 1.1, h: 1.1 }, { ax: 'x', c: [10.5, -4.6], y: 20.95, w: 1.5, sp: 1.1, h: 1.1 }, { ax: 'x', c: [10.5, 6], y: 12.95, w: 1.5, sp: 1, h: 1.1 }, { ax: 'x', c: [-10.5, 5.4], y: 12.95, w: 1.5, sp: 1, h: 1.1 }];
