// the breath over the bridge: she rises, a flash, the fire runs along it. The posts keep it off, the foot of the bridge as well; who stands in it burns
import { enter, at, sheet, pos, report, only, count, hits, S, E, N, W } from './lib.mjs';
export default async ({ ev, step, shot, key, log }) => {
  log(await enter(ev, { peace: 0, flags: { 'c.w1': 1, 'c.seen': 1 } })); const ok = report(log), n = [], sh = async (k, f = 1) => { await shot('br-' + k, f); n.push('br-' + k); }; await count(ev); await only(ev);
  const wait = async (f, max = 240, d = 4) => { for (let i = 0; i < max; i += d) { await step(d); if (await f()) return i + d; } return 0; }, s = () => ev(() => G.cra.folk.sh?.s);
  ok('she is there', await ev(() => !!G.cra.folk.shade)); await ev(() => { window.CUES = []; const e = G.cra.folk.shade, c = e.cue.bind(e); e.cue = () => { CUES.push(+G.t.toFixed(2)); c(); }; });
  // in the open, from both ends
  for (const [x, z] of [[0, .6], [-5.6, .4], [5.6, .4], [0, -.4]]) { await ev(() => { G.cra.folk.sh = { s: 'wait', t: 0 }; G.cra.folk.shade._douse(); HITS.length = CUES.length = 0; G.player.hp = G.player.maxHP; }); await at(ev, [x, 18, z, N]); await wait(async () => (await s()) === 'rise', 60, 1); const t0 = await ev(() => G.t); let h = null; for (let i = 0; i < 150; i++) { await step(2); if (x === 0 && z > 0 && i === 40) await sh('rise'); const q = await ev(() => [HITS.length, G.cra.folk.sh.s]); if (q[0] && !h) { h = await ev(() => HITS[0]); if (z > 0) await sh('fire' + x); } if (q[1] === 'sink') break; } const c = await ev(() => CUES); ok(`burns who stands at ${x} ${z}`, h && h[2] - c[0] >= .4, [h, c, 'after ' + (h ? h[2] - t0 : 0).toFixed(2) + ' s']); const p = await pos(ev); log('  thrown to', p); await wait(async () => (await s()) === 'wait', 200); }
  // behind every post, whichever way it comes
  for (const px of [-8.4, -2.8, 2.8, 8.4]) for (const sd of [1, -1]) { await ev(() => { G.cra.folk.sh = { s: 'wait', t: 0 }; G.cra.folk.shade._douse(); HITS.length = 0; }); await at(ev, [px, 18, -.25, N]); await wait(async () => (await s()) === 'rise', 60, 1); await ev((sd) => { G.cra.folk.shade.sd = sd; }, sd); await wait(async () => (await s()) === 'burn', 200, 2); if (px === 2.8 && sd > 0) { await step(60); await sh('post'); } await wait(async () => (await s()) === 'sink', 200, 4); ok(`post at ${px}, fire from the ${sd > 0 ? 'east' : 'west'}`, !(await hits(ev)).length, await pos(ev)); }
  // the pause is long enough to reach the next post
  await ev(() => { G.cra.folk.sh = { s: 'wait', t: 0 }; HITS.length = 0; }); await at(ev, [-2.8, 18, -.25, E]); await wait(async () => (await s()) === 'sink', 400); const t1 = await ev(() => G.t); await wait(async () => (await s()) === 'rise', 900); ok('time between two breaths', (await ev(() => G.t)) - t1 > 7, (await ev(() => G.t)) - t1);
  // nobody comes for those on the raft or once the lava is lower
  await sheet(n, 'bridge', 3, 800); ok.end();
};
