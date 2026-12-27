// What the camera sees, and what can throw a shadow into that: tested with a little slack, so that nothing has to be sorted anew for every small turn of the head.
import * as THREE from 'three/webgpu';
const D = Math.PI / 180, SLACK = 5 * D, TURN = Math.cos(3.4 * D), STEP = .6;
export class View {
  constructor(cam, sun) { this.cam = cam; this.p = new THREE.Vector3(1e9, 0, 0); this.f = new THREE.Vector3(); this.N = [0, 1, 2, 3].map(() => new THREE.Vector3()); this.L = new THREE.Vector3(); this.sun = sun; this.fov = 0; this.asp = 0; this.n = 0; this.cut = [[-1e9, 15], [13, 56]]; }
  // true when the lists must be made again
  update(force) {
    const c = this.cam, e = c.matrixWorld.elements; const fx = -e[8], fy = -e[9], fz = -e[10], P = this.p, dx = e[12] - P.x, dy = e[13] - P.y, dz = e[14] - P.z;
    if (!force && dx * dx + dy * dy + dz * dz < STEP * STEP && fx * this.f.x + fy * this.f.y + fz * this.f.z > TURN && Math.abs(c.fov - this.fov) < 1.5 && c.aspect === this.asp) return false;
    P.set(e[12], e[13], e[14]); this.f.set(fx, fy, fz).normalize(); this.fov = c.fov; this.asp = c.aspect; this.n++;
    const R = new THREE.Vector3(e[0], e[1], e[2]).normalize(), U = new THREE.Vector3(e[4], e[5], e[6]).normalize(), v = c.fov * D / 2 + SLACK, h = Math.atan(Math.tan(c.fov * D / 2) * c.aspect) + SLACK, S = (n, a, x, s) => n.copy(this.f).multiplyScalar(Math.sin(a)).addScaledVector(x, s * Math.cos(a));
    S(this.N[0], h, R, 1); S(this.N[1], h, R, -1); S(this.N[2], v, U, 1); S(this.N[3], v, U, -1);
    if (this.sun) { this.L.copy(this.sun.position).normalize().negate(); const s = this.sun.shadow._cascadeSplits; if (s?.[2] > 1) { this.cut[0][1] = s[1]; this.cut[1][0] = s[1] * .88; this.cut[1][1] = s[2]; } }
    return true;
  }
  // a ball in the picture?
  sees(x, y, z, r) { const P = this.p, m = -r - STEP - .1; x -= P.x; y -= P.y; z -= P.z; if (this.f.x * x + this.f.y * y + this.f.z * z < m) return false; for (const n of this.N) if (n.x * x + n.y * y + n.z * z < m) return false; return true; }
  // a character: itself, or its shadow within the range of the near shadows
  figure(p, h) { const r = Math.max(1.6, h * 1.2), y = p.y + h / 2; return this.n < 1 || this.sees(p.x, y, p.z, r) || this.shades(p.x, y, p.z, r, h * 6 + 4, 0) || this.shades(p.x, y, p.z, r, h * 6 + 4, 1); }
  // does the shadow of a ball (it reaches `len` metres along the light) fall on the part of the picture that cascade i draws?
  shades(x, y, z, r, len, i) {
    const P = this.p, L = this.L, m = -r - STEP - .1; x -= P.x; y -= P.y; z -= P.z; const a = x + L.x * len, b = y + L.y * len, c = z + L.z * len;
    const d0 = this.f.x * x + this.f.y * y + this.f.z * z, d1 = this.f.x * a + this.f.y * b + this.f.z * c, [lo, hi] = this.cut[i]; if (Math.max(d0, d1) < Math.max(lo, 0) + m || Math.min(d0, d1) > hi - m) return false;
    for (const n of this.N) if (n.x * x + n.y * y + n.z * z < m && n.x * a + n.y * b + n.z * c < m) return false; return true;
  }
}
// drawn objects sort themselves by layer: 0 everything, 1 only the near shadow cascade, 2 only the wide one (and the far map), 3 only the picture itself
export const LAYER = { near: 1, wide: 2, eye: 3 };
