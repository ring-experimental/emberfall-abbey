// Map of the liner, one sheet per deck, from the same plan as her steel. She is six times as long as wide: the sheet shows the after half above and the fore half below it.
import { ROOMS, CORES, FLOORS, FY, SHUTTERS, GATES, RING, HULL } from '../game/cruise/plan.js'; import { BREAKERS, SHRINES5 } from '../game/cruise/stuff.js'; export { floorOf } from '../game/cruise/plan.js';
const HX = 183, HZ = 31, f2 = (v) => +v.toFixed(2), lvl = (y) => FY.findIndex((h) => Math.abs(h - y) < 1.7);
// everything twice: once for each half, cut off at midships
const halves = (g) => `<svg viewBox="0 0 ${HX} ${HZ * 4}"><defs><clipPath id="hA"><rect x="0" y="0" width="${HX}" height="${HZ * 2}"/></clipPath><clipPath id="hB"><rect x="0" y="${HZ * 2}" width="${HX}" height="${HZ * 2}"/></clipPath></defs><g clip-path="url(#hA)"><g transform="translate(${HX} ${HZ})">${g}</g></g><g clip-path="url(#hB)"><g transform="translate(0 ${HZ * 3})">${g}</g></g><path d="M4 ${HZ * 2}H${HX - 4}" class="cut"/></svg>`;
const box = (x0, x1, z0, z1, c) => `<rect x="${f2(x0)}" y="${f2(z0)}" width="${f2(x1 - x0)}" height="${f2(z1 - z0)}" class="${c}"/>`;
export const at = (x, z) => { const a = x < 0; return `left:${((a ? x + HX : x) / HX * 100).toFixed(2)}%;top:${((z + (a ? HZ : HZ * 3)) / (HZ * 4) * 100).toFixed(2)}%`; };
export const floorsSeen = (S) => { const M = S.bmap ?? {}; return FLOORS.map((_, f) => !!M['s.st' + f] || ROOMS.some((r) => lvl(r.y) === f && M['s.' + r.id])); };
export function sheet(S, f) {
  const M = S.bmap ?? {}, F = S.flags, has = (k) => !!F['s.' + k], seen = (k) => !!M['s.' + k], y = FY[f], power = has('w3') ? 3 : has('w2') ? 2 : has('w1') ? 1 : 0; let g = `<path d="M${[...HULL, ...[...HULL].reverse().map(([x, w]) => [x, -w])].map((p) => p.join(' ')).join('L')}Z" class="hull"/>`, m = ''; const mark = (c, x, z, t = '') => (m += `<i class="${c}" style="${at(x, z)}">${t}</i>`), mine = ROOMS.filter((r) => lvl(r.y) === f && seen(r.id)), names = new Set();
  for (const R of mine) g += box(...R.r, 'r');
  for (const R of mine) { const [a, b, c, d] = R.r, k = R.n + (c > 5 ? 's' : ''); if (names.has(k)) continue; names.add(k); let x = (a + b) / 2; if (b - a > 100) x = a / 2; if (Math.abs(x) < 14) x = x < 0 ? -14 : 14; mark('t' + (d - c < 9 || b - a < 16 ? ' sm' : ''), x, (c + d) / 2 + (R.id === 'lido' ? 9 : 0), R.n); }
  for (const [id, x, s, y0, y1] of CORES) if (y > y0 - 1 && y < y1 + 1 && (seen('st' + f) || mine.some((R) => R.r[0] < x + 10 && R.r[1] > x - 2))) { const a = s < 0 ? -14.2 : 8.5; void id; g += box(x, x + 9, a, a + 5.7, 'blk'); for (let i = 1; i < 9; i++) g += `<path d="M${x + i} ${a}V${a + 5.7}" class="st"/>`; }
  for (const q of [...SHUTTERS, ...GATES]) if (Math.abs(q.y - y) < 1.2 && !(q.p ? power >= q.p : has(q.id)) && mine.some((R) => q.x > R.r[0] - 2 && q.x < R.r[1] + 2 && q.z > R.r[2] - 7 && q.z < R.r[3] + 7)) g += q.X ? box(q.x - .7, q.x + .7, q.z - q.w / 2, q.z + q.w / 2, 'gt') : box(q.x - q.w / 2, q.x + q.w / 2, q.z - .7, q.z + .7, 'gt');
  if (f === 0 && seen('lido')) g += `<circle cx="${RING.x}" cy="${RING.z}" r="${RING.r}" class="lit"/>`;
  for (const q of BREAKERS) if (Math.abs(q.y - y) < 1.8 && mine.some((R) => q.x > R.r[0] - 1 && q.x < R.r[1] + 1 && q.z > R.r[2] - 1 && q.z < R.r[3] + 1)) mark('wh' + (has(q.id) ? ' on' : ''), q.x, q.z);
  for (const [id, s] of Object.entries(SHRINES5)) if (s.f === f && (S.shrines.includes(id) || mine.some((R) => s.p[0] > R.r[0] && s.p[0] < R.r[1] && s.p[2] > R.r[2] && s.p[2] < R.r[3]))) mark('s' + (S.shrines.includes(id) ? '' : ' no'), s.p[0], s.p[2]);
  return halves(g) + m;
}
