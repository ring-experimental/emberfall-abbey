import sys,os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import alib as A, numpy as np, pickle
from shortlist import S
from concurrent.futures import ThreadPoolExecutor
d=pickle.load(open(A.SRC+'/meta/idx.pkl','rb'))
def one(i):
    if not os.path.exists(f'{A.SRC}/fsd/{i}.wav'): return
    x=A.load(i); e=A.env(x,10); s=A.spec_stats(x); o=A.onsets(x)
    clip=int((np.abs(x)>.999).sum())
    return f"{i} {'0' if d[i]['lic']=='CC0' else 'B'} {len(x)/A.SR:5.1f}s pk{A.db(np.abs(x).max()):6.1f} fl{A.db(np.percentile(e,8)/(e.max()+1e-9)):5.0f} on{len(o):3d} c{s['cent']:6.0f} lo{s['lo']*100:3.0f} r{s['roll']:6.0f} cl{clip:4d} {d[i]['user'][:8]}|{d[i]['title'][:34]} |{','.join('%.2f'%t for t in o[:7])}"
for k in (sys.argv[1:] or S):
    print('##',k)
    with ThreadPoolExecutor(12) as ex:
        for r in ex.map(one,S[k].split()):
            if r: print(r)
