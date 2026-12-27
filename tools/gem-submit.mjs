// runs inside `ego-browser nodejs`; reads assets-src/gemini/jobs.json, submits jobs[from..from+n] to pages p1..pn
import fs from 'node:fs';
export async function submit(useTaskSpace, from, n) {
  const J = JSON.parse(fs.readFileSync('D:/fable-effect/maximum-quality/assets-src/gemini/jobs.json', 'utf8')).slice(from, from + n); const task = await useTaskSpace('rpg game images');
  const pages = await task.pages(); while (pages.length < J.length) pages.push(await task.newPage());
  for (let i = 0; i < J.length; i++) { const p = pages[i], j = J[i];
    try { await p.goto('https://gemini.google.com/image'); await p.waitForSelector('loc=css:button[aria-label="가로세로 비율"]', { timeout: 15000 });
      await p.click('loc=css:button[aria-label="가로세로 비율"]'); await p.click(`loc=role:menuitemradio[name='${j.ratio}']`); await p.click('loc=css:button[aria-label="해상도"]'); await p.click("loc=role:menuitemradio[name='2K']");
      await p.click('div.ql-editor'); await p.keyboard.paste(j.prompt); await p.waitForSelector('loc=css:button[aria-label="메시지 보내기"]', { timeout: 6000 }); await p.click('loc=css:button[aria-label="메시지 보내기"]'); console.log('sent', j.name); } catch (e) { console.log('ERR', j.name, e.message.slice(0, 300)); } }
}
export async function collect(useTaskSpace, from, n) {
  const J = JSON.parse(fs.readFileSync('D:/fable-effect/maximum-quality/assets-src/gemini/jobs.json', 'utf8')).slice(from, from + n); const task = await useTaskSpace('rpg game images'); const pages = await task.pages();
  await Promise.all(J.map(async (j, i) => { const p = pages[i]; try {
    await p.waitForFunction(() => [...document.querySelectorAll('button')].some((b) => /원본 크기|이미지 다운로드|다운로드/.test(b.getAttribute('aria-label') || '')), undefined, { timeout: 95000 });
    const lab = await p.evaluate(() => [...document.querySelectorAll('button')].map((b) => b.getAttribute('aria-label')).find((x) => x && /원본 크기|이미지 다운로드|다운로드/.test(x)));
    const d = p.waitForEvent('download', { timeout: 60000 }); await p.click(`loc=css:button[aria-label="${lab}"]`); const f = await d; const out = `D:/fable-effect/maximum-quality/assets-src/gemini/${j.name}${(f.suggestedFilename().match(/\.\w+$/) || ['.png'])[0]}`; await f.saveAs(out); console.log('ok', out, fs.statSync(out).size >> 10, 'KB');
  } catch (e) { console.log('ERR', j.name, e.message.slice(0, 200), await p.evaluate(() => (document.querySelector('model-response,message-content')?.innerText || '').slice(0, 200)).catch(() => '')); } }));
}
