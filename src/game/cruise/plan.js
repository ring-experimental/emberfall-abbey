// The liner HAEMURI: one plan for everything, like the cradle's (docs/CRUISE.md). Her steel comes from the 3D Builds model (tools/cruise/build.mjs turns it into chunks, collision and floors); which
// doors are welded shut, which shutters wait for power and which bolts can be drawn is said here and used by the converter, the game and the map.
// Metres, y up, the sea at 0. x runs towards the bow, +z is starboard, -z port; in the world the ship stands at x + OX.
export const OX = 2400, HX = 183, HZ = 31;
export const GIB = { min: [-181.5, -8.4, -30], n: [242, 38, 40], c: 1.5 }; // grid of the baked light, one volume per state of the power and one for the morning after
// floors for the map: name, lowest height of the sheet, height of the floor
export const FLOORS = ['해무리 갑판', '함교층', '객실 갑판', '공원 갑판', '산책 갑판', '아케이드', '연회층', '승무원 통로', '기관실'];
export const FY = [42.6, 27.6, 21.6, 18, 14.4, 10.8, 7.2, 3.6, -7.2];
export const floorOf = (y) => (y > 36 ? 0 : y > 25.6 ? 1 : y > 20.6 ? 2 : y > 17 ? 3 : y > 13.4 ? 4 : y > 9.8 ? 5 : y > 6.2 ? 6 : y > 2.6 ? 7 : 8);
// ---- rooms: id, floor of the map, name, x0, x1, z0, z1, floor height, headroom. The first that fits is taken
const R = (id, n, x0, x1, z0, z1, y, h, o = {}) => ({ id, n, r: [x0, x1, z0, z1], y, h, ...o });
export const ROOMS = [
  R('e1', '기관실', -95, -50, -20.6, 20.6, -7.2, 10.6), R('ea', '기관실 뒷방', -105, -95, -8.5, 8.5, -7.2, 10.6), R('ef', '기관실 앞방', -50, -39, -8.5, 8.5, -7.2, 10.6),
  R('cw', '승무원 통로', -105, 114.2, -3.1, 3.1, 3.6, 3.4), R('cwa', '승무원 통로', -105, -96, -8.5, 8.5, 3.6, 3.4), R('cwm', '승무원 통로', -48, -39, -8.5, 8.5, 3.6, 3.4), R('cwf', '승무원 통로', 105, 114, -8.5, 8.5, 3.6, 3.4),
  R('din', '만찬장', -39, 15, -19.1, 19.1, 7.2, 3.4), R('dl', '만찬장 앞방', -48, -39, -8.5, 8.5, 7.2, 3.4), R('atr', '아트리움', 15, 45, -16.1, 16.1, 7.2, 17.5), R('foy', '연회장 로비', 45, 62, -16.1, 16.1, 7.2, 10.8), R('hall', '대연회장', 62, 98, -18.1, 18.1, 7.2, 10.8), R('fl', '뱃머리 로비', 98, 117.2, -18.1, 18.1, 7.2, 10.8),
  R('stern', '고물 테라스', -178, -147, -23.6, 23.6, 10.8, 30, { open: 1 }), R('amp', '원형 극장', -147, -126, -13, 13, 10.8, 30, { open: 1 }), R('al', '고물 로비', -126, -117, -23.6, 23.6, 10.8, 3.4), R('sap', '고물 회랑', -147, -126, -23.6, -13, 10.8, 3.4), R('sas', '고물 회랑', -147, -126, 13, 23.6, 10.8, 3.4), R('arc', '아케이드', -117, 15, -8.6, 8.6, 10.8, 7),
  R('pp', '좌현 산책로', -147, 117.4, -24, -13, 14.4, 7, { open: 1 }), R('ps', '우현 산책로', -147, 117.4, 13, 24, 14.4, 7, { open: 1 }), R('park', '중앙 공원', -128, 15, -8.6, 8.6, 18, 26, { open: 1 }),
  R('lou', '이물 라운지', 114, 128, -22, 22, 21.6, 2.9), R('fore', '이물 갑판', 122, 182, -23.4, 23.4, 21.6, 40, { open: 1 }), R('c9p', '객실 복도', -132, 114, -22, -14, 21.6, 2.9), R('c9s', '객실 복도', -132, 114, 14, 22, 21.6, 2.9),
  R('bri', '함교', 114, 132.4, -29.6, 29.6, 27.6, 3), R('c11p', '객실 복도', -126, 114, -22, -14, 27.6, 2.9), R('c11s', '객실 복도', -126, 114, 14, 22, 27.6, 2.9),
  R('lido', '해무리 갑판', -114, 121, -25, 25, 42.6, 40, { open: 1 }),
];
// ---- stair towers: x of the after wall, which side, from which height to which. Every storey goes up in the lane with the smaller |ship y| to port, the larger to starboard, turns, and comes back in the other
export const CORES = [['sp', -105, -1, -7.2, 18], ['ss', -105, 1, -7.2, 18], ['mp', -48, -1, -7.2, 18], ['ms', -48, 1, -7.2, 18], ['fp', 105, -1, 3.6, 42.6], ['fs', 105, 1, 3.6, 14.4]];
// the way up from height y in a tower: a plate across the lane and one beside it, whose lower edge leaves room for the heads of those who turn on the landing below
export const stairSeal = (x, s, y, h = 3.4) => (s < 0 ? [[x + 3.9, x + 4.08, y, y + h, -11.36, -8.4], [x + 3.9, x + 9, y + .55, y + h, -11.36, -11.24]] : [[x + 3.9, x + 4.08, y, y + h, 11.24, 14.2], [x + 3.9, x + 9, y + .55, y + h, 11.24, 11.36]]);
const slab = (x, z, y, w = 1.9, h = 2.5) => [x - w / 2, x + w / 2, y, y + h, z - .1, z + .1], slabX = (x, z, y, w, h = 2.6) => [x - .1, x + .1, y, y + h, z - w / 2, z + w / 2];
// ---- welded shut for good: [x0, x1, y0, y1, z0, z1]
export const SEALS = [
  ...[-1, 1].flatMap((s) => [...stairSeal(-105, s, 18, 3.4), ...stairSeal(-48, s, 18, 3.4)]), ...stairSeal(105, 1, 14.4, 3.4),
  ...[24.6, 30.6, 33.6, 36.6, 39.6].map((y) => slab(107, -14.1, y)), ...[21.6, 27.6].flatMap((y) => [...[-103, -46].flatMap((x) => [slab(x, -14.1, y), slab(x, 14.1, y)]), slab(107, 14.1, y)]),
  ...[-103, -46].flatMap((x) => [slab(x, -14.1, 42.6), slab(x, 14.1, 42.6)]), slab(107, 8.5, 42.6),
  slabX(15, 0, 18, 17.4, 3.4), // the glass of the park gate has burst: steel over the whole width
  ...[27, 33].flatMap((x) => [slab(x, -19.2, 14.4, 2.7), slab(x, 19.2, 14.4, 2.7)]), slab(115.3, -19.2, 14.4, 3.4, 3.3), slab(115.3, 19.2, 14.4, 3.4, 3.3), slab(-46, 8.5, 7.2), slab(111, 19.2, 14.4, 2.7),
];
// ---- steel shutters that rise when their part of the ship has power again: p 1 engine room, 2 great hall, 3 bridge
export const SHUTTERS = [
  { id: 'q1', p: 1, x: 15, y: 10.8, z: 0, X: true, w: 17, h: 3.4, n: '아케이드 셔터' }, { id: 'q1a', p: 1, x: 15, y: 14.4, z: -7.3, X: true, w: 2.6, h: 3.3 }, { id: 'q1b', p: 1, x: 15, y: 14.4, z: 7.3, X: true, w: 2.6, h: 3.3 },
  { id: 'q2', p: 2, x: 109, y: 14.4, z: -9.88, X: true, w: 2.8, h: 3.3, n: '뱃머리 계단 셔터', side: 14.4 }, { id: 'q3', p: 3, x: 109, y: 27.6, z: -9.88, X: true, w: 2.8, h: 2.8, n: '해무리 갑판 셔터', side: 27.6 },
];
export const SIDES = [[109, 111.4, 14.4, 17.8, -11.36, -11.24], [109, 111.4, 27.6, 30.4, -11.36, -11.24]]; // the plates beside those two lanes stay
// ---- bolted doors, short cuts for good. side: from where the bolt can be reached (sign along the passage)
export const GATES = [
  { id: 'k1', x: 60, y: 3.6, z: 0, X: true, w: 6.2, h: 3.35, side: 1, name: '승무원 통로의 방수문' }, { id: 'k2', x: -46, y: 7.2, z: -8.5, X: false, w: 1.8, h: 2.4, side: 1, name: '만찬장 뒷문' }, { id: 'k3', x: 111, y: 14.4, z: -19.2, X: false, w: 2.6, h: 2.5, side: 1, name: '뱃머리 산책로 문' },
];
// ---- the great hall and the round place under the halo, where the two fights are
export const HALL = { x0: 63, x1: 89, z0: -17, z1: 17, y: 7.2 }, RING = { x: 62, z: 0, r: 12.6, y: 42.6 };
// ---- slopes only a body feels, over steps too steep for the feet: [x0, x1, y0, y1, z0, z1], rising towards +x. Both ends of the stage of the great hall
export const RAMPS = [[88, 89.75, 7.2, 8.1, 8.3, 10.2], [88, 89.75, 7.2, 8.1, -10.2, -8.3]];
// ---- half steps only a body feels before the tiers of the open theatre (.45 m each, a hair too high for a walk): the box [x0, x1, y0, y1, z0, z1] in front of every riser
export const TIERS = [-145.99, -145.05, -144.1, -143.14, -142.19, -141.24, -140.3, -139.35, -136.74, -135.8, -134.85, -133.89, -132.94, -131.99, -131.05, -130.1].map((x, i) => [x - .32, x + .02, 10.8 + i * .45 - .1, 10.8 + i * .45 + .225, -12.9, 12.9]);
// ---- where the rail of the model leaves a gap: walls only a body feels
export const HOLD = [];
// ---- half width of the hull at the water, from stern to bow: the sea leaves her out
export const HULL = [[-178, 0], [-178, 17], [-172, 21], [-160, 23.4], [-140, 24], [100, 24], [120, 22.6], [135, 18.6], [148, 13], [158, 7.6], [166, 2.4], [168.5, 0]];
