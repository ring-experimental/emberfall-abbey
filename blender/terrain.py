# numpy only: shared by level.py. World: X east, Y north, Z up (three: x=X, y=Z, z=-Y). Sea level 0.
import numpy as np, os
X0,Y0,SIZE,N=-160.,-190.,384.,769; G=SIZE/(N-1); O=os.path.dirname(os.path.abspath(__file__))+'/out/'
xs=X0+np.arange(N)*G; ys=Y0+np.arange(N)*G; X,Y=np.meshgrid(xs,ys)
PLACE={ # name: (x,y,z,rot deg)
 'riev':(-8.,48.,25.2,-90.),'clois':(18.,-13.,24.9,0.),'olav':(-37.,-16.,24.6,12.),'alphage':(-3.,-60.,23.4,90.),'bally':(92.,66.,38.,-35.)}
PATH=[(-52,-133,1.3),(-38,-128,1.8),(-20,-131,3.2),(2,-131,6.2),(20,-124,9.6),(31,-110,13.6),(26,-97,17.2),(10,-88,20.4),(-1,-78,22.6),(-3,-66,23.4)]
TRAILS=[[(-3,-66),(-3,-54),(-8,-42),(-20,-34),(-30,-30),(-34,-16)],[(-8,-42),(6,-38),(18,-34)],[(-8,-42),(-8,-28),(-8,-10),(-9,2),(-15,10),(-19,17),(-24,22.5),(-31,29)],[(13,6),(4,9.5),(-8,9.5),(-15,10)],[(18,-36),(34,-40),(46,-30),(58,-22),(66,-16)],[(66,-8),(69,8),(69,24),(69,38),(76,47),(84,58)]]
# roads cut into the slopes so that they stay below ~15 deg: (x,y) or (x,y,z); a missing z is interpolated along the road
GRADE=[([(66,2),(68.5,8),(69,24),(70,37),(76,47),(82,55)],2.6,9.),([(6,9.2),(-8,9.6),(-15,10.5),(-18,15)],2.2,6.),([(-8.4,-7),(-9,2),(-11.5,8.6)],2.2,6.)]
def _p(ix,iy,s):
    h=(ix.astype(np.int64)*374761393+iy.astype(np.int64)*668265263+s*1274126177)&0xffffffff; h=((h^(h>>13))*1274126177)&0xffffffff; return ((h^(h>>16))&0xffff)/65535.*2*np.pi
def perlin(x,y,s=0):
    ix,iy=np.floor(x),np.floor(y); fx,fy=x-ix,y-iy; u,v=fx*fx*fx*(fx*(fx*6-15)+10),fy*fy*fy*(fy*(fy*6-15)+10)
    def g(a,b): t=_p(ix+a,iy+b,s); return np.cos(t)*(fx-a)+np.sin(t)*(fy-b)
    return ((g(0,0)*(1-u)+g(1,0)*u)*(1-v)+(g(0,1)*(1-u)+g(1,1)*u)*v)*1.5
def fbm(x,y,o=5,s=0,l=2.03,p=.5): return sum(perlin(x*l**i,y*l**i,s+i)*p**i for i in range(o))
def ridged(x,y,o=5,s=0): return sum((1-np.abs(perlin(x*2.1**i,y*2.1**i,s+i)))**2*.5**i for i in range(o))
def sst(a,b,x): t=np.clip((x-a)/(b-a),0,1); return t*t*(3-2*t)
def smin(a,b,k): h=np.clip(.5+.5*(b-a)/k,0,1); return b*(1-h)+a*h-k*h*(1-h)
def seg(P,poly): # distance to polyline and interpolated z
    x,y=P; D=np.full(x.shape,1e9); Z=np.zeros(x.shape)
    for a,b in zip(poly[:-1],poly[1:]):
        dx,dy=b[0]-a[0],b[1]-a[1]; t=np.clip(((x-a[0])*dx+(y-a[1])*dy)/(dx*dx+dy*dy),0,1); d=np.hypot(x-a[0]-t*dx,y-a[1]-t*dy); m=d<D; D=np.where(m,d,D)
        if len(a)>2: Z=np.where(m,a[2]+(b[2]-a[2])*t,Z)
    return D,Z
def spline(P,n=8):
    P=[np.array(p,float) for p in P]; P=[P[0]*2-P[1]]+P+[P[-1]*2-P[-2]]; out=[]
    for i in range(1,len(P)-2):
        for k in range(n):
            t=k/n; a,b,c,d=P[i-1:i+3]; out.append(.5*((2*b)+(c-a)*t+(2*a-5*b+4*c-d)*t*t+(3*b-a-3*c+d)*t**3))
    return [tuple(p) for p in out]+[tuple(P[-2])]
def sample(A,x,y,x0,y0,g):
    u,v=(x-x0)/g,(y-y0)/g; i=np.clip(np.floor(u).astype(int),0,A.shape[1]-2); j=np.clip(np.floor(v).astype(int),0,A.shape[0]-2); fu,fv=np.clip(u-i,0,1),np.clip(v-j,0,1); return (A[j,i]*(1-fu)+A[j,i+1]*fu)*(1-fv)+(A[j+1,i]*(1-fu)+A[j+1,i+1]*fu)*fv
def ground_at(H,x,y): return sample(H,np.asarray(x,float),np.asarray(y,float),X0,Y0,G)
def build():
    warp=fbm(X/46,Y/46,4,5)*7; w2=fbm(X/13,Y/13,4,9)*2.6
    west=X+80+warp+w2+6*np.sin(Y/31); south=Y+84-warp+w2+8*np.sin(X/37+1); d=smin(west,south,18)
    # headland that carries the beach path
    shelf=1-np.sqrt(((X+8)/62)**2+((Y+122)/27)**2)+fbm(X/18,Y/18,4,21)*.12
    plate=24.3+fbm(X/60,Y/60,4,2)*1.5+fbm(X/14,Y/14,4,3)*.28+sst(20,150,X)*9+sst(60,170,Y)*10
    hills=sst(104,190,X)*26*(1+.5*fbm(X/40,Y/40,5,31))+sst(100,185,Y)*30*(1+.5*fbm(X/40,Y/40,5,33)); plate=plate+hills
    # small rocky knolls outside of the play spaces
    kn=np.maximum(0,ridged(X/38,Y/38,5,41)-1.12)*7; keep=np.ones_like(X)
    for a in [(-8,48,62),(18,-13,34),(-37,-16,24),(-3,-58,22),(66,-12,26),(92,66,36)]: keep=np.minimum(keep,sst(a[2]*.75,a[2]*1.25,np.hypot(X-a[0],Y-a[1])))
    for t in TRAILS: keep=np.minimum(keep,sst(5,14,seg((X,Y),t)[0]))
    plate=plate+kn*keep
    sea=-5-np.clip(-d,0,60)*.22+fbm(X/20,Y/20,4,51)*1.4
    cl=sst(-7,3.5,d+ridged(X/11,Y/11,4,61)*1.6-1.6); H=sea*(1-cl)+plate*cl
    # talus at the cliff foot
    H=np.maximum(H,-5+9*np.exp(-np.maximum(0,-d-4)/7)*(.6+.5*fbm(X/9,Y/9,4,71))*(d<4))
    beach=1.5+sst(-160,-95,-Y*0+X*.0+Y)*1.0+fbm(X/12,Y/12,4,81)*.45-sst(-133,-147,Y)*4.5; sm=sst(-.05,.22,shelf); H=np.where(cl<.98,np.maximum(H,H*(1-sm)+np.maximum(beach,H*.6)*sm),H)
    # climbing path
    P=spline(PATH); D,Z=seg((X,Y),P); bed=Z+fbm(X/7,Y/7,3,91)*.18; k=1-sst(2.6,8.5,D+fbm(X/8,Y/8,3,95)*1.2); lim=np.where(H>bed,k,1-sst(3.2,13,D)); H=H*(1-lim)+bed*lim
    # cloister yard etc: scan ground rasters
    def pad(name,flat=None,ext=(0,0),feather=9,off=0.):
        nonlocal H
        px,py,pz,r=PLACE[name]; a=np.radians(-r); lx=(X-px)*np.cos(a)-(Y-py)*np.sin(a); ly=(X-px)*np.sin(a)+(Y-py)*np.cos(a)
        if flat is None:
            f=np.load(O+name+'_ground.npz'); A,x0,y0,g=f['G'],float(f['x0']),float(f['y0']),float(f['g']); h,w=A.shape; x1,y1=x0+w*g,y0+h*g; T=sample(A.astype(float),lx,ly,x0+g/2,y0+g/2,g)+pz+off
        else: x0,y0,x1,y1=-ext[0],-ext[1],ext[0],ext[1]; T=np.full_like(X,pz+flat)
        dd=np.hypot(np.maximum(np.maximum(x0-lx,lx-x1),0),np.maximum(np.maximum(y0-ly,ly-y1),0)); m=1-sst(0,feather,dd); H=H*(1-m)+T*m; return dd
    dr=pad('riev',feather=12,off=.1); dc=pad('clois',flat=.02,ext=(20.8,21.2),feather=7); do=pad('olav',off=.07,feather=8); da=pad('alphage',off=.08,feather=7); db=pad('bally',off=.1,feather=20)
    cx,cy=np.abs(X-18),np.abs(Y+13); m=1-sst(18.4,19.6,np.maximum(cx,cy)); H=H*(1-m)+25.17*m; m=1-sst(9.9,10.5,np.maximum(cx,cy)); H=H*(1-m)+25.46*m # cloister floor + garth
    # graveyard terrace
    gy=np.hypot((X-66)/1.25,Y+14); m=1-sst(15,27,gy); H=H*(1-m)+(25.4+fbm(X/9,Y/9,3,99)*.35)*m
    rd,rz=seg((X,Y),[(-2.8,-60,23.3),(-2.8,-51,24.7),(-3.4,-44.5,25.75)]); m=(1-sst(1.9,3.6,np.abs(X+3)))*sst(-61,-58,Y)*(1-sst(-46.5,-43,Y)); H=H*(1-m)+rz*m # ramp out of the gatehouse
    td=np.min([seg((X,Y),spline(t,6) if len(t)>2 else t)[0] for t in TRAILS],axis=0); tr=(1-sst(.9,2.3,td+fbm(X/3,Y/3,3,101)*.7))*sst(18,20,np.maximum(np.abs(X-18),np.abs(Y+13))); H-=tr*.12*(dr>0)
    for pts,w,fe in GRADE:
        L=np.concatenate([[0],np.cumsum([np.hypot(b[0]-a[0],b[1]-a[1]) for a,b in zip(pts[:-1],pts[1:])])]); z0,z1=float(ground_at(H,*pts[0])),float(ground_at(H,*pts[-1])); P=spline([(x,y,z0+(z1-z0)*l/L[-1]) for (x,y),l in zip(pts,L)]); D2,Z2=seg((X,Y),P); q=D2+fbm(X/8,Y/8,3,97)*.8; e=sst(0,5,np.minimum(np.hypot(X-pts[0][0],Y-pts[0][1]),np.hypot(X-pts[-1][0],Y-pts[-1][1]))); k=(1-sst(w,w+fe,q))*(.25+.75*e); H=H*(1-k)+(Z2+fbm(X/7,Y/7,3,93)*.14)*k
    H+=fbm(X/2.6,Y/2.6,3,111)*.045*sst(17.5,20,np.maximum(np.abs(X-18),np.abs(Y+13)))
    gx=np.gradient(H,G,axis=1); gyy=np.gradient(H,G,axis=0); sl=np.hypot(gx,gyy); nz=1/np.sqrt(1+sl*sl)
    rock=sst(.55,1.05,sl+fbm(X/5,Y/5,4,121)*.22); sand=(1-sst(3.,5.2,H+fbm(X/8,Y/8,4,131)*1.1))*(1-rock*.8)
    pathw=np.maximum(tr,(1-sst(1.2,3.4,D+fbm(X/3,Y/3,3,141)*.9))*(H>3)); inn=np.exp(-dr/2)*0
    dirt=np.clip(pathw+sst(.35,.8,fbm(X/7,Y/7,4,151))*.55+(1-sst(6,14,gy))*.35,0,1)*(1-sand)*(1-rock*.7)
    W=np.stack([np.clip(1-rock-sand-dirt,0,1),dirt,rock,sand],-1); W/=W.sum(-1,keepdims=True)
    return H.astype(np.float32),W.astype(np.float32),dict(d=d,slope=sl,path=D,trail=td,dr=dr,dc=dc,do=do,da=da,db=db)
