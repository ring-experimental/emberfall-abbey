// devices: bell, jump, gates, chain, lift, walls, loot, words, great bell, water, well
import { enter, at, sheet } from './lib.mjs'; const S = 0, E = Math.PI / 2, N = Math.PI, W = -Math.PI / 2;
export default async ({ ev, step, shot, key, tap, log }) => { log(await enter(ev)); const ok = (n, v, x = '') => log((v ? 'ok   ' : 'FAIL ') + n, JSON.stringify(x));
  await ev(() => { G.bel.spawn0 = G.bel.spawn; for (const e of G.enemies) { e.gone = 1; e.alive = false; e.root.visible = false; } G.enemies.length = 0; });
  const near = (n) => ev((n) => { const c = []; G.bel.interact(c, (o, d) => d); return c.map((q) => q[1]); }, n); const run = (label) => ev(async (label) => { const c = []; G.bel.interact(c, (o, d) => d); const q = c.find((q) => q[1].includes(label)); if (!q) return 'none: ' + c.map((x) => x[1]); const r = q[2](); return 'did ' + q[1]; }, label);
  const P = () => ev(() => [+(G.player.pos.x - 600).toFixed(2), +G.player.pos.y.toFixed(2), +G.player.pos.z.toFixed(2), G.player.state]);
  // jump is locked before the bell
  await at(ev, [-13, 36, 15.5, W]); await step(20); await tap('KeyV', 3); let top = 0; for (let i = 0; i < 20; i++) { await step(2); top = Math.max(top, (await P())[1]); } ok('no jump before the bell', top < 36.2, top);
  await at(ev, [-13.9, 36, 17, W]); await step(10); log(await near()); log(await run('종을 울리기')); await step(150); ok('small bell', await ev(() => G.bel.can), await ev(() => Object.keys(G.save.flags))); await shot('g-small', 4);
  await at(ev, [-15, 36, 13, W]); await step(30); const J = await ev(() => (G.input.leapOn)); await tap('KeyV', 3); top = 0; for (let i = 0; i < 24; i++) { await step(2); top = Math.max(top, (await P())[1]); } ok('jump', top > 36.8, [top, J]);
  // jump over the first gap, running
  await at(ev, [-15.5, 36, 6.4, N]); await step(10); await key('KeyW'); await key('ShiftLeft'); for (let i = 0; i < 60; i++) { await step(1); if ((await P())[2] < 4.35) break; } await tap('KeyV', 2); await step(70); await key('KeyW', false); await key('ShiftLeft', false); const p1 = await P(); ok('over the gap', p1[1] > 35.5 && p1[2] < 1.3, p1);
  // wrong side, then right side of a gate
  await at(ev, [7.3, 36, 12.4, E]); await step(5); log(await run('문을 열기')); await step(5); ok('gate shut from here', !(await ev(() => G.bel.has('s1')))); const g0 = await ev(() => { const P = G.player; P.pos.x = 608.6; return 1; }); await key('KeyW'); await step(60); await key('KeyW', false); ok('gate blocks', (await P())[0] < 9.5, await P());
  await at(ev, [10.6, 36, 12.4, W]); await step(5); log(await run('빗장')); await step(120); await shot('g-gate', 4); await key('KeyW'); await step(110); await key('KeyW', false); ok('through the gate', (await P())[0] < 8.6, await P());
  // chain
  await at(ev, [0, 28, 7.4, N]); await step(5); log(await run('사슬')); await at(ev, [0, 20, 7.4, N]); await step(5); log(await run('평형추')); await step(20); log(await run('오르기')); await ev(() => new Promise((r) => setTimeout(r, 1600))); await step(10); ok('chain up', (await P())[1] > 27.8, await P());
  // lift
  await at(ev, [13.2, 12.6, -13.2, E]); await step(5); log(await run('지렛대')); await step(10); await at(ev, [15.5, 12.6, -15.5, E]); await step(10); log(await near()); log(await run('올라가기')); await step(120); const l1 = await P(); await step(480); const l2 = await P(); ok('lift', l2[1] > 35.8, [l1, l2]); await key('KeyS'); await step(50); await key('KeyS', false); await at(ev, [13.2, 36, -13.2, E]); await step(200); log(await near()); await shot('g-lift', 4);
  // false walls: with the blade, with a roll
  await at(ev, [-15.5, 20, 7.6, S]); await step(10); await tap('M0', 3); await step(60); ok('false wall by a blow', await ev(() => G.bel.has('w1')), await P()); await shot('g-wall', 3); await at(ev, [-7.9, 12, -15, W]); await step(10); await tap('M0', 3); await step(70); ok('false wall 2', await ev(() => G.bel.has('w2')), await P());
  // loot
  await at(ev, [-17.4, 37.2, -17.4, W]); await step(8); const f0 = await ev(() => G.save.flaskMax); log(await run('줍기')); await step(20); ok('shard', (await ev(() => G.save.flaskMax)) === f0 + 1); await at(ev, [13, 28, -4.6, W]); await step(8); log(await run('글을')); await step(20); await shot('g-words', 10); await ev(() => G.guide.shut?.());
  await sheet(['g-small', 'g-gate', 'g-lift', 'g-wall', 'g-words'], 'G1', 2, 800); };
