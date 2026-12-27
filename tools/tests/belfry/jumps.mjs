// every leap the way asks for, by keys alone: how early or late one may take off
import { enter, at } from './lib.mjs'; const S = 0, E = Math.PI / 2, N = Math.PI, W = -Math.PI / 2;
export default async ({ ev, step, shot, key, log }) => { log(await enter(ev, { flags: { 'b.small': 1 } })); await ev(() => { for (const e of G.enemies) { e.alive = false; e.gone = 1; e.root.visible = false; } G.enemies.length = 0; });
  // from, heading, run?, distance along the heading at which one leaps, test
  const J = async (name, from, yaw, sprint, d, ok) => { await at(ev, [...from, yaw]); await step(6); const r = await ev(async (yaw, sprint, d) => { const P = G.player, x0 = P.pos.x, z0 = P.pos.z, fx = Math.sin(yaw), fz = Math.cos(yaw); window.__step = 1; window.__norender = true; G.input.press('KeyW'); if (sprint) G.input.press('ShiftLeft'); let top = -99, lept = 0; for (let i = 0; i < 170; i++) { G.frame(1 / 60); const s = (P.pos.x - x0) * fx + (P.pos.z - z0) * fz; if (!lept && s >= d) { lept = i + 1; G.input.press('KeyV'); } if (lept && i === lept + 2) G.input.release('KeyV'); if (lept && i > lept + 6 && P.ground) { G.input.release('KeyW'); G.input.release('ShiftLeft'); } top = Math.max(top, P.pos.y); if (i % 40 === 39) await new Promise((r) => setTimeout(r, 0)); if (lept && i > lept + 60) break; } for (const k of ['KeyW', 'ShiftLeft', 'KeyV']) G.input.release(k); window.__norender = false; return [+(P.pos.x - 600).toFixed(2), +P.pos.y.toFixed(2), +P.pos.z.toFixed(2), +top.toFixed(2), P.state, Math.round(P.hp)]; }, yaw, sprint, d); log((ok(r) ? 'ok   ' : 'FAIL ') + name, JSON.stringify(r)); await ev(() => G.player.restore()); };
  for (const d of [2.1, 2.3, 2.5, 2.7]) await J('gallery gap, leaving ' + (2.8 - d).toFixed(1) + ' m before the edge', [7.6, 36, -5.4], S, true, d, (r) => r[1] > 35.8 && r[2] > .7);
  for (const d of [2.5, 2.7]) await J('gallery gap is too wide at a jog', [7.6, 36, -5.4], S, false, d, (r) => r[1] < 35);
  for (const d of [.9, 1.1, 1.3, 1.5]) await J('ledge above, running, leaving at ' + d, [18, 22.4, 7.4], N, true, d, (r) => r[1] > 23.5);
  await J('ledge above, jog at the edge', [18, 22.4, 7.4], N, false, 1.5, (r) => r[1] > 23.5);
  await J('gap 2.6 m (run)', [-15.5, 36, 6.4], N, true, 2.35, (r) => r[1] > 35.8 && r[2] < 1.2);
  await J('gap 2.6 m (jog)', [-15.5, 36, 6.4], N, false, 2.45, (r) => r[1] > 35.8 && r[2] < 1.2);
  await J('ledge 1.2 m (jog)', [-13.4, 36, -18.4], W, false, 2.1, (r) => r[1] > 37.1);
  await J('ledge 1.2 m (run)', [-13.0, 36, -18.4], W, true, 2, (r) => r[1] > 37.1);
  await J('isle 1', [-8.4, 20, -15.4], E, false, .75, (r) => r[1] > 19.8);
  await J('isle 2', [-4.9, 20, -15.2], E, false, 1.3, (r) => r[1] > 19.8 && r[0] > -1.2);
  await J('isle 3', [-.6, 20, -15.2], E, false, 1.75, (r) => r[1] > 19.8 && r[0] > 3.6);
  await J('isle 4', [4.1, 20, -15.2], E, false, 1.45, (r) => r[1] > 19.8 && r[0] > 7.6);
  await J('tomb 1', [14.4, 20, 3.6], S, false, 1.4, (r) => r[1] > 21.1);
  await J('tomb 2', [13.7, 21.2, 6.6], E, false, 1.4, (r) => r[1] > 22.3);
  await J('stall 1', [2.6, 12, -15.4], N, false, 1.2, (r) => r[1] > 13.1); await J('stall 2', [2.6, 13.2, -17.5], N, false, .25, (r) => r[1] > 14.2);
  await J('slab from water', [-5.8, 12, -.6], N, false, 1.2, (r) => r[1] > 12.9);
  await J('over the wire', [1.2, 28, 15.4], W, false, 2.1, (r) => r[0] < -1.9); log(JSON.stringify(await ev(() => G.bel.traps.wire?.s ?? G.bel.traps.wire?.on ?? null)));
};
