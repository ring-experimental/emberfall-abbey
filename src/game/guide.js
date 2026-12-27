// learning by doing: watches what the pilgrim has already done; only when he hesitates or fails does one short line appear
const LEAP = /jumpatk|dash|ov_spin|pound/; const near = (c, a, b) => c.foe && c.fd >= a && c.fd < b;
// order = priority. need: known before; when(c, a): situation holds; wait: seconds it must hold; show / gap: seconds; max: times until death or a new game; fight: may appear in combat
export const LESSONS = [
  { id: 'flask', need: ['move'], fight: 1, wait: 1, show: 7, gap: 14, max: 4, when: (c, a) => c.S.flasks > 0 && !c.unlit && (c.hp < .35 || (c.hp < .5 && a.low > 2.5)), t: '{flask} 재의 성배로 상처를 달랜다' },
  { id: 'move', wait: 0, show: 8, gap: 8, max: 99, when: (c, a) => a.still > 2.5 && a.move < 1, t: '{move} 걸음을 옮긴다' },
  { id: 'look', need: ['move'], wait: 2, show: 6, gap: 20, max: 3, when: (c, a) => a.look < .3 && c.v > 1, t: '{look} 주위를 둘러본다' },
  { id: 'light', fight: 1, wait: .9, show: 5, gap: 3, max: 6, when: (c) => near(c, 0, 3.8) && !c.P.sprinting, t: '{light} 베어 낸다' },
  { id: 'guard', need: ['light'], fight: 1, wait: .5, show: 5, gap: 6, max: 4, when: (c, a) => a.raw >= 2 && near(c, 0, 7), t: '{guard} 방패를 들어 막는다' },
  { id: 'roll', need: ['light'], fight: 1, wait: .5, show: 5, gap: 10, max: 3, when: (c, a) => a.leap >= 1 && near(c, 0, 9), t: '{roll} 뛰어드는 적은 옆으로 굴러 피한다' },
  { id: 'heavy', need: ['light'], fight: 1, wait: .3, show: 6, gap: 8, max: 4, when: (c, a) => a.shield >= 2 && near(c, 0, 6), t: '{heavy} 온 힘으로 내리쳐 방패를 무너뜨린다' },
  { id: 'lock', need: ['light'], fight: 1, wait: .2, show: 5, gap: 12, max: 3, when: (c, a) => near(c, 0, 9) && (a.off > .6 || a.whiff >= 2), t: '{lock} 적에게서 눈을 떼지 않는다' },
  { id: 'parry', need: ['guard'], fight: 1, wait: .5, show: 7, gap: 40, max: 3, when: (c, a) => a.block >= 3 && near(c, 0, 7), t: '무기가 <b>번쩍이는 순간</b> {guard} 들어 올리면 튕겨 낸다' },
  { id: 'chain', need: ['light', 'guard'], fight: 1, wait: .4, show: 5, gap: 30, max: 2, when: (c, a) => a.hits >= 4 && near(c, 0, 4), t: '{light} 이어서 벤다. 세 번째가 가장 무겁다' },
  { id: 'swap', need: ['lock'], fight: 1, wait: 2, show: 5, gap: 60, max: 2, when: (c) => c.P.lock && c.n > 1, t: '{swap} 다른 적에게 눈길을 돌린다' },
  { id: 'crouch', fight: 1, wait: .6, show: 5, gap: 12, max: 3, when: (c) => c.calm > 1.2 && c.back && c.bd > 3 && !c.P.crouch, t: '{crouch} 웅크리면 발소리가 죽는다', more: '{crouch} 웅크리고 등 뒤로 다가간다. 뛰면 들킨다' },
  { id: 'walk', need: ['crouch'], wait: .3, show: 5, gap: 20, max: 2, when: (c) => c.back?.state === 'sleep' && c.bd < 11 && !c.P.crouch && c.v > 2.3, t: '{walk} 천천히 걸으면 잠든 자는 깨지 않는다' },
  { id: 'sp', need: ['light'], fight: 1, wait: .8, show: 6, gap: 30, max: 2, when: (c) => (c.S.kills >= 5 || c.S.shrines.includes('gate')) && c.front && c.P.fp >= 14 && c.fd > 7 && !c.P.sprinting, t: '{sp1} 성화를 던져 먼저 친다' },
  { id: 'flaskfp', need: ['sp'], fight: 1, wait: 1, show: 6, gap: 30, max: 2, when: (c) => c.P.fp < 14 && c.S.fpflasks > 0 && c.fd > 5, t: '{flaskfp} 푸른 성배가 집중력을 되돌린다' },
  { id: 'drop', wait: 1.5, show: 7, gap: 60, max: 1, when: (c) => c.S.drop && c.S.deaths < 4, t: '잃어버린 재는 쓰러진 자리에 남아 있다' },
  { id: 'rest', need: ['use'], wait: 3, show: 6, gap: 90, max: 2, when: (c) => !c.S.flasks && c.hp < .6 && c.calm > 5 && c.S.shrines.length, t: '밝혀 둔 성소에서 쉬면 성배가 다시 찬다' },
  { id: 'equip', wait: 1, show: 7, gap: 90, max: 2, when: (c) => c.S.weapons.length + c.S.talismans.length > 1 && c.calm > 3, t: '{menu} 새로 얻은 것을 몸에 지닐 수 있다' },
  { id: 'sprint', need: ['move'], wait: 0, show: 5, gap: 25, max: 3, when: (c, a) => a.jog > 4.5 && !c.back && c.calm > 4, t: '{sprint} 누른 채 나아가면 달린다' },
  { id: 'dash', need: ['light', 'sprint', 'heavy'], fight: 1, wait: .1, show: 4, gap: 60, max: 2, when: (c) => c.P.sprinting && near(c, 4, 11), t: '{light} 달리던 기세 그대로 찌른다' },
  { id: 'jump', wait: .6, show: 7, gap: 9, max: 6, when: (c) => c.P.G.deep?.can && c.calm > 1, t: '{jump} 몸이 가볍다. 틈을 뛰어넘는다', more: '{sprint} 달리다가 {jump} 뛰면 더 멀리 간다' },
  { id: 'plunge', need: ['jump'], fight: 1, wait: .4, show: 6, gap: 25, max: 3, when: (c) => c.P.G.deep?.over, t: '{jump} 뛰어내리며 {light} 위에서 내리꽂는다' },
  { id: 'ring', need: ['jump'], fight: 1, wait: .1, show: 6, gap: 9, max: 3, when: (c, a) => a.ring > 0, t: '{jump} 바닥을 달리는 불은 뛰어넘는다' },
  { id: 'map', need: ['move'], wait: 0, show: 7, gap: 120, max: 2, when: (c, a) => c.calm > 5 && a.lost > 60, t: '{map} 지도를 펼쳐 길을 짚어 본다' },
];
export class Guide {
  constructor(G) { this.G = G; this.zero(); }
  zero() { this.cur = this.book = this.c = this.last = this.l0 = null; this.q = this.tk = 0; this.y0 = undefined; this.s0 = 'free'; this.st0 = 0; this.m = {}; this.a = { move: 0, look: 0, still: 0, jog: 0, sprint: 0, sneak: 0, walk: 0, rolls: 0, raw: 0, leap: 0, block: 0, shield: 0, hits: 0, whiff: 0, off: 0, lost: 0, low: 0, cues: 0, ring: 0, best: 1e9, ob: '' }; this.G.ui?.strip(null); }
  get K() { return (this.G.save.know ??= {}); } get on() { return this.G.setting.guide !== false; }
  did(id) { if (!id || this.K[id]) return; this.K[id] = 1; if (this.cur?.id === id) this.hide(); }
  cue(e) { if (this.ring(e)) this.a.cues++; }
  // ---- results of blows, called from Player.hurt and Player._hit
  took(h, r) { const a = this.a; if (r === 'parry' || r === 'block') { this.did('guard'); a.raw = 0; if (r === 'parry') this.did('parry'); else a.block++; } else if (r === 'dodge') { if (this.G.player.state === 'roll') this.did('roll'); } else if (r === 'hit') { a.raw++; this.last = h.src?.mv?.clip; if (LEAP.test(this.last)) a.leap++; } }
  gave(e, r) { const a = this.a, k = this.G.player.mvId; if (/^h/.test(k)) this.did('heavy'); if (/^l/.test(k)) { this.did('light'); if (r === 'block') a.shield++; else a.hits++; } if (/dash|jump/.test(k)) this.did('dash'); }
  // ---- what the body does, read from its state every frame
  watch(dt) { const G = this.G, P = G.player, a = this.a, v = Math.hypot(P.vel.x, P.vel.z), free = P.state === 'free', c = this.c;
    if (P.wish) { a.still = 0; a.move += v * dt; } else a.still += dt; if (a.move > 4) this.did('move');
    const y = G.cam.yaw, dy = Math.abs(y - (this.y0 ?? y)); this.y0 = y; if (!P.lock && G.cam.recenter === undefined && dy < .5) a.look += dy; if (a.look > 1) this.did('look');
    a.low = c && !G.inCombat && !c.unlit && c.hp < .5 ? a.low + dt : 0; a.jog = free && !P.sprinting && v > 3.3 ? a.jog + dt : 0; if (P.sprinting && (a.sprint += dt) > 1) this.did('sprint'); if (P.crouch && v > .3 && (a.sneak += dt) > 1.5) this.did('crouch'); if (free && !P.crouch && !P.guard && P.wish && v > .3 && v < 2.2 && (a.walk += dt) > 2) this.did('walk');
    if (P.state !== this.s0 || P.st < this.st0) { if (this.s0 === 'attack' && !this.mv0?.stab) a.whiff = this.h0 ? 0 : a.whiff + (c?.fd < 5 ? 1 : 0); if (P.state === 'attack') { if (P.mvId === 'l3') this.did('chain'); if (P.mvId === 'crit') this.did('crit'); if (P.mv.stab) this.did('stab'); } else if (P.state === 'roll') { if (P.cur === 'dback') this.did('back'); else if (G.inCombat || ++a.rolls > 2) this.did('roll'); } else if (P.state === 'cast') this.did('sp'); }
    this.s0 = P.state; this.st0 = P.st; this.mv0 = P.mv; this.h0 = P.hitSet.size; if (P.lock && P.lock !== this.l0 && !G.bossE) { this.did('lock'); if (this.l0?.alive) this.did('swap'); } this.l0 = P.lock;
    a.off = c?.foe && c.fd < 9 && !G.onScreen(c.foe) ? a.off + dt : 0; const o = G.ui.objective?.p; if (o) { const d = Math.hypot(o[0] - P.pos.x, o[1] - P.pos.z); if (a.ob !== '' + o || d < a.best - 4) { a.ob = '' + o; a.best = d; a.lost = 0; } else if (P.wish && !G.inCombat) a.lost += dt; } }
  // ---- the situation, ten times a second
  look() { const G = this.G, P = G.player, S = G.save, c = { P, S, hp: P.hp / P.maxHP, v: Math.hypot(P.vel.x, P.vel.z), calm: G.calm ?? 9, n: 0, foe: null, fd: 99, back: null, bd: 13, front: null, ff: 21, unlit: G.fires.some((f) => !S.shrines.includes(f.id) && f.p.distanceTo(P.pos) < 14) };
    for (const e of G.enemies) { if (!e.alive || e.hidden || e.dormant || e.state === 'wait') continue; const d = e.pos.distanceTo(P.pos); if (d > 21) continue; if (!e.unaware) { if (d < 10) c.n++; if (d < c.fd) { c.foe = e; c.fd = d; } } const slp = e.state === 'sleep', av = Math.abs(e.angleTo(P.pos.x, P.pos.z)), b = !(this.K.crouch && this.K.walk) && e.unaware && !e.boss && d < c.bd && (slp || av > 1.7), f = !this.K.sp && d > 9 && d < c.ff && !slp && (!e.unaware || av < 1.3 || d > 12); if ((b || f) && G.visible(e, 21)) { if (b) { c.back = e; c.bd = d; } if (f) { c.front = e; c.ff = d; } } }
    return (this.c = c); }
  show(L, m) { m.n++; m.t = 0; m.cool = L.gap; this.cur = { id: L.id, L, left: L.show, on: 0 }; this.G.ui.strip(m.n > 1 && L.more ? L.more : L.t); }
  hide() { const i = this.cur?.id, a = this.a; if (i === 'roll') a.leap = 0; if (i === 'guard') a.raw = 0; if (i === 'heavy') a.shield = 0; this.cur = null; // a line that was read comes back only after the same mistake
    this.q = this.G.inCombat ? 1.5 : 3; this.G.ui.strip(null); }
  // an epitaph stays while the reader stands by it
  read(w) { this.cur = null; this.book = { w, left: 9, on: 0 }; this.G.ui.strip(`<i>${w.n}</i>${w.t}`, 'ep'); }
  update(dt) { const G = this.G, P = G.player, ui = G.ui; if (G.mode !== 'play' || !P.alive) { if (this.cur || this.book) { this.book = null; this.hide(); } return; } this.watch(dt); if ((this.tk -= dt) <= 0) { this.tk = .1; this.look(); } const c = this.c, a = this.a; if (this.book) { const w = this.book.w; this.book.on += dt; if ((this.book.left -= dt) < 0 || G.inCombat || (this.book.on > .2 && ui._p) || Math.hypot(w.x - P.pos.x, w.z - P.pos.z) > 3.4) { this.book = null; this.hide(); } return; }
    const busy = ui.busy() || !this.on; if (this.cur) { const k = this.cur; k.on += dt; if ((k.left -= dt) < 0 || busy || (k.on > 1.2 && !k.L.when(c, a)) || (G.inCombat && !k.L.fight)) this.hide(); return; }
    this.q -= dt; const ring = G.enemies.some((e) => e.state === 'attack' && e.hitIn > 0 && e.hitIn < .85 && this.ring(e)); for (const L of LESSONS) { const m = (this.m[L.id] ??= { n: 0, t: 0, cool: 0 }); m.cool -= dt; if (this.K[L.id]) continue; const ok = (!L.need || L.need.every((k) => this.K[k])) && (!G.inCombat || L.fight) && L.when(c, a); m.t = ok ? m.t + dt : 0; if (ok && !this.cur && m.t >= L.wait && m.cool <= 0 && m.n < L.max && this.q <= 0 && !busy && !ring) this.show(L, m); } }
  // ---- button picture on the ring of a coming blow, glowing slot, line on the death screen
  ring(e) { const K = this.K; if (!this.on || !K.light || !e.mv || this.a.cues > 20) return null; if (LEAP.test(e.mv.clip) && !K.roll) return 'roll'; if (!K.guard) return 'guard'; return !K.parry && e.hitIn < G_parry(this.G, e) ? 'guard' : null; }
  slot() { const P = this.G.player, S = this.G.save, K = this.K; if (!this.on || !P) return ''; return !K.flask && S.flasks && P.hp < P.maxHP * .5 ? 'flask' : K.sp && !K.flaskfp && S.fpflasks && P.fp < 14 ? 'flaskfp' : ''; }
  dying() { const K = this.K, S = this.G.save; if (!this.on) return ''; if (!K.guard) return '번쩍이는 칼 앞에서는 방패를 든다 {guard}'; if (!K.roll && LEAP.test(this.last)) return '뛰어드는 적은 옆으로 굴러 피한다 {roll}'; if (!K.flask && S.flasks) return '성배는 아직 비지 않았다 {flask}'; if (!K.parry) return '무기가 번쩍이는 그 순간에 방패를 들어 올린다 {guard}'; return ''; }
}
export const G_parry = (G, e) => Math.max(G.dif.parry, Math.min(.42, G.dif.parry * (e?.rd?.parry ?? 1))); // never earlier than the flash (CUE)
export const IDS = ['move', 'look', 'use', 'light', 'chain', 'heavy', 'dash', 'guard', 'parry', 'crit', 'roll', 'back', 'lock', 'swap', 'crouch', 'walk', 'stab', 'flask', 'flaskfp', 'sp', 'sprint', 'rest', 'level', 'equip', 'map', 'drop', 'smith'];
