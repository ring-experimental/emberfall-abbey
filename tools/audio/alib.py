"""Small numpy audio lib (run with Blender's bundled python, no installs)."""
import numpy as np, subprocess, os
SR=48000
HERE=os.path.dirname(os.path.abspath(__file__)); ROOT=os.path.abspath(os.path.join(HERE,'..','..'))
SRC=os.path.join(ROOT,'assets-src','audio'); OUT=os.path.join(ROOT,'public','assets','audio')
def load(p,ch=1,ss=None,t=None,af=None):
    if not os.path.isabs(p): p=os.path.join(SRC,'fsd',p+'.wav') if p.isdigit() else os.path.join(SRC,p)
    c=['ffmpeg','-v','error','-nostdin']
    if ss is not None: c+=['-ss',str(ss)]
    if t is not None: c+=['-t',str(t)]
    c+=['-i',p]
    if af: c+=['-af',af]
    c+=['-ac',str(ch),'-ar',str(SR),'-f','f32le','-']
    x=np.frombuffer(subprocess.run(c,capture_output=True,check=True).stdout,np.float32).astype(np.float64)
    return x if ch==1 else x.reshape(-1,ch)
def db(v): return 20*np.log10(max(float(v),1e-9))
def env(x,ms=10):
    n=int(SR*ms/1000); m=len(x)//n
    if m<1: return np.array([np.sqrt(np.mean(x**2))])
    return np.sqrt(np.mean(x[:m*n].reshape(m,n)**2,axis=1))
def spec_stats(x):
    n=min(len(x),SR*20); s=x[:n]*np.hanning(n); P=np.abs(np.fft.rfft(s))**2; f=np.fft.rfftfreq(n,1/SR); t=P.sum()+1e-20; c=np.cumsum(P)/t
    return dict(cent=float((P*f).sum()/t),lo=float(P[f<200].sum()/t),hi=float(P[f>4000].sum()/t),roll=float(f[min(np.searchsorted(c,.95),len(f)-1)]))
def onsets(x,rel=-22,gap=.12):
    """times where the 5ms envelope jumps >9 dB over the previous 40ms and exceeds rel dB of the peak"""
    e=env(x,5); pk=e.max()+1e-12; out=[]; last=-1
    for i in range(len(e)):
        a=e[max(0,i-8):i]; b=np.min(a) if len(a) else 0
        if e[i]>pk*10**(rel/20) and e[i]>b*2.8+1e-9 and (i*.005-last)>gap: out.append(i*.005); last=i*.005
    return out
