// What stands, burns, waits and falls in the cradle of fire. Coordinates as in plan.js; yaw 0 looks south (+z), PI / 2 east (+x)
import { pol } from './plan.js';
const S = 0, E = Math.PI / 2, N = Math.PI, W = -Math.PI / 2;
// ---- fires: kind, x, y, z, yaw, colour (b: ghost fire of the dead, w: warm: shrines, forge and secrets)
export const LAMPS = [
  // 1 brow
  ['stand', 23.6, 36, 18.6, 0, 'b'], ['cand', 22.4, 36, 4.6, 1, 'b'], ['bra', 18.4, 36, 4.6, 0, 'b'], ['bra', 23, 36, 1.4, 1, 'b'], ['stand', 11.6, 36, 23.8, 0, 'b'], ['stand', -9.4, 36, 24.4, 2, 'b'], ['cand', 2.2, 36, 25.6, 0, 'b'], ['stand', -19.6, 36, 15.6, 1, 'b'], ['stand', -24.6, 40.5, 6.4, 0, 'b'], ['cand', -24.4, 40.5, -2.6, 1, 'b'],
  ['stand', -7.6, 36, -23.8, 0, 'b'], ['cand', 1.1, 33.4, -25.8, 0, 'w'], ['stand', 3.4, 36, -25, 1, 'b'], ['bra', 13.4, 36, -23.6, 0, 'b'], ['stand', 24.6, 36, -12.6, 0, 'b'], ['stand', 16, 36, -26.4, 0, 'b'],
  // 2 forge
  ['bra', 21.6, 27, -19.2, 0, 'b'], ['stand', 15.8, 27, -15.8, 0, 'b'], ['bra', 26.2, 27, -11.6, 0, 'b'], ['stand', 17.8, 27, -11.8, 1, 'b'], ['bra', 26.2, 27, 3.6, 0, 'b'], ['stand', 17.8, 27, 12.2, 2, 'b'], ['stand', 10, 27, -17.8, 0, 'b'], ['bra', -4.8, 27, -18, 1, 'b'], ['bra', 4.8, 27, -18, 1, 'b'], ['cand', 2.8, 29.5, -26.5, 0, 'b'], ['stand', -12.2, 27, -17.8, 0, 'b'], ['cand', -9.4, 29.5, -26.5, 1, 'b'],
  ['stand', -15.8, 27, -26.2, 0, 'b'], ['cand', -26.2, 27, -25.9, 1, 'w'], ['stand', -16, 27, -16, 0, 'b'], ['stand', -17.8, 27, -12.2, 0, 'b'], ['bra', -26.2, 27, -3.4, 0, 'b'], ['bra', -26.2, 27, 3.4, 1, 'b'], ['stand', -17.8, 27, 12.2, 1, 'b'], ['stand', -26.2, 27, 15.8, 0, 'b'], ['stand', -24.8, 27, 26.2, 0, 'b'], ['stand', -12.4, 27, 17.7, 0, 'b'], ['cand', -4.6, 27, 20.9, 0, 'b'], ['cand', 4.4, 27, 20.6, 1, 'b'], ['stand', 12.4, 27, 26.3, 0, 'b'], ['stand', 16, 27, 16, 0, 'b'], ['stand', 26.2, 27, 26.2, 1, 'b'],
  // 3 galleries
  ['cand', -14.2, 22.05, 26.6, 0, 'b'], ['cand', -25.8, 19.05, 17.2, 1, 'b'], ['stand', -18, 18, 10.6, 0, 'b'], ['stand', -18.2, 18, -11.4, 1, 'b'], ['cand', -26.2, 18, -2.9, 0, 'b'], ['cand', -25.6, 18, -25.4, 0, 'w'], ['cand', -17.4, 18, -24.6, 1, 'w'], ['cand', -20.4, 18, -16.9, 2, 'w'],
  ['stand', -12, 18, -18.2, 0, 'b'], ['cand', 1.6, 18, -25.6, 0, 'b'], ['cand', 1.9, 18, -18.1, 0, 'b'], ['stand', 11.8, 18, -18.2, 1, 'b'], ['stand', 14.6, 18, 3.2, 0, 'b'], ['stand', -14.6, 18, 3.4, 0, 'b'], ['bra', 25.9, 19.4, -11.9, 0, 'b'], ['stand', 18.2, 18, 11.6, 0, 'b'], ['bra', 26, 18, -4.8, 0, 'b'], ['stand', 17, 18, 25, 0, 'b'], ['cand', 25.6, 18, 17, 0, 'b'], ['cand', -11.8, 18, 18.6, 0, 'b'], ['stand', 11.4, 18, 25.7, 0, 'b'], ['cand', -3.6, 18, 14.9, 0, 'b'],
  // 4 throat
  ['stand', -18.8, 9, -11.2, 0, 'b'], ['cand', -26, 9, 3.4, 1, 'b'], ['stand', -18.8, 9, 11.6, 1, 'b'], ['cand', -26, 9, -18.4, 1, 'b'], ['stand', -16.8, 9, -25.4, 0, 'b'], ['bra', -11.8, 9, -25.8, 0, 'w'], ['bra', 11.8, 9, -25.8, 1, 'w'], ['bra', -11.8, 9, -18.8, 0, 'w'], ['bra', 11.8, 9, -18.4, 1, 'w'], ['stand', 16.2, 9, -16.4, 0, 'b'], ['cand', 26.4, 9.2, -23.6, 0, 'w'], ['stand', 18.8, 9, -11.8, 0, 'b'], ['stand', 18.8, 9, 11.6, 1, 'b'], ['stand', 25.6, 9, 16.8, 0, 'b'], ['cand', 16.8, 9, 24.4, 0, 'b'], ['stand', 11.8, 9, 25.8, 0, 'b'], ['stand', -11.8, 9, 18.8, 1, 'b'], ['stand', -26.2, 9, 15.8, 0, 'b'],
  ['stand', -26.2, 3, 26.2, 0, 'b'], ['stand', -15.9, -3, 17.4, 0, 'b'], ['cand', -13.4, -3, 12, 0, 'b'], ['cand', -12.2, -3, 13.4, 0, 'b'],
];
export const FIRE = { b: { rgb: [.26, .56, 1], I: 12, r: 8.5 }, w: { rgb: [1, .5, .19], I: 12, r: 9 } }, KIND = { stand: [1.7, .75], bra: [2, 1], cand: [.6, .42] };
export const LAVAC = [1, .27, .045], GLOW = [2.7, .68, .1]; // colour of the lava's light, mean radiance of its surface
export const DAY = { dir: [-.5, .78, .34], col: [.7, .8, 1], I: 5.5, sky: [.5, .6, .8] }; // what comes in from above: the end of a day behind veils of ash
// lava that pours out of a wall: x, z, y of the lip, height at which it lands (null: the lava's own level), width, [out of the wall], off: how far it stands off; lv: only while these levels stand. The two without it run down the whole crater; once it is empty they end in a pool of their own on the floor of the last hall. The first dries up when the columns below it become a way (SPIRAL)
export const FALLS = [
  { x: -6.36, z: -11.2, y: 32.2, w: 1.5, dir: [.49, .87], off: .4, lv: [0, 1] }, { x: 12.3, z: 5.1, y: 23.4, w: 1.1, dir: [-.92, -.38], off: .3 }, { x: -5.6, z: 12.3, y: 14.2, w: 1.7, dir: [.41, -.91], off: .4 },
  { x: -7, z: -26.95, y: 29.2, w: 1.3, dir: [0, 1], lv: [0] }, { x: 7, z: -26.95, y: 29.2, w: 1.3, dir: [0, 1], lv: [0] }, { x: 26.95, z: 0, y: 29.4, w: 1.6, dir: [-1, 0], lv: [0] }, { x: 26.7, z: -2.4, y: 12.4, w: 1.2, dir: [-1, 0], lv: [2] },
];
// ---- shrines: where the fire is, where one stands up
export const SHRINES4 = { brow: { p: [18.4, 36, 12.6], at: [16.9, 14.2], f: 0 }, miner: { p: [-21.6, 18, -21.8], at: [-20.2, -20.4], f: 2 }, cradle: { p: [0, -3, -13.2], at: [0, -10.2], f: 4 } };
export const ENTRY = [25.6, 36, 15.6, W]; // the crack: way back to the belfry
export const LANDING = [24.4, 36, 15.6, W]; // where one stands after coming through it
export const CRACK = { x: 12.93, y: 0, z: 3.4, yaw: E, at: [11.6, 3.4], back: [10.6, 3.2, W] }; // in the belfry: the same crack in the eastern wall of the last hall
// ---- set pieces: name, x, y, z, yaw, scale, variant
export const DRESS = [
  ['statue', 14.9, 36, 4.9, S, 1, 0], ['statue', 26, 36, 4.9, W, 1, 0], ['menhir', 9.6, 36, 25.4, .4, .7, 0], ['menhir', -13.4, 36, 24.2, 1.4, .8, 0], ['cross', 21.6, 36, 23.9, -.8, 1, 0], ['cross2', -22.4, 40.5, 8.2, 1.2, 1, 0], ['menhir', -20.8, 40.5, -8.6, 2, .7, 0], ['mossrock2', -11.4, 36.4, -23.6, 1, .6, 0], ['menhir', 9.6, 36, -23.8, 2.2, .8, 0], ['statue', 15.6, 36, -13.2, S, 1, 0], ['rocksC', 25.4, 36, -10, 2, .2, 0],
  ['effigy', 23, 27, -17.4, 0, 1, 0], ['statue', -26, 27, -9.8, E, 1, 0], ['statue', -26, 27, 9.8, E, 1, 0], ['mourner', 19.4, 27, 25.9, N, 1, 0], ['rocksC', -11.8, 27, -25.8, 1, .2, 0], ['rocksC', 25.6, 27, 9.4, 0, .22, 0],
  ['rocksC', -18.4, 18, -7, 1.2, .3, 0], ['rocksC', -25.8, 18, 9.6, .4, .32, 0], ['rocksC', -18.4, 18, 3.2, 2, .24, 0], ['mossrock', -24.6, 18, -17.6, 1, .5, 0], ['rocksC', 24.8, 18, 24.8, 1, .3, 0], ['effigy', 9.8, 18, 18.6, .4, 1, 0], ['rocksC', 12, 18, -25.4, 0, .24, 0],
  ['rocksC', -25.6, 9, -10.8, 1, .3, 0], ['rocksC', -16.8, 9, -17, 2, .24, 0], ['rocksC', 12, 9, 19, 1, .3, 0], ['rocksC', 25.8, 9, -11.4, 1, .28, 0], ['mossrock2', 24.6, 9, 25.4, 1, .6, 0], ['rocksC', -4.4, 9, 26, 1, .26, 0],
  ['rocksC', 6.2, -3.2, -13.6, 0, .34, 0], ['rocksC', -7.2, -3.2, -13.2, 2, .3, 0], ['rocksC', 13.4, -3.2, 6.4, 1, .3, 0],
];
// ---- things of the forge: kind, x, y, z, yaw. anvil, rack of tongs, bellows, bones (a rib cage of something big), egg
export const FORGE = [['anvil', 21, 27, -9.6, .3], ['anvil', 24.4, 27, -7, -.5], ['rack', 26.5, 27, -9, W], ['anvil', 19.6, 27, 8, 1.2], ['rack', 26.5, 27, 7, W], ['bellows', -25.4, 27, -20.6, E], ['anvil', -18.4, 27, 5.2, .6], ['anvil', -6.2, 9, -20.4, .4], ['anvil', 5.4, 9, -24.4, 1.9], ['anvil', 8.4, 9, -19.8, -.6], ['rack', -9, 9, -26.6, S], ['rack', 9, 9, -26.6, S],
  ['bones', -22, 9, -21.6, .5], ['bones', -1.4, 9, 20.8, 2.2], ['bones', -19.5, 9, -6, 1.62], ['bones', 6.9, -4.15, 17.1, 1.1]];
export const EGGS = [[-25.4, 9, -7.4, .9], [-24.2, 9, -9.4, .8], [-25.8, 9, -4.6, 1], [-24.9, 9, 1, .85], [-25.6, 9, 6.2, .95], [-24, 9, 8.2, .8], [-23.4, 9, 10.6, .9], [-19, 9, -9.2, .75], [-19.4, 9, 6.6, .8]]; // x, y, z, size; the first one is not empty
export const SUITS = [[-26.2, 27, 17, E], [-26.2, 27, 25, E], [-15.8, 27, 25, W], [-15.8, 27, 17, W]]; // empty armour on its stand
// ---- the procession: pilgrims burnt to ash where they knelt: x, z, yaw towards the fire below, pose
const cast = (x, z, p) => [x, 36, z, Math.atan2(-x, -z), p]; export const CASTS = [cast(8.4, 18.4, 0), cast(5.4, 21.6, 1), cast(1.4, 19.8, 0), cast(-1, 17.2, 2), cast(3.4, 24.4, 0), cast(-5.8, 23, 1), cast(7.6, 23.4, 2), cast(-3.6, 25.2, 0)];
// ---- the dead who are only dead: x, y, z, yaw, clip
export const DEAD = [[12.2, 36, -20.6, 2.3, 'death'], [-22.6, 40.5, -5.4, .4, 'death2'], [19.4, 27, -21.6, 1, 'death'], [-24.2, 27, -18.6, .4, 'death2'], [-19, 18, -25.4, 2, 'death'], [22.6, 18, 18, 1.2, 'death2'], [-23.4, 9, -24.6, .6, 'death']];
// ---- foes: type, x, y, z, yaw, opts. as: how they hide (stage.js); lv: only from this lava level on
export const FOES = [
  ['ash', 3.6, 36, 17.4, 3.35, { as: 'cast', id: 'h1' }], ['ash', -2, 36, 21.6, 3.05, { as: 'cast', id: 'h2' }], ['ash', -6, 36, 18.4, 2.8, { as: 'cast', id: 'h3' }], ['ash', -8.4, 36, 16.4, 2.6, { as: 'demo', id: 'demo' }],
  ['caster', -16.4, 40.5, 5, 1.9, { still: 1 }], ['ash', -21.4, 40.5, -2.8, E, { sleep: 1 }], ['fskel', -8.2, 36, -20.2, 2.2], ['osent', 5.6, 36, -18.6, W, { still: 1 }], ['fskel', 21, 36, -9.4, S], ['ash', 17, 36, -4.4, 1, { sleep: 1 }],
  ['fskel', 22.6, 27, -8.4, N, { still: 1 }], ['fskel', 19.4, 27, -5.4, 2.4], ['popper', 24.8, 27, -10.6, W], ['caster', 25, 27, 10.8, N, { still: 1 }], ['popper', 19, 27, 5, 0],
  ['fskel', 3.4, 27, -18.8, E], ['popper', -3, 27, -25, .4], ['fskel', -11, 27, -20, E, { still: 1 }], ['caster', -10.8, 29.5, -26.2, S, { still: 1 }],
  ['ash', -17.4, 27, -25.4, 1, { sleep: 1 }], ['fknight', -22.4, 27, 1.6, N, { still: 1 }], ['popper', -19.2, 27, -8.4, 1], ['popper', -25, 27, 7.6, 2],
  ['armour', -26.2, 27, 21.1, E, { as: 'suit', id: 'a1' }], ['armour', -17, 27, 26.2, N, { as: 'suit', id: 'a2' }], ['ash', 17.6, 27, 24.6, 2, { sleep: 1 }], ['ash', 1.6, 23.4, 21, 1, { sleep: 1, lv: 1 }], ['fskel', -6.4, 23.4, 24.6, E, { lv: 1 }],
  ['osent', -19, 18, -10.2, S, { still: 1 }], ['osent', -25, 18, 5.4, 2.4], ['ash', -18.4, 18, 6.8, 2, { sleep: 1 }], ['osent', -7.2, 18, -24.2, S, { as: 'glass', id: 'g1' }], ['osent', 3.3, 18, -19.4, N, { as: 'glass', id: 'g2' }],
  ['caster', 24.4, 19.4, -11, S, { still: 1 }], ['fknight', 22.4, 18, 3, W, { still: 1 }], ['popper', 19, 18, -5.6, 2], ['popper', 24.8, 18, 9.2, W], ['fskel', -6.2, 18, 21.8, 1.2, { sleep: 1, as: 'buried' }], ['fskel', 1.2, 18, 23.6, 2.6, { sleep: 1, as: 'buried' }], ['fskel', 6.8, 18, 20.6, .4, { sleep: 1, as: 'buried' }], ['ash', 19.4, 18, 23.6, 2, { sleep: 1 }],
  ['whelp', -22.4, 9, 2.4, E, { still: 1 }], ['whelp', -25.4, 9, -7.4, E, { as: 'egg', id: 'e0' }], ['caster', -24.6, 9, -24.4, 1, { still: 1 }], ['ash', -18, 9, -22, 2, { sleep: 1 }], ['lurk', 22, 8.1, 4.6, 0, { as: 'lava', id: 'u1' }], ['lurk', 20.4, 8.1, -4.4, 0, { as: 'lava', id: 'u2' }], ['lurk', -7.6, 8.1, 23.4, 0, { as: 'lava', id: 'u3' }], ['lurk', 7.8, 8.1, 21.2, 0, { as: 'lava', id: 'u4' }],
  ['popper', 17.6, 9, 18.4, 0], ['whelp', .6, 9, 24.2, N, { still: 1 }], ['fskel', -24.8, 9, 16.4, E, { still: 1, lv: 3 }],
];
export const HAKON_AT = [2.4, 9, -21.8, S], BOSS4_AT = [0, -3, -6.4, S];
// ---- chests: id, x, y, z, yaw, what
export const CHESTS4 = [
  ['c0', -24.4, 40.5, 2.2, E, { give: ['stone', 2], souls: 1400 }], ['c1', -12.2, 29.5, -26.1, E, { give: ['talisman', 'bellows'] }], ['c2', -21, 27, 26.2, N, { give: ['weapon', 'obsidian'] }], ['c3', 25.9, 27, 21.6, W, { give: ['stone', 1], souls: 1600 }], ['c4', 5.4, 23.4, 18.1, S, { give: ['stone', 2], souls: 1800 }],
  ['c5', 11.9, 18, -21.9, W, { give: ['stone', 3] }], ['c6', -11.9, 18, 21.8, E, { give: ['talisman', 'slag'] }], ['c7', -25.9, 9, -20.4, E, { give: ['stone', 2], souls: 2000 }], ['c8', 25.6, 9.2, -25.4, W, { give: ['stone', 3], souls: 3600 }], ['c9', 25.8, 9, 10.6, W, { give: ['talisman', 'scale'] }], ['c10', -12, 9, 24.4, E, { give: ['stone', 2], souls: 2200 }],
];
// ---- small lights on the ground: id, x, y, z, what
export const LOOT = [
  ['i1', 0, 33.4, -25, ['shard', 1]], ['i2', .1, 27, 25.6, ['shard', 1]], ['i3', 2.2, 32.4, 12.3, ['stone', 1]], ['i4', 2.2, 36, 21.2, ['souls', 1100]], ['i5', -25.8, 27, -24.6, ['stone', 1]], ['i6', -9.6, 9, 13, ['souls', 1500]], ['i7', 21.8, 9, .4, ['stone', 1]], ['i8', 6.6, 18, -14, ['souls', 1700]], ['i9', -26, 18, -24, ['stone', 1]], ['i10', 26, 36, -5, ['souls', 1200]], ['i11', 13.7, 27, 8.5, ['souls', 1300]], ['i12', -14.8, 22, 26.4, ['stone', 1]], ['i13', 20.6, 18, 25.4, ['souls', 1900]],
];
// ---- barred doors: which side opens them (sign along the passage)
export const GATES = [{ id: 'k1', door: 'gate', side: -1, name: '턱의 쇠문' }, { id: 'k3', door: 's2se2', side: -1, name: '담금질실의 빗장' }, { id: 'k4', door: 'nw3n3', side: -1, name: '은신처의 빗장' }];
// ---- the three sluices: wheel, which way one looks at it, and from where the crater is seen while the lava sinks
export const SLUICES = [{ id: 'w1', x: -26.3, y: 27, z: 0, yaw: W, n: '첫째 수문' }, { id: 'w2', x: 26.3, y: 18, z: -1.6, yaw: E, n: '둘째 수문' }, { id: 'w3', x: 0, y: 9, z: -26.4, yaw: N, n: '셋째 수문' }];
export const VALVE = { id: 'valve', x: 20, y: 9, z: 26.4, yaw: S };
export const QUENCH = { id: 'quench', x: 22, y: 27, z: 0, top: 31, posts: [[18.2, -3.3], [18.2, 3.3]], r: [20.7, 23.3, -2.62, 2.62] }; // the trough over the channel, chains to strike, the bridge it leaves
// ---- traps
export const JETS = [{ z: -21, ph: 0 }, { z: -18.9, ph: 1.05 }, { z: -16.8, ph: 2.1 }].map((q) => ({ ...q, y: 27, x0: -26.9, x1: -15.3, T: 3.15, on: .95 }));
export const STAL = [[-23.4, 18, -7.6], [-22.2, 18, -.6], [-23, 18, 3.8], [-20.8, 18, 9.6], [-24.4, 18, -10.6], [20.6, 18, 8.4], [-22.4, 9, -4], [22, 9, 9.6]];
export const BOULDER = { id: 'boulder', r: 1.2, plate: [-23.05, 20.05, 21.2, 1], from: [-14.1, 24.9, 24.3], path: [[-14.1, 24.3], [-19.6, 24.3], [-22.6, 22.6], [-23.5, 19.6], [-23.5, 12.4], [-23.5, -12.8]], wall: { x: -23.5, z: -13.1, y: 18, w: 2.5, h: 3.1 } };
// ---- where thin white steam leaks out of a wall: something is behind it
export const LEAKS = [[-23.5, 18.6, -12.6, 0, 1], [-14.1, 27.5, 16.9, 0, 1]];
// ---- words: x, y, z, yaw, who, what
export const WORDS = [
  { x: 14.7, y: 36, z: 18.4, n: '순례자의 돌', t: '흰 숨은 올리고, 붉은 숨은 태운다. 산은 번갈아 쉰다.' }, { x: 18, y: 27, z: -3.7, n: '단야장의 규칙', t: '쇠는 물을 기다린다. 불도 그러하다. 사슬을 쳐라.' }, { x: -11.4, y: 27, z: 23.4, n: '감독의 글', t: '식은 껍질은 한 번은 참아 준다. 두 번 디디지 마라.' },
  { x: -15, y: 22.1, z: 22.9, n: '광부의 표식', t: '벽이 숨을 쉬면 그 너머는 비어 있다. 우리는 바위로 두드렸다.' }, { x: -14.7, y: 18, z: -2.9, n: '까맣게 탄 글씨', t: '그녀가 숨을 들이쉬면 기둥 뒤에 서라. 기둥은 넷, 숨은 길다.' }, { x: 12.2, y: 9, z: -18.8, n: '하콘의 일지', t: '우리는 불씨를 빌린 것이 아니다. 알에서 꺼낸 것이다. 종을 멈추지 마라.' },
];
