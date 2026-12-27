// Ground and ruins never move, so their draw commands are recorded once and replayed by the graphics card (render bundles) until one of them changes its level of detail.
// three.js still walks over every recorded object each frame to look for changed values; here one object per material is enough: it carries the values they all share (camera, sun, lamps).
// Both shadow cascades use the same render objects with a camera of their own, and a replay does not set it, so that is done here (else both maps are drawn with one camera).
import * as THREE from 'three/webgpu';
export class Fixed {
  constructor(r, view) {
    this.r = r; this.view = view; this.G = []; this.on = false; this.i = 0; this.zone = 'abbey'; this.per = 1; const draw = r._renderBundle.bind(r);
    r._renderBundle = (b, ...a) => { const d = r.backend.get(r._bundles.get(b.bundleGroup, b.camera, r._currentRenderContext)); if (d.renderObjects) for (const o of d.renderObjects) o.camera = b.camera; draw(b, ...a); if (!b.bundleGroup.userData.fixed || d.version === null || d.thin === d.version) return; d.thin = d.version; const S = new Set(); d.renderObjects = d.renderObjects.filter((o) => { const k = o.getNodeBuilderState(); return S.has(k) ? false : S.add(k); }); };
  }
  // meshes that belong together; `lod(moved)` may change their geometry and says whether it did
  add(meshes, name, lod = () => false, zone = 'abbey') { const g = new THREE.BundleGroup(); g.isBundleGroup = this.on; g.name = name; g.matrixAutoUpdate = false; g.userData.fixed = true; g.add(...meshes); const b = new THREE.Box3(); for (const m of meshes) { m.geometry.boundingBox ?? m.geometry.computeBoundingBox(); b.union(m.geometry.boundingBox.clone().applyMatrix4(m.matrixWorld)); } const s = b.getBoundingSphere(new THREE.Sphere()); this.G.push({ g, lod, s, zone, len: Math.min(60, (b.max.y - b.min.y) * 6 + 6) }); return g; }
  // recording pays once everything is there; before that things come in every frame
  start() { if (this.on || !this.r.backend.beginBundle) return; this.on = true; for (const { g } of this.G) { g.isBundleGroup = true; for (const m of g.children) m.frustumCulled = false; g.needsUpdate = true; } }
  _lod(q, all) { if (q.lod(all)) q.g.needsUpdate = true; }
  // one group per frame is checked for new levels of detail, so a new recording never holds more than that
  // only what belongs to the place where one is (`zone`)
  update(moved) { if (moved) for (const { g, s, len, zone } of this.G) { if (zone !== this.zone) { g.visible = false; continue; } const c = s.center, V = this.view; g.visible = V.sees(c.x, c.y, c.z, s.radius) || V.shades(c.x, c.y, c.z, s.radius, len, 1) || V.shades(c.x, c.y, c.z, s.radius, len, 0); } if (this.on) for (let n = 0, k = 0; n < this.per && k < this.G.length; k++) { const q = this.G[this.i++ % this.G.length]; if (q.zone === this.zone) { this._lod(q); n++; } } else for (const q of this.G) if (q.zone === this.zone) this._lod(q); }
  all() { for (const q of this.G) { q.g.visible = q.zone === this.zone; if (q.g.visible) this._lod(q, true); } }
}
