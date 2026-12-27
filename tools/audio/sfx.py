"""One-shot recipes. usage: sfx.py [group ...]  (records source ids per output in meta/used_<group>.json)"""
import sys,os,json; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import alib as A, numpy as np, dsp as D
from dsp import *
from music import write
USED=set(); _l=A.load
def _load(p,*a,**k): USED.add(p); return _l(p,*a,**k)
A.load=_load
def R(x): return x[::-1].copy()
def air(x,a=900,b=5000,key='air'):
    e=np.repeat(A.env(x,5),240)[:len(x)]; e=np.pad(e,(0,len(x)-len(e)),mode='edge'); k=np.hanning(961); e=np.convolve(np.pad(e,480,mode='edge'),k/k.sum(),'valid')[:len(x)]; return n0(bp(rng(key).standard_normal(len(x)),a,b)*e)
def cascade(sl,dur,n,key,p=1.8,d=-9):
    r=rng(key); L=[]
    for i in range(n): t=dur*r.random()**p; L.append((st(sl[r.integers(len(sl))],r.uniform(-7,1)),t,r.uniform(-9,0)+d*t/dur))
    return mix(*L)
def helmet(x): return n0(rev(eq(eq(bp(x,130,3400),470,8,3),1250,6,4),.14,-5,.003,3000,'helm'))
_ch={}
def CH(s=0,d=3.4):
    """synthesised wordless choir (additive voices, 'ah' formants, vibrato and drift), tuned to the hand bells: E B E F# B"""
    if (s,d) in _ch: return _ch[s,d]
    n=int(d*SR); t=np.arange(n)/SR; r=rng('choir'); y=np.zeros(n)
    for f,gn in ((165.4,1),(247.8,.9),(330.7,.9),(371.2,.5),(495.7,.55)):
        for v in range(4):
            f0=f*2**(s/12+r.normal(0,5)/1200); vib=r.uniform(8,17)*np.sin(2*np.pi*r.uniform(4.3,5.6)*t+r.uniform(0,7))*np.minimum(1,t/.8)+9*np.sin(2*np.pi*r.uniform(.3,.9)*t+r.uniform(0,7))
            ph=2*np.pi*np.cumsum(f0*2**(vib/1200))/SR+r.uniform(0,7); k=r.uniform(.94,1.07); a=np.clip((t-r.uniform(0,.12))/r.uniform(.15,.4),0,1)**1.3*gn*r.uniform(.7,1)
            for h in range(1,int(5200/f0)):
                fh=h*f0; am=h**-1.1*(.05+sum(A_/(1+((fh-F*k)/B)**2) for F,B,A_ in((640,95,1),(1080,120,.6),(2500,190,.22),(3200,240,.12))));
                if am>.0008: y+=a*am*np.sin(h*ph+r.uniform(0,7))
    y=n0(y)+.02*n0(bp(r.standard_normal(n),900,4500)); _ch[s,d]=fade(n0(y),.05,min(.8,d/3)); return _ch[s,d]
BELL_B=lambda s=0,d=4: cut(339809,.255,d,s,.6)
BELL_E=lambda s=0,d=4: cut(339812,.325,d,s,.6)
BOWL=lambda s=0,d=4: cut(59158,0,d,s,.8)
pav=[(273116,1.80),(273116,6.23),(273116,8.60),(273116,14.12),(273117,9.49),(273117,12.02)]
heel=[(429317,.95),(429317,2.78),(429317,1.18),(429317,.95),(429317,2.78),(429317,2.08)]
sod=[4.00,4.80,7.17,15.08,23.41,23.89]; gr=[(85603,2.62,.42),(370931,.02,.36),(85603,3.48,.42),(370931,.82,.36),(370931,1.95,.36),(85603,2.90,.38)]; hi=[.15,.71,1.24,1.78,.15,1.24]
grv=[.82,1.57,3.56,4.37,7.23,8.45]
pots=[(181261,.38,.35),(181261,1.36,.5),(181261,5.53,.35),(181261,7.06,.4),(181261,9.99,.3),(181261,11.42,.35)]; key=[336202,336203,336204,336197,336201,336198]; ck=[.10,.72,1.31,1.72,.24,.49]
cl=[326841,326851,326800,326795,326782]; body=[(164561,.235),(54850,1.48),(164220,.235),(121684,.115),(54850,4.33)]
def step_stone(i): return trim(mix((cut(pav[i][0],pav[i][1],.32,[-1,.8,-2.4,0,-1.6,1][i]),0,0),(hp(cut(heel[i][0],heel[i][1],.2),700),.002,-9),(cut(422762,.03,.25,[0,3,-3,5,-5,2][i]),.004,-11)))
def step_grass(i): a,s,d=gr[i]; return trim(mix((hp(cut(278931,sod[i]-.01,.3,[0,-3.5,3,-1.5,4.5,-5][i]),55),0,[0,-1,-1,0,-2,0][i]),(lp(hp(gate(cut(a,s,d)),300),[4200,6500,4200,7000,6500,4200][i]),0,[-3,-4,-3,-2,-4,-3][i]),(lp(cut(167157,hi[i],.3),7000),0,-12)))
def step_gravel(i): return trim(mix((cut(401346,grv[i]-.005,.36),0,0),(cut(278931,sod[i]-.01,.25),0,-11)))
def armor(i): a,s,d=pots[i]; return trim(mix((lp(hp(cut(a,s,d,-1),250),7500),0,0),(lp(cut(key[i],0,None,-7),6500),.015,-7),(lp(cut(270270,ck[i],.3,-5),6000),.05,-8)),maxd=.75)
def wl(i):
    x=[lambda:cut(60004,0,None,1),lambda:cut(74688,0,None,1),lambda:cut(60003,0,None,2),lambda:cut(74690,0,None,0)][i](); x=hp(x,110); return trim(mix((x,0,0),(air(x,1500,7000,i),0,-13)))
def wh(i):
    x=[lambda:cut(77936,.45,.8,-3),lambda:cut(78248,.05,None,-1),lambda:cut(77937,.33,.7,-4),lambda:cut(60001,0,None,-8)][i](); x=n0(hp(x,150,3)); return trim(thr=-15,x=mix((x,0,0),(hp(cut(121652,.95,.7),150),0,-9),(air(x,300,2600,i+9),0,-4)))
def hit_flesh(i):
    t=[lambda:cut(71274,.09,.4),lambda:cut(397601,3.01,.3),lambda:cut(346692,.47,.4),lambda:cut(397601,8.09,.3)][i](); w=[lambda:cut(237926,0,.4,-2),lambda:cut(148972,.17,.4,-3),lambda:cut(411743,.47,.4,-2),lambda:cut(270483,0,.35,-6)][i](); s=[lambda:cut(35213,0,.4,-2),lambda:cut(388274,.54,.35,-3),lambda:cut(35213,0,.4,-5),lambda:cut(218462,.24,.4,-1)][i]()
    return trim(mix((sat(hp(t,65),1.6),0,0),(lp(w,6500),.012,-5),(lp(s,7000),0,-9)),maxd=.6)
def hit_armor(i):
    a,s=body[i]; c=decay(cut(cl[i],0,.9,[-4,-6,-3,-5,-7][i]),.55); return trim(mix((sat(cut(a,s,.5),1.6),0,0),(eq(c,2500,-2),0,-4),(cut(397601,3.01,.3),0,-5),(cut(209002,1.30,.5,-2),.02,-14)),maxd=.9)
def hit_stone(i):
    a=[(330796,.075,0),(330796,1.335,1),(330796,.075,-4)][i]; b=[4.87,6.23,12.70][i]; r=[.64,1.38,.86][i]; return trim(mix((hp(cut(a[0],a[1],.3,a[2]),[50,50,110][i]),0,0),(hp(cut(93959,b,.35),50),0,-4),(cut(204110,r,.45,-3),.04,-13)),maxd=.8)
def parry(i):
    c=[326851,326800][i]; return trim(rev(mix((cut(c,0,1.2,[0,2][i]),0,0),(decay(cut(321889,[2.535,5.225][i],1.6,[4,7][i]),1.6),.002,-5),(cut(319529,.015,.8,[2,5][i]),0,-9),(cut(397601,3.01,.25),0,-9)),1.3,-15,.008,9000),maxd=2.0,o=.5)
def block(i): return trim(mix((sat(hp(cut(121678,[.065,1.655,3.095][i],[.45,.27,.45][i],[-1,1,-1][i]),70),1.5),0,0),(decay(cut(cl[i+1],0,.5,-8),.35),0,-9),(cut(151121,.045,.4),0,-7)),maxd=.8)
def roll(i): return trim(mix((cut(396429,[.37,.62][i],.55,-1),0,-1),(cut(161415,.52,.8,2),0,-8),(cut(278931,sod[i]-.01,.3,-2),[.2,.24][i],-2),(cut(278931,sod[i+2]-.01,.3,-3),[.42,.45][i],-6),(lp(cut(421154,[2.0,9.0][i],.55,-6),5000),.08,-13),(lp(cut(181261,[1.36,7.06][i],.4,-3),4000),.3,-15)),maxd=.95)
def land(i): return trim(mix((hp(cut([346692,346694][i],.475,.5),45),0,0),(cut(pav[i+3][0],pav[i+3][1],.3,-3),0,-3),(armor(i+2),.02,-11)),maxd=.8)
def draw(i): return trim(rev(mix((cut(394338,.035,1.6,-2),0,0),(cut(245204,1.19,1.3,-3),.02,-8)),.9,-20,.01,8000),maxd=1.8,o=.4)
GV=[(2.325,.33),(8.05,.3),(9.20,.34),(12.81,.28)]; HV=[(4.06,.5),(0,.62),(6.11,.66)]
def grunt(i): return trim(hp(cut(218894,*GV[i],o=.05),90))
def hurt(i): return trim(hp(cut(218894,*HV[i],o=.06),90))
def death_p(i): return trim(mix((hp(cut(218894,10.54,.72,-2,.1),80),0,0),(hp(cut(169747,2.14,1.7,-3,.7),100),.62,-11)),maxd=2.4,o=.6)
def undead(i):
    x=[lambda:cut(196721,.23,1.7,-1,.2),lambda:cut(196723,.03,1.6,-2,.2),lambda:cut(196718,.21,1.6,-2,.2),lambda:cut(196720,.23,.8,-6,.1),lambda:cut(218893,7.70,1.1,-3,.15)][i](); return trim(rev(hp(sat(gate(x),1.8),70),.5,-17,.01,2800,'u'),maxd=2.0,o=.2)
def undead_d(i):
    x=mix((cut(348310,.15,.95,-6,.2),0,0),(cut(196723,1.95,1.5,-4,.6),.75,-5)) if i==0 else mix((cut(196721,2.10,1.5,-2,.3),0,0),(cut(249811,.62,1.4,-5,.3),.7,-9)); return trim(rev(hp(sat(x,1.6),70),.7,-16,.01,2800,'u'),maxd=2.6,o=.5)
def knight(i): s,d=[(0,.56),(1.21,.6),(2.64,.42),(5.78,.42)][i]; return trim(helmet(cut(218895,s,d,-2,.06)),maxd=1.0)
def troll_roar(i):
    x=mix((cut(186673,0,2.3,-1,.5),0,0),(cut(69571,14.12,1.44,-4,.3),.05,-3),(cut(186673,.9,1.3,-6,.4),0,-5),(cut(270386,.03,2,-2,.5),.1,-7)) if i==0 else mix((cut(186673,4.86,2.2,-2,.5),0,0),(cut(223978,3.31,2.2,-5,.4),0,-3),(cut(186673,0,2.0,-6,.5),.04,-5)); return trim(rev(eq(hp(sat(x,2),75),1400,4,.8),1.1,-15,.015,3000,'t'),maxd=3.4,o=.8)
def troll_voice(i): s,d=[(.22,1.27),(2.09,1.2),(3.98,1.04)][i]; return trim(thr=-18,x=rev(hp(sat(mix((cut(157890,s,d,-3,.15),0,0),(cut([210170,267149,210170][i],[.29,.10,8.48][i],[.65,1.2,.6][i],-4,.15),.02,-6)),1.8),85),.5,-18,.01,3000,'t'),maxd=1.9,o=.25)
def troll_step(i): return trim(mix((n0(sat(hp(cut([332661,332668][i],.03,.45),48,3),2.5)),0,0),(hp(cut(278930,[14.165,5.105][i],.3,-4),60),0,-1),(n0(hp(cut(330796,1.335,.3,[-8,-6][i]),110)),0,-3),(cut(204110,[.64,2.2][i],.5,-5),.05,-11),(hp(cut(147583,.08,.9,3),45),0,-12)),maxd=1.1,o=.3)
def boss_roar(i):
    s=cut(248321,[3.99,11.38][i],2.4,-7,.8); r=cut(127976,[1,4][i],3.2,0,.9)
    v=mix((cut(334474,.04,2.6,-6,.7),0,0),(cut(223978,[10.53,13.58][i],1.8,-8,.5),0,-2),(cut(71139,.04,1.5,-13,.6),0,-7)) if i==0 else mix((cut(186673,4.86,2.3,-7,.7),0,0),(cut(223978,13.58,1.8,-9,.5),0,-1),(cut(69571,14.12,1.44,-9,.5),.05,-5))
    gh=lp(R(rev(R(v),1.2,-3,.0,2500,'gh')),2500); gh=gh[max(0,len(gh)-len(v)):]
    return trim(rev(hp(sat(mix((v,0,0),(gh,0,-10),(s,0,-7),(r,0,-8)),2.2),35),2.6,-10,.03,2600,'boss'),maxd=5.2,o=1.6)
def boss_step(i): return trim(rev(mix((n0(sat(hp(cut([332668,332661][i],.035,.45,-1),42,3),3)),0,0),(n0(hp(cut(93959,[10.37,12.70][i],.2,-3,.08),80)),0,0),(n0(hp(cut(330796,1.335,.3,-6),90)),0,-1),(cascade([cut(204110,t,.3,-6) for t in(.64,1.38,2.2)],.7,9,'bs%d'%i,1.3,-8),.05,-10),(lp(cut(121684,.115,.8,-7),1800),0,-7),(hp(cut(147583,.08,1.6),42),0,-11)),1.0,-17,.015,2200,'boss'),maxd=1.9,o=.6)
def boss_slam(i):
    rb=cascade([cut(204110,t,.5) for t in(.13,.64,1.38,2.2)]+[cut(238764,t,.45) for t in(3.5,5.98,8.57)],2.0,26,'sl%d'%i)
    return trim(rev(mix((sat(hp(cut([430977,331555][i],[0,.75][i],2.8,[-2,1][i],1),42),2),0,0),(cut(93959,[19.745,14.895][i],.6,-5),0,-1),(cut(330796,1.335,.3,-6),0,-4),(rb,.1,-9),(cut(147584,.08,2.5),0,-6)),1.7,-13,.02,2500,'boss'),maxd=4.0,o=1.4)
def crumble(i):
    sl=[cut(204110,t,.45) for t in(.13,.64,.86,1.38,2.2,2.9)]+[cut(238764,t,.5) for t in(2.22,3.5,4.8,5.98,8.57,9.92)]+[cut(330796,1.335,.3)]
    return trim(rev(mix((cascade(sl,2.6,46,'cr%d'%i,1.5),0,0),(cut(93959,[10.37,19.745][i],.6,-3),0,-3),(hp(cut(248321,[7.99,14.6][i],1.5,-5,.8),60),0,-9)),.9,-17,.01,3000,'cr'),maxd=3.6,o=1.0)
def flask(i): return trim(mix((n0(hp(cut(434143,5.42,.3,0,.08),320)),0,0),(n0(hp(cut(418853,.94,.62,-1,.05),90)),.3,-3),(n0(hp(cut(418853,1.85,.5,-2,.08),90)),.86,-4)),maxd=1.8,o=.12)
def heal(i): return trim(rev(mix((lp(BOWL(0,3),5000),0,-2),(swell(CH(0,3.2),.7,1.2),0,-3),(lp(cut(257551,.02,2.2,-7,.8),7000),.05,-14),(lp(BELL_E(-12,2.5),3000),.0,-8)),2.0,-10,.02,6000,'m'),maxd=3.6,o=1.3)
def ember(i):
    c=R(cut(198850,.03,1.3,[-7,-4][i],.4)); return trim(thr=-14,x=rev(mix((swell(lp(c,5500),.6,1.5),0,-3),(swell(air(np.ones(int(.9*SR)),600,3500,'e%d'%i),.7,2),0,-13),(lp(BOWL([0,3][i],1.8),4500),.62,-2),(cut(211624,[.17,2.27][i],1.3,-8,.5),.5,-19),(CH([0,3][i],1.8),.35,-9)),1.4,-10,.015,6000,'m'),maxd=2.6,o=.9)
def levelup(i): return trim(rev(mix((cut(157432,0,.95,-2,.4),0,-6),(BELL_B(-12,4),0,0),(BELL_E(-12,3.6),.2,-2),(BELL_B(0,3),.4,-4),(swell(CH(0,3.4),.5),.1,-2),(lp(cut(198850,.03,2.2,-3,.8),8000),.38,-12)),2.4,-9,.025,6500,'m'),maxd=4.8,o=1.8)
def shrine(i): return trim(rev(mix((hp(cut(412558,.17,1.6,0,.6),45),0,0),(lp(BELL_E(-12,3),3500),.12,-7),(swell(CH(-5,3.2),.8),.1,-5),(lp(cut(257551,.02,1.8,-7,.8),6500),.25,-17)),2.0,-11,.02,5500,'m'),maxd=3.6,o=1.4)
def cast(i):
    x=mix((cut(421882,.2,1.1,0,.4),0,0),(cut(274211,.03,.7,-4),0,-6),(cut(77691,.42,.9,0,.3),.12,-4)) if i==0 else mix((hp(cut(421879,.21,1.2,3,.4),130),0,0),(cut(274211,.03,.7,-7),0,-5),(cut(421878,.5,1,2,.4),0,-10)); return trim(rev(mix((hp(x,60),0,0),(air(n0(x),1200,6000,'c%d'%i),0,-15),(lp(cut(198850,.03,1,-9,.4),5000),0,-15)),.9,-15,.01,5000,'m'),maxd=1.7,o=.5)
def fire_loop(i):
    n=int(2.4*SR); y=np.zeros(n); r=rng('fl'); sg=int(.8*SR); w=np.sin(np.linspace(0,np.pi,sg))
    for id,db_ in((381862,0),(387924,-3),(421878,-10)):
        src=hp(n0(_load(str(id))),120)
        for k in range(6): s=r.integers(0,len(src)-sg); q=src[s:s+sg]; q=q/np.sqrt((q**2).mean()); np.add.at(y,(np.arange(sg)+k*n//6)%n,q*w*10**(db_/20))
    a=rng('fa').standard_normal(3*n); a=bp(a,500,4200)[n:2*n+2400]; f=np.linspace(0,1,2400); a[:2400]=a[:2400]*np.sqrt(f)+a[-2400:]*np.sqrt(1-f); a=a[:n]; e=np.abs(y); K=np.hanning(1921); e=np.convolve(np.concatenate([e[-960:],e,e[:960]]),K/K.sum(),'valid')
    return n0(y)+n0(a*e)*.35
def fire_hit(i):
    x=mix((cut(421881,0,2.4,0,.8),0,0),(cut(331557,.94,1.6,3,.8),0,-3),(cut(77691,.42,.9,-3,.3),0,-8)) if i==0 else mix((cut(275608,0,2.2,1,.8),0,0),(cut(421881,0,2.2,-3,.8),0,-3),(cut(430977,0,1.8,2,.8),0,-5)); return trim(rev(hp(sat(x,1.7),45),1.0,-17,.01,4000,'m'),maxd=2.6,o=.9)
def holy(i): return trim(rev(mix((swell(CH(0,3.5),.12,1),0,0),(BELL_B(0,3),0,-6),(BOWL(5,2.5),0,-9),(swell(air(np.ones(SR),2000,9000,'h'),.5),0,-24)),2.6,-8,.02,7500,'m'),maxd=4.2,o=1.6)
def chest(i): return trim(rev(mix((cut(164649,.11,.5,-5),0,-3),(cut(104096,.06,1.6,-4,.2),.32,-3),(hp(cut(397601,6.60,.3,-2),50),1.95,0),(cut(276173,0,.5,-8),1.99,-19)),.6,-17,.01,3500,'d'),maxd=2.7,o=.4)
def door(i): return trim(rev(mix((cut(164649,.11,.5,-10),0,-7),(hp(cut(216879,.85,.3,-7),50),.1,-4),(cut(98152,2.85,1.5,-8,.4),.3,-5),(cut(345963,2.1,2.2,-5,.4),.3,-7),(hp(cut(402465,3.03,.8,-4,.2),40),2.75,0)),1.4,-13,.02,2800,'d'),maxd=4.6,o=1.0)
def gate_(i): return trim(rev(mix((n0(hp(cut(399449,0,None,-3,.3),50)),0,0),(n0(cascade([lp(cut(390368,t,.3,-8),5000) for t in(.02,.3,.6,.95)],3.4,30,"chain",1.0,0)),.1,-10),(cut(98151,4.4,2.0,-9,.5),.2,-7),(cut(340061,4.6,3,-6,.6),0,-10),(cut(151132,.295,1.2,-6,.4),3.6,1),(cut(121684,.115,1,-8),3.6,-5)),1.6,-13,.02,3000,'d'),maxd=5.6,o=1.2)
def pickup(i): return trim(mix((cut(396429,[.64,.37][i],.38),0,0),(lp(cut([336575,336573][i],0,.6,-6),6000),.03,-9),(lp(BOWL([7,12][i],.9),6000),.06,-13)),maxd=.9,o=.4)
def bell(i): x=cut(160689,1.165,5,-6,1.5); return trim(rev(mix((x,0,0),(cut(160689,1.165,2.5,-18,1.5),0,-9),(lp(cut(121684,.115,.3,-3),900),0,-14)),3.6,-13,.03,3000,'bell'),floor=-60,maxd=9,o=3)
def ui_hover(i): return trim(hp(lp(cut(191489,0,.12,-5),2200),180),maxd=.14)
def ui_click(i): return trim(mix((lp(cut(191489,0,.25,-7),3500),0,0),(cut(403167,1.475,.12,2),0,-3)),maxd=.25)
def ui_open(i): return trim(mix((lp(cut(396429,.37,.4,1),7000),0,-3),(cut(211246,.44,.5),.02,-2),(lp(BOWL(-5,1),2500),.03,-9)),maxd=.9,o=.4)
def ui_close(i): return trim(mix((hp(cut(320456,.06,.4,4),110),0,0),(R(cut(211246,.44,.3)),0,-6)),maxd=.5)
def ui_equip(i): return trim(mix((cut(396429,.62,.4),0,-2),(lp(cut(270270,.72,.27,-4),7000),.05,-3),(lp(cut(181261,.38,.3,-3),5000),.12,-6)),maxd=.7)
def ui_error(i): t=hp(lp(cut(104368,3.155,.16,12),1800),190); return trim(mix((t,0,0),(st(t,-3),.13,-1),(cut(397601,1.40,.12),0,-9)),maxd=.45)
def quest_new(i): return trim(rev(mix((lp(BOWL(-7,4),3500),0,0),(cut(157432,1.01,2.5,-3,1),0,-5),(swell(CH(-5,3.2),1),.1,-6)),2.2,-11,.02,4500,'m'),maxd=4.2,o=1.6)
def quest_done(i): return trim(rev(mix((BELL_E(-12,3),0,0),(BELL_B(-12,3),.22,-1),(BELL_E(0,3),.44,-4),(swell(CH(0,3.2),.5),.2,-4),(lp(cut(257551,.02,1.6,-5,.6),8000),.44,-18)),2.2,-11,.02,6000,'m'),maxd=4.4,o=1.7)
def coin(i): return trim(eq(lp(cut(276173,0,.55,-6),7500),3000,5,.8),maxd=.7)
def anvil(i): return trim(rev(cut([103629,274846][i],[.045,2.725][i],1.3,0,.3),.8,-20,.01,6000,'a'),maxd=1.8,o=.5)
def page(i): return trim(hp(cut(211246,.31,1.4),150),maxd=1.3,o=.15)
G={'step_stone':(step_stone,6),'step_grass':(step_grass,6),'step_gravel':(step_gravel,6),'armor':(armor,6),'whoosh_light':(wl,4),'whoosh_heavy':(wh,4),'hit_flesh':(hit_flesh,4),'hit_armor':(hit_armor,5),'hit_stone':(hit_stone,3),'parry':(parry,2),'block':(block,3),'roll':(roll,2),'land':(land,2),'draw_sword':(draw,1),'grunt_player':(grunt,4),'hurt_player':(hurt,3),'death_player':(death_p,1),'undead_voice':(undead,5),'undead_death':(undead_d,2),'knight_voice':(knight,4),'troll_roar':(troll_roar,2),'troll_voice':(troll_voice,3),'troll_step':(troll_step,2),'boss_roar':(boss_roar,2),'boss_step':(boss_step,2),'boss_slam':(boss_slam,2),'stone_crumble':(crumble,2),'flask':(flask,1),'heal':(heal,1),'ember_absorb':(ember,2),'levelup':(levelup,1),'shrine_light':(shrine,1),'magic_cast':(cast,2),'fireball_loop':(fire_loop,1),'fireball_hit':(fire_hit,2),'holy':(holy,1),'chest_open':(chest,1),'door_heavy':(door,1),'gate':(gate_,1),'pickup':(pickup,2),'bell':(bell,1),'ui_hover':(ui_hover,1),'ui_click':(ui_click,1),'ui_open':(ui_open,1),'ui_close':(ui_close,1),'ui_equip':(ui_equip,1),'ui_error':(ui_error,1),'quest_new':(quest_new,1),'quest_done':(quest_done,1),'coin':(coin,1),'anvil':(anvil,2),'page':(page,1)}
if __name__=='__main__':
    for k in (sys.argv[1:] or G):
        f,n=G[k]; xs=[]; U={}
        for i in range(n): USED.clear(); xs.append(f(i)); U[f'{k}_{i+1}']=sorted(map(str,USED))
        xs=[D.g(n0(xs[0]),-3)] if k=='fireball_loop' else group(xs)
        for i,x in enumerate(xs): write(x,f'{k}_{i+1}',4,1)
        json.dump(U,open(f'{A.SRC}/meta/used_{k}.json','w')); print(k,' '.join('%.2fs/%.0f'%(len(x)/SR,loud(x)) for x in xs),flush=True)
