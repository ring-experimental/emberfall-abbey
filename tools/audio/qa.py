"""QA of finished one-shots: attack time, peak, DC, spectrum, end level, variant similarity."""
import sys,os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import sfx, alib as A, numpy as np
from seam import dec
from dsp import loud
from concurrent.futures import ThreadPoolExecutor
names=[f'{k}_{i+1}' for k,(f,n) in sfx.G.items() for i in range(n)]
with ThreadPoolExecutor(6) as e: D=dict(zip(names,e.map(lambda n:dec(f'{A.OUT}/{n}.ogg',1),names)))
print('name              dur   peak  T-20ms Tpk ms cent  <200 >4k  end dB  clip'); 
for n in names:
    x,err=D[n]; x=x[:,0]; e=A.env(x,2); pk=np.abs(x).max(); t20=np.argmax(np.abs(x)>pk*.1)/48; tp=np.argmax(e)*2; s=A.spec_stats(x); end=A.db(np.sqrt((x[-480:]**2).mean())/pk); fl=[]
    if A.db(pk)>-2: fl.append('PEAK')
    if t20>10: fl.append('LATE')
    if end>-40 and 'loop' not in n: fl.append('CUT')
    if abs(x.mean())>.003: fl.append('DC')
    if err: fl.append(err)
    print('%-16s %5.2f %6.1f %6.1f %6d %5d %.2f %.2f %6.0f %3d %s'%(n,len(x)/48000,A.db(pk),t20,tp,s['cent'],s['lo'],s['hi'],end,(np.abs(x)>.99).sum(),' '.join(fl)))
print('similar variants (max cross-correlation > .6):')
for k,(f,n) in sfx.G.items():
    for i in range(n):
        for j in range(i):
            a,b=D[f'{k}_{i+1}'][0][:,0],D[f'{k}_{j+1}'][0][:,0]; N=1<<int(np.ceil(np.log2(len(a)+len(b)))); c=np.abs(np.fft.irfft(np.fft.rfft(a,N)*np.conj(np.fft.rfft(b,N)))).max()/np.linalg.norm(a)/np.linalg.norm(b)
            if c>.6: print(f'  {k} {j+1}/{i+1} {c:.2f}')
