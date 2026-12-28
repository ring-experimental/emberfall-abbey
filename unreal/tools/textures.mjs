// webp pictures, sky and sounds of the browser game -> Export/tex, Export/worldtex, Export/audio (png/hdr/wav), ready for Unreal
import { readdirSync, mkdirSync, copyFileSync, existsSync } from 'node:fs'; import { execFile } from 'node:child_process'; import { promisify } from 'node:util'; import sharp from 'sharp';
const A = 'public/assets/', O = 'unreal/Export/', run = promisify(execFile); const jobs = [];
for (const d of ['tex', 'worldtex', 'audio', 'sky']) mkdirSync(O + d, { recursive: true });
for (const f of readdirSync(A + 'tex').filter((f) => f.endsWith('.webp'))) jobs.push(() => sharp(A + 'tex/' + f).png({ compressionLevel: 2 }).toFile(O + 'tex/T_' + f.replace('.webp', '.png')));
for (const f of readdirSync(A + 'world').filter((f) => /\.(webp|png)$/.test(f))) jobs.push(() => sharp(A + 'world/' + f, { limitInputPixels: false }).png({ compressionLevel: 2 }).toFile(O + 'worldtex/T_' + f.replace(/\.\w+$/, '.png')));
jobs.push(() => sharp(A + 'ui/glass_saint.webp').png().toFile(O + 'worldtex/T_glass_saint.png'));
for (const f of readdirSync(A + 'sky').filter((f) => f.endsWith('.hdr'))) copyFileSync(A + 'sky/' + f, O + 'sky/' + f);
for (const f of readdirSync(A + 'audio').filter((f) => f.endsWith('.ogg'))) if (!existsSync(O + 'audio/' + f)) copyFileSync(A + 'audio/' + f, O + 'audio/' + f);
await Promise.all(Array.from({ length: 6 }, async () => { while (jobs.length) await jobs.pop()(); })); console.log('done');
