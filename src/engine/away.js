import { local } from './net.js';
// Silence and pause when nobody is playing any more. Three ways a game is left while its page lives on in the browser:
// the page is hidden or closed, it is hardly drawn any more (ego lite keeps closed and covered pages alive, calls them visible
// and draws them about 5 times a second: under 12 frames a second for 4 s without any input counts as left), or the game's own server (the play.bat window) was shut (asked only there, not on a web site).
export function away({ audio, pause, note, frames, loaded }) {
  const why = new Set(); let miss = 0, seen = -1, still = 0, slow = 0, tl = performance.now(), touch = tl, busy = false, back = false; const st = { why, step };
  const set = (k, on) => { if (why.has(k) === on) return; on ? why.add(k) : why.delete(k); if (on) pause(); if (k === 'gone') note(on ? 'gone' : null); audio.sleep(why.size > 0); };
  const vis = () => { still = slow = 0; set('hidden', document.hidden); if (!document.hidden) step(); }; document.addEventListener('visibilitychange', vis); addEventListener('pageshow', vis); addEventListener('pagehide', () => set('hidden', true)); document.addEventListener('freeze', () => set('hidden', true));
  async function step() {
    if (!document.hidden) { const f = frames(); const now = performance.now(), fps = ((f - seen) * 1000) / Math.max(1, now - tl); still = f === seen ? still + 1 : 0; slow = loaded() && fps < 12 && now - touch > 4000 ? slow + 1 : 0; seen = f; tl = now; st.fps = fps; set('still', still > 1 || slow > 3); }
    if (busy || (why.has('hidden') && !why.has('gone'))) return; busy = true; // a tiny plain GET: web filters such as AdGuard answer a HEAD wrongly and spoil the next download on the same connection
    const ok = !local || await fetch('assets/world/terrain.json?alive', { cache: 'no-store' }).then((r) => r.text()).then(() => true, () => false); busy = false;
    if (ok) { miss = 0; if (why.has('gone') && !back) { back = true; note('back'); } } else { back = false; if (why.has('gone')) note('gone'); else if (++miss > 1) set('gone', true); }
  }
  // the server is there again (perhaps for a newer tab): this one only goes on when it is asked to
  const go = () => { touch = performance.now(); if (why.has('still')) { still = slow = 0; set('still', false); } if (back && !document.hidden) { back = false; miss = 0; set('gone', false); } }; addEventListener('pointerdown', go, true); addEventListener('keydown', go, true); addEventListener('pointermove', (e) => (e.movementX || e.movementY) && go(), true); addEventListener('wheel', go, { capture: true, passive: true }); st.go = go;
  setInterval(step, 1000); if (document.hidden) vis(); return st;
}
