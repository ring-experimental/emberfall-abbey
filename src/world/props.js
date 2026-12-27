// instanced props with several levels of detail; only what the camera sees, or what shades it, is handed to the graphics card
import * as THREE from 'three/webgpu';
import { positionPrevious, positionGeometry, Fn, positionLocal, positionWorld, time, sin, vec3, vec4, float, attribute, uv, mix, texture, normalWorldGeometry, smoothstep, mx_noise_float, normalWorld } from 'three/tsl';
import { fromStd } from '../engine/gmat.js'; import { triplanar, toView } from '../engine/materials.js'; import { LAYER } from './view.js';
const FOL = /fern|shrub|nettle|heath/;
export class Props {
  constructor(scene, gl, sets) { this.scene = scene; this.gl = gl; this.sets = sets; this.lib = {}; this.batches = []; this.zone = 'abbey'; }
  fetch(name) { return ((this.raw ??= {})[name] ??= Promise.all([this.gl.loadAsync(`assets/props/${name}.glb`), fetch(`assets/props/${name}.json`).then((r) => r.json())])); }
  // variants[i].L[level] = parts of that level (see tools/lods.mjs), .err[level] = how far it strays from the full model, in metres
  async load(name) {
    return (this.lib[name] ??= (async () => {
      const [g, j] = await this.fetch(name); const v = {}, mats = new Map(), flat = new Map(); g.scene.updateMatrixWorld(true);
      g.scene.traverse((o) => { if (!o.isMesh) return; let p = o; while (p && !/L\d$/.test(p.name)) p = p.parent; if (!p) return; const [, k, l] = p.name.match(/^(.*?)\.?L(\d)$/); let geo = o.geometry, M = o.matrixWorld.clone();
        if (FOL.test(name)) { // the wind bends them in metres: plain positions (shared by all levels)
          const src = geo; geo = new THREE.BufferGeometry(); geo.setIndex(src.index); for (const a in src.attributes) geo.setAttribute(a, src.attributes[a]); const key = src.attributes.position; if (!flat.has(key)) { const t = new THREE.BufferGeometry(); for (const a of ['position', 'normal']) { const A = src.attributes[a], F = new Float32Array(A.count * 3); for (let i = 0; i < A.count; i++) { F[i * 3] = A.getX(i); F[i * 3 + 1] = A.getY(i); F[i * 3 + 2] = A.getZ(i); } t.setAttribute(a, new THREE.BufferAttribute(F, 3)); } t.applyMatrix4(M); flat.set(key, t); } const t = flat.get(key); geo.setAttribute('position', t.attributes.position); geo.setAttribute('normal', t.attributes.normal); M = new THREE.Matrix4(); }
        const e = (v[k] ??= { L: [], err: [0] }); (e.L[+l] ??= []).push({ geo, mat: mats.get(o.material) ?? (mats.set(o.material, this._mat(name, o.material)), mats.get(o.material)), M }); if (p.userData.err) e.err[+l] = p.userData.err; });
      const jk = Object.keys(j.v); return { name, variants: Object.keys(v).map((k) => { const e = v[k], ok = e.L.map((x, i) => i).filter((i) => e.L[i]); return { k, L: ok.map((i) => e.L[i]), err: ok.map((i) => e.err[i]), L0: e.L[0], meta: j.v[jk.find((q) => q.replace(/[^\w]/g, '') === k.replace(/[^\w]/g, '')) ?? jk[0]] }; }) }; })());
  }
  _mat(name, m) { const g = fromStd(m); if (FOL.test(name)) { g.alphaTest = .45; g.side = THREE.DoubleSide; g.metalness = 0; const w = positionGeometry.y.max(0); g.positionNode = Fn(() => { const ph = time.mul(1.7).add(positionLocal.x.mul(1.3)).add(positionLocal.z.mul(.9)).toVar(); const q = positionLocal.add(vec3(sin(ph).mul(.06), 0, sin(ph.mul(.83).add(1.3)).mul(.05)).mul(w.mul(w).add(w.mul(.4)))).toVar(); positionPrevious.assign(q); return q; })(); g.color.multiplyScalar(name === 'fern' ? .62 : .7); }
    else if (/cliff|crag|rocks|boulder|mossrock/.test(name) && m.map) { const mo = triplanar(this.sets.moss, .5); const c = texture(m.map).rgb; const k = smoothstep(.5, .9, normalWorldGeometry.y.add(mx_noise_float(positionWorld.mul(.45)).mul(.35))).mul(name.startsWith('rocks') ? .25 : .75); const wet = smoothstep(2.6, .3, positionWorld.y); const lum = c.dot(vec3(.33)); g.colorNode = vec4(mix(mix(c, vec3(lum), .45).mul(vec3(.62, .6, .6)), mix(vec3(mo.diff.dot(vec3(.33))), mo.diff, .55).mul(vec3(.40, .41, .30)), k).mul(mix(float(1), float(.42), wet)), 1); g.roughnessNode = mix(texture(m.roughnessMap ?? m.map).g, float(.25), wet); g.roughnessMap = null; }
    if (/cliff|crag|rocks|boulder|mossrock|grave|cross|niche|menhir|ship/.test(name)) g.side = THREE.DoubleSide; // scans are open at the back
    if (/grave|cross|highcross|menhir|mourner|statue|effigy|niche/.test(name) && m.map) { const mo = triplanar(this.sets.moss, .9); const c = texture(m.map).rgb; const lum = c.dot(vec3(.33)); const k = smoothstep(.45, .95, normalWorldGeometry.y.mul(.8).add(mx_noise_float(positionWorld.mul(2.1)).mul(.4)).add(.12)).mul(/effigy|niche/.test(name) ? 0 : .7); g.colorNode = vec4(mix(mix(c, vec3(lum), .35).mul(name === 'mourner' ? .55 : .62), mix(vec3(mo.diff.dot(vec3(.33))), mo.diff, .6).mul(vec3(.42, .45, .32)), k), 1); }
    if (name === 'nun' && m.map) { // plain linen habit under the cloak: skin below the neck is covered, hands stay bare
      const c = texture(m.map).rgb, y = positionGeometry.y; const skin = smoothstep(.07, .16, c.r); const hand = smoothstep(.40, .46, positionGeometry.x.abs()); const k = smoothstep(.655, .63, y).mul(skin).mul(float(1).sub(hand)); const lum = c.dot(vec3(.33)); g.colorNode = vec4(mix(c, vec3(.050, .044, .056).mul(lum.mul(1.5).add(.35)), k), 1); g.roughnessNode = mix(texture(m.roughnessMap ?? m.map).g, float(.88), k); g.roughnessMap = null; }
    g.positionNode ??= Fn(() => { positionPrevious.assign(positionLocal); return positionLocal; })(); // they stand still, whatever slot of the list they are in
    return g; }
  // list: [{p:[x,y,z], q:[x,y,z,w], s, v}]. Each variant gets one instanced mesh per level for the picture and two for the shadows (near and wide cascade); update() fills them with what is needed from where the camera is.
  async add(name, list, { cast = true, far = 1e9, zone = 'abbey' } = {}) {
    const L = await this.load(name); const by = new Map(); for (const i of list) { const v = typeof i.v === 'string' ? L.variants.findIndex((a) => a.k.includes(i.v)) : (i.v ?? 0) % L.variants.length; if (!by.has(v)) by.set(v, []); by.get(v).push(i); }
    for (const [vi, items] of by) { const V = L.variants[vi], n = items.length, m = V.meta, C = new Float32Array(n * 6), W = new Map(), v = new THREE.Vector3(); const T = items.map((i) => new THREE.Matrix4().compose(new THREE.Vector3(...i.p), new THREE.Quaternion(...(i.q || [0, 0, 0, 1])), new THREE.Vector3().setScalar(i.s ?? 1)));
      items.forEach((i, k) => { const s = i.s ?? 1, a = m?.min ?? [-1, 0, -1], b = m?.max ?? [1, 2, 1]; v.set((a[0] + b[0]) / 2, (a[1] + b[1]) / 2, (a[2] + b[2]) / 2).applyMatrix4(T[k]); const r = Math.hypot(b[0] - a[0], b[1] - a[1], b[2] - a[2]) / 2 * s; C.set([v.x, v.y, v.z, r, s, Math.min(60, r * 13 + 5)], k * 6); });
      const world = (M) => { const key = M.elements.join(); if (!W.has(key)) { const F = new Float32Array(n * 16), t = new THREE.Matrix4(); T.forEach((x, k) => t.multiplyMatrices(x, M).toArray(F, k * 16)); W.set(key, F); } return W.get(key); };
      const slot = (l, layer, shadow) => ({ l, n: 0, was: 0, ids: new Int32Array(n).fill(-1), ch: false, M: V.L[l].map((p) => { const im = new THREE.InstancedMesh(p.geo, p.mat, n); im.castShadow = shadow; im.receiveShadow = !shadow; im.frustumCulled = false; im.visible = false; im.name = name; im.layers.set(layer); im.matrixAutoUpdate = false; im.userData.W = world(p.M); this.scene.add(im); return im; }) });
      const top = V.L.length - 1, eye = V.L.slice(0, V.meta && Math.max(...C.filter((_, i) => i % 6 === 3)) > 4 ? 4 : 3).map((_, l) => slot(l, LAYER.eye, false)); this.batches.push({ zone, new: 3, name, n, C, err: V.err, far, eye, near: cast ? slot(Math.min(1, top), LAYER.near, true) : null, wide: cast ? slot(Math.min(2, top), LAYER.wide, true) : null }); }
    this.stale = true; return L;
  }
  // static pass: every prop goes into the once-drawn far shadow map
  mode(st) { this.st = st; this.stale = true; }
  // view: what the camera sees (view.js); pix: pixels per metre at one metre, divided by the error that may show
  update(view, pix, moved) {
    let nu = false; for (const b of this.batches) if (b.new > 0) nu = true; if (!moved && !this.stale && !nu) return; this.stale = false; const P = view.p, put = (q, i) => { if (q.ids[q.n] !== i) { q.ids[q.n] = i; q.ch = true; for (const im of q.M) im.instanceMatrix.array.set(im.userData.W.subarray(i * 16, i * 16 + 16), q.n * 16); } q.n++; };
    for (const b of this.batches) { const C = b.C, E = b.err, top = b.eye.length - 1, Q = b.near ? [...b.eye, b.near, b.wide] : b.eye; for (const q of Q) q.n = 0; const here = b.zone === this.zone;
      for (let i = 0, k = 0; here && i < b.n; i++, k += 6) { const x = C[k], y = C[k + 1], z = C[k + 2], r = C[k + 3]; if (this.st) { if (b.wide) put(b.wide, i); continue; }
        const d = Math.hypot(x - P.x, y - P.y, z - P.z) - r; if (d > b.far) continue; if (view.sees(x, y, z, r)) { let l = top; const e = Math.max(.3, d) / (pix * C[k + 4]); while (l > 0 && E[l] > e) l--; put(b.eye[l], i); }
        if (b.near) { const len = C[k + 5]; if (view.shades(x, y, z, r, len, 0)) put(b.near, i); if (view.shades(x, y, z, r, len, 1)) put(b.wide, i); } }
      if (b.new > 0 && !this.st && (here || b.zone === 'abbey')) { b.new--; for (const q of Q) if (!q.n) put(q, 0); }
      for (const q of Q) { for (let i = q.n; i < q.was; i++) q.ids[i] = -1; q.was = q.n; for (const im of q.M) { im.count = q.n; im.visible = q.n > 0; if (q.ch) { const A = im.instanceMatrix; A.clearUpdateRanges(); A.addUpdateRange(0, q.n * 16); A.needsUpdate = true; } } q.ch = false; } }
  }
}
