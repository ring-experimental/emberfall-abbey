// How often and how finely the picture is drawn: a frame cap that always is an even share of the monitor's own rate (144 Hz and "60" -> every second refresh = 72),
// and a drawing scale that goes down when the graphics card cannot keep up with that rate, and back up to `base` when it can.
export class Pace {
  constructor({ target = 60, base = 1, min = .5, auto = true, apply = () => {} } = {}) { Object.assign(this, { target, base, min, auto, apply, scale: base }); this.D = []; this.period = 0; this.tick = this.drawn = 0; this.gpu = this.every = 0; this.wait = 7000; this.up = false; this.n = 0; this.ready = false; this.changed = 0; }
  get gap() { return !this.period || !this.target ? this.period : Math.max(1, Math.floor(1000 / this.period / this.target + .07)) * this.period; }
  // t: time stamp of the browser's refresh; false = leave this one out
  due(t) {
    const d = t - this.tick; this.tick = t; if (d > .05 && d < 60) { this.D.push(d); if (this.D.length >= 48) { this.D.sort((a, b) => a - b); const p = this.D[6]; this.period = this.period ? Math.min(p, this.period * 1.25) : p; this.D.length = 0; } }
    if (this.target && this.period && t - this.drawn < this.gap - this.period * .5) return false; { const e = t - this.drawn; if (e < 60) this.every += (e - this.every) * .04; } this.drawn = t; return true;
  }
  // the first seconds in the world still load and compile: they say nothing about the card
  start(on) { if (on && !this.ready) { this.changed = performance.now() + 3000; this.every = this.gap; } this.ready = on; }
  // after a frame: how long does the card go on working once the processor is done?
  measure(queue) {
    if (!this.auto || !this.ready || this.n++ % 3) return; const end = performance.now();
    queue.onSubmittedWorkDone().then(() => { const now = performance.now(); this.gpu += (now - end - this.gpu) * .08; this._fit(now); });
  }
  // The card counts as too slow only when frames really come late. (The time until it reports "done" is no measure by itself: with little to do it lowers its own clock.)
  _fit(now) {
    const since = now - this.changed; if (since < 1800) return; const B = Math.max(this.gap, 1000 / 75), late = this.every > B * 1.07; let s = this.scale;
    if (late && this.gpu > B * .45) { s *= Math.max(.8, Math.sqrt(.88 * B / this.every)); if (this.up && since < 9000) this.wait = Math.min(120000, this.wait * 2); } // a raise that did not hold: wait longer before the next try
    else if (s < this.base && !late && since > this.wait) s *= 1.12;
    s = Math.min(this.base, Math.max(this.min, s)); if (Math.abs(s - this.scale) < .015) return; this.up = s > this.scale; this.scale = s; this.changed = now; this.apply(s);
  }
}
