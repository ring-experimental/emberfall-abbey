import * as THREE from 'three/webgpu';
import { rtt, pass, mrt, output, normalView, velocity, diffuseColor, packNormalToRGB, unpackRGBToNormal, sample, screenUV, uv, vec2, vec3, vec4, float, uniform, Fn, Loop, texture3D, time, mix, max, min, exp, pow, dot, normalize, length, saturation, smoothstep, interleavedGradientNoise, screenCoordinate, getViewPosition, renderOutput, luminance, convertToTexture, int, fract, clamp, add, metalness, roughness } from 'three/tsl';
import { ssgi } from 'three/addons/tsl/display/SSGINode.js';
import { ao } from 'three/addons/tsl/display/GTAONode.js';
import { traa } from 'three/addons/tsl/display/TRAANode.js';
import { upscale } from './upscale.js';
import { bloom } from 'three/addons/tsl/display/BloomNode.js';
import { film } from 'three/addons/tsl/display/FilmNode.js';

export function makeNoise3D(n = 64) {
  // tileable fbm of value noise, single channel
  const lat = {}; const rnd = (s) => { const g = new Float32Array(s * s * s); for (let i = 0; i < g.length; i++) g[i] = Math.random(); return g; };
  const d = new Uint8Array(n * n * n); const f = (t) => t * t * t * (t * (t * 6 - 15) + 10);
  const oct = [[4, .5], [8, .27], [16, .15], [32, .08]].map(([s, a]) => [s, a, rnd(s)]);
  let k = 0;
  for (let z = 0; z < n; z++) for (let y = 0; y < n; y++) for (let x = 0; x < n; x++) {
    let v = 0;
    for (const [s, a, g] of oct) {
      const X = x / n * s, Y = y / n * s, Z = z / n * s, xi = X | 0, yi = Y | 0, zi = Z | 0, u = f(X - xi), w = f(Y - yi), q = f(Z - zi);
      const G = (i, j, l) => g[(i % s) + (j % s) * s + (l % s) * s * s]; const L = (p, r, t) => p + (r - p) * t;
      v += a * L(L(L(G(xi, yi, zi), G(xi + 1, yi, zi), u), L(G(xi, yi + 1, zi), G(xi + 1, yi + 1, zi), u), w), L(L(G(xi, yi, zi + 1), G(xi + 1, yi, zi + 1), u), L(G(xi, yi + 1, zi + 1), G(xi + 1, yi + 1, zi + 1), u), w), q);
    }
    d[k++] = Math.min(255, v * 255);
  }
  const t = new THREE.Data3DTexture(d, n, n, n); t.format = THREE.RedFormat; t.minFilter = t.magFilter = THREE.LinearFilter; t.wrapS = t.wrapT = t.wrapR = THREE.RepeatWrapping; t.unpackAlignment = 1; t.needsUpdate = true; return t;
}

export class Post {
  constructor(renderer, scene, camera, sun, opts = {}) {
    const o = this.o = Object.assign({ gi: 'gtao', scale: 1, up: (opts.scale ?? 1) !== 1, fogSteps: 24 }, opts);
    this.renderer = renderer; this.scene = scene; this.camera = camera; this.sun = sun;
    this.u = {
      fogDensity: uniform(0.012), fogHeight: uniform(0.0), fogFalloff: uniform(0.09), fogMax: uniform(400), fogNoise: uniform(0.65),
      fogSun: uniform(new THREE.Color(1, .8, .55)), fogSunI: uniform(2.2), fogAmb: uniform(new THREE.Color(.35, .45, .6)), fogAmbI: uniform(0.35), fogG: uniform(0.72),
      aoPower: uniform(1), giPower: uniform(1), bloom: uniform(0.35), bloomThreshold: uniform(1.0),
      contrast: uniform(1.05), saturation: uniform(1.06), vignette: uniform(0.28), grain: uniform(0.035), sharpen: uniform(0.25),
      shadowTint: uniform(new THREE.Color(0.96, 1.0, 1.06)), highTint: uniform(new THREE.Color(1.04, 1.0, 0.95)), hurt: uniform(0), desat: uniform(0), fade: uniform(0), exposure: uniform(1), lift: uniform(1), /* eyes used to the dark: how many times the shadows are raised */
    };
    this.noise = makeNoise3D(); this.build();
  }
  // depth texture of the opaque pass, needed by the FX materials before build()
  build() {
    if (this.pipeline) this.pipeline.dispose?.();
    const { renderer, scene, camera, u, o } = this;
    const sp = this.scenePass = pass(scene, camera); if (o.scale !== 1) sp.setResolutionScale(o.scale);
    sp.setMRT(mrt({ output, normal: vec4(packNormalToRGB(normalView), roughness), diffuseColor: vec4(diffuseColor.rgb.mul(metalness.oneMinus()), 1), velocity }));
    for (const n of ['normal', 'diffuseColor']) sp.getTexture(n).type = THREE.UnsignedByteType;
    if (typeof o.fx === 'function') o.fx = o.fx(sp.renderTarget.depthTexture); this.fx = o.fx;
    const color = sp.getTextureNode('output'), depth = sp.getTextureNode('depth'), nrm = sp.getTextureNode('normal'), alb = sp.getTextureNode('diffuseColor'), vel = sp.getTextureNode('velocity');
    const sceneNormal = sample((uv) => unpackRGBToNormal(nrm.sample(uv)));
    let lit;
    if (o.gi === 'ssgi') {
      const g = this.gi = ssgi(color, depth, sceneNormal, camera); g.sliceCount.value = o.slices ?? 2; g.stepCount.value = o.steps ?? 10; g.radius.value = o.radius ?? 8; g.thickness.value = 1.2; g.giIntensity.value = o.giI ?? 8; g.aoIntensity.value = 1.1;
      lit = color.rgb.mul(mix(float(1), g.a, u.aoPower)).add(alb.rgb.mul(g.rgb).mul(u.giPower));
    } else if (o.gi === 'gtao') {
      const g = this.gtao = ao(depth, sceneNormal, camera); g.useTemporalFiltering = true; g.samples.value = 16; g.radius.value = o.radius ?? 0.9; g.thickness.value = 1.2;
      const a = g.getTextureNode().r; const A = alb.rgb; // multi-bounce AO tint (Jimenez)
      const ca = A.mul(2.0404).sub(0.3324), cb = A.mul(-4.7951).add(0.6417), cc = A.mul(2.7552).add(0.6903);
      const mb = max(vec3(a), ca.mul(a).add(cb).mul(a).add(cc).mul(a)); lit = color.rgb.mul(mix(vec3(1), mb, u.aoPower));
    } else lit = color.rgb;
    const viewInv = uniform(camera.matrixWorld), projInv = uniform(camera.projectionMatrixInverse), camPos = uniform(new THREE.Vector3()).onRenderUpdate((_, self) => self.value.setFromMatrixPosition(camera.matrixWorld));
    const sunDir = uniform(new THREE.Vector3()).onRenderUpdate((_, self) => self.value.copy(this.sun.position).normalize());
    this.fogNode = Fn(() => {
      const d = depth.sample(uv()).r; const vp = getViewPosition(uv(), d, projInv); const wp = viewInv.mul(vec4(vp, 1)).xyz;
      const ray = wp.sub(camPos).toVar(); const full = length(ray).toVar(); const dir = ray.div(full).toVar(); const dist = min(full, u.fogMax).toVar();
      const jitter = interleavedGradientNoise(screenCoordinate.xy.add(fract(time.mul(61.7)).mul(64).floor().mul(5.588238)));
      const T = float(1).toVar(), Ls = vec3(0).toVar(); const N = o.fogSteps;
      const cosT = dot(dir, sunDir); const g = u.fogG; const g2 = g.mul(g);
      const phase = float(1).sub(g2).div(pow(float(1).add(g2).sub(g.mul(cosT).mul(2)), 1.5)).mul(0.0796).add(0.02);
      const prev = float(0).toVar();
      Loop({ start: int(0), end: int(N), type: 'int', condition: '<' }, ({ i }) => {
        const s = float(i).add(jitter).div(N); const t = s.mul(s).mul(dist).toVar(); const dt = t.sub(prev).toVar(); prev.assign(t);
        const p = camPos.add(dir.mul(t)).toVar();
        const n = texture3D(this.noise, p.mul(0.021).add(vec3(time.mul(0.006), time.mul(-0.002), time.mul(0.004))), 0).r;
        const n2 = texture3D(this.noise, p.mul(0.09).add(vec3(time.mul(0.013), 0, 0)), 0).r;
        const dens = u.fogDensity.mul(exp(max(p.y.sub(u.fogHeight), -2).mul(u.fogFalloff).negate())).mul(mix(float(1), smoothstep(0.3, 0.72, n.mul(0.7).add(n2.mul(0.3))).mul(2.1), u.fogNoise)).toVar();
        const sh = this.sun.fogShadow(p);
        const Lin = u.fogSun.mul(u.fogSunI).mul(phase).mul(sh).add(u.fogAmb.mul(u.fogAmbI));
        const a = exp(dens.mul(dt).negate()); Ls.addAssign(Lin.mul(T).mul(a.oneMinus())); T.mulAssign(a);
      });
      return vec4(Ls, T);
    })();
    const fog = this.o.fog === false ? vec4(0, 0, 0, 1) : this.fogNode;
    let cc = lit.mul(fog.a).add(fog.rgb);
    if (o.fx) { const fp = this.fxPass = pass(o.fx.scene, camera, { depthBuffer: false }); fp.setClearColor?.(0x000000, 0); fp.setResolutionScale(o.scale); const t = fp.getTextureNode(); cc = cc.mul(t.a.oneMinus().clamp()).add(t.rgb); }
    // everything up to here (light, fog, particles) is worked out at the drawing scale; the upscaler then builds the full picture from several frames
    const composed = o.up ? (this.small = rtt(vec4(cc, 1), null, null, { type: THREE.HalfFloatType, resolutionScale: o.scale })) : vec4(cc, 1);
    const aa = this.aa = o.up ? upscale(composed, depth, vel, camera) : traa(composed, depth, vel, camera);
    const aaT = aa.getTextureNode ? aa.getTextureNode() : convertToTexture(aa);
    const res = uniform(new THREE.Vector2()).onRenderUpdate((_, self) => renderer.getDrawingBufferSize(self.value));
    // luminance-weighted sharpening in the resolved image
    const sharp = Fn(() => {
      const p = uv(), e = vec2(1).div(res); const c = aaT.sample(p).rgb.toVar();
      const w = (x) => x.div(luminance(x).add(1)); const b = w(aaT.sample(p.add(vec2(e.x, 0))).rgb).add(w(aaT.sample(p.sub(vec2(e.x, 0))).rgb)).add(w(aaT.sample(p.add(vec2(0, e.y))).rgb)).add(w(aaT.sample(p.sub(vec2(0, e.y))).rgb)).mul(.25);
      const cw = w(c); const s = clamp(cw.add(cw.sub(b).mul(u.sharpen.mul(2))), 0, 0.999); return s.div(luminance(s).oneMinus().max(0.002));
    })();
    const bl = this.bloom = bloom(aaT, 1, 0.75, u.bloomThreshold);
    let c = sharp.add(bl.rgb.mul(u.bloom)).mul(u.exposure).toVar(); c = c.mul(u.lift.sub(1).mul(float(.05).div(luminance(c).add(.05))).add(1)); // the darker, the more: windows, lamps and lava stay as they are
    c = renderOutput(vec4(c, 1)).rgb; // tone map + sRGB
    const grade = Fn(() => {
      const x = c.toVar(); const l = luminance(x); x.mulAssign(mix(u.shadowTint, u.highTint, smoothstep(0.05, 0.75, l)));
      x.assign(saturation(x, u.saturation)); x.assign(x.sub(0.5).mul(u.contrast).add(0.5));
      x.assign(mix(x, vec3(luminance(x)), u.desat)); const q = uv().sub(0.5); x.assign(mix(x, vec3(.32, .012, .008).mul(l.mul(.6).add(.4)), smoothstep(.12, .62, dot(q, q).mul(1.55)).mul(u.hurt))); x.mulAssign(float(1).sub(dot(q, q).mul(u.vignette).mul(2)));
      const gn = interleavedGradientNoise(screenCoordinate.xy.add(fract(time.mul(13.7)).mul(128).floor())).sub(0.5); x.addAssign(gn.mul(u.grain).mul(float(1).sub(l.mul(.7))));
      return vec4(clamp(x.mul(u.fade.oneMinus()), 0, 1), 1);
    })();
    const rp = this.pipeline = new THREE.RenderPipeline(renderer); rp.outputColorTransform = false; rp.outputNode = grade; this.setScale(o.scale);
  }
  // drawing scale (1 = the size of the canvas); may change at any time when built with `up`
  setScale(s) { this.o.scale = s; this.scenePass.setResolutionScale(s); this.small?.setResolutionScale(s); this.fxPass?.setResolutionScale(s); if (this.gtao) this.gtao.resolutionScale = s * (this.o.aoScale ?? (this.o.up ? .72 : 1)); }
  render() { this.pipeline.render(); }
}
