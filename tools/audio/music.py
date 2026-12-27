"""Seamless music loops: self-similarity loop-point search, beat alignment, equal-power crossfade."""
import sys,os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import alib as A, numpy as np, json
SR=A.SR; HOP=2400; N=8192; FPS=SR/HOP
def feats(m):
    k=(len(m)-N)//HOP; w=np.hanning(N); f=np.fft.rfftfreq(N,1/SR)
    edges=np.geomspace(50,9000,49); mb=np.digitize(f,edges)-1
    ch=np.full(len(f),-1); ok=(f>80)&(f<2500); ch[ok]=np.round(12*np.log2(f[ok]/440)).astype(int)%12
    M=np.zeros((k,48)); C=np.zeros((k,12))
    for i in range(k):
        S=np.abs(np.fft.rfft(m[i*HOP:i*HOP+N]*w))
        M[i]=np.bincount(np.clip(mb,0,47),S*((mb>=0)&(mb<48)),48); C[i]=np.bincount(np.where(ch<0,0,ch),S*(ch>=0),12)
    L=np.log(M+1e-3*M.max()); lvl=L.mean(1,keepdims=True); T=L-L.mean(0); T/=np.linalg.norm(T,axis=1,keepdims=True)+1e-9
    C/=np.linalg.norm(C,axis=1,keepdims=True)+1e-9
    return T,C,lvl[:,0]
def match(F,ra,rb,lmin,lmax,pre=2.0,post=3.0):
    T,C,L=F; a0,a1=[int(t*FPS) for t in ra]; b0,b1=[int(t*FPS) for t in rb]; p,q=int(pre*FPS),int(post*FPS)
    a0=max(a0,p); b0=max(b0,p); a1=min(a1,len(T)-q-1); b1=min(b1,len(T)-q-1)
    ia=np.arange(a0-p,a1+q); ib=np.arange(b0-p,b1+q)
    S=.5*T[ia]@T[ib].T+.9*C[ia]@C[ib].T-.25*np.abs(L[ia][:,None]-L[ib][None])
    W=p+q; best=[]
    D=np.zeros((a1-a0,b1-b0))
    for k in range(W): D+=S[k:k+a1-a0,k:k+b1-b0]
    D/=W; la=(np.arange(b0,b1)[None]-np.arange(a0,a1)[:,None])/FPS; D[(la<lmin)|(la>lmax)]=-9
    i,j=np.unravel_index(np.argmax(D),D.shape); return (a0+i)/FPS,(b0+j)/FPS,float(D[i,j])
def flux(m,s,n):
    h=48; e=np.array([np.sqrt(np.mean(m[s+i*h:s+i*h+480]**2)) for i in range(n)]); return np.maximum(0,np.diff(np.log(e+1e-4)))
def align(m,a,b):
    """refine b so onsets, then waveform phase, line up with a"""
    a=int(a*SR); b=int(b*SR); n=3500; fa=flux(m,a-24000,n); r=[]
    for d in range(-80,81): r.append(float(fa@flux(m,b-24000+d*48,n)))
    b+=(int(np.argmax(r))-80)*48
    k=24000; X=np.fft.rfft(m[a:a+k],131072); Y=np.fft.rfft(m[b-600:b+k+600],131072); c=np.fft.irfft(np.conj(X)*Y)[:1200]
    sc=c.max()/(np.linalg.norm(m[a:a+k])*np.linalg.norm(m[b:b+k])+1e-9)
    if sc>.25: b+=int(np.argmax(c))-600
    return a,b,float(sc)
def xfade(x,p,q,xf,corr):
    """join: ... x[:p] -> x[q:], fade of xf samples starting at p / q"""
    t=np.linspace(0,1,xf)[:,None]; fi,fo=(t,1-t) if corr>.6 else (np.sin(t*np.pi/2),np.cos(t*np.pi/2))
    return x[p:p+xf]*fo+x[q:q+xf]*fi
def lufs(p):
    import subprocess,re
    r=subprocess.run(['ffmpeg','-nostdin','-hide_banner','-i',p,'-af','ebur128=peak=true','-f','null','-'],capture_output=True,text=True,encoding='utf8',errors='ignore').stderr.split('Summary:')[-1]
    return float(re.search(r'I:\s+(-?[\d.]+|-inf)',r).group(1)),float(re.search(r'Peak:\s+(-?[\d.]+|-inf)',r).group(1))
def limit(x,c=10**(-1.5/20)):
    pk=np.abs(x).max(axis=1) if x.ndim>1 else np.abs(x); w=240
    if pk.max()<=c: return x
    pad=np.pad(pk,(w,w)); from numpy.lib.stride_tricks import sliding_window_view as V
    n=len(pk); g=np.empty(n)
    for s in range(0,n,1<<20): g[s:s+(1<<20)]=np.minimum(1,c/(V(pad[s:s+(1<<20)+2*w],2*w+1).max(1)[:min(1<<20,n-s)]+1e-9))
    k=np.hanning(2*w+1); k/=k.sum(); g=np.convolve(np.pad(g,w,mode='edge'),k,'valid')
    return x*(g[:,None] if x.ndim>1 else g)
def write(x,name,q,ch):
    import subprocess
    os.makedirs(A.OUT,exist_ok=True); p=f'{A.OUT}/{name}.ogg'
    subprocess.run(['ffmpeg','-y','-v','error','-f','f32le','-ar',str(SR),'-ac',str(ch),'-i','-','-map_metadata','-1','-c:a','libvorbis','-q:a',str(q),p],input=x.astype(np.float32).tobytes(),check=True); return p
def master(x,name,target,loop,q=5):
    p=write(x*.5,name,q,2); I,_=lufs(p); g=.5*10**((target-I)/20)
    if loop:  # limiter must see the wrap-around
        k=4800; y=limit(np.concatenate([x[-k:],x,x[:k]])*g)[k:-k]
    else: y=limit(x*g)
    p=write(y,name,q,2); return lufs(p),len(y)/SR,os.path.getsize(p)
def loop(name,src,ra,rb,lmin,lmax,xf=2.0,target=-18,splice=None):
    x=A.load('music/'+src+'.mp3',2); m=x.mean(1); F=feats(m); note=''
    if splice:
        p,q,s=match(F,splice[0],splice[1],5,200,1.5,2.5); p,q,c=align(m,p,q); n=int(splice[2]*SR)
        note=f' splice {p/SR:.2f}->{q/SR:.2f} s{s:.2f} c{c:.2f}'
        x=np.concatenate([x[:p],xfade(x,p,q,n,c),x[q+n:]]); m=x.mean(1); F=feats(m)
    a,b,s=match(F,ra,rb,lmin,lmax); a,b,c=align(m,a,b); n=int(xf*SR)
    y=x[a:b].copy(); y[:n]=xfade(x,b,a,n,c)
    r=master(y,name,target,True)
    print(f'{name}: {src} loop {a/SR:.2f}-{b/SR:.2f} ({(b-a)/SR:.1f}s) sim {s:.2f} corr {c:.2f}{note} -> LUFS {r[0][0]} peak {r[0][1]} {r[2]/1e6:.2f}MB',flush=True)
def sting(name,src,s,e,fi,fo,target=-16,rev=False):
    x=A.load('music/'+src+'.mp3',2)[int(s*SR):int(e*SR)].copy(); n=int(fi*SR); k=int(fo*SR)
    if n: x[:n]*=np.linspace(0,1,n)[:,None]**.5
    x[-k:]*=(np.cos(np.linspace(0,np.pi,k))*.5+.5)[:,None]
    r=master(x,name,target,False); print(f'{name}: {src} {s}-{e} LUFS {r[0]} {r[1]:.1f}s {r[2]/1e6:.2f}MB',flush=True)
JOBS={
 'mus_title':lambda:loop('mus_title','sb_memories-of-stone',(1,90),(130,300),110,170,2.5),
 'mus_explore':lambda:loop('mus_explore','sb_katabasis-i',(6,120),(140,330),130,190,3.0),
 'mus_cloister':lambda:loop('mus_cloister','km_virtutes_vocis',(8,110),(120,245),105,160,3.0),
 'mus_combat':lambda:loop('mus_combat','sb_juggernaut',(30,95),(130,205),85,140,.8),
 'mus_boss':lambda:loop('mus_boss','sb_the-summoning',(26,75),(110,150),80,130,.8,splice=((92,106),(142,168),.8)),
 'mus_dawn':lambda:loop('mus_dawn','sb_light-in-dark-places-2019-remaster',(12,55),(80,113),45,100,1.5),
 'mus_victory':lambda:sting('mus_victory','sb_victor-lux',189.30,201.8,.01,3.0),
 'mus_death':lambda:sting('mus_death','sb_the-fall',1.13,12.6,.005,5.0),
}
if __name__=='__main__':
    for k in (sys.argv[1:] or JOBS): JOBS[k]()
