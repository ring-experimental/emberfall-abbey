// Turns the browser build's assets into files Unreal can import. Reads public/ and src/, writes only unreal/Export/.
//   node unreal/tools/export.mjs chars|weapons|props|world|stages|terrain|data      (the parts are independent: run them side by side)
// GLB stays in glTF axes (Y up, metres): Unreal's importer turns (x, y, z) m into (x, z, y) cm. data/layout.json is already in Unreal axes.
import fs from 'node:fs'; import path from 'node:path'; import { fileURLToPath, pathToFileURL } from 'node:url';
import { NodeIO, Document } from '@gltf-transform/core'; import { ALL_EXTENSIONS } from '@gltf-transform/extensions'; import { dequantize, prune } from '@gltf-transform/functions';
import { MeshoptDecoder } from 'meshoptimizer'; import sharp from 'sharp';
const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '../..'), IN = path.join(ROOT, 'public/assets'), OUT = path.join(ROOT, 'unreal/Export');
const part = process.argv[2], mk = (d) => (fs.mkdirSync(path.join(OUT, d), { recursive: true }), path.join(OUT, d)), rd = (f) => { const k = path.join(OUT, 'furnish/skin', f.slice(7)); return fs.readFileSync(f.startsWith('cruise/stone.') && fs.existsSync(k) ? k : path.join(IN, f)); } /* the liner without its old furniture: see tools/cruise/build.mjs, SKIN */, js = (f) => JSON.parse(rd(f));
await MeshoptDecoder.ready; const io = new NodeIO().registerExtensions(ALL_EXTENSIONS).registerDependencies({ 'meshopt.decoder': MeshoptDecoder });
const LOD = /\.?L[1-9]$/; // simplified copies: Nanite makes its own

async function models(dir) {
  const out = mk(dir), rep = {};
  for (const f of fs.readdirSync(path.join(IN, dir)).filter((x) => x.endsWith('.glb'))) {
    const d = await io.read(path.join(IN, dir, f)), r = d.getRoot(); let cut = 0;
    if (dir !== 'chars') for (const n of r.listNodes()) if (LOD.test(n.getName()) && n.getMesh() && !n.listChildren().length) { n.dispose(); cut++; }
    await d.transform(dequantize({ pattern: /^(?!JOINTS_)/ }), prune({ keepAttributes: true, keepLeaves: true }));
    for (const t of r.listTextures()) if (t.getMimeType() === 'image/webp') { t.setImage(new Uint8Array(await sharp(t.getImage()).png({ compressionLevel: 6 }).toBuffer())).setMimeType('image/png'); if (t.getURI()) t.setURI(t.getURI().replace(/\.webp$/, '.png')); }
    for (const e of r.listExtensionsUsed()) if (/meshopt|webp|quantization/.test(e.extensionName)) e.dispose();
    await io.write(path.join(out, f), d); let tri = 0; for (const m of r.listMeshes()) for (const p of m.listPrimitives()) tri += (p.getIndices()?.getCount() ?? p.getAttribute('POSITION').getCount()) / 3;
    rep[f] = { meshes: r.listMeshes().length, tri, lodsCut: cut, clips: r.listAnimations().length, skins: r.listSkins().length };
  }
  fs.writeFileSync(path.join(out, '_report.json'), JSON.stringify(rep, null, 1)); console.log(dir, Object.keys(rep).length, 'files', Object.values(rep).reduce((a, x) => a + x.tri, 0), 'triangles');
}

// belfry, cradle, cruise: 16-byte packed vertices, meshopt streams (see src/world/deep.js). The stone's own 4 values go to COLOR_0
async function stages() {
  const out = mk('stages');
  const only = process.argv.slice(3); /* stages cradle: only this one */ for (const name of ['belfry', 'cradle', 'cruise'].filter((q) => !only.length || only.includes(q))) {
    const sj = js(name + '/stone.json'), src = new Uint8Array(rd(name + '/stone.bin')), d = new Document(), buf = d.createBuffer(), sc = d.createScene(name), mat = d.createMaterial('stone').setMetallicFactor(0).setRoughnessFactor(.9); let tri = 0;
    const add = (id, P, N, C, I, at = [0, 0, 0]) => { const A = (t, a) => d.createAccessor().setType(t).setArray(a).setBuffer(buf); const p = d.createPrimitive().setMaterial(mat).setAttribute('POSITION', A('VEC3', P)).setAttribute('NORMAL', A('VEC3', N)).setAttribute('COLOR_0', A('VEC4', C).setNormalized(true)).setIndices(A('SCALAR', I)); sc.addChild(d.createNode(id).setMesh(d.createMesh(id).addPrimitive(p)).setTranslation(at)); tri += I.length / 3; };
    for (const p of sj.parts) {
      const V = new Uint8Array(p.nv * 16); MeshoptDecoder.decodeVertexBuffer(V, p.nv, 16, src.subarray(p.vb[0], p.vb[0] + p.vb[1])); const U = new Uint16Array(V.buffer), S = new Int8Array(V.buffer), P = new Float32Array(p.nv * 3), N = new Float32Array(p.nv * 3), C = new Uint8Array(p.nv * 4);
      for (let i = 0; i < p.nv; i++) { const n = [0, 1, 2].map((q) => S[i * 16 + 8 + q]), l = Math.hypot(...n) || 1; for (let q = 0; q < 3; q++) { P[i * 3 + q] = U[i * 8 + q] / 65535 * p.size; N[i * 3 + q] = n[q] / l; } C.set(V.subarray(i * 16 + 12, i * 16 + 16), i * 4); if (name === 'belfry') C[i * 4 + 3] = 255; }
      const l = p.lod[0], I = new Uint8Array(l.n * 4); MeshoptDecoder.decodeIndexBuffer(I, l.n, 4, src.subarray(l.ib[0], l.ib[0] + l.ib[1])); add(name + '_' + p.key.replaceAll(',', '_'), P, N, C, new Uint32Array(I.buffer), p.min);
    }
    await io.write(path.join(out, name + '.glb'), d); console.log(name, sj.parts.length, 'parts', tri, 'triangles');
    const cp = rd(name + '/col.pos'), ci = rd(name + '/col.idx'); fs.writeFileSync(path.join(out, name + '_col.pos'), cp); fs.writeFileSync(path.join(out, name + '_col.idx'), ci);
  }
}

// 769² heights over 384 m -> 1009² landscape (a size Unreal accepts), 16 bit, and one 8-bit weight picture per layer
async function terrain() {
  const out = mk('terrain'), t = js('world/terrain.json'), hb = rd('world/height.f32'), H = new Float32Array(hb.buffer.slice(hb.byteOffset, hb.byteOffset + hb.length)), n = t.n, M = 1009;
  const { data: sp, info } = await sharp(rd('world/splat.png')).raw().toBuffer({ resolveWithObject: true }); if (info.width !== n || info.height !== n) throw Error('splat size ' + info.width);
  const at = (get, i, j) => { const u = Math.min(n - 1.001, i * (n - 1) / (M - 1)), v = Math.min(n - 1.001, j * (n - 1) / (M - 1)), a = u | 0, b = v | 0, f = u - a, g = v - b; return (get(a, b) * (1 - f) + get(a + 1, b) * f) * (1 - g) + (get(a, b + 1) * (1 - f) + get(a + 1, b + 1) * f) * g; };
  let lo = 1e9, hi = -1e9; for (const h of H) { lo = Math.min(lo, h); hi = Math.max(hi, h); } const mid = (lo + hi) / 2, span = hi - lo, R = new Uint16Array(M * M), W = ['grass', 'dirt', 'rock', 'sand'].map(() => new Uint8Array(M * M));
  for (let j = 0; j < M; j++) for (let i = 0; i < M; i++) { const k = j * M + i; R[k] = Math.round((at((a, b) => H[b * n + a], i, j) - lo) / span * 65535); const c = [0, 1, 2].map((q) => at((a, b) => sp[(b * n + a) * info.channels + q], i, j)); W[0][k] = Math.max(0, 255 - c[0] - c[1] - c[2]); c.forEach((v, q) => (W[q + 1][k] = v)); }
  fs.writeFileSync(path.join(out, 'height_1009.r16'), Buffer.from(R.buffer)); for (const [q, s] of ['grass', 'dirt', 'rock', 'sand'].entries()) await sharp(W[q], { raw: { width: M, height: M, channels: 1 } }).toColourspace('b-w').png().toFile(path.join(out, 'weight_' + s + '.png'));
  // Unreal: z = (v - 32768) / 128 * scaleZ + location
  const sz = span * 100 * 128 / 65535, info2 = { size: M, scale: [t.size * 100 / (M - 1), t.size * 100 / (M - 1), sz], location: [t.x0 * 100, t.z0 * 100, lo * 100 + 32768 / 128 * sz], heights: [lo, hi], place: t.place };
  fs.writeFileSync(path.join(out, 'landscape.json'), JSON.stringify(info2, null, 1)); let e = 0; for (let j = 0; j < M; j += 21) for (let i = 0; i < M; i += 21) e = Math.max(e, Math.abs(((R[j * M + i] - 32768) / 128 * sz + info2.location[2]) / 100 - at((a, b) => H[b * n + a], i, j))); console.log('terrain', lo.toFixed(2), hi.toFixed(2), 'largest rounding error (m)', e.toFixed(5));
}

const tidy = (v, key, lost) => typeof v === 'function' ? (lost.push(key), undefined) : v instanceof Set ? [...v] : v instanceof RegExp ? String(v) : Array.isArray(v) ? v.map((x, i) => tidy(x, key + '.' + i, lost) ?? null) : v && typeof v === 'object' ? Object.fromEntries(Object.entries(v).map(([k, x]) => [k, tidy(x, key + '.' + k, lost)]).filter((x) => x[1] !== undefined)) : typeof v === 'number' && !Number.isFinite(v) ? String(v) : v;
async function data() {
  const out = mk('data'), lost = []; const list = { game: 'data.js', ...Object.fromEntries(['belfry', 'cradle', 'cruise'].flatMap((p) => ['plan', 'stuff'].map((f) => [p + '_' + f, p + '/' + f + '.js']))) };
  for (const [k, f] of Object.entries(list)) { const m = await import(pathToFileURL(path.join(ROOT, 'src/game', f))); fs.writeFileSync(path.join(out, k + '.json'), JSON.stringify(tidy({ ...m }, k, lost), null, 1)); }
  const L = js('world/layout.json'); let c = 0; const P = Object.fromEntries(Object.entries(L.props).map(([k, a]) => [k, a.map(({ p, q, s, ...rest }) => (c++, { loc: [p[0] * 100, p[2] * 100, p[1] * 100], rot: [q[0], q[2], q[1], -q[3]], scale: s, ...rest }))]));
  fs.writeFileSync(path.join(out, 'layout.json'), JSON.stringify({ axes: 'props: unreal cm, quaternion xyzw. source: metres, Y up', props: P, source: { ...L, props: undefined } }, null, 1));
  fs.writeFileSync(path.join(out, '_functions_to_port.json'), JSON.stringify(lost, null, 1)); const ch = {}; for (const f of fs.readdirSync(path.join(IN, 'chars')).filter((x) => x.endsWith('.json'))) ch[f.slice(0, -5)] = js('chars/' + f); fs.writeFileSync(path.join(out, 'chars.json'), JSON.stringify(ch)); console.log('data', Object.keys(list).length, 'modules', c, 'placed props', lost.length, 'functions left to port by hand');
}
const run = { chars: () => models('chars'), weapons: () => models('weapons'), props: () => models('props'), world: () => models('world'), stages, terrain, data }[part]; if (!run) throw Error('part?'); await run();
