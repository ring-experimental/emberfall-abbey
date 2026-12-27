import sys,os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import alib as A, numpy as np
def f0(x):
    n=4096
    if len(x)<n: x=np.pad(x,(0,n-len(x)))
    i=int(np.argmax(np.convolve(x**2,np.ones(n),'valid'))); s=x[i:i+n]*np.hanning(n)
    r=np.fft.irfft(np.abs(np.fft.rfft(s,2*n))**2)[:n]; r/=r[0]+1e-12
    lo,hi=int(A.SR/500),int(A.SR/55); k=lo+int(np.argmax(r[lo:hi])); return A.SR/k,r[k]
def segs(x,thr=-32,hang=.12,minl=.05):
    """regions above thr dB rel. to peak, merged across gaps shorter than hang"""
    e=A.env(x,5); on=e>e.max()*10**(thr/20); out=[]; st=None; last=0
    for i,v in enumerate(on):
        if v:
            if st is None: st=i
            last=i
        elif st is not None and (i-last)*.005>hang:
            out.append((st*.005,(last+1)*.005)); st=None
    if st is not None: out.append((st*.005,len(e)*.005))
    return [(a,b) for a,b in out if b-a>=minl]
if __name__=='__main__':
    thr=float(os.environ.get('THR','-32')); hang=float(os.environ.get('HANG','.12'))
    for i in sys.argv[1:]:
        x=A.load(i); print('#',i,'%.1fs'%(len(x)/A.SR)); r=[]
        for a,b in segs(x,thr,hang):
            s=x[int(a*A.SR):int(b*A.SR)]; f,c=f0(s); sp=A.spec_stats(s)
            r.append(f"{a:.2f}+{b-a:.2f} p{A.db(np.abs(s).max()):.0f} f{f:.0f}/{c:.1f} c{sp['cent']:.0f}")
        print('  '+' ; '.join(r))
