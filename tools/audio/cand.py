"""Steadiness of ambience candidates: level spread, transients, spectrum, floor."""
import sys,os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import alib as A, numpy as np, fsq
d=fsq.load()
for i in sys.argv[1:]:
    p=f'{A.SRC}/fsd/{i}.wav'
    if i not in d or not os.path.exists(p): print(i,'-- not on disk'); continue
    x=A.load(i); e=20*np.log10(A.env(x,250)+1e-7); f=20*np.log10(A.env(x,10)+1e-7); s=A.spec_stats(x); m=np.median(e)
    print('%-7s %5.1fs med %6.1f p5 %6.1f p95 %6.1f crest10 %5.1f cent %5d lo %.2f hi %.2f clip %d  %s [%s]'%(i,len(x)/48000,m,np.percentile(e,5)-m,np.percentile(e,95)-m,f.max()-m,s['cent'],s['lo'],s['hi'],(np.abs(x)>.99).sum(),d[i]['title'][:44],d[i]['lic'][-24:]))
