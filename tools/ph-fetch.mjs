// Poly Haven (CC0) fetcher. usage: node tools/ph-fetch.mjs <model|texture|hdri> <res> id[:res] ...
import fs from 'node:fs/promises'; import path from 'node:path'; import crypto from 'node:crypto';
import { fileURLToPath } from 'node:url';
const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '../assets-src/polyhaven');
const [kind, defRes, ...ids] = process.argv.slice(2);
const H = { 'User-Agent': 'browser-rpg-asset-fetch/1.0' };
const jobs = [];
async function dl({ url, size, md5 }, out) {
  try { const s = await fs.stat(out); if (!size || s.size === size) return 0; } catch {}
  await fs.mkdir(path.dirname(out), { recursive: true });
  for (let i = 0; i < 4; i++) {
    try {
      const r = await fetch(url, { headers: H }); if (!r.ok) throw new Error(r.status + ' ' + url);
      const b = Buffer.from(await r.arrayBuffer());
      if (md5 && crypto.createHash('md5').update(b).digest('hex') !== md5) throw new Error('md5 ' + url);
      await fs.writeFile(out, b); return b.length;
    } catch (e) { if (i === 3) { console.error('FAIL', out, e.message); return 0; } }
  }
}
const pick = (o, res) => o[res] || o['2k'] || o['4k'] || o['1k'] || Object.values(o)[0];
await Promise.all(ids.map(async (spec) => {
  const [id, r] = spec.split(':'); const res = r || defRes;
  const resp = await fetch('https://api.polyhaven.com/files/' + id, { headers: H });
  if (!resp.ok) { console.error('NO SUCH', id); return; }
  const f = await resp.json(); const dir = path.join(root, kind + 's', id);
  if (kind === 'model') {
    const g = pick(f.gltf, res).gltf; jobs.push([g, path.join(dir, id + '.gltf')]);
    for (const [p, v] of Object.entries(g.include || {})) jobs.push([v, path.join(dir, p.replace(/_(\d+)k\./, '_$1k.'))]);
  } else if (kind === 'texture') {
    const map = { diff: f.Diffuse || f.diffuse || f.col_01 || f.col_1, nor: f.nor_gl, arm: f.arm, disp: f.Displacement, rough: f.Rough, ao: f.AO };
    if (map.arm) { delete map.rough; delete map.ao; }
    for (const [k, v] of Object.entries(map)) if (v) { const e = pick(v, res); const x = (k === 'disp' && e.png) ? 'png' : (e.jpg ? 'jpg' : 'png'); jobs.push([e[x], path.join(dir, `${k}.${x}`)]); }
  } else { const e = pick(f.hdri, res); jobs.push([e.hdr || e.exr, path.join(dir, `${id}_${res}.${e.hdr ? 'hdr' : 'exr'}`)]); }
}));
let i = 0, tot = 0; const t = Date.now();
await Promise.all(Array.from({ length: 1 }, async () => { while (i < jobs.length) { const j = jobs[i++]; tot += await dl(...j) || 0; } }));
console.log(`${ids.length} ${kind}s, ${jobs.length} files, ${(tot / 1048576).toFixed(0)} MB in ${((Date.now() - t) / 1000).toFixed(0)}s`);
