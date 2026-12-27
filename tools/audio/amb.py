"""Ambience beds. Everything is added into a circular buffer (segments, events and reverb tails wrap), so the loop point has no seam."""
import sys,os,json; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import sfx, alib as A, numpy as np
from dsp import *
from dsp import _bw
from music import master
def circ(x,N):
    y=np.zeros(N); 
    for k in range(0,len(x),N): s=x[k:k+N]; y[:len(s)]+=s
    return y
def tex(ids,N,seg,key,filt=lambda x:x,keep=.35,skip=.3):
    """overlapping random segments (sin windows, 50% overlap); segment levels pulled together, `keep` of the natural swell remains"""
    r=rng(key); src=[filt(A.load(str(i))) for i in ids]; src=[s[int(skip*SR):-int(skip*SR)] for s in src]; src=[s/np.sqrt(np.median(A.env(s,250)**2)+1e-12) for s in src]
    n=max(2,int(round(N/SR/(seg/2)))); hop=N/n; L=int(2*hop); w=np.sin(np.linspace(0,np.pi,L)); y=np.zeros(N); last=-1
    for k in range(n):
        c=[j for j in range(len(src)) if len(src[j])>=L and (j!=last or len(src)==1)] or [int(np.argmax([len(s) for s in src]))]; j=c[r.integers(len(c))]; last=j; s=src[j]; l=min(L,len(s)); o=r.integers(0,len(s)-l+1); q=s[o:o+l]; q=q/np.sqrt((q**2).mean())**(1-keep)
        np.add.at(y,(np.arange(l)+int(k*hop))%N,q*(w if l==L else np.sin(np.linspace(0,np.pi,l))))
    return y/np.sqrt((y**2).mean())
def stereo(f,N,mid=.35):
    a,b,c=f('L'),f('R'),f('M'); return np.stack([a+mid*c,b+mid*c],1)
def lfo(N,key,depth=3,n=4):
    """slow loop-periodic gain movement in dB"""
    r=rng(key); t=np.arange(N)/N*2*np.pi; g_=sum(r.uniform(.4,1)/k*np.sin(k*t+r.uniform(0,7)) for k in range(1,n+1)); return 10**(depth*g_/np.abs(g_).max()/20)[:,None]
def pan(x,p): a=(p+1)*np.pi/4; return np.stack([x*np.cos(a),x*np.sin(a)],1)
def put(Y,x,t,db_,p):
    """event into the circular buffer, constant-power pan with a small interaural delay"""
    q=pan(n0(x),p)*10**(db_/20); d=int(abs(p)*.0006*SR); i=int(t*SR)
    for c in(0,1): np.add.at(Y[:,c],(np.arange(len(q))+i+(d if (c==0)==(p>0) else 0))%len(Y),q[:,c])
def crev(Y,rt,key,dark=3000,pre=.03):
    """circular stereo reverb: tails wrap around the loop"""
    N=len(Y); o=np.zeros_like(Y); M=Y.mean(1)
    for c in(0,1):
        n=min(N,int(rt*1.3*SR)); h=rng(f'{key}{c}').standard_normal(n)*10**(-3*np.arange(n)/(rt*SR)); h=hp(lp(h,dark,1),150,1); h/=np.sqrt((h**2).sum()); H=np.zeros(N); p=int(pre*SR); H[:min(n,N-p)+p][p:]=h[:N-p]; o[:,c]=np.fft.irfft(np.fft.rfft(.6*Y[:,c]+.4*M)*np.fft.rfft(H),N)
    return o
def rm(x): return x/np.sqrt((x**2).mean())
def times(N,n,key,gap=.6):
    """n spread-out random event times over the loop"""
    r=rng(key); T=N/SR; return [(k+r.uniform(0,gap))*T/n for k in range(n)]
WIND=[113173,113175,113176]
def gusts(N,key,lo=170,hi=1100,n=7,depth=11):
    """synthesised gusts: loop-periodic noise through a band that rises and opens as the gust gets stronger; stereo sides move slightly apart"""
    r=rng(key); t=np.arange(N)/N*2*np.pi; f=np.fft.rfftfreq(N,1/SR); B=6; fc=np.geomspace(lo,hi,B); ks=np.arange(1,n+1); a=r.uniform(.4,1,n)/ks**.35; ph=r.uniform(0,7,n); Y=[]
    for c,off in(('L',0),('R',.05)):
        g_=sum(a[i]*np.sin(ks[i]*(t+off)+ph[i]) for i in range(n)); g_=(g_-g_.min())/(g_.max()-g_.min()); W=np.fft.rfft(rng(key+c).standard_normal(N)); y=np.zeros(N); pos=g_*(B-1)
        for b in range(B): y+=np.fft.irfft(W*np.abs(_bw(1j*f/(fc[b]*1.5),2))*np.abs(_bw(fc[b]*.55/(1j*np.maximum(f,1e-3)),2))/np.sqrt(fc[b]),N)*np.cos(np.clip(np.abs(pos-b),0,1)*np.pi/2)
        Y.append(y*10**(depth*(g_-1)/20))
    return rm(np.stack(Y,1))
def wind(N=60*SR):
    low=stereo(lambda c:tex(WIND,N,6.5,'w'+c,lambda x:hp(x,60)),N); gust=stereo(lambda c:tex([42973],N,8,'g'+c,lambda x:hp(x,90),.8),N,.6); hiss=stereo(lambda c:tex([23769],N,7,'h'+c,lambda x:hp(x,250)),N)
    return .5*rm(low)*lfo(N,'w1',6,5)+.5*rm(gust)*lfo(N,'w2',5,5)+1.0*gusts(N,'gw')+.25*rm(hiss)*lfo(N,'w3',5,3)
def sea(N=64*SR):
    bed=stereo(lambda c:tex([368915,187724,263155],N,9,'s'+c,lambda x:hp(x,45),.6),N); surf=stereo(lambda c:tex([424736],N,14,'f'+c,lambda x:lp(hp(x,60),6500),.9),N,.7); Y=np.zeros((N,2)); r=rng('surge'); src=[(61011,0),(61013,0),(61011,-3),(61013,-4)]
    for k,t in enumerate(times(N,7,'sea')):
        i,s=src[k%4]; put(Y,lp(cut(i,0,5,s,1.2,.35),4200),t,r.uniform(-4,0),r.uniform(-.7,.7))
    Y=Y*.6+crev(Y,2.2,'cliff',2200)*.6; return rm(bed)+.5*rm(surf)+.75*rm(Y)
def cloister(N=54*SR):
    room=stereo(lambda c:tex(WIND,N,7,'c'+c,lambda x:lp(hp(x,50),260)),N,.7)*lfo(N,'c1',2); airy=np.stack([circ(lp(rng('ca'+c).standard_normal(N),420,1),N) for c in 'LR'],1); Y=np.zeros((N,2)); r=rng('dr'); d=[cut(166317,0,.6),cut(166318,0,.6),cut(249806,.20,1.3)]
    for k,t in enumerate(times(N,17,'drips',.9)): put(Y,st(d[[0,1,0,1,2][k%5]],r.uniform(-5,3)),t,r.uniform(-13,0),r.uniform(-.85,.85))
    W=.35*Y+1.0*crev(Y,3.6,'cl',3200); return .6*rm(room)+.75*gusts(N,'gc',90,320,4,6)+.22*rm(airy)+W/np.abs(W).max()*5.5
def night(N=66*SR):
    cr=stereo(lambda c:tex([129678],N,7,'n'+c,lambda x:lp(hp(x,1800),7500)),N,.2)*lfo(N,'n1',3); w=stereo(lambda c:tex(WIND,N,6.5,'nw'+c,lambda x:lp(hp(x,60),900)),N)*lfo(N,'n2',4); Y=np.zeros((N,2))
    for x,t,d,p in((cut(361899,3.44,1.75,0,.2),7.5,0,-.6),(cut(361899,10.58,1.68,0,.2),13.2,-2,-.6),(cut(398734,0,None,0,.4),31,-7,.7),(cut(361899,9.5,.98,-1,.2),47.5,-4,.35),(cut(361899,3.44,1.75,-1,.2),50.2,-3,.35)): put(Y,lp(hp(x,200),2600),t,d,p)
    W=.35*Y+crev(Y,2.4,'forest',1800); return .32*rm(cr)+.4*rm(w)+.32*gusts(N,'gn',150,700,6,9)+W/np.abs(W).max()*3.6
def fire(N=36*SR):
    bed=stereo(lambda c:tex([91114],N,8,'fb'+c,lambda x:hp(x,70)),N,.5); low=stereo(lambda c:tex([234548],N,6,'fl'+c,lambda x:lp(hp(x,60),700)),N,.6); ck=stereo(lambda c:tex([410404,164471],N,7,'fc'+c,lambda x:hp(x,250),.6),N,.3)
    q=rm(ck); q=np.sign(q)*np.minimum(np.abs(q),6)**.9; return rm(bed)+.6*rm(low)*lfo(N,'f1',2)+.45*rm(q)
def crows(N=72*SR):
    w=stereo(lambda c:tex(WIND,N,6.5,'cw'+c,lambda x:lp(hp(x,80),1400)),N)*lfo(N,'cw1',3); Y=np.zeros((N,2)); r=rng('cr')
    A1=[(418181,.68,.42),(418181,1.41,.5),(418181,2.22,.47)]; A2=[(418181,6.2,.41),(418181,7.0,.42)]; A3=[(418181,8.45,.44),(418181,9.31,.48)]; B=[(96950,7.28,.86),(96950,8.37,.87),(96950,9.41,.84),(96950,10.44,1.1)]
    for G,t0,gap,db_,p,s in((A1,4,.78,-1,-.6,0),(B,15.5,1.1,-4,.5,0),(A2,25,.85,-6,.75,-1),(A3,38.5,.86,-2,-.3,0),(A1[:2],52,.9,-8,.1,-1),(B[2:],61,1.2,-6,-.75,-1)):
        for k,(i,a,d) in enumerate(G): put(Y,lp(hp(gate(cut(i,a,d,s,.06)),350),3600),t0+k*gap+r.uniform(-.05,.05),db_+r.uniform(-1.5,0),p)
    for t,p in((20.5,.8),(45,-.8),(66.5,.3)): put(Y,lp(hp(cut(322855,[3.6,12.4,3.6][int(t)%3],1.45,-2,.2),700),2800),t,-11,p)
    W=.4*Y+crev(Y,1.9,'cliffs',2200); h=stereo(lambda c:tex([23769],N,7,'ch'+c,lambda x:lp(hp(x,300),5000)),N); return .35*rm(w)+.36*gusts(N,'gk',200,1000,8,9)+.2*rm(h)+W/np.abs(W).max()*4.2
G={'amb_wind':wind,'amb_sea':sea,'amb_cloister':cloister,'amb_night':night,'amb_fire':fire,'amb_crows':crows}
if __name__=='__main__':
    for k in (sys.argv[1:] or G):
        sfx.USED.clear(); x=G[k](); x=rm(x)
        c={'amb_fire':9,'amb_cloister':9}.get(k,8); W=np.concatenate([x[-4800:],x,x[:4800]]); x=np.stack([lim(W[:,j],20*np.log10(c)) for j in(0,1)],1)[4800:-4800]
        e=np.convolve(np.diff(np.concatenate([x[-2400:],x,x[:2401]]).mean(1),2)**2,np.hanning(4800),'same')[2400:2400+len(x)-10]; x=np.roll(x,-int(np.argmin(e)),0); x=x/np.abs(x).max()*.5  # loop point in the calmest 100 ms
        r=master(x,k,-30,True,4); json.dump({k:sorted(map(str,sfx.USED))},open(f'{A.SRC}/meta/used_{k}.json','w')); print(k,'LUFS',r[0],'%.1fs %.2fMB'%(r[1],r[2]/1e6),flush=True)
