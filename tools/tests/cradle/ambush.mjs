// those who wait, and the traps of the first four floors
import { enter, at, sheet, pos, report, only, count, hits, act, S, E, N, W } from './lib.mjs';
export default async ({ ev, step, shot, key, tap, log }) => {
  const part = process.env.PART ?? 'ab', lv = +(process.env.LV ?? 2); log(await enter(ev, { peace: 0, flags: lv ? { 'c.w1': 1, 'c.w2': 1, 'c.seen': 1 } : { 'c.seen': 1 } })); const ok = report(log), n = [], sh = async (k) => { await shot('a-' + k, 2); n.push('a-' + k); }; await count(ev);
  const who = (id) => ev((id) => { const e = G.cra.by[id] ?? G.enemies.find((e) => e.type === id && e.alive); return e && [e.state, !!e.hidden, !!e.dormant, e.alive, +(e.pos.x - 1200).toFixed(2), +e.pos.y.toFixed(2), +e.pos.z.toFixed(2)]; }, id), respawn = async () => { await ev(() => G.spawnAll()); await step(4); };
  const wait = async (f, max = 240) => { for (let i = 0; i < max; i += 6) { await step(6); if (await f()) return i + 6; } return 0; };
  if (part.includes('a')) {
  // a pilgrim of ash
  await only(ev, ['h1']); ok('ash kneels', (await who('h1'))[2], await who('h1')); await at(ev, [2, 36, 14.6, S]); await step(20); await sh('ash0'); ok('ash still kneels at 3 m', (await who('h1'))[2]); await at(ev, [3.2, 36, 16, S]); await step(24); await sh('ash1'); ok('ash rises', !(await who('h1'))[2], await who('h1')); await hits(ev); ok('ash strikes', await wait(async () => (await hits(ev)).length, 420), await who('h1'));
  // he who shows what a hole does
  await respawn(); await only(ev, ['demo']); await at(ev, [2, 36, 17.6, W]); ok('red breath burns the first one', await wait(async () => !(await who('demo'))?.[3], 700), await who('demo')); await sh('demo');
  // empty armour that is not empty
  await respawn(); await only(ev, ['a1']); await at(ev, [-23.6, 27, 21.1, W]); await step(60); ok('armour stands while seen', (await who('a1'))[2], await who('a1')); await sh('suit0'); await at(ev, [-21.8, 27, 21.1, E]); const s1 = await wait(async () => !(await who('a1'))[2]); ok('armour wakes behind', s1, [s1, await who('a1')]); await ev(() => (G.cam.yaw = G.player.yaw)); await step(12); await sh('suit1');
  } if (lv && part.includes('b')) {
    // glass pillars
    await only(ev, ['g1', 'g2']); await at(ev, [-6.6, 18, -21.2, N]); await step(60); await sh('glass0'); ok('glass stands while seen', (await who('g1'))[1], await who('g1')); await at(ev, [-6.6, 18, -20.6, S]); const g = await wait(async () => !(await who('g1'))[1]); ok('glass breaks behind', g, [g, await who('g1')]); await ev(() => (G.cam.yaw = G.player.yaw)); await step(6); await sh('glass1');
    await at(ev, [3.3, 18, -21, S]); await step(6); await tap('M0', 3); await step(50); const g2 = await who('g2'); ok('glass broken first: staggered', !g2[1], g2); await sh('glass2');
    // the egg that is not empty: quietly past, then not
    await respawn(); await only(ev, ['e0']); await ev(() => (G.player.crouch = true)); await at(ev, [-23.3, 9, -7.4, W]); await step(90); ok('egg sleeps for one who crouches', (await who('e0'))[1], [await who('e0'), await ev(() => G.player.crouch)]); await sh('egg0'); await ev(() => (G.player.crouch = false)); const h = await wait(async () => !(await who('e0'))[1], 300); ok('egg hatches', h, [h, await who('e0')]); await step(20); await sh('egg1'); await hits(ev); ok('whelp strikes', await wait(async () => (await hits(ev)).length, 600), await who('e0')); await sh('whelp');
    await respawn(); await only(ev, ['e0']); await at(ev, [-23.7, 9, -7.4, W]); await step(4); await tap('M0', 3); await step(50); const e1 = await who('e0'); ok('egg struck first: stunned', !e1[1] && ['stun', 'dead'].includes(e1[0]), e1);
    // below the surface
    await respawn(); await only(ev, ['u1']); await at(ev, [22.6, 9, 9.2, N]); const u0 = await who('u1'); const lk = await wait(async () => !(await who('u1'))[1], 600); ok('lurker leaps out', lk, [lk, u0, await who('u1')]); await step(8); await sh('lurk0'); await step(80); const u1 = await who('u1'); ok('lurker lands ashore', u1[3] && u1[5] > 8.9, u1); await sh('lurk1');
    // buried in ash
    await respawn(); await only(ev, []); await respawn(); await at(ev, [-2.6, 18, 22, W]); await step(20); await sh('buried0'); await key('KeyW'); const b = await wait(() => ev(() => G.enemies.filter((e) => e.as === 'buried' && e.state !== 'sleep').length), 300); await key('KeyW', false); ok('buried rise', b, b); await step(40); await sh('buried1');
    // the bursting one
    await respawn(); await only(ev, ['popper']); await ev(() => { let k = 0; for (const e of G.enemies) if (e.type === 'popper' && e.alive && Math.abs(e.pos.y - 18) < 1 && !k) { k = 1; G.cra.by.pp = e; } }); await only(ev, ['pp']); const p0 = await who('pp'); await at(ev, [p0[4], 18, p0[6] + 5, N]); await ev(() => { G.cra.by.pp.yaw = 0; }); await hits(ev); const bt = await wait(async () => (await hits(ev)).some((q) => q[0] >= 100), 700); ok('popper bursts', bt, [bt, await who('pp')]); await sh('pop');
  }
  await sheet(n, 'ambush' + part, 4, 640); ok.end();
};
