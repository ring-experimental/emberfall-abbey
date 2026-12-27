// What stands, shines, waits and falls aboard the Haemuri. Coordinates as in plan.js; yaw 0 looks to starboard (+z), PI / 2 to the bow (+x)
const S = 0, E = Math.PI / 2, N = Math.PI, W = -Math.PI / 2;
// ---- light. The ship is dark until her three switchboards are thrown: state 0 .. 3, and 4 is the morning after
export const hs = (i) => { const q = Math.sin(i * 78.233 + 4.1) * 43758.5453; return q - Math.floor(q); };
// the great hall wakes with the engines: the encore there never ended
export const zoneOf = (x, y) => (y > 21 ? 3 : x < 15 || (x > 61 && x < 99 && y > 6.5) ? 1 : 2);
// a lamp of the model, number i at (x, y, z): what it does in state k. null: dead
export const lamp = (i, x, y, z, post, k) => { const on = k >= zoneOf(x, y), h = hs(i); if (post) return on && h > .2 ? { c: [1, .78, .5], I: 26, r: 9 } : null; if (on) return h < .56 ? { c: [1, .87, .68], I: 25, r: 9, f: h < .1 } : null; return h > .9 ? { c: [1, .12, .05], I: 34, r: 8 } : null; };
// work lamps the game hangs itself, mostly in the engine room: x, y, z, height of the cable
export const EXTRA = [-92, -79.5, -66, -53].flatMap((x) => [[x, -2.7, 0, 2], [x, -4.2, 13.2, 1.2], [x, -4.2, -13.2, 1.2]]);
export const work = (i, x, y, z, k) => (k >= zoneOf(x, y) ? (hs(i + 900) < .86 ? { c: [1, .8, .52], I: 60, r: 11 } : null) : hs(i + 900) > .55 ? { c: [1, .12, .05], I: 80, r: 11 } : null);
export const NIGHT = { dir: [-.42, .66, .5], col: [.56, .7, 1], I: 3.2, sky: [.1, .135, .19] }, DAWN = { dir: [.86, .3, .34], col: [1, .7, .42], I: 9, sky: [.5, .56, .7] };
export const FIRE = { w: { rgb: [1, .5, .19], I: 12, r: 9 } };
// ---- shrines: where the fire is, where one stands up. The last one is only there once the fight under the halo is over
export const SHRINES5 = { aft: { p: [-151, 10.8, -9.5], at: [-153, -8.6], f: 5 }, salon: { p: [19.5, 7.2, -9.6], at: [21, -8.2], f: 6 }, helm: { p: [120.5, 21.6, -12], at: [119, -10.8], f: 2 }, halo: { p: [62, 42.6, 0], at: [59.4, 1.4], f: 0 } };
// the two lifeboats that hang by one last rope: which one of the model (x, side)
export const BOAT = [{ x: -54, s: -1 }, { x: 18, s: 1 }];
// ---- the rule of this ship: wet floor carries current. A torn cable hangs into every pool; it hisses, sparks creep over the water, then it strikes. T seconds from blow to blow. p: awake once this many switchboards are thrown
export const SHOCK = { T: 3.8, warn: .95, live: .5, dmg: 105 };
export const PUDDLES = [
  { x: -138, y: 10.8, z: -17.5, r: 2, p: 0, ph: 0 }, { x: -99, y: 10.8, z: 3.6, r: 2.1, p: 1, ph: 1.2 }, { x: -76, y: 10.8, z: -5.2, r: 2, p: 0, ph: .4 }, { x: -48, y: 10.8, z: 5, r: 2.1, p: 0, ph: 2.1 }, { x: -31, y: 10.8, z: -4.6, r: 2.3, p: 1, ph: .9 },
  { x: -100, y: -7.2, z: 0, r: 2.4, p: 0, ph: 0 }, { x: -89, y: -7.2, z: 2.4, r: 2.5, p: 0, ph: 1.3 }, { x: -79.5, y: -7.2, z: -2.2, r: 2.6, p: 0, ph: 2.6 }, { x: -79.6, y: -7.2, z: 15.8, r: 2, p: 0, ph: .7 }, { x: -65.5, y: -7.2, z: 15.9, r: 2, p: 0, ph: 2.6 },
  { x: -20, y: 3.6, z: .4, r: 2.2, p: 0, ph: .2 }, { x: 28, y: 3.6, z: -.6, r: 2.2, p: 1, ph: 1.9 },
  { x: 26, y: 7.2, z: 7.4, r: 2.4, p: 1, ph: .5 }, { x: -6, y: 7.2, z: -4, r: 2.3, p: 1, ph: 1.7 }, { x: 53, y: 7.2, z: 5.2, r: 2.6, p: 1, ph: 2.8 }, { x: 104, y: 7.2, z: -3, r: 2.6, p: 2, ph: .3 },
  { x: 119, y: 27.6, z: 17, r: 2, p: 2, ph: 1 }, { x: 96, y: 42.6, z: -10, r: 2.4, p: 3, ph: 0 }, { x: 88, y: 42.6, z: -14.5, r: 2.3, p: 3, ph: 1.9 },
];
// ---- the three switchboards: at: where one stands
export const BREAKERS = [{ id: 'w1', x: -72.5, y: -7.2, z: 17.72, at: [-72.5, 17], yaw: N, n: '기관실 배전반', cam: [[-79, 13.9, 4], [-20, 12.2, 0]] }, { id: 'w2', x: 95.3, y: 8.1, z: 0, at: [94.4, 0], yaw: W, n: '무대 뒤 배전반', cam: [[17.5, 13.2, 11], [42, 9.5, -4]] }, { id: 'w3', x: 124.6, y: 27.6, z: 0, at: [123.8, 0], yaw: W, n: '함교 배전반', cam: [[84, 52, -30], [50, 44.5, 6]] }];
export const ARRIVE = [-160, 10.8, -11, E], BACK = { x: -163, y: 10.8, z: -13.4 };
export const BEACH = { x: -50.5, z: 131.5, yaw: .7, at: [-47.6, 129.4], back: [-44.5, 126.8, -.91] };
// ---- who is still aboard. as: 'dummy' stands among the shop windows until one turns the back on him
export const FOES = [
  ['wdrown', -148, 10.8, 6, W, { sleep: 1 }], ['wdrown', -142.5, 10.8, -17.6, E, {}], ['crewman', -138, 14.4, 3, W, {}], ['signal', -138, 14.4, -6, W, { still: 1 }],
  ['wdrown', -121, 10.8, 9, W, {}], ['crewman', -109, 10.8, -3, W, {}], ['dummy', -92, 10.8, 5.6, N, { as: 'dummy' }], ['dummy', -74, 10.8, 6, N, { as: 'dummy' }], ['wdrown', -74.2, 10.8, -3.4, W, { sleep: 1 }], ['crewman', -52, 10.8, 2.6, W, {}], ['dummy', -36, 10.8, -6, S, { as: 'dummy' }], ['officer', -18, 10.8, 4.6, W, {}],
  ['wdrown', -112, 14.4, -21.6, W, {}], ['crewman', -80, 14.4, -21.8, W, {}], ['wdrown', -20, 14.4, -21.6, W, { sleep: 1 }], ['officer', -70, 14.4, 21.6, W, {}], ['wdrown', 2, 14.4, 21.6, W, {}],
  ['wdrown', -92, 18, 2.4, W, { sleep: 1 }], ['signal', -46, 18, 0, W, { still: 1 }], ['mate', -8, 18, 0, W, {}],
  ['wdrown', -97, -7.2, 3.6, W, {}], ['wdrown', -88.6, -7.2, 0, W, {}], ['wdrown', -78, -7.2, -4.6, W, { sleep: 1 }], ['chief', -66, -7.2, 0, W, { id: 'chief' }],
  ['officer', -70, 3.6, 0, W, {}], ['wdrown', -22, 3.6, 1.6, W, { sleep: 1 }], ['crewman', 14, 3.6, 0, W, {}],
  ['crewman', 27, 7.2, 3.8, W, {}], ['wdrown', 24.4, 7.2, 9.6, W, {}], ['signal', 42, 10.8, 5, W, { still: 1 }], ['wdrown', 4, 7.2, -9, E, { sleep: 1 }], ['wdrown', -8, 7.2, -7, E, {}], ['wdrown', -16, 7.2, 6, E, { sleep: 1 }], ['mate', -30, 7.2, 0, E, {}], ['officer', 50, 7.2, -4, W, {}], ['dummy', 58, 7.2, 12, N, { as: 'dummy' }],
  ['crewman', 107, 7.2, 5, W, {}], ['officer', 106, 14.4, -17, S, {}], ['crewman', 119, 21.6, 8, N, {}], ['wdrown', 100, 21.6, -15.3, E, {}], ['wdrown', 60, 21.6, 15.3, E, { sleep: 1 }], ['mate', 150, 21.6, 6, W, {}],
  ['officer', 108, 27.6, -15.3, E, {}], ['signal', 121, 27.6, 12, W, { still: 1 }], ['crewman', 120, 27.6, -6, N, {}],
  ['wdrown', 101, 42.6, -11.6, E, {}], ['crewman', 93, 42.6, -15, E, {}], ['officer', 82, 42.6, -12, E, {}], ['signal', 78, 42.6, 4, E, { still: 1 }],
];
export const HALL_BOSS = [82, 7.2, 0, W], LAST_BOSS = [57, 42.6, 0, E];
// ---- what is to be found
export const CHESTS5 = [['h1', -42.6, 14.4, -16.6, S, { give: ['stone', 3], souls: 2600 }], ['h2', -53, -7.2, -15.8, E, { give: ['talisman', 'halo'] }], ['h3', 11, 18, 0, W, { give: ['stone', 4], souls: 4200 }], ['h4', -36, 7.2, -14.5, E, { give: ['stone', 4], souls: 5200 }], ['h5', 172, 21.6, 0, W, { give: ['stone', 5], souls: 9000 }], ['h6', 96, 14.4, 15.4, W, { give: ['talisman', 'rubber'] }]];
export const LOOT = [['l1', -170, 10.8, 9.5, ['stone', 1]], ['l2', -54, 14.4, -21.8, ['stone', 2]], ['l3', 18, 14.4, 21.8, ['shard', 1]], ['l4', -57, -7.2, 15.9, ['stone', 2]], ['l5', 100, 3.6, 0, ['souls', 2400]], ['l6', -27, 7.2, 14, ['stone', 2]], ['l7', 27, 18, 14.6, ['souls', 3000]], ['l8', 124, 27.6, -26, ['stone', 3]], ['l9', -120, 18, 3.4, ['souls', 1600]], ['l10', 126, 21.6, 20, ['souls', 3600]], ['l11', 30, 42.6, -16, ['stone', 4]]];
export const WORDS = [
  { x: -156.5, y: 10.8, z: -4, yaw: W, n: '승선 안내판', t: '해무리호에 오신 것을 환영합니다. 저녁 만찬은 일곱 시, 입항은 새벽입니다. 불빛이 보이면 곧 도착합니다.' },
  { x: -141.5, y: 10.8, z: -14.6, yaw: S, n: '젖은 경고문', t: '젖은 바닥은 전기를 나른다. 끊어진 전선이 울면 물에서 나와라. 그다음은 셋을 세면 온다.' },
  { x: -62, y: 14.4, z: -20.5, yaw: S, n: '갑판원의 쪽지', t: '구명정 밧줄이 다 삭았다. 아래로 지나지 말 것. 밧줄을 건드리는 건 더더욱.' },
  { x: 10.6, y: 10.8, z: 6.2, yaw: W, n: '비상 셔터 안내', t: '정전이 되면 셔터가 내려옵니다. 기관실, 무대 뒤, 함교. 세 배전반이 배를 나누어 깨웁니다.' },
  { x: -102.3, y: -7.2, z: -4.6, yaw: E, n: '기관장의 일지', t: '선장이 불을 모두 끄라 했다. 등대가 꺼졌으니 우리도 보이지 말아야 한다고. 불 꺼진 배를 누가 찾는단 말인가.' },
  { x: 47.6, y: 7.2, z: -7.4, yaw: E, n: '마지막 공연표', t: '오늘 밤의 지휘는 로웬. 앙코르가 끝날 때까지 자리를 뜨지 마십시오. 앙코르는 아직 끝나지 않았습니다.' },
  { x: 120.4, y: 27.6, z: 4, yaw: W, n: '항해 일지', t: '수도원의 불이 꺼졌다. 뱃머리를 어디로 두어야 할지 모르겠다. 새벽이 오지 않는다면 도착할 곳도 없다. 그러니 새벽을 멈춘다.' },
];
export const LAMPS = [], KIND = {}, GATES_NONE = [];
export const DEAD = [[-153.4, 10.8, 4, 1, 'death'], [-117.5, 10.8, 6.4, 2.2, 'death2'], [-93, -7.2, -3.4, .4, 'death'], [-23, 3.6, -1.4, 1.4, 'death2'], [35, 7.2, -8, -1, 'death'], [66, 7.2, -13, .6, 'death2'], [121, 27.6, -14, 2, 'death']];
