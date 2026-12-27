import sys,os,glob; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import alib as A, numpy as np
from concurrent.futures import ThreadPoolExecutor
def one(p):
    x=A.load(p); n=os.path.basename(p)[:-4]; w=5*A.SR; m=len(x)//w
    e=[A.db(np.sqrt(np.mean(x[i*w:(i+1)*w]**2))) for i in range(m)]
    f=A.env(x,10); d=np.maximum(0,np.diff(20*np.log10(f+1e-5))); on=[int((d[i*500:(i+1)*500]>4).sum()) for i in range(m)]
    s=A.spec_stats(x[len(x)//2:])
    return f"{n:32s} {len(x)/A.SR:6.1f}s cent{s['cent']:5.0f} lo{s['lo']*100:3.0f}\n   E: "+' '.join('%d'%-v for v in e)+"\n   O: "+' '.join(map(str,on))
with ThreadPoolExecutor(8) as ex:
    for r in ex.map(one,sorted(glob.glob(A.SRC+'/music/*.mp3'))): print(r)
