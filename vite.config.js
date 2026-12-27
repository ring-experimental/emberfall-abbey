import { defineConfig } from 'vite';
import path from 'node:path'; import fs from 'node:fs';
// dev only: /raw/* serves assets-src (un-processed downloads) to the lookdev lab; /assets/* bypasses Vite's cached public listing
const MT = { gltf: 'model/gltf+json', json: 'application/json', webp: 'image/webp', jpg: 'image/jpeg', png: 'image/png', ogg: 'audio/ogg', glb: 'model/gltf-binary' };
const serve = (s, url, dir, cc) => { const root = path.join(import.meta.dirname, dir); s.middlewares.use(url, (q, r, n) => { const f = path.join(root, decodeURIComponent(q.url.split('?')[0])); if (!f.startsWith(root) || !fs.existsSync(f)) return n(); const st = fs.statSync(f); if (!st.isFile()) return n(); const tag = `"${st.mtimeMs.toString(36)}-${st.size}"`; r.setHeader('ETag', tag); r.setHeader('Cache-Control', cc); if (q.headers['if-none-match'] === tag) { r.statusCode = 304; return r.end(); } r.setHeader('Content-Length', st.size); r.setHeader('Content-Type', MT[f.split('.').pop()] || 'application/octet-stream'); fs.createReadStream(f).pipe(r); }); };
const raw = { name: 'raw', configureServer(s) { serve(s, '/raw', 'assets-src', 'no-cache'); serve(s, '/assets', 'public/assets', 'no-cache'); } };
export default defineConfig({ base: './', plugins: [raw], build: { target: 'esnext', chunkSizeWarningLimit: 6000 }, server: { port: 5188, strictPort: true, watch: { ignored: ['**/assets-src/**', '**/public/assets/**', '**/blender/**'] } } });
// ok
