# usage: obja-get.py id id ... -> assets-src/objaverse/<id>.glb + credits entry
import pickle, sys, os, json, urllib.request, time
from concurrent.futures import ThreadPoolExecutor
R = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'assets-src'); D = R + '/objaverse'; os.makedirs(D, exist_ok=True)
r = {x[0]: x for x in pickle.load(open(R + '/meta/obja.pkl', 'rb'))}
def g(u):
    x = r[u]; p = f'{D}/{u}.glb'
    if x[4] not in ('by', 'cc0'): return f'SKIP license {x[4]} {u}'
    if not os.path.exists(p):
        for k in range(4):
            try:
                q = urllib.request.Request(f'https://huggingface.co/datasets/allenai/objaverse/resolve/main/glbs/{x[13]}/{u}.glb', headers={'User-Agent': 'browser-rpg-asset-fetch/1.0'})
                with urllib.request.urlopen(q, timeout=60) as s, open(p + '.part', 'wb') as f:
                    while (b := s.read(1 << 20)): f.write(b)
                os.replace(p + '.part', p); break
            except Exception as e:
                if k == 3: return f'FAIL {u} {e}'
                time.sleep(2)
    return f'ok {u} {os.path.getsize(p)//1048576}MB {x[1]}'
ids = [u for a in sys.argv[1:] for u in r if u.startswith(a) and len(a) >= 7]
sys.stdout.reconfigure(encoding='utf8')
with ThreadPoolExecutor(1) as p:
    for m in p.map(g, ids): print(m, flush=True)
c = f'{D}/credits.json'; C = json.load(open(c, encoding='utf8')) if os.path.exists(c) else {}
for u in ids: x = r[u]; C[u] = dict(name=x[1], author=x[9], license='CC-BY 4.0' if x[4] == 'by' else 'CC0', url=x[10], note=x[14][:300])
json.dump(C, open(c, 'w', encoding='utf8'), ensure_ascii=False, indent=1)
