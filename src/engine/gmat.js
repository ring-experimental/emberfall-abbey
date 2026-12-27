// Game material: MeshStandard + baked irradiance volume (diffuse GI) + occluded IBL specular
import * as THREE from 'three/webgpu'; 
import { Fn, vec3, vec4, float, normalWorld, normalView, positionWorld, positionViewDirection, roughness, cameraWorldMatrix, pow4, isolate, If, materialEnvIntensity, pmremTexture, uniform, texture3D, texture, uv, select, luminance, max, smoothstep, clamp, dot, mix, normalMap, attribute, instanceIndex, normalWorldGeometry } from 'three/tsl';
export const GI = { vols: [], on: uniform(1), power: uniform(1), sky: uniform(new THREE.Color(.5, .6, .8)), specFloor: uniform(.12), envLum: uniform(1), revision: 0, zone: uniform(0), base: uniform(new THREE.Color(0, 0, 0)), near: uniform(new THREE.Vector4()), org: uniform(new THREE.Vector3()), cell: uniform(.6), dims: uniform(new THREE.Vector3(1, 1, 1)), node: null }; // near: the light that goes with the pilgrim (place, strength); below ground the walls hand a little of it on
// all places share one texture slot: `zone` says which layout the atlas holds (0 abbey, 1 a place below it: one volume, its grid in org, cell, dims); enter with GI.use()
GI.use = (zone, atlas, B) => { GI.zone.value = zone; GI.node.value = atlas; if (B) { const g = B.grid; GI.org.value.set(g.min[0] + B.ox, g.min[1], g.min[2]); GI.cell.value = g.c; GI.dims.value.set(...g.n); } };
const PI = Math.PI;
// volumes: {tex:[r,g,b], min:Vector3, size:Vector3}; first match wins (fine first)
// least: share of the mean light a face turned right away from it still gets. Two bands of harmonics go below nothing there, and a closed room has no such side
const pick = (c, nz, z0, dim, n, least = 0) => { const at = (k) => GI.node.sample(c.add(vec3(0, 0, nz.isNode ? nz.mul(k) : z0 + k * nz)).div(dim)).level(0); const sh = vec4(.8862, 1.0233, 1.0233, 1.0233).mul(vec4(1, n.x, n.y, n.z)); const a = at(0).toVar(), b = at(1).toVar(), d = at(2).toVar(); return max(vec3(dot(a, sh), dot(b, sh), dot(d, sh)), least ? vec3(a.x, b.x, d.x).mul(.8862 * least) : vec3(0)); };
const deep = (p, n, hand) => { const N = GI.dims, h = vec3(.5); const l = GI.near.xyz.sub(p), d2 = dot(l, l), o = pick(clamp(p.sub(GI.org).div(GI.cell), h, N.sub(h)).toVar(), N.z, 0, vec3(N.x, N.y, N.z.mul(3)), n, .34); return hand ? o.add(vec3(1, .88, .74).mul(GI.near.w.mul(hand).div(d2.add(2)).mul(dot(n, l).div(d2.add(.05).sqrt()).max(0).mul(-.8).add(1)))) : o; }; // mostly for the faces its own rays miss
export const sampleGI = (p, n, hand = 1) => {
  if (!GI.vols.length) return null; GI.node ??= texture3D(GI.atlas); const o = vec3(0).toVar(); If(GI.zone.lessThan(.5), () => { o.assign(abbey(p, n)); }).Else(() => { o.assign(deep(p, n, hand)); }); return o;
};
const abbey = (p, n) => {
  let out = null;
  for (let i = GI.vols.length - 1; i >= 0; i--) { const V = GI.vols[i]; const q = p.sub(vec3(...V.min)).div(vec3(...V.size)); const [nx, ny, nz] = V.n, h = .5; const c = clamp(q.mul(vec3(nx, ny, nz)), vec3(h), vec3(nx - h, ny - h, nz - h)).toVar(); const e = pick(c, nz, V.z0, vec3(GI.dim.x, GI.dim.y, GI.dim.z), n);
    const m = q.sub(.5).abs(); const edge = smoothstep(.45, .5, max(m.x, max(m.y, m.z))); out = out ? mix(e, out, edge) : e; }
  return out;
};
class GIEnvNode extends THREE.LightingNode {
  static get type() { return 'GIEnvNode'; }
  constructor(env) { super(); this.env = env; }
  setup(builder) {
    let env = this.env; if (env.isTextureNode) env = pmremTexture(env.value); let refl = null;
    const rad = isolate(env.context({ getUV: () => (refl ??= pow4(roughness).mix(positionViewDirection.negate().reflect(normalView), normalView).normalize().transformDirection(cameraWorldMatrix)), getTextureLevel: () => roughness }).mul(materialEnvIntensity));
    const irrEnv = isolate(env.context({ getUV: () => normalWorld, getTextureLevel: () => float(1) }).mul(PI).mul(materialEnvIntensity));
    const g = sampleGI(positionWorld.add(normalWorld.mul(.45)), normalWorld);
    if (!g) { builder.context.radiance.addAssign(rad); builder.context.irradiance.addAssign(irrEnv); return; }
    const B = builder.material.boost ?? 1; const gi = g.mul(GI.power).add(GI.base.mul(normalWorld.y.mul(.35).add(.8))).toVar(); /* a little more from above, so that corners and steps keep their shape */ builder.context.irradiance.addAssign(mix(irrEnv, gi, GI.on).mul(B));
    const occ = clamp(luminance(gi).div(max(luminance(irrEnv), .001)).mul(1.15), B > 1 ? float(.4) : GI.specFloor, 1.25); builder.context.radiance.addAssign(rad.mul(mix(float(1), occ, GI.on)).mul(B > 1 ? 1.5 : 1));
  }
}
export class GMat extends THREE.MeshStandardNodeMaterial {
  static get type() { return 'GMat'; }
  setupEnvironment(b) { const e = super.setupEnvironment(b); if (!e) return null; const env = e.envNode ?? e; return new GIEnvNode(env); }
}
// convert a loaded glTF material
export function fromStd(m, o = {}) {
  const g = new GMat(); g.name = m.name; g.color.copy(m.color); g.map = m.map; g.normalMap = m.normalMap ?? null; if (m.normalScale) g.normalScale.copy(m.normalScale); g.roughnessMap = m.roughnessMap ?? null; g.metalnessMap = m.metalnessMap ?? null; g.aoMap = m.aoMap ?? null; g.roughness = m.roughness ?? .85; g.metalness = m.metalness ?? 0; if (m.emissive) { g.emissive.copy(m.emissive); g.emissiveMap = m.emissiveMap; g.emissiveIntensity = m.emissiveIntensity; } g.side = m.side;
  for (const k of ['map', 'normalMap', 'roughnessMap', 'metalnessMap']) if (g[k]) g[k].anisotropy = 8;
  if (m.transparent || m.alphaTest) { g.alphaTest = o.alphaTest ?? .5; g.transparent = false; g.side = THREE.DoubleSide; } return g;
}
