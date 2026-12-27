import * as THREE from 'three/webgpu'; import { bytes } from './net.js'; import { bc, blank, fill, pack } from './bc.js';
import { Fn, int, texture, vec2, vec3, vec4, float, positionWorld, normalWorldGeometry, normalWorld, cameraViewMatrix, mix, smoothstep, max, pow, normalize, uv, luminance, dot, clamp, abs, sign, attribute, positionLocal } from 'three/tsl';

// images are decoded off the main thread; `tex.wait` collects them so that a loader can await its textures
export function tex(url, { srgb = false, repeat = true, aniso = 16, flip = true, packed = false } = {}) { // packed: there is a ready-made .bc7 next to it (made with the same flip)
  const web = (t) => fetch(url).then((r) => r.blob()).then((b) => createImageBitmap(b, { imageOrientation: flip ? 'flipY' : 'none', colorSpaceConversion: 'none', premultiplyAlpha: 'none' })).then((i) => { t.image = i; t.needsUpdate = true; return t; }); const t = packed && bc.on ? blank() : new THREE.Texture(); t.flipY = false; t.ready = t.isCompressedTexture ? pack(url).then((p) => fill(t, p)) : web(t); if (srgb) t.colorSpace = THREE.SRGBColorSpace; if (repeat) t.wrapS = t.wrapT = THREE.RepeatWrapping; t.anisotropy = aniso; return t;
}
// all tiling sets share three texture arrays (keeps shaders under the 16 sampler limit)
// BC7 layers with ready-made mips go straight to the GPU as they arrive; without BC support the .webp files are decoded and mipmapped
export async function loadSets(names, r, base = 'assets/tex/', size = 2048) {
  if (r?.backend?.device?.features.has('texture-compression-bc')) { const dev = r.backend.device, mips = []; for (let w = size; w >= 1; w >>= 1) mips.push(w); const mk = (m) => { const t = new THREE.CompressedArrayTexture(mips.map((w) => ({ width: w, height: w, data: null })), size, size, names.length, THREE.RGBA_BPTC_Format, THREE.UnsignedByteType); t.name = 'set_' + m; t.colorSpace = m === 'diff' ? THREE.SRGBColorSpace : THREE.NoColorSpace; t.wrapS = t.wrapT = THREE.RepeatWrapping; t.minFilter = THREE.LinearMipmapLinearFilter; t.magFilter = THREE.LinearFilter; t.anisotropy = 8; t.source.dataReady = false; t.needsUpdate = true; r.initTexture(t); return t; };
    const T = { diff: mk('diff'), nor: mk('nor'), arm: mk('arm') }; const ready = Promise.all(names.flatMap((n, i) => Object.entries(T).map(async ([m, t]) => { const b = await bytes(`${base}${n}_${m}.bc7`, 'low'); const g = r.backend.get(t).texture; let off = 0; mips.forEach((w, k) => { const c = Math.max(1, w >> 2), W = c * 4; dev.queue.writeTexture({ texture: g, mipLevel: k, origin: [0, 0, i] }, b, { offset: off, bytesPerRow: c * 16, rowsPerImage: c }, [W, W, 1]); off += c * c * 16; }); }))); return Object.assign(Object.fromEntries(names.map((n, i) => [n, { diff: { arr: T.diff, i }, nor: { arr: T.nor, i }, arm: { arr: T.arm, i } }])), { ready }); } // shaders can be built from the empty arrays; await .ready before showing them
  const mk = async (m) => { const L = size * size * 4, D = new Uint8Array(L * names.length); await Promise.all(names.map(async (n, i) => { const b = await createImageBitmap(await (await fetch(`${base}${n}_${m}.webp`)).blob(), { colorSpaceConversion: 'none', premultiplyAlpha: 'none' }); const c = new OffscreenCanvas(size, size), x = c.getContext('2d', { willReadFrequently: true }); x.drawImage(b, 0, 0, size, size); D.set(x.getImageData(0, 0, size, size).data, i * L); b.close(); })); const t = new THREE.DataArrayTexture(D, size, size, names.length); t.format = THREE.RGBAFormat; t.type = THREE.UnsignedByteType; t.colorSpace = m === 'diff' ? THREE.SRGBColorSpace : THREE.NoColorSpace; t.wrapS = t.wrapT = THREE.RepeatWrapping; t.minFilter = THREE.LinearMipmapLinearFilter; t.magFilter = THREE.LinearFilter; t.generateMipmaps = true; t.anisotropy = 8; t.needsUpdate = true; return t; };
  const [diff, nor, arm] = await Promise.all(['diff', 'nor', 'arm'].map(mk)); return Object.fromEntries(names.map((n, i) => [n, { diff: { arr: diff, i }, nor: { arr: nor, i }, arm: { arr: arm, i } }]));
}
export const smp = (t, u) => (t.arr ? texture(t.arr, u).depth(int(t.i)) : texture(t, u));
export const pbrSet = (base) => ({ diff: tex(base + 'diff.jpg', { srgb: true }), nor: tex(base + 'nor.jpg'), arm: tex(base + 'arm.jpg') });

export const triWeights = (sharp = 6) => { const w = pow(abs(normalWorldGeometry), vec3(sharp)); return w.div(w.x.add(w.y).add(w.z)); };
// returns { diff, arm, nor(world) } projected from three axes
export function triplanar(set, scale, { p = positionWorld, sharp = 6, nStrength = 1 } = {}) {
  const w = triWeights(sharp).toVar(); const q = p.mul(scale).toVar(); const N = normalWorldGeometry;
  const ux = q.zy, uy = q.xz, uz = q.xy;
  const tri = (t) => smp(t, ux).mul(w.x).add(smp(t, uy).mul(w.y)).add(smp(t, uz).mul(w.z));
  const un = (t, u) => { const n = smp(t, u).xyz.mul(2).sub(1); return vec3(n.xy.mul(nStrength), n.z); };
  const nx = un(set.nor, ux), ny = un(set.nor, uy), nz = un(set.nor, uz);
  const X = vec3(nx.xy.add(N.zy), nx.z.abs().mul(N.x)), Y = vec3(ny.xy.add(N.xz), ny.z.abs().mul(N.y)), Z = vec3(nz.xy.add(N.xy), nz.z.abs().mul(N.z));
  return { diff: tri(set.diff).rgb, arm: tri(set.arm).rgb, nor: normalize(X.zyx.mul(w.x).add(Y.xzy.mul(w.y)).add(Z.xyz.mul(w.z))) };
}
export const toView = (n) => cameraViewMatrix.transformDirection(n);

// photogrammetry mesh: its own low-res albedo is the macro colour, tiling PBR stone supplies close-up detail
export function scanMaterial(macroMap, set, { scale = 0.45, detail = 0.85, avg = 0.35, tint = 0xffffff, moss = null, mossAmt = 0.5, rough = 1, nStrength = 1, uvNode = null } = {}) {
  const m = new THREE.MeshStandardNodeMaterial(); m.metalness = 0;
  const d = triplanar(set, scale, { nStrength });
  const macro = texture(macroMap, uvNode ?? uv()).rgb.mul(vec3(new THREE.Color(tint).r, new THREE.Color(tint).g, new THREE.Color(tint).b));
  let col = macro.mul(mix(vec3(1), d.diff.div(avg), detail)); let n = d.nor, r = d.arm.g, a = d.arm.r;
  if (moss) {
    const g = triplanar(moss, 0.6); const green = macro.g.sub(max(macro.r, macro.b)); const k = smoothstep(0.0, 0.07, green.add(normalWorldGeometry.y.sub(0.55).mul(0.12)).add(d.arm.r.oneMinus().mul(0.05))).mul(mossAmt).toVar();
    col = mix(col, g.diff.mul(macro.div(luminance(macro).max(0.02)).mul(0.35).add(0.65)), k); n = normalize(mix(n, g.nor, k)); r = mix(r, g.arm.g, k);
  }
  m.colorNode = vec4(col, 1); m.normalNode = toView(n); m.roughnessNode = clamp(r.mul(rough), 0.05, 1); m.aoNode = a;
  return m;
}
