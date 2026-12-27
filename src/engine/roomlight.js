// A point light that stays in its room: beyond the box (lo, hi) it fades within half a metre, so nothing shines through floors and walls although no shadow is drawn for it
import * as THREE from 'three/webgpu'; import { uniform, renderGroup, positionWorld, min, smoothstep } from 'three/tsl';
class RoomLightNode extends THREE.PointLightNode {
  static get type() { return 'RoomLightNode'; }
  constructor(light = null) { super(light); this.lo = uniform(new THREE.Vector3()).setGroup(renderGroup); this.hi = uniform(new THREE.Vector3()).setGroup(renderGroup); }
  update(f) { super.update(f); this.lo.value.copy(this.light.lo); this.hi.value.copy(this.light.hi); }
  setupDirect(b) { const d = super.setupDirect(b), p = positionWorld.sub(this.lo), q = this.hi.sub(positionWorld), m = min(min(min(p.x, p.y), p.z), min(min(q.x, q.y), q.z)); return { ...d, lightColor: d.lightColor.mul(smoothstep(-.25, .25, m)) }; }
}
export class RoomLight extends THREE.PointLight { constructor(...a) { super(...a); this.lo = new THREE.Vector3(); this.hi = new THREE.Vector3(); this.room(null); } room(b) { if (b) { this.lo.set(b[0], b[1], b[2]); this.hi.set(b[3], b[4], b[5]); } else { this.lo.setScalar(-1e5); this.hi.setScalar(1e5); } } }
RoomLight.registerNode(RoomLightNode);
