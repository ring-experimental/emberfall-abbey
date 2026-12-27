// camera-following instanced blades; the vertex shader wraps a fixed random field around the camera
import * as THREE from 'three/webgpu';
import { If, positionPrevious, Fn, vec2, vec3, vec4, float, uniform, attribute, time, sin, cos, mix, smoothstep, normalize, mx_noise_float, positionLocal, max, varying, instanceIndex, mod, length, cross, step, dot, positionWorld, faceDirection, select } from 'three/tsl';
import { GMat } from '../engine/gmat.js'; import { toView } from '../engine/materials.js';
function blade(seg) { const P = [], I = []; for (let i = 0; i <= seg; i++) { const t = i / seg; if (i === seg) P.push(0, 1, 0); else P.push(-1, t, 0, 1, t, 0); } for (let i = 0; i < seg - 1; i++) { const a = i * 2; I.push(a, a + 1, a + 2, a + 1, a + 3, a + 2); } const a = (seg - 1) * 2; I.push(a, a + 1, a + 2); const g = new THREE.InstancedBufferGeometry(); g.setAttribute('position', new THREE.Float32BufferAttribute(P, 3)); g.setIndex(I); return g; }
export class Grass {
  constructor(scene, terrain) { this.cam = uniform(new THREE.Vector3()); this.side = [0, 1, 2, 3].map(() => uniform(new THREE.Vector3())); this.pusher = uniform(new THREE.Vector4(0, 0, 0, 0)); this.meshes = [this._ring(scene, terrain, { n: 260000, S: 44, seg: 4, h: [.22, .62], w: .0085, r0: 0 }), this._ring(scene, terrain, { n: 240000, S: 130, seg: 2, h: [.3, .7], w: .028, r0: 18 })]; }
  _ring(scene, terrain, { n, S, seg, h, w, r0 }) {
    const g = blade(seg); const A = new Float32Array(n * 4); for (let i = 0; i < n; i++) { A[i * 4] = Math.random() * S; A[i * 4 + 1] = Math.random() * S; A[i * 4 + 2] = Math.random(); A[i * 4 + 3] = Math.random(); } g.setAttribute('seed', new THREE.InstancedBufferAttribute(A, 4)); g.instanceCount = n;
    const m = new GMat(); m.name = 'grass'; m.side = THREE.DoubleSide; m.metalness = 0; const s = attribute('seed', 'vec4'); const vT = varying(float(0), 'gT'), vC = varying(vec3(0), 'gC'), vN = varying(vec3(0, 1, 0), 'gN');
    m.positionNode = Fn(() => {
      const cxz = this.cam.xz; const xz = mod(s.xy.sub(cxz), S).add(cxz).sub(S / 2).toVar(); const d = length(xz.sub(cxz)).toVar(); const hgt = terrain.heightNode(xz).toVar(), q = vec3(0, -1e4, 0).toVar(), oT = float(0).toVar(), oC = vec3(0).toVar(), oN = vec3(0, 1, 0).toVar(); // (varyings set inside the If would be reset after it)
      const rel = vec3(xz.x, hgt.add(.4), xz.y).sub(this.cam);
      // blades beside or behind the picture end here (they come to lie on one point, which draws nothing)
      If(this.side.map((n) => dot(rel, n).greaterThan(-1.8)).reduce((a, b) => a.and(b)).and(d.lessThan(S * .5)).and(d.greaterThan(Math.max(0, r0 - 5))), () => {
      const sp = terrain.splatNode(xz).level(0); const gw = float(1).sub(sp.r).sub(sp.g).sub(sp.b).toVar(); const cl = mx_noise_float(xz.mul(.33)).mul(.5).add(.5).toVar(), cl2 = mx_noise_float(xz.mul(.08)).mul(.5).add(.5).toVar();
      const keep = smoothstep(.42, .72, gw.sub(s.z.mul(.28)).add(cl.sub(.5).mul(.5))); const edge = smoothstep(S * .5, S * .36, d).mul(r0 ? smoothstep(r0 - 5, r0 + 3, d) : 1); const H = mix(float(h[0]), float(h[1]), s.w.mul(.55).add(cl.mul(.45))).mul(mix(float(.65), float(1.25), cl2)).mul(keep).mul(edge).toVar();
      const y = positionLocal.y; const a = s.z.mul(43.7), wd = vec2(cos(a), sin(a)); const wind = mx_noise_float(xz.mul(.12).add(vec2(time.mul(-.9), time.mul(-.35)))).add(sin(time.mul(2.3).add(xz.x.mul(1.1)).add(s.w.mul(6))).mul(.16)); const bend = vec2(.93, .3).mul(wind.mul(.55).add(.22)).add(vec2(cos(s.w.mul(50)), sin(s.w.mul(50))).mul(.32)).toVar();
      const pv = xz.sub(this.pusher.xy); const pd = length(pv); bend.addAssign(pv.div(max(pd, .05)).mul(smoothstep(.95, .15, pd)).mul(1.3)); const by = y.mul(y); const wid = positionLocal.x.mul(w).mul(y.mul(.75).oneMinus()).mul(step(.02, H)).mul(mix(float(1), float(1.6), smoothstep(10, 40, d)));
      oT.assign(y); const dry = smoothstep(.35, .75, cl2.add(s.w.mul(.3)).sub(.12)); oC.assign(mix(mix(vec3(.075, .115, .032), vec3(.125, .15, .05), s.z), mix(vec3(.27, .215, .1), vec3(.2, .175, .075), s.z), dry)); oN.assign(normalize(vec3(bend.x.mul(-.5).add(wd.y.mul(.35)), 1, bend.y.mul(-.5).sub(wd.x.mul(.35)))));
      q.assign(vec3(xz.x.add(wd.x.mul(wid)).add(bend.x.mul(by).mul(H)), hgt.add(y.mul(H).mul(float(1).sub(by.mul(.22)))).sub(.02), xz.y.add(wd.y.mul(wid)).add(bend.y.mul(by).mul(H)))); }); vT.assign(oT); vC.assign(oC); vN.assign(oN); positionPrevious.assign(q); return q;
    })();
    m.colorNode = vec4(vC.mul(mix(float(.32), float(1.25), vT)), 1); m.normalNode = toView(normalize(vN)); m.roughness = .72; m.aoNode = mix(float(.35), float(1), vT); const o = new THREE.Mesh(g, m); o.name = 'grass'; o.frustumCulled = false; o.castShadow = false; o.receiveShadow = true; scene.add(o); return o;
  }
  update(p, actor, view) { this.cam.value.copy(p); if (view) this.side.forEach((u, i) => u.value.copy(view.N[i])); if (actor) this.pusher.value.set(actor.x, actor.z, 0, 0); }
}
