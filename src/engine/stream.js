// Pipelines are always built off the main thread: an object whose shaders are not ready yet is skipped, not waited for (three checks isReady before every draw).
// Things that are drawn only once (environment map) switch this off for a moment with sync().
export class Stream {
  constructor(r) { this.r = r; this.pend = new Set(); this.now = false; this.n = 0; const U = r.backend.pipelineUtils, mk = U.createRenderPipeline; U.createRenderPipeline = (o, pr = null) => { if (pr || this.now) return mk.call(U, o, pr); const a = []; mk.call(U, o, a); this.n++; for (const p of a) { this.pend.add(p); p.finally(() => this.pend.delete(p)); } }; }
  sync(f) { this.now = true; try { return f(); } finally { this.now = false; } }
  // draw frames until nothing new is being compiled
  async settle(frame, max = 400) { for (let i = 0, q = 0; i < max && q < 2; i++) { const n = this.n; frame(); await tickFrame(); if (this.pend.size) { await Promise.race([Promise.all([...this.pend]), new Promise((r) => setTimeout(r, 60))]); q = 0; } else q = this.n === n ? q + 1 : 0; } }
}
// the next frame; a hidden tab gets none, so a timer stands in
export const tickFrame = () => new Promise((q) => { const t = setTimeout(q, document.hidden ? 16 : 120); requestAnimationFrame(() => { clearTimeout(t); setTimeout(q, 0); }); });
// jobs that may wait: one per frame, and never more than a handful of pipelines in the works
// a job may say where in the world it belongs (pts: [x, z] ...) and which files it needs (urls): the one nearest to `here()` comes first. Without a place: at once; last: after all others
export class Queue {
  constructor(stream) { this.s = stream; this.q = []; this.idle = Promise.resolve(); this.on = false; this.hold = false; }
  far(j) { if (j.last) return Infinity; if (!j.pts || !this.here) return 0; const [x, z] = this.here(); let d = 1e9; for (const p of j.pts) d = Math.min(d, Math.hypot(p[0] - x, p[1] - z)); return d; }
  next() { let b = 0, m = Infinity; this.q.forEach((j, i) => { const d = this.far(j); if (d < m) { m = d; b = i; } }); return this.q.splice(b, 1)[0]; }
  // the file wanted most among those `free` lets through
  file(free) { let u = null, m = Infinity; for (const j of this.q) { const f = j.urls?.find(free); if (!f) continue; const d = j.last ? 1e8 : this.far(j); if (d < m) { m = d; u = f; } } return u; }
  add(...jobs) { this.q.push(...jobs); if (!this.on) { this.on = true; this.idle = this._run(); } return this.idle; }
  first(...jobs) { this.q.unshift(...jobs); return this.add(); }
  async _run() { while (this.q.length) { while (this.hold) await tickFrame(); const j = this.next(); try { await j(); } catch (e) { console.error('[stream]', e); (window.__err ??= []).push('stream ' + (e?.stack || e)); } await tickFrame(); for (let i = 0; this.s.pend.size > 6 && i < 200; i++) await tickFrame(); } for (let i = 0; this.s.pend.size && i < 300; i++) await tickFrame(); this.on = false; if (this.q.length) return this.add(); }
}
// draw something wherever it is for a few frames, so that its pipelines and textures are ready before it comes into view
export async function prime(objs, frames = 3) { const L = []; for (const o of objs) o?.traverse((m) => { if (m.isMesh && m.frustumCulled) { m.frustumCulled = false; L.push(m); } }); for (let i = 0; i < frames; i++) await tickFrame(); for (const m of L) m.frustumCulled = true; }
