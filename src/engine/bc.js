// Pictures made ready for the graphics card (tools/build-bc.mjs): BC7 with all mips, next to the original as <file>.bc7. A quarter of the video memory, and nothing to decode while loading.
// Cards without BC7, and files whose original has changed since, use the .webp inside the model.
import * as THREE from 'three/webgpu'; import { bytes } from './net.js';
export const bc = { on: false }; // set by createRenderer
const packs = new Map();
export const pack = (url) => { const k = url.replace(/\.\w+$/, '.bc7'); if (!packs.has(k)) packs.set(k, bytes(k).then((b) => { const n = new DataView(b).getUint32(0, true); return { b, at: 4 + n, images: JSON.parse(new TextDecoder().decode(new Uint8Array(b, 4, n))).images }; }).finally(() => packs.delete(k))); return packs.get(k); };
export function fill(t, p, i = 0) {
  const e = p.images[i], M = []; let at = p.at + e.at; for (let w = e.w, h = e.h; ; w = Math.max(1, w >> 1), h = Math.max(1, h >> 1)) { const n = Math.ceil(w / 4) * Math.ceil(h / 4) * 16; M.push({ width: w, height: h, data: new Uint8Array(p.b, at, n) }); at += n; if (w === 1 && h === 1) break; }
  t.mipmaps = M; t.image = { width: e.w, height: e.h }; t.onUpdate = () => { t.mipmaps = M.map(({ width, height }) => ({ width, height, data: null })); t.onUpdate = null; }; t.needsUpdate = true; return t; // the copy in main memory goes once the card has it
}
export const blank = () => { const t = new THREE.CompressedTexture([], 4, 4, THREE.RGBA_BPTC_Format, THREE.UnsignedByteType); t.magFilter = THREE.LinearFilter; t.minFilter = THREE.LinearMipmapLinearFilter; return t; };
// the published models come without their own pictures (tools/strip.mjs); who needs them fetches them
const tails = new Map(), tail = (url) => { if (!tails.has(url)) tails.set(url, bytes(url.replace(/\.glb$/, '.webps')).finally(() => tails.delete(url))); return tails.get(url); };
// a GLTFLoader that takes the pictures of its models from there
export function withBC(gl) {
  const web = 'EXT_texture_webp'; gl.register((parser) => ({ name: web, loadTexture(i) {
    const J = parser.json, s = J.textures[i].extensions?.[web]?.source; if (s === undefined) return null; const plain = async () => { if (J.asset.extras?.tail) { const n = J.images[s].bufferView, v = J.bufferViews[n], t = await tail(parser.options.path); parser.cache.add('bufferView:' + n, Promise.resolve(t.slice(v.byteOffset, v.byteOffset + v.byteLength))); } return parser.loadTextureImage(i, s, parser.textureLoader); }; if (!bc.on) return plain();
    return pack(parser.options.path).then((p) => { const e = p.images[s]; if (e === null) return null; /* not used by any material */ if (e.src !== J.bufferViews[J.images[s].bufferView].byteLength) throw new Error('original has changed'); return parser.loadTextureImage(i, s, { load: (_, ok) => ok(fill(blank(), p, s)) }); }).catch((e) => { console.warn('[bc] ' + parser.options.path, e.message); return plain(); });
  } })); gl.loadAsync = async (url) => gl.parseAsync(await bytes(url), url); return gl; // the whole address as path, so that the pack can be found; models hold no other references
}
