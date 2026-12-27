// Gemini web image worker (ego-browser). await work(useTaskSpace, workers, ms) ; await grab(useTaskSpace, {name: conversationUrl})
import fs from 'node:fs'; const D = 'D:/fable-effect/maximum-quality/assets-src/gemini/';
const have = (n) => fs.readdirSync(D).some((f) => f.startsWith(n + '.') && !f.endsWith('.json'));
const FIND = () => { const i = [...document.querySelectorAll('img')].filter((i) => i.src.startsWith('blob:') && i.naturalWidth >= 700); return i.length > 0; };
async function save(p, name, TO = 90000) { await p.waitForFunction(FIND, undefined, { timeout: TO }); const r = await p.evaluate(async () => { const i = [...document.querySelectorAll('img')].filter((i) => i.src.startsWith('blob:') && i.naturalWidth >= 700).pop(); const c = document.createElement('canvas'); c.width = i.naturalWidth; c.height = i.naturalHeight; c.getContext('2d').drawImage(i, 0, 0); const u = c.toDataURL('image/png'); return { u, w: i.naturalWidth, h: i.naturalHeight, t: 'image/png' }; }); const ext = r.t.includes('jpeg') ? 'jpg' : r.t.includes('webp') ? 'webp' : 'png'; fs.writeFileSync(D + name + '.' + ext, Buffer.from(r.u.split(',')[1], 'base64')); console.log('ok', name, r.w + 'x' + r.h, r.t); }
export async function grab(useTaskSpace, map) { const task = await useTaskSpace('rpg game images'); const pages = await task.pages(); await Promise.all(Object.entries(map).map(async ([n, u], i) => { const p = pages[i]; try { if (u) await p.goto(u); await save(p, n, 12000); } catch (e) { console.log('ERR', n, e.message.slice(0, 150)); } })); }
export async function work(useTaskSpace, W, ms = 100000) {
  const t0 = Date.now(), task = await useTaskSpace('rpg game images'); const pages = await task.pages(); while (pages.length < W) pages.push(await task.newPage());
  const J = JSON.parse(fs.readFileSync(D + 'jobs.json', 'utf8')).filter((j) => !have(j.name)); let k = 0;
  await Promise.all(pages.slice(0, W).map(async (p) => { while (k < J.length && Date.now() - t0 < ms * 0.5) { const j = J[k++]; try {
    await p.goto('https://gemini.google.com/image'); const R = 'loc=css:button[aria-label^="가로세로 비율"]';
    await p.waitForSelector('div.ql-editor', { timeout: 15000 }); await p.waitForSelector(R, { timeout: 5000 }).catch(async () => { await p.click('loc=css:button[aria-label="업로드 및 도구"]'); await p.click('text=이미지 만들기').catch(() => p.click("loc=role:menuitemcheckbox[name='이미지 만들기']")); await p.waitForSelector(R, { timeout: 8000 }); });
    await p.click(R); await p.click(`loc=role:menuitemradio[name='${j.ratio}']`); await p.click('loc=css:button[aria-label^="해상도"]'); await p.click("loc=role:menuitemradio[name='2K']");
    await p.click('div.ql-editor'); await p.evaluate((t) => { const e = document.querySelector('div.ql-editor'); e.focus(); document.execCommand('insertText', false, t); }, j.prompt);
    const S = 'loc=css:button[aria-label="메시지 보내기"]'; await p.waitForSelector(S, { timeout: 6000 }); await p.click(S); console.log(((Date.now() - t0) / 1000) | 0, 'sent', j.name); await save(p, j.name);
  } catch (e) { console.log(((Date.now() - t0) / 1000) | 0, 'ERR', j.name, e.message.slice(0, 160)); } } }));
}
