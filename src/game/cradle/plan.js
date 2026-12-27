// The cradle of fire: one plan for everything, like the belfry's (docs/CRADLE.md). The stone is cut from it (tools/cradle), the game places lava, vents, crusts, doors, foes and lights from it, the map is drawn from it.
// Metres, y up. The centre of the crater is (0, 0); in the world the whole place stands at x + OX. Angles in degrees from east (+x) towards south (+z).
export const OX = 1200;
export const FY = [36, 27, 18, 9, -3]; // floor heights: 1 brow of ash, 2 forge, 3 obsidian galleries, 4 throat of the mountain, 5 the cradle
export const LV = [26.2, 17.2, 8.2, -3.9]; // how high the lava stands after 0, 1, 2, 3 sluices
export const CR = 13, EDGE = 27; // radius of the crater, half the width of the brow
export const GIB = { min: [-28.8, -5.2, -28.8], n: [72, 60, 72], c: .8 }; // grid of the baked light, one per lava level
export const FLOORS = ['재의 턱', '단야장', '흑요석 갱도', '산의 목', '요람'];
const { cos, sin, PI, hypot, max, min, abs } = Math; export const pol = (a, r) => [+(cos(a * PI / 180) * r).toFixed(3), +(sin(a * PI / 180) * r).toFixed(3)];
// k: hall = masonry of the smith monks (vaults), cave = hewn or grown. r [x0, x1, z0, z1], h height, sp where the vault springs, bays along x and z
export const ROOMS = [
  { id: 'n2', f: 1, k: 'hall', n: '주조 홀', r: [-13, 13, -27, -17], h: 5.6, sp: 4.4, bays: [3, 1] }, { id: 'nw2', f: 1, k: 'hall', n: '풀무실', r: [-27, -15, -27, -15], h: 5.4, sp: 2.7, bays: [1, 1] },
  { id: 'w2', f: 1, k: 'hall', n: '첫째 수문', r: [-27, -17, -13, 13], h: 5.6, sp: 2.9, bays: [1, 3] }, { id: 'sw2', f: 1, k: 'hall', n: '무기고', r: [-27, -15, 15, 27], h: 5, sp: 2.5, bays: [3, 3] },
  { id: 's2', f: 1, k: 'hall', n: '용암 저장고', r: [-13, 13, 17, 27], y: 23.4, h: 9, sp: 6.4, bays: [3, 1] }, { id: 'se2', f: 1, k: 'hall', n: '담금질실', r: [15, 27, 15, 27], h: 5.2, sp: 2.6, bays: [1, 1] }, { id: 'e2', f: 1, k: 'hall', n: '모루의 길', r: [17, 27, -13, 13], h: 5.6, sp: 2.9, bays: [1, 3] },
  { id: 'w3', f: 2, k: 'cave', n: '흑요석 채굴장', r: [-27, -17, -13, 13], h: 6, sp: 2.6, m: 3 }, { id: 'nw3', f: 2, k: 'cave', n: '광부의 은신처', r: [-27, -16, -27, -15.4], h: 4.4, sp: 1.9, m: 3 }, { id: 'n3', f: 2, k: 'cave', n: '거울 갱도', r: [-13, 13, -26.6, -17], h: 5, sp: 2.6, m: 5 },
  { id: 'e3', f: 2, k: 'cave', n: '둘째 수문', r: [17, 27, -13, 13], h: 6, sp: 2.8, m: 3 }, { id: 'se3', f: 2, k: 'cave', n: '감압실', r: [15.4, 27, 15.4, 27], h: 5, sp: 2.2, m: 3 }, { id: 's3', f: 2, k: 'cave', n: '재의 방', r: [-13, 13, 17, 27], h: 4, sp: 1.9, m: 3 },
  { id: 'w4', f: 3, k: 'cave', n: '알의 방', r: [-27, -17.6, -13, 13], h: 5.6, sp: 2, m: 3 }, { id: 'nw4', f: 3, k: 'cave', n: '뼈 무덤', r: [-27, -15.4, -27, -15.4], h: 5, sp: 1.8, m: 3 }, { id: 'n4', f: 3, k: 'cave', n: '하콘의 단조대', r: [-13, 13, -27, -17.6], h: 6.6, sp: 3, m: 2 },
  { id: 'ne4', f: 3, k: 'cave', n: '샘', r: [15.4, 27, -27, -15.4], h: 5, sp: 2, m: 3 }, { id: 'e4', f: 3, k: 'cave', n: '끓는 못', r: [17.6, 27, -13, 13], h: 6, sp: 2.2, m: 3 }, { id: 'se4', f: 3, k: 'cave', n: '숨의 굴뚝', r: [15.4, 27, 15.4, 27], h: 5, sp: 2.2, m: 3 }, { id: 's4', f: 3, k: 'cave', n: '먹이 터', r: [-13, 13, 17.6, 27], h: 5, sp: 2, m: 3 },
];
// stairs in a square tower, 12 x 12 m inside: landing along the north side, down along one side, south, the other side, north; fx -1 turns first west
export const TOWERS = [{ id: 't1', c: [21, -21], y0: 36, y1: 27, fx: -1, f: 0, n: '권양기 탑' }, { id: 't2', c: [-21, 21], y0: 9, y1: -3, fx: 1, f: 3, n: '마지막 계단' }];
// passages: ax the way one walks, c centre, y floor, len, w; k rock = grown, no frame; hall = arch of dressed stone
export const DOORS = [
  { id: 'n1t1', ax: 'x', c: [14.5, -25.6], y: 36, len: 1.8, w: 2 }, { id: 'gate', ax: 'z', c: [20.6, 3], y: 36, len: 1.6, w: 2.4 },
  { id: 't1n2', ax: 'x', c: [14, -19.6], y: 27, len: 2, w: 2.4 }, { id: 't1e2', ax: 'z', c: [20.6, -14], y: 27, len: 2, w: 2.4 }, { id: 'n2nw2', ax: 'x', c: [-14, -23.4], y: 27, len: 2, w: 2.2 }, { id: 'nw2w2', ax: 'z', c: [-23.6, -14], y: 27, len: 2, w: 2.2 }, { id: 'w2sw2', ax: 'z', c: [-21, 14], y: 27, len: 2, w: 2.2 },
  { id: 'sw2s2', ax: 'x', c: [-14, 21], y: 27, len: 2, w: 2.2 }, { id: 's2se2', ax: 'x', c: [14, 20.6], y: 27, len: 2, w: 2.2 }, { id: 'se2e2', ax: 'z', c: [20.6, 14], y: 27, len: 2, w: 2.2 },
  { id: 'n2r2', ax: 'z', c: [0, -16.1], y: 27, len: 2.2, w: 2.6 }, { id: 'w2r2', ax: 'x', c: [-16.1, 0], y: 27, len: 2.2, w: 3 }, { id: 'e2r2', ax: 'x', c: [15.4, 6.7], y: 27, len: 3.4, w: 2 },
  { id: 'w3r3', ax: 'x', c: [-16, 0], y: 18, len: 2.6, w: 2.8, k: 'rock' }, { id: 'w3nw3', ax: 'z', c: [-23.5, -14.2], y: 18, len: 2.8, w: 2.5, k: 'rock' }, { id: 'nw3n3', ax: 'x', c: [-14.5, -21.6], y: 18, len: 3.4, w: 2, k: 'rock' }, { id: 'n3r3', ax: 'z', c: [3.6, -16], y: 18, len: 2.8, w: 2.4, k: 'rock' },
  { id: 'e3r3', ax: 'x', c: [16, 0], y: 18, len: 2.6, w: 2.8, k: 'rock' }, { id: 'e3se3', ax: 'z', c: [21.4, 14.2], y: 18, len: 2.8, w: 2.2, k: 'rock' }, { id: 's3se3', ax: 'x', c: [14.2, 21], y: 18, len: 2.8, w: 2.2, k: 'rock' }, { id: 's3r3', ax: 'z', c: [0, 16], y: 18, len: 2.8, w: 2.4, k: 'rock' },
  { id: 'w4r4', ax: 'x', c: [-16.8, 0], y: 9, len: 2.4, w: 3, k: 'rock' }, { id: 'n4r4', ax: 'z', c: [0, -16.8], y: 9, len: 2.4, w: 3, k: 'rock' }, { id: 's4r4', ax: 'z', c: [0, 16.8], y: 9, len: 2.4, w: 2.6, k: 'rock' }, { id: 'e4r4', ax: 'x', c: [15.2, -10.3], y: 9, len: 5.6, w: 2.2, k: 'rock' },
  { id: 'w4nw4', ax: 'z', c: [-22.4, -14.2], y: 9, len: 2.8, w: 2.2, k: 'rock' }, { id: 'nw4n4', ax: 'x', c: [-14.2, -21.4], y: 9, len: 2.8, w: 2.2, k: 'rock' }, { id: 'n4ne4', ax: 'x', c: [14.2, -20.4], y: 9, len: 2.8, w: 2.2, k: 'rock' }, { id: 'e4se4', ax: 'z', c: [20.4, 14.2], y: 9, len: 2.8, w: 2.2, k: 'rock' }, { id: 's4se4', ax: 'x', c: [14.2, 20.6], y: 9, len: 2.8, w: 2.2, k: 'rock' }, { id: 'w4t2', ax: 'z', c: [-21, 14], y: 9, len: 2.4, w: 2.4 },
];
// ledges cut into the wall of the crater: floor, from, to (degrees), outer radius. Whoever is thrown up by the lava finds the shore here
export const RINGS = [[1, 248, 292, 15.5], [1, 158, 202, 15.5], [1, 8, 52, 15.5], [2, 148, 206, 15.6], [2, 258, 396, 15.6], [2, 72, 108, 15.6], [3, 0, 360, 16.2]];
export const SPIRAL = { a0: 346, a1: 166, r0: 10.5, r1: 13.4, y0: 18, y1: 9 }; // columns that stand free once the second sluice is open: down against the clock
export const BRIDGE = { w: 1.65, posts: [-8.4, -2.8, 2.8, 8.4], z: -1.2, r: .5, h: 3.1 };
export const TUBE = { p: [[-8.6, 23.4, 24.3], [-19.6, 21.1, 24.3], [-22.6, 20.3, 22.6], [-23.5, 19.7, 19.6], [-23.5, 18, 12.4]], r: 1.95, bays: [[-14.6, 22.05, 26.2], [-25.4, 19.05, 17]], pocket: [-14.1, 24.9, 24.3] }; // the way the lava ran out: a floor line, two hollows to press into, the pocket of the boulder
export const FLUE = { c: [23.2, 23.2], r: 1.6 }; // the chimney through all floors
// brow (floor 1): the high terrace in the west (a cliff, reached on steam), the ramp down from it, the broken place in the north, a ledge in the crater's wall
export const BROW = { high: 40.5, cliff: 150, top: 212, foot: 250, pit: [-1.8, 1.8, -26.4, -14.8, 33.4], ledge: [75, 12.1, 1.8, 32.4], crack: [27.9, 15.6] };
// blocks one stands on or walks around: [x0, x1, z0, z1, y0, y1, kind]
export const BLOCKS = [
  [11, 13, -23.3, -21.7, 27, 27.95, 'iron'], [11, 13, -25.3, -23.3, 27, 28.8, 'iron'], [-13, 13, -27, -25.3, 29.1, 29.5, 'loft'], [-3.4, 3.4, -23.6, -20.4, 27, 27.75, 'mould'], // casting hall: steps, loft, the mould
  [-13, -9.4, 17, 27, 23.4, 27, 'pier'], [9.4, 13, 17, 27, 23.4, 27, 'pier'], [-5.7, -3.5, 20.6, 22.8, 23.4, 27, 'pier'], [3.4, 5.5, 20.3, 22.5, 23.4, 27, 'pier'], [-.8, 1, 24.7, 26.4, 23.4, 27, 'pier'], // reservoir
  [21, 27, -13, -9.2, 18, 19.4, 'dais'], [-19.8, -17.6, -3, 3, 9, 9.35, 'dais'], [23.2, 27.6, -27.6, -22.8, 7.6, 9.2, 'dais'],
  [20.4, 23.4, -1.6, 1.4, 7.6, 9, 'pier'], // the island in the boiling pool
];
// ramps: [x0, x1, z0, z1, ax, ya, yb]: height goes from ya at the low coordinate to yb at the high one
export const RAMPS = [[-9.6, -1, 17, 18.9, 'x', 27, 23.4], [1, 9.6, 25.1, 27, 'x', 23.4, 27], [17.2, 21.05, -12.4, -10.4, 'x', 18, 19.4]];
// where the lava runs or stands at each level: discs [cx, cz, r1, r0], strips [x0, x1, z0, z1]; bed: what is cut out of the floor for it [.., y of the bottom]
export const LAVA = [
  { disc: [[0, 0, 13.7, 0]], rect: [[-8.3, -5.7, -27, -12], [5.7, 8.3, -27, -12], [12, 27, -2.5, 2.5], [-9.6, 9.6, 17, 27], [-1.9, 1.9, 12.4, 17]] },
  { disc: [[0, 0, 13.7, 0]], rect: [] },
  { disc: [[0, 0, 13.7, 0]], rect: [[18, 27, -7.6, 7.6], [17.4, 27.4, -27.4, -15], [-10.6, -4.6, 21, 25.6], [5, 10.6, 19, 23.4], [-27, -15, 15, 27]] },
  { disc: [[0, 0, 21, 15.6]], rect: [] },
];
export const BEDS = [[-8.3, -5.7, -27, -12, 26.02], [5.7, 8.3, -27, -12, 26.02], [12, 27, -2.5, 2.5, 26.02], [18, 27.4, -7.6, 7.6, 8.02], [17.4, 27.6, -27.6, -14.8, 8.02], [-10.6, -4.6, 21, 25.6, 8.02], [5, 10.6, 19, 23.4, 8.02]];
export const inLava = (k, x, z) => { const L = LAVA[k]; for (const [a, b, r1, r0] of L.disc) { const q = hypot(x - a, z - b); if (q < r1 && q >= r0) return true; } for (const [x0, x1, z0, z1] of L.rect) if (x > x0 && x < x1 && z > z0 && z < z1) return true; return false; };
export const lavaGap = (k, x, z) => { const L = LAVA[k]; let d = 99; for (const [a, b, r1, r0] of L.disc) { const q = hypot(x - a, z - b); d = min(d, max(q - r1, r0 - q)); } for (const [x0, x1, z0, z1] of L.rect) d = min(d, max(x0 - x, x - x1, z0 - z, z - z1)); return d; }; // < 0 above lava
// the cradle itself: an island of columns in a moat; low platforms that stay dry when the tide comes, pillars to hide behind
export const NEST = { r: 16, wall: 20.4, spring: 1.4, top: 7.3, bed: -6, plat: [[0, 12.4], [88, 12.4], [178, 12.4], [246, 12.2], [294, 12.2]], pr: 1.95, ph: 1.15, cols: [[45, 11.6], [135, 11.6], [212, 11.6], [328, 11.6]], cr: .95, cradle: [270, 13.2] };
// crusts of cooled lava that carry one for a moment: [level, x, z, r]
export const CRUSTS = [[0, -7.4, 21.6, 1.15], [0, -1.7, 20.8, 1.15], [0, 1.5, 22.3, 1.1], [0, 7.4, 21.6, 1.15],
  [2, 21, -5.6, 1.15], [2, 24.6, -3.4, 1.1], [2, 22.8, 3.6, 1.15], [2, 20.4, 6, 1.05], [2, -3.9, 2.6, 1.2], [2, -6.6, 4.4, 1.2], [2, -9.4, 5.2, 1.2], [2, 3.8, 2.8, 1.2], [2, 6.4, 5.2, 1.2], [2, 8.4, 7.8, 1.2]];
export const ISLE = [2, 0, 0, 2.3]; // a big slab adrift in the middle of the throat, above it the breath that catches whoever jumps
export const RAFT = { lv: 1, r: 9.4, a: [166, 14], w: 1.5, T: 34 }; // the drifting slab on the lake of the third floor: along the southern arc and back
// vents: [id, x, y, z, r, height, kind]. white: always lifts; turn: lifts and burns in turns; lv: only while the lava stands at these levels
export const VENTS = [
  ['v1', -8.4, 36, 16.2, 1.15, 6.5, 'turn'], ['v2', -16, 36, 11.4, 1.3, 7.6, 'white'], ['v3', 0, 33.4, -20.6, 1.25, 5.6, 'white'], ['v4', 3.13, 32.4, 11.7, .8, 6.6, 'white'], ['v5', 5.5, 36, -22.4, 1.1, 5, 'turn'], ['v6', 22.6, 36, -6.4, 1.15, 5, 'turn'],
  ['v7', 20, 27, 10.6, 1.05, 4.4, 'turn'], ['v8', -20.6, 27, -4.6, 1.15, 4.6, 'turn'],
  ['v9', 0, 8.5, 0, 1.6, 11, 'white', [2]], ['v10', 21.9, 9, -.1, 1.2, 5, 'turn', [2, 3]], ['v11', -19.4, 9, 9.4, 1.1, 4.4, 'turn'], ['v12', 3, 9, 25.2, 1.05, 4, 'turn'],
  ['w0', 0, -3, 0, 2, 14, 'white', [3]],
];
export const ARENAV = [[20, 6.8], [140, 6.8], [262, 6.4]]; // vents that breathe during the last fight
