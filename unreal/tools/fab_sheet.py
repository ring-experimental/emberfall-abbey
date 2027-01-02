# lists the answers of a Fab search and lays the preview pictures out on one page:  python unreal/tools/fab_sheet.py answers.json page.html [word ...]
import json, sys, html
sys.stdout.reconfigure(encoding='utf8'); seen = {}; out = []
for k, a, e in json.load(open(sys.argv[1], encoding='utf8')):
    x = json.loads(a) if a else {}
    if isinstance(x, str): x = json.loads(x)
    r = json.loads(x['returnValue']) if x else {'results': []}; print('#', k, r.get('query'), e[:120])
    for q in r.get('results', []):
        if q['listingId'] in seen: continue
        seen[q['listingId']] = 1; fm = sorted({o.get('assetFormat', '') + ' ' + o.get('engineVersion', '') for o in q.get('installOptions', [])})
        print(f"{len(seen)} {q['title']} | {q['seller']} | {q.get('listingType')} | free {q.get('free')} | {q.get('rating')} ({q.get('ratingCount')}) | {[l if isinstance(l, str) else l.get('name') for l in q['licenses']]} | {fm[-2:]} | {q['listingId']}")
        out.append(f'<figure><img src="{html.escape(q.get("thumbnailUrl") or "")}"><figcaption>{len(seen)} {html.escape(q["title"][:60])}</figcaption></figure>')
open(sys.argv[2], 'w', encoding='utf8').write('<meta charset=utf8><style>body{margin:0;display:grid;grid-template-columns:repeat(6,1fr);gap:4px;font:11px sans-serif;background:#222;color:#eee}figure{margin:0}img{width:100%;aspect-ratio:16/9;object-fit:cover}</style>' + ''.join(out))
