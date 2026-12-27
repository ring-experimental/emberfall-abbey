// those who wait, and the traps
import { enter, at, sheet } from './lib.mjs'; const S = 0, E = Math.PI / 2, N = Math.PI, W = -Math.PI / 2;
export default async ({ ev, step, shot, key, tap, log }) => { log(await enter(ev, { flags: { 'b.small': 1 } })); const ok = (n, v, x = '') => log((v ? 'ok   ' : 'FAIL ') + n, JSON.stringify(x)); const n = [], sh = async (k, f = 2) => { await shot(k, f); n.push(k); };
  await ev(() => { G.player.hurt0 = G.player.hurt; window.HITS = []; G.player.hurt = function (h, p) { HITS.push([Math.round(h.dmg), +G.t.toFixed(1)]); h.dmg = 1; return this.hurt0(h, p); }; });
  const who = (id) => ev((id) => { const e = G.bel.by[id]; return e && [e.state, e.hidden, e.dormant, e.alive, +(e.pos.x - 600).toFixed(2), +e.pos.y.toFixed(2), +e.pos.z.toFixed(2)]; }, id); const only = (ids) => ev((ids) => { for (const e of G.enemies) if (!ids.some((i) => G.bel.by[i] === e)) { e.alive = false; e.gone = 1; e.root.visible = false; } }, ids); const respawn = () => ev(() => G.spawnAll());
  // recess
  await only(['n1']); ok('niche hidden', (await who('n1'))[1], await who('n1')); await at(ev, [2.4, 28, 17, .9]); await step(20); await sh('i-niche0'); await at(ev, [4.6, 28, 18, .6]); await step(14); await sh('i-niche1'); await step(60); await sh('i-niche2'); ok('niche bursts', !(await who('n1'))[1], await who('n1'));
  // cage
  await ev(() => { HITS.length = 0; }); await respawn(); await only(['c1']); log(JSON.stringify(await who('c1'))); await at(ev, [-15, 28, 6, -2.6]); await step(20); await sh('i-cage0'); await at(ev, [-17, 28, 4.4, N]); await step(8); await sh('i-cage1'); await step(50); await sh('i-cage2'); ok('cage falls', (await who('c1'))[5] < 28.3, await who('c1'));
  // stone brother
  await respawn(); await only(['s1']); await at(ev, [13.6, 20, 5.0, S]); await step(4); await at(ev, [15.4, 20, 5, S]); await step(40); await sh('i-stone0'); ok('stone stands', (await who('s1'))[2], await who('s1')); await at(ev, [13.8, 20, 4.6, N]); await step(50); ok('stone wakes behind', !(await who('s1'))[2], await who('s1')); await ev(() => { G.cam.yaw = G.player.yaw; }); await step(30); await sh('i-stone1');
  // plates
  await ev(() => { HITS.length = 0; }); await only([]); await at(ev, [14.4, 36, 1.2, N]); await key('KeyW'); await step(75); await key('KeyW', false); await sh('i-arrows'); await step(60); ok('arrows', (await ev(() => HITS.length)) > 0, await ev(() => HITS));
  // pendulum
  await ev(() => { HITS.length = 0; }); await at(ev, [-4.2, 28, 0, E]); for (let i = 0; i < 10; i++) { await step(30); if (await ev(() => HITS.length)) break; } ok('pendulum', (await ev(() => HITS.length)) > 0, [await ev(() => HITS), await ev(() => [G.player.pos.x - 600, G.player.pos.y, G.player.pos.z, G.player.state])]); await sh('i-pend');
  // spikes
  await ev(() => { HITS.length = 0; }); await at(ev, [15.5, 12.6, -5.6, N]); await step(200); ok('spikes', (await ev(() => HITS.length)) > 0, await ev(() => HITS)); await sh('i-spikes');
  // crumbling slab
  await at(ev, [-17.6, 28, 17.6, S]); await step(140); const p = await ev(() => [G.player.pos.x - 600, G.player.pos.y, G.player.pos.z, G.player.state]); ok('slab gives way', p[1] < 25, p); await sh('i-crumble', 8);
  // wire
  await respawn(); await only(['z1', 'z2', 'z3']); await at(ev, [.4, 28, 15, W]); log(JSON.stringify(await who('z1'))); await key('KeyW'); await step(60); await key('KeyW', false); await step(40); ok('wire wakes', (await who('z1'))[0] !== 'sleep', [await who('z1'), await who('z2')]); await sh('i-wire');
  await sheet(n, 'G3', 4, 480); };
