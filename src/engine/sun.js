// Hybrid sun: near range = 2 dynamic cascades (SunLight), far range = one static high-res map.
// The static map is also the occluder source for the volumetric fog.
import * as THREE from 'three/webgpu';
import { Fn, float, positionView, shadow as shadowTSL, smoothstep, uniform, renderGroup, vec3, vec4, texture, select } from 'three/tsl';
import { SunLight } from 'three/addons/lights/SunLight.js';
import { SunLightNode } from 'three/addons/lights/SunLightNode.js';
import { SunShadowNode } from 'three/addons/lights/SunShadowNode.js';

class HybridShadowNode extends SunShadowNode {
  static get type() { return 'HybridShadowNode'; }
  _setupCascades(builder, filterFn) {
    const near = super._setupCascades(builder, filterFn);
    const sun = this.light;
    if (!sun.staticLight) return near;
    const last = uniform('vec4').setGroup(renderGroup).onRenderUpdate(() => this.shadow._cascadeData[1]);
    const t = smoothstep(last.z, last.y, positionView.z.negate());
    const far = (sun._far ??= shadowTSL(sun.staticLight, sun.staticLight.shadow)); // one node = one 8k map for every material
    return near.sub(t.mul(float(1).sub(far))).clamp(0, 1);
  }
}
class HybridSunNode extends SunLightNode {
  static get type() { return 'HybridSunNode'; }
  setupShadowNode() { return new HybridShadowNode(this.light); }
}
SunLight.registerNode(HybridSunNode);

export class Sun extends SunLight {
  constructor({ color = 0xffffff, intensity = 4, dir = new THREE.Vector3(1, 1, 1), nearRange = 70, mapSize = 4096, staticExtent = 160, staticMap = 8192, center = new THREE.Vector3() } = {}) {
    super(color, intensity);
    this.position.copy(dir).normalize().multiplyScalar(100);
    this.castShadow = true;
    this.shadow.mapSize.set(mapSize, mapSize);
    this.shadow.camera.near = 0.5; this.shadow.camera.far = nearRange;
    this.shadow.bias = -0.0004; this.shadow.normalBias = 0.03; this.shadow.radius = 1.6;
    const L = this.staticLight = new THREE.DirectionalLight(0xffffff, 1);
    L.castShadow = true; const s = L.shadow;
    s.mapSize.set(staticMap, staticMap); s.autoUpdate = false; s.needsUpdate = true;
    s.camera.left = s.camera.bottom = -staticExtent; s.camera.right = s.camera.top = staticExtent; s.camera.near = 1; s.camera.far = 900;
    s.bias = -0.0006; s.normalBias = 0.08; s.radius = 1.2;
    this._c = center.clone(); this.updateStatic();
    this.shadow._cameras.forEach((c, i) => (c.layers.mask = 1 | (2 << i))); s.camera.layers.mask = 1 | 4; // see LAYER in world/view.js
    this.fogMatrix = uniform(new THREE.Matrix4()).onRenderUpdate(() => s.matrix);
  }
  setDirection(v) { this.position.copy(v).normalize().multiplyScalar(100); this.updateStatic(); }
  updateStatic() {
    const L = this.staticLight, d = this.position.clone().normalize();
    L.position.copy(this._c).addScaledVector(d, 450); L.target.position.copy(this._c); L.updateMatrixWorld(true); L.target.updateMatrixWorld(true);
    L.shadow.updateMatrices(L); L.shadow.needsUpdate = true;
  }
  // 0..1 sun visibility at a world position, for volumetrics
  fogShadow(worldPos) {
    const dt = this.staticLight.shadow.map?.depthTexture; if (!dt) return float(1);
    const c = this.fogMatrix.mul(vec4(worldPos, 1)); // ortho -> w == 1
    const inside = c.x.greaterThan(0).and(c.x.lessThan(1)).and(c.y.greaterThan(0)).and(c.y.lessThan(1)).and(c.z.lessThan(1));
    const uvf = vec3(c.x, c.y.oneMinus(), c.z.sub(0.0008));
    return select(inside, texture(dt, uvf.xy).compare(uvf.z), float(1));
  }
}
