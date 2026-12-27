// Eyes that get used to the dark. Instead of reading the picture back from the graphics card, the baked light is asked how bright it is around the pilgrim and where the camera looks: lava, candles and lamps on the screen cannot make it flicker.
// What comes of it: `lift` for the shadows of the picture (engine/post.js: bright things keep their light), a stronger and wider light of the pilgrim, a little more light from everywhere (GI.base).
// air.eyes of a place: { key: light at which nothing is done, max: how many times the shadows may be raised, fill: how much stronger the pilgrim's light gets, base: light from everywhere in full darkness [r, g, b] }; a place without it is left alone. deep.least: the least of it, for rooms with lamps and black corners
import { DataUtils } from 'three/webgpu'; import { GI } from '../engine/gmat.js';
const FAN = [[0, 0], [0, 3], [.5, 3], [-.5, 3], [0, 6.5], [.45, 6.5], [-.45, 6.5], [0, 11], [.3, 11], [-.3, 11]], hf = DataUtils.fromHalfFloat;
export class Eyes {
  constructor() { this.t = 0; this.k = this.to = 0; this.e = 1; }
  // mean light at a point of the volume; null inside stone
  at(B, x, y, z) { const g = B.grid, [nx, ny, nz] = g.n, i = Math.floor((x - B.ox - g.min[0]) / g.c), j = Math.floor((y - g.min[1]) / g.c), k = Math.floor((z - g.min[2]) / g.c), D = B.gi.image?.data; if (!D || i < 0 || j < 0 || k < 0 || i >= nx || j >= ny || k >= nz) return null; const o = (j * nx + i) * 4, s = nx * ny * 4, f = (c) => hf(D[(k + nz * c) * s + o]); const l = f(0) * .2126 + f(1) * .7152 + f(2) * .0722; return l > 0 ? l * .8862 : null; }
  // k: 0 as bright as `key` or brighter, 1 three stops below it
  look(G, B) { const E = B.air.eyes, P = G.player.pos, c = G.camera, yaw = Math.atan2(P.x - c.position.x, P.z - c.position.z); let s = 0, n = 0; for (const [a, d] of FAN) { const l = this.at(B, P.x + Math.sin(yaw + a) * d, P.y + 1.5, P.z + Math.cos(yaw + a) * d); if (l === null) continue; const w = d < 4 ? 1.5 : 1; s += Math.log2(Math.max(l * GI.power.value, 1e-4)) * w; n += w; } if (!n) return; this.e = 2 ** (s / n); this.to = Math.min(1, Math.max(G.deep.least ?? 0, Math.log2(E.key / this.e) / 3)); }
  update(G, dt) { const d = G.deep, B = d?.on ? d.B : null, E = B?.air?.eyes, u = G.post.u; if (!E) { if (this.on) { this.on = false; this.k = this.to = 0; u.lift.value = 1; } return; }
    if ((this.t -= dt) < 0) { this.t = .2; this.look(G, B); } if (!this.on) { this.on = true; this.k = this.to; } // into the light quickly, into the dark in a second or two
    this.k += (this.to - this.k) * (1 - Math.exp(-dt * (this.to < this.k ? 3 : 1.1))); u.lift.value = 1 + (E.max - 1) * this.k; const b = d.base ?? B.air.base; GI.base.value.setRGB(...b.map((v, i) => v + E.base[i] * this.k)); this.fill = 1 + (E.fill - 1) * this.k; }
}
