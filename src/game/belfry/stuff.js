// What stands, burns, waits and falls in the belfry. Coordinates as in plan.js (metres from the centre of the shaft); yaw 0 looks south (+z), PI / 2 east (+x)
const S = 0, E = Math.PI / 2, N = Math.PI, W = -Math.PI / 2;
// ---- fires: kind, x, y, z, yaw, colour (b: ghost fire of the dead, w: lit by somebody alive: shrines and secrets)
export const LAMPS = [
  // 1 threshold
  ['stand', -7.3, 36, 12, 0, 'b'], ['stand', 7.2, 36, 19.2, 1, 'b'], ['bra', -19, 36, 12, 0, 'b'], ['cand', -13.6, 36, 18.9, 0, 'b'], ['cand', -16.6, 36, 18.8, 2, 'b'], ['stand', -11.8, 36, 8.2, 0, 'b'], ['cand', -19.3, 36, -1.2, 1, 'b'], ['stand', -19.2, 36, -8.2, 2, 'b'],
  ['cand', -13.1, 36, -12.4, 0, 'b'], ['cand', -12.3, 36, -12.2, 2, 'b'], ['bra', -8.2, 36, -19.2, 0, 'b'], ['bra', 8.2, 36, -19.2, 1, 'b'], ['stand', 3.4, 36, -11.8, 0, 'b'], ['stand', 19.2, 36, -19.2, 0, 'b'], ['stand', 6.6, 36, -7.4, 0, 'b'], ['stand', 9.3, 36, 4.2, 1, 'b'], ['stand', 19.2, 36, -8.2, 0, 'b'], ['stand', 11.8, 36, 8.2, 2, 'b'], ['cand', 12.2, 36, 11.7, 0, 'b'],
  // 2 hanging gallery
  ['stand', 11.8, 28, 19.3, 0, 'b'], ['stand', 8.2, 28, 11.8, 1, 'b'], ['cand', 0, 28, 19.4, 0, 'b'], ['stand', -8.2, 28, 11.8, 2, 'b'], ['stand', -11.8, 28, 11.8, 0, 'b'], ['cand', -13.2, 28, 19.3, 1, 'b'], ['bra', -11.9, 28, 8.1, 0, 'b'], ['stand', -19.2, 28, -8.2, 1, 'b'], ['cand', -19.3, 28, 1.6, 2, 'b'], ['stand', -8.6, 28, 3.2, 0, 'b'], ['stand', 0, 28, 9.3, 1, 'b'],
  ['bra', -8.2, 28, -19.2, 0, 'b'], ['bra', 8.2, 28, -19.2, 1, 'b'], ['stand', 8.2, 28, -11.8, 2, 'b'], ['stand', -4.2, 28, -9.2, 0, 'b'], ['stand', 9.2, 28, -2.9, 0, 'b'], ['bra', 13, 28.5, -8.2, 1, 'b'], ['bra', 18, 28.5, -8.2, 0, 'b'], ['stand', 11.8, 28, 8.2, 2, 'b'], ['stand', -11.8, 28, -11.8, 0, 'b'],
  // 3 ossuary
  ['stand', -19.2, 20, -11.8, 0, 'b'], ['stand', -19.2, 20, -8.3, 1, 'b'], ['stand', -11.8, 20, -8.3, 0, 'b'], ['cand', -19.4, 20, .6, 1, 'b'], ['cand', -11.7, 20, 1.8, 2, 'b'], ['cand', -14.1, 20, 8.5, 0, 'w'], ['cand', -13.9, 20, 8.2, 2, 'w'],
  ['stand', -8.3, 20, -11.8, 0, 'b'], ['bra', 12, 20, -19.2, 0, 'b'], ['stand', 12, 20, -11.8, 2, 'b'], ['stand', 3.8, 20, -8.9, 0, 'b'], ['stand', -9.2, 20, 2.4, 1, 'b'], ['stand', 11.8, 20, 3.4, 0, 'b'], ['stand', 11.8, 20, -8.3, 1, 'b'], ['cand', 19.4, 23.6, 3.3, 0, 'w'],
  ['bra', -4.2, 20, 19.2, 0, 'b'], ['bra', 4.2, 20, 19.2, 1, 'b'], ['stand', -8.3, 20, 11.8, 2, 'b'], ['stand', 11.8, 20, 11.7, 0, 'b'], ['cand', -19.4, 20, 11.8, 0, 'w'],
  // 4 flooded choir
  ['stand', 11.8, 12, 19.3, 0, 'b'], ['bra', 8.2, 12, 19.2, 1, 'b'], ['bra', -8.2, 12, 19.2, 0, 'b'], ['stand', -8.3, 12, 11.6, 0, 'b'], ['bra', -19.2, 12, -4.4, 0, 'b'], ['bra', -19.2, 12, 4.4, 1, 'b'], ['stand', -13.8, 12, 8.3, 0, 'b'], ['stand', 11.8, 12, 8.3, 1, 'b'], ['stand', 19.2, 12.6, -8.3, 0, 'b'], ['stand', 19.2, 12.6, -19.2, 0, 'b'],
  ['cand', -8.5, 12, -13.5, 0, 'w'], ['cand', -8.6, 12, -16.4, 1, 'w'], ['bra', 8.2, 12, -11.9, 0, 'b'], ['stand', 0, 13.2, -17.7, 1, 'b'], ['cand', -19.4, 12, -19.3, 0, 'w'], ['stand', -7.4, 12, -7.4, 0, 'b'], ['stand', 7.4, 12, 7.4, 1, 'b'],
  ['stand', -19.2, 12.6, 11.8, 0, 'b'], ['stand', -11.8, 7.55, 19.2, 0, 'b'], ['stand', -11.9, 3.1, 11.9, 0, 'b'],
  // 5 bottom of the bell
  ...[0, 1, 2, 3, 4, 5, 6].map((k) => { const a = Math.PI * (.75 + (k + 1) / 4); return ['bra', +(Math.cos(a) * 12).toFixed(2), 0, +(Math.sin(a) * 12).toFixed(2), a, 'b']; }),
];
export const FIRE = { b: { rgb: [.26, .56, 1], I: 13, r: 9 }, w: { rgb: [1, .5, .19], I: 12, r: 9 } }, KIND = { stand: [1.7, .75], bra: [2, 1], cand: [.6, .42] }; // height of the light, its share
// ---- shrines: where the fire is, where one stands up
export const SHRINES3 = { bell: { p: [0, 36, 15.5], at: [-1.3, 16.6], f: 0 }, ossuary: { p: [-13.2, 20, 13.4], at: [-14.6, 14.6], f: 2 }, deep: { p: [0, 0, 0], at: [1.4, 1.6], f: 4 } };
export const ENTRY = [-6.1, 36, 17.9, 2]; // foot of the well
export const LANDING = [.5, 36, 17.4, 3.2]; // where one stands after the climb down: shrine, barred window and the great bell in one look
// ---- set pieces made of props: name, x, y, z, yaw, scale, variant
export const DRESS = [
  ['effigy', -4.5, 36, 12, 0, 1, 0], ['statue', 7, 36, 12, W, 1, 0], ['statue', -8.4, 36, -12, E, 1, 0], ['statue', 8.4, 36, -12, W, 1, 0], ['mourner', 13, 36, -18.8, S, 1, 0], ['mourner', 18, 36, -18.8, S, 1, 0], ['effigy', 18.6, 36, 2.4, E, 1, 0], ['effigy', 12.1, 36, -5, E, 1, 0], ['roots', -18.7, 36, 18.8, .6, .8, 0],
  ['niche', -18.9, 28, 5.6, E, .7, 0], ['statue', -12, 28, -8.3, S, 1, 0], ['effigy', 14.5, 28, 3.4, 0, 1, 0], ['effigy', 14.5, 28, 5.6, 0, 1, 0], ['mourner', 6.8, 28, -18.9, S, .95, 0], ['mourner', -6.8, 28, -18.9, S, .95, 0], ['rocksC', 6.2, 28, 13, 1, .16, 0], ['rocksC', -13, 28, 12.8, 0, .2, 0],
  ['effigy', -16, 20, -18.6, 0, 1, 0], ['angel', 0, 20.6, 19.1, N, .52, 0], ['mourner', -8.2, 20, 18.9, N, 1, 0], ['mourner', 8.2, 20, 18.9, N, 1, 0], ['statue', -19, 20, 19, 2.4, 1, 0], ['rocksC', -14.2, 20, 18.9, 1, .2, 0], ['statue', 16, 20, -8.3, S, 1, 0], ['roots', 18.9, 20, 18.7, 2, .8, 0],
  ['mourner', -7.8, 12, -12.2, E, 1, 0], ['mourner', 7.8, 14.3, -19.2, S, 1, 0], ['mourner', -7.8, 14.3, -19.2, S, 1, 0], ['statue', -12, 12, -8.2, S, 1.1, 0], ['statue', -12, 12, 8.4, N, 1.1, 0], ['rocksC', 0, 11.7, -8.6, 1.5, .2, 0], ['rocksC', 18.4, 11.8, 7, .4, .25, 0], ['rocksC', 5.2, 11.8, 12.4, 2, .2, 0], ['effigy', -16, 12, -12.4, 0, 1, 0], ['angel', 15.5, 12.6, -18.9, S, .42, 0],
  ['rocksC', 6.5, -.3, -9.5, .6, .4, 0], ['rocksC', -9.5, -.3, -4.5, 2, .34, 0],
];
// ---- the dead who are only dead: x, y, z, yaw, clip
export const DEAD = [[-12.5, 36, -13.6, 2.3, 'death'], [15.2, 36, -3.2, .4, 'death2'], [-4.6, 28, 14.6, 1.2, 'death'], [13, 12.6, -13, .6, 'death2']];
// ---- foes: type, x, y, z, yaw, opts. as: how they hide (belfry.js)
export const FOES = [
  ['undeadsw', -14, 36, -2.4, S, { still: 1 }], ['bcorpse', -16, 36, -14.6, .8, { sleep: 1 }], ['undeadsw', -4.4, 36, -14.8, W], ['bskel', 4.4, 36, -16.6, W], ['bskel', 7.6, 36, -5.2, N, { still: 1 }], ['undeadsw', 17.4, 36, -3.4, S],
  ['bskel', 5.6, 28, 20.7, N, { as: 'niche', id: 'n1' }], ['bskel', -6.6, 28, 13, 1, { sleep: 1, id: 'z1' }], ['bskel', -7.4, 28, 16.4, 2, { sleep: 1, id: 'z2' }], ['undeadsw', -3.6, 28, 18.4, -1, { sleep: 1, id: 'z3' }], ['bspear', -13, 28, 17.6, E, { still: 1 }],
  ['bskel', -17.4, 31, 3.4, E, { as: 'cage', id: 'c1' }], ['bskel', -13.6, 31, -2.2, S, { as: 'cage', id: 'c2' }], ['undeadsw', -15.4, 28, -7, S, { still: 1 }], ['bskel', -8.3, 28, -3.4, .4], ['bspear', -4.6, 28, -15.6, 1, { still: 1 }], ['bspear', 4.6, 28, -15.6, -1, { still: 1 }], ['priest', 15.4, 28, -3.4, S, { still: 1 }], ['bskel', 14.4, 28, 1.6, W],
  ['priest', -15.5, 20, -7.4, S, { still: 1 }], ['bskel', -20.6, 20, -3.6, E, { as: 'niche', id: 'n2' }], ['bskel', -10.4, 20, 3.6, W, { as: 'niche', id: 'n3' }], ['priest', 10.4, 20, -13.4, W, { still: 1 }], ['bskel', -4.4, 20, -8.4, W], ['bspear', 8.6, 20, 1.6, N, { still: 1 }],
  ['choirman', 13.6, 20, 8.2, N, { as: 'stone', id: 's1' }], ['choirman', 2.6, 20, 13.6, S, { as: 'stone', id: 's2' }],
  ['drowned', -4.6, 12, 4.4, 0, { sleep: 1, as: 'water' }], ['drowned', 5.2, 12, 2.4, 2, { sleep: 1, as: 'water' }], ['drowned', 3.4, 12, -5.2, 4, { sleep: 1, as: 'water' }], ['drowned', -4.4, 12, -1.6, 1, { sleep: 1, as: 'water' }], ['drowned', .6, 12, 8.4, 3, { sleep: 1, as: 'water' }], ['priest', 7.4, 12, -5.6, S, { still: 1 }],
  ['dknight', -15.6, 12, .4, E, { still: 1 }], ['drowned', 15.2, 12, 6.4, N, { sleep: 1, as: 'water' }], ['drowned', 13.4, 12, -1.4, 0, { sleep: 1, as: 'water' }], ['bskel', 17.6, 15.4, -1.6, S, { as: 'cage', id: 'c3' }], ['drowned', 4.6, 12, -12.4, W, { still: 1 }], ['drowned', -2.4, 12, 14.4, 1, { sleep: 1, as: 'water' }],
];
export const DUMMY = [[17.4, 20, 8.2, N]]; // his neighbour is only a statue
export const BOSS_AT = [3.4, 0, -4.4, W * .5];
// ---- chests: id, x, y, z, yaw, what
export const CHESTS3 = [
  ['b0', 18.9, 36, -7, W, { give: ['stone', 2], souls: 900 }], ['b2', 0, 28, -19.2, S, { give: ['talisman', 'feather'] }], ['b3', -18.8, 28, 14.4, E, { give: ['stone', 2], souls: 1200 }], ['b4', 19.1, 23.6, -6, W, { give: ['weapon', 'tuner'] }], ['b5', -19.1, 20, 13, E, { give: ['stone', 3] }], ['b7', 3.4, 14.3, -19.3, S, { give: ['weapon', 'drownedsw'] }], ['b8', -18.9, 12, -15.5, E, { give: ['talisman', 'toll'] }],
];
export const MIMIC = ['m1', 13, 20, -6.6, S];
// ---- small lights on the ground: id, x, y, z, what
export const LOOT = [
  ['l1', -18, 37.2, -18, ['shard', 1]], ['l2', .2, 20, -15.2, ['shard', 1]], ['l3', -12.7, 36, -14.6, ['souls', 700]], ['l4', -5.2, 28, 14.1, ['souls', 900]], ['l5', 8.2, 28, 1.4, ['stone', 1]], ['l6', 2.4, 20, 8.2, ['stone', 1]], ['l7', 5.2, 13, 16.7, ['souls', 1500]], ['l8', 7.2, 12.95, 3.9, ['stone', 1]], ['l9', -18.6, 28, -5.4, ['stone', 1]], ['l10', 12, 20, -17.4, ['souls', 1200]], ['l11', -19.2, 33.7, 2.2, ['stone', 1]],
];
// ---- bells to ring: id, x, y (floor), z, height of the hanging point, radius
export const BELLS = [{ id: 'small', x: -15, y: 36, z: 17.4, h: 3.6, r: .5 }, { id: 'b1', x: 15.5, y: 28.5, z: -7, h: 4.3, r: .95 }, { id: 'b2', x: 0, y: 20.6, z: 17.6, h: 4.2, r: .95 }, { id: 'b3', x: -18, y: 13, z: 0, h: 4, r: .95 }];
export const GREAT = { x: 0, y: 36.8, z: 0, r: 2.5, h: 4.4, rest: [2, -.35, -9.6], tilt: [.62, .3, -.5] };
// ---- barred doors: which side opens them (sign along the passage)
export const GATES = [
  { id: 's1', door: 'a1f1', side: 1, name: '문턱의 빗장' }, { id: 's2', door: 'f2g2', side: -1, name: '종지기의 빗장' }, { id: 's4', door: 'a3b3', side: -1, name: '기도실의 빗장' }, { id: 'grate', door: 'a4t4', side: 0, name: '봉인된 창살', bars: 1 },
];
export const CHAIN = { id: 's3', lo: [0, 20, 6.7], hi: [0, 28, 6.7], x: 0, z: 5.5, top: 33 };
export const LIFT3 = { id: 's5', lo: [13.2, 12.6, -13.2], hi: [13.2, 36, -13.2] };
// ---- traps. plates: x, z, y, half size, the arrows come from `from` towards `dir`, three side by side
export const PLATES = [{ x: 14.4, z: -1.6, y: 36, from: [12.8, 37.1, 8.9], dir: [.151, -.9886], w: 1.1 }, { x: -15.5, z: 4.2, y: 20, from: [-18, 21.1, 8.9], dir: [.47, -.8827], w: 1.1 }, { x: -15.5, z: -.2, y: 20, from: [-19.9, 21.1, -.2], dir: [1, 0], w: .8 }];
export const SPIKES = [{ x: 15.5, z: -5.6, y: 12.6, hx: 1.6, hz: .9 }, { x: 15.5, z: -8.6, y: 12.6, hx: 1.15, hz: .7 }];
export const WIRE = { x: -1.6, z0: 11, z1: 20, y: 28.32, wakes: ['z1', 'z2', 'z3'] };
export const CAGES = [{ id: 'c1', x: -17.4, y: 31, z: 3.4, top: 32.6 }, { id: 'c2', x: -13.6, y: 31, z: -2.2, top: 32.6 }, { id: 'c3', x: 17.6, y: 15.4, z: -1.6, top: 17.1 }, { id: 'e1', x: -13.2, y: 30.8, z: 4.6, top: 32.6 }, { id: 'e2', x: -17.8, y: 31.1, z: -4.2, top: 32.6 }, { id: 'e3', x: 13.4, y: 15.3, z: 3.8, top: 17.1 }];
export const PENDULA = [{ x: -4.2, y: 34.6, ph: 0 }, { x: 4.2, y: 34.6, ph: Math.PI * .62 }].map((q) => ({ ...q, z: 0, L: 5.5, T: 3.4, A: .72 }));
export const CRUMBLE = [{ id: 'fall1', r: [-19, -16.2, 16.2, 19], y: 28 }, { id: 'fall2', r: [6.4, 10.1, -4.05, -2.35], y: 20 }];
export const BRIDGE = { r: [-3.1, 3.1, -.85, .85], y: 28 };
export const FALSE = [{ id: 'w1', ax: 'z', c: [-15.5, 9.15], y: 20, w: 2, h: 3.2 }, { id: 'w2', ax: 'x', c: [-9.15, -15], y: 12, w: 2, h: 3.2 }];
// ---- words scratched into stone: x, y, z, yaw, who, what
export const WORDS = [
  { x: -11.4, y: 36, z: 12.2, n: '조율사의 글', t: '작은 종이 울리면 몸이 가벼워진다. 이 우물 안에서만.' }, { x: -9.5, y: 28, z: 1.9, n: '긁힌 글씨', t: '추는 서두르는 자를 데려간다. 지나간 뒤에 걸을 것.' }, { x: 11.7, y: 28, z: -4.9, n: '종지기의 일지', t: '셋이 응답하면 큰 종이 내려온다. 그가 막고 있는 것은 문이 아니라 소리다.' },
  { x: -10.2, y: 20, z: -12.2, n: '석공의 표식', t: '따뜻한 촛불은 산 사람이 켰다. 산 사람은 벽 앞에 촛불을 두지 않는다.' }, { x: 9.6, y: 12, z: 11.9, n: '물때 묻은 글', t: '물은 발소리를 듣는다. 돌에서 돌로 건너라.' },
];
