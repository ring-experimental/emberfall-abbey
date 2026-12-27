"""Causal filters, pitch, reverb, layering and group loudness matching for one-shots (numpy only)."""
import numpy as np, zlib
import alib as A
SR=A.SR
def _filt(x,H):
    n=1<<int(np.ceil(np.log2(len(x)+SR//2))); f=np.fft.rfftfreq(n,1/SR); return np.fft.irfft(np.fft.rfft(x,n)*H(f),n)[:len(x)]
def _bw(s,o):
    h=np.ones_like(s)
    for k in range(o): h=h/(s-np.exp(1j*np.pi*(2*k+o+1)/(2*o)))
    return h
def lp(x,fc,o=2): return _filt(x,lambda f:_bw(1j*f/fc,o))
def hp(x,fc,o=2): return _filt(x,lambda f:_bw(fc/(1j*np.maximum(f,1e-3)),o))
def bp(x,a,b,o=2): return lp(hp(x,a,o),b,o)
def eq(x,fc,g,q=1.0):
    a=10**(g/40)
    def H(f): s=1j*f/fc; return (s*s+s*a/q+1)/(s*s+s/(a*q)+1)
    return _filt(x,H)
def st(x,semi):
    """varispeed pitch: down = slower and lower"""
    if not semi: return x
    n=len(x); m=int(round(n/2**(semi/12))); p=512; y=np.concatenate([np.zeros(p),x,np.zeros(p)]); L=len(y); M=int(round(L*m/n))
    Y=np.fft.rfft(y); Z=np.zeros(M//2+1,complex); k=min(len(Y),len(Z)); Z[:k]=Y[:k]; o=int(round(p*m/n)); return np.fft.irfft(Z,M)[o:o+m]*(M/L)
def g(x,db): return x*10**(db/20)
def pk(x): return np.abs(x).max()+1e-12
def n0(x): return x/pk(x)
def fade(x,i=.002,o=.03):
    x=x.copy(); a=max(1,min(len(x)//2,int(i*SR))); b=max(1,min(len(x)-a,int(o*SR))); x[:a]*=np.linspace(0,1,a); x[-b:]*=.5+.5*np.cos(np.linspace(0,np.pi,b)); return x
def cut(id,s=0,d=None,semi=0,o=.03,i=.002):
    """peak-normalised slice of a source clip"""
    x=A.load(str(id)); a=int(max(0,s)*SR); x=x[a:a+int(d*SR)] if d else x[a:]
    return st(fade(n0(x-x.mean()),i,o),semi)
def mix(*L):
    """layers: (signal, start seconds, gain dB)"""
    n=max(int(t*SR)+len(x) for x,t,_ in L); y=np.zeros(n)
    for x,t,d in L: s=int(t*SR); y[s:s+len(x)]+=x*10**(d/20)
    return y
def rng(k): return np.random.default_rng(zlib.crc32(str(k).encode()))
def rev(x,rt=.8,wet=-12,pre=.012,dark=4500,key='r'):
    n=int(rt*1.3*SR); r=rng(key).standard_normal(n)*10**(-3*np.arange(n)/(rt*SR)); r=hp(lp(r,dark,1),120,1); r/=np.sqrt((r**2).sum())
    N=len(x)+n+int(pre*SR); L=1<<int(np.ceil(np.log2(N))); w=np.fft.irfft(np.fft.rfft(x,L)*np.fft.rfft(r,L),L)[:N-int(pre*SR)]
    y=np.zeros(N); y[int(pre*SR):]=w*10**(wet/20); y[:len(x)]+=x; return y
def sat(x,d=2.0): return np.tanh(n0(x)*d)/np.tanh(d)
def gate(x,thr=-38,ratio=2.5):
    e=np.repeat(A.env(x,10),480); e=np.pad(e,(0,max(0,len(x)-len(e))),mode='edge')[:len(x)]; k=np.hanning(1441); e=np.convolve(e,k/k.sum(),'same')
    t=e.max()*10**(thr/20); return x*np.minimum(1,(e/t+1e-9)**(ratio-1))
def swell(x,a,p=2):
    y=x.copy(); n=min(len(x),int(a*SR)); y[:n]*=np.linspace(0,1,n)**p; return y
def decay(x,t60): return x*10**(-3*np.arange(len(x))/(t60*SR))
def trim(x,thr=-21,floor=-52,pre=.002,maxd=None,o=.04):
    t=np.where(np.abs(x)>pk(x)*10**(thr/20))[0][0]; x=x[max(0,t-int(pre*SR)):]
    if maxd: x=x[:int(maxd*SR)]
    e=A.env(x,5); l=np.where(e>e.max()*10**(floor/20))[0][-1]; return fade(x[:min(len(x),(l+3)*240)],.002,min(o,len(x)/SR*.4))
def lim(x,c=-3.0):
    c=10**(c/20); a=np.abs(x)
    if a.max()<=c: return x
    from numpy.lib.stride_tricks import sliding_window_view as V
    w=144; G=np.minimum(1,c/(V(np.pad(a,(w,w)),2*w+1).max(1)+1e-9)); k=np.hanning(2*w+1); k/=k.sum()
    return x*np.convolve(np.pad(G,w,mode='edge'),k,'valid')
def loud(x,win=.1):
    """max short-window level with a K-weighting-like tilt"""
    y=hp(x,90,2); y=y+.55*hp(x,1800,1); n=max(1,int(win*SR)); c=np.concatenate([[0],np.cumsum(np.pad(y,(0,n))**2)]); return 10*np.log10((c[n:]-c[:-n]).max()/n+1e-12)
def group(items,peak=-3.0,up=6.0,down=5.0):
    """match loudness in a group; peaks stay at or below `peak`"""
    a=[g(n0(x),peak) for x in items]; L=[loud(x) for x in a]; T=float(np.median(L)); r=[]
    for x,l in zip(a,L): r.append(lim(g(x,np.clip(T-l,-down,up)),peak))
    return r
