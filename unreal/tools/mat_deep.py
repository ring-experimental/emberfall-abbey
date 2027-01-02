# materials of the places below and beyond the abbey -> /Game/Emberfall/Mat.  sh unreal/tools/ue.sh unreal/tools/mat_deep.py [names]
import os, sys
want_ = sys.argv[1:]; sys.argv = sys.argv[:1]
exec(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'materials.py'), encoding='utf8').read().split("\nscan('riev'")[0]); want = want_
# inputs in browser space: P where the grain lies (the world, or the thing itself when it moves), W the place in the world
GRAD = '''
struct Gr { SamplerState s; float3 dx,dy; float3 t(Texture2D m,float2 u,float2 a,float2 b){ return Texture2DSampleGrad(m,s,u,a,b).rgb; } float3 tn(Texture2D m,float2 u,float2 a,float2 b){ return UnpackNormalMap(Texture2DSampleGrad(m,s,u,a,b)).xyz; }
 float3 tri(Texture2D m,float3 p,float3 w){ return t(m,p.zy,dx.zy,dy.zy)*w.x+t(m,p.xz,dx.xz,dy.xz)*w.y+t(m,p.xy,dx.xy,dy.xy)*w.z; }
 float3 triN(Texture2D m,float3 p,float3 w,float3 N){ float3 a=tn(m,p.zy,dx.zy,dy.zy),b=tn(m,p.xz,dx.xz,dy.xz),c=tn(m,p.xy,dx.xy,dy.xy); return normalize(float3(N.x,a.y+N.y,a.x+N.z)*w.x+float3(b.x+N.x,N.y,b.y+N.z)*w.y+float3(c.x+N.x,c.y+N.y,N.z)*w.z); } } G; G.s=E.S();
'''
def stone(name, kinds, tail, loose=False, outs=(), more=None):
    """kinds: set, tiles per metre, tint, how grey - chosen by the red of the vertex colour (kind * 50)"""
    if want and name not in want: return
    m = new('M_' + name, **{**nan, 'two_sided': not loose}); i = {'WP': ex(m, 'WorldPosition'), 'VN': ex(m, 'VertexNormalWS'), 'VC': ex(m, 'VertexColor')}
    if more: i.update(more(m, i))
    if loose:
        a = ex(m, 'TransformPosition', transform_source_type=unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_WORLD, transform_type=unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_LOCAL); ML.connect_material_expressions(i['WP'], '', a, ''); b = ex(m, 'Transform', transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_WORLD, transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_LOCAL); ML.connect_material_expressions(i['VN'], '', b, ''); i['LP'] = a; i['LN'] = b
    for s in dict.fromkeys(k[0] for k in kinds):
        for q in ('diff', 'arm', 'nor'): i[s + q[0].upper()] = texo(m, f'T_{s}_{q}')
    code = LIB + GRAD + ('float3 W=P; P=LP.xzy/100; N=normalize(LN.xzy);\n' if loose else 'float3 W=P;\n') + f'int id=int(VC.r*{kinds[0][4] if len(kinds[0]) > 4 else 5.1}+.5); float3 w=E.w3(N),d=0,a=0,tn=N,tint=1; float grey=.5; float3 dX=DDX(P),dY=DDY(P);\n'
    for n, (s, k, t, g, *_) in enumerate(kinds): code += f'[branch] if(id=={n}{"||id>" + str(n) if n == len(kinds) - 1 else ""}){{ float3 q=P*{k}; G.dx=dX*{k}; G.dy=dY*{k}; d=G.tri({s}D,q,w); a=G.tri({s}A,q,w); tn=G.triN({s}N,q,w,N); tint=float3({t[0]},{t[1]},{t[2]}); grey={g}; }}\n'
    code += 'float n1=E.noise(P*.34)*1.25,n2=E.noise(P*float3(1.7,.5,1.7))*1.25,ao=VC.g,worn=VC.b,up=N.y,lum=dot(d,float3(.3,.5,.2)); float3 c=lerp(d,lum,grey)*tint*(n1*.28+1)*lerp(.62,1,smoothstep(.15,.85,ao))*(worn*.55+1); c*=lerp(1,.66,smoothstep(.05,.7,n2)*smoothstep(.6,.2,abs(up))); float r=a.g; float3 n=tn;\n' + tail
    if loose:
        c = custom(m, code + 'ON=n.xzy; RG=clamp(r,.06,1); AO=a.r*lerp(.45,1,ao); return c;', i, STDO); t = ex(m, 'Transform', transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL, transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD); ML.connect_material_expressions(c, 'ON', t, ''); ML.connect_material_property(t, '', P.MP_NORMAL); done(m, c, [q for q in STD if q[0] != 'ON'])
    else: done(m, custom(m, code + 'ON=n.xzy; RG=clamp(r,.06,1); AO=a.r*lerp(.45,1,ao); return c;', i, STDO + [(n, F3) for n, _ in outs]), STD + list(outs))
BEL = [('wall', .4, (1.5, 1.62, 1.85), .55), ('pave', .42, (.62, .66, .7), .6), ('cliff', .3, (.62, .65, .7), .75), ('strata', .22, (.3, .33, .38), .85), ('dry', .5, (.42, .4, .38), .5)]
WET = '''float moss=smoothstep(.1,.75,n1+n2*.5+up*.35+(1-ao)*.35)*smoothstep(17,34,W.y)*smoothstep(13,8,length(W.xz-float2(600,0)))*.75; c=lerp(c,float3(.05,.06,.034)*(lum*5+.5),moss);
float wet=max(smoothstep(13.6,12.6,W.y+n2*.35)*smoothstep(9,11,W.y),smoothstep(-.12,.32,n1+n2*.3)*smoothstep(.75,.95,up)*smoothstep(3.6,.1,W.y)*.9); c*=lerp(1,.45,wet); n=normalize(lerp(n,N,wet*.6)); r=lerp(r,.16,wet);
'''
stone('belfry', BEL, WET); stone('belfry_loose', BEL, '', loose=True)
# ---- bronze, iron, beams, plaster, black water: things that move carry their grain with them
def thing(name, code, sets_={}, metal=False, par=None, glow=False):
    if want and name not in want: return
    m = new('M_' + name, **{**nan, 'two_sided': False}); i = {'WP': ex(m, 'WorldPosition'), 'VN': ex(m, 'VertexNormalWS'), 'VC': ex(m, 'VertexColor')}; i.update(par(m, i) if par else {})
    a = ex(m, 'TransformPosition', transform_source_type=unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_WORLD, transform_type=unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_LOCAL); ML.connect_material_expressions(i['WP'], '', a, ''); b = ex(m, 'Transform', transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_WORLD, transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_LOCAL); ML.connect_material_expressions(i['VN'], '', b, ''); i['LP'] = a; i['LN'] = b
    for s, t in sets_.items():
        for q in ('diff', 'arm', 'nor'): i[s + q[0].upper()] = texo(m, f'T_{t}_{q}')
    c = custom(m, LIB + 'P=LP.xzy/100; N=normalize(LN.xzy); float3 n=N,c=0; float r=.5,ao=1,me=0; float3 gl=0;\n' + code + ('GL=gl; ' if glow else '') + 'ON=n.xzy; RG=clamp(r,.06,1); AO=ao; ME=me; return c;', i, STDO + [('ME', F1)] + ([('GL', F3)] if glow else [])); t = ex(m, 'Transform', transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL, transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD); ML.connect_material_expressions(c, 'ON', t, ''); ML.connect_material_property(t, '', P.MP_NORMAL); done(m, c, [q for q in STD if q[0] != 'ON'] + [('ME', P.MP_METALLIC)] + ([('GL', P.MP_EMISSIVE_COLOR)] if glow else []))
# bronze that many hands have rubbed: polished enough to show who stands before it, green only in runs and in its hollows
thing('bronze', 'float q=E.gn(P*1.1)*1.1+E.gn(P*float3(5,.9,5))*.75+E.gn(P*14)*.2,k=smoothstep(.24,.66,q),h=E.gn(P*float3(9,2,9))*.5+.5; c=lerp(lerp(float3(.56,.34,.15),float3(.38,.21,.09),h*.6),float3(.085,.19,.155),k); me=lerp(1,.2,smoothstep(.0,.3,k)); r=lerp(.03+h*h*.06,.8,smoothstep(0,.8,k)); n=normalize(N+float3(E.gn(P*3.1),E.gn(P*3.1+9),E.gn(P*3.1+21))*.006);\n')
thing('iron', 'float k=smoothstep(-.22,.42,E.gn(P*2.3)+E.gn(P*9)*.55+E.gn(P*31)*.4); c=lerp(float3(.12,.118,.12),float3(.16,.08,.04),k); me=lerp(.8,.15,k); r=lerp(.45,.92,k);\n')
thing('beam', 'float3 w=E.w3(N),q=P*.9; float3 d=E.tri(SD,q,w),a=E.tri(SA,q,w); c=lerp(d,dot(d,.33),.5)*float3(.62,.52,.44); n=E.triN(SN,q,w,N); r=a.g; ao=a.r;\n', {'S': 'bark'})
thing('plaster', 'float3 w=E.w3(N),q=P*.3; float3 d=E.tri(SD,q,w); float n0=E.noise(P*2.1)*1.25,v=E.noise(P*1.1+7.3)*1.25,cr=smoothstep(.03,0,abs(E.noise(P*3.4+n0*.5)))*smoothstep(.02,.3,v); c=dot(d,.33)*float3(1.12,1.12,1.14)*(n0*.35+1)*(smoothstep(-.7,.3,v)*.4+.6)*(1-cr*.8); n=E.triN(SN,q,w,N); r=.95;\n', {'S': 'plaster'})
if not want or 'blackwater' in want:
    m = new('M_blackwater', two_sided=True, tangent_space_normal=False); i = {'WP': ex(m, 'WorldPosition'), 'VN': ex(m, 'VertexNormalWS'), 'Tn': texo(m, 'T_beach_nor'), 'TS': ex(m, 'TwoSidedSign')}
    for k in range(4): e_ = i[f'R{k}'] = ex(m, 'VectorParameter', parameter_name=f'Rip{k}', default_value=unreal.LinearColor(0, 0, -99, 0)); i[f'S{k}'] = (e_, 'A') # the plain pin carries three numbers only
    done(m, custom(m, LIB + '''float2 p=P.xz-float2(600,0); float t=View.RealTime; float2 q=(E.nm(Tn,p*.11+t*float2(.006,.004)).xy+E.nm(Tn,p*.23+t*float2(-.007,.005)).xy)*.09; float4 R[4]={float4(R0,S0),float4(R1,S1),float4(R2,S2),float4(R3,S3)}; for(int k=0;k<4;k++){ float2 v=p-R[k].xy; float l=max(length(v),.01),a=t-R[k].z,e=l-a*1.5; q+=v/l*sin(e*9)*smoothstep(.75,0,abs(e))*smoothstep(2.2,0,a)*R[k].w; }
ON=normalize(float3(q.x,1,q.y)).xzy*TS; RG=.05; AO=1; return float3(.006,.011,.013);''', i, STDO), STD)
if not want or 'ghost' in want: # flames of the dead: blue; w: warm. A drop that leans with the draught
    m = new('M_ghost', shading_model=unreal.MaterialShadingModel.MSM_UNLIT, used_with_instanced_static_meshes=True); t = ex(m, 'VectorParameter', parameter_name='Tint', default_value=unreal.LinearColor(.28, .75, 2.6, 1)); done(m, custom(m, 'float h=saturate(dot(VN,float3(0,0,1))*.5+.5); return Tint.rgb*lerp(14,5,h)+lerp(2,0,h);', {'VN': ex(m, 'VertexNormalWS'), 'Tint': t}), [('return', P.MP_EMISSIVE_COLOR)])
if not want or 'coldfloor' in want: # the floor of the bell when it burns: cracks fill with light, then everything
    m = new('M_coldfloor', shading_model=unreal.MaterialShadingModel.MSM_UNLIT, blend_mode=unreal.BlendMode.BLEND_ADDITIVE); i = {'WP': ex(m, 'WorldPosition'), 'VN': ex(m, 'VertexNormalWS'), 'K': ex(m, 'ScalarParameter', parameter_name='K', default_value=0), 'Fl': ex(m, 'ScalarParameter', parameter_name='F', default_value=0)}
    done(m, custom(m, LIB + '''float t=View.GameTime; float n=E.noise(float3(P.xz*.55,t*.12))*1.25,q=E.noise(float3(P.xz*1.7,t*.5))*1.25,v=smoothstep(.09,0,abs(n+q*.22)),g=smoothstep(.5,0,abs(n+q*.3)),f=smoothstep(-.2,.6,E.noise(float3(P.xz*1.1,t*3))*1.25); return (float3(.35,1.4,5)*v*K*1.5+float3(.08,.34,1.4)*g*K*.6+float3(.5,1.9,5.5)*Fl*(f*.8+.35))*3;''', i), [('return', P.MP_EMISSIVE_COLOR)])
if not want or 'surge' in want: # a low wall of cold fire running outwards: an open ring, V upwards by the height above the floor
    m = new('M_surge', shading_model=unreal.MaterialShadingModel.MSM_UNLIT, blend_mode=unreal.BlendMode.BLEND_ADDITIVE, two_sided=True); i = {'WP': ex(m, 'WorldPosition'), 'VN': ex(m, 'VertexNormalWS'), 'OP': ex(m, 'ObjectPositionWS'), 'On': ex(m, 'ScalarParameter', parameter_name='On', default_value=1), 'H': ex(m, 'ScalarParameter', parameter_name='H', default_value=.75), 'Tint': ex(m, 'VectorParameter', parameter_name='Tint', default_value=unreal.LinearColor(.4, 1.6, 5.5, 1))}
    done(m, custom(m, LIB + '''float2 d=(WP.xy-OP.xy)/100; float a=atan2(d.y,d.x),R=length(d),h=saturate(WP.z/100/H),t=View.GameTime; float n=E.noise(float3(cos(a)*R*2.2,h*2.6-t*3.4,sin(a)*R*2.2))*1.25; float k=smoothstep(h*1.25-.35,h*1.25+.25,n*.5+.62-h*.35); return Tint.rgb*k*(1-h)*On*3.2;''', i), [('return', P.MP_EMISSIVE_COLOR)])

# ---------------------------------------------------------------- the cradle of fire. The state of its lava is known to all of its stone: MPC_Cradle (Lv, Was, Hot, Cold; Dark: something that passes under the crust)
MPC = None
def mpc():
    global MPC
    if MPC: return MPC
    q = D + '/MPC_Cradle'
    if not EL.does_asset_exist(q):
        c = AT.create_asset('MPC_Cradle', D, unreal.MaterialParameterCollection, unreal.MaterialParameterCollectionFactoryNew()); L = []
        for n, v in (('Lv', 26.2), ('Was', 26.2), ('Hot', 0), ('Cold', 0)): e = unreal.CollectionScalarParameter(); e.set_editor_property('parameter_name', n); e.set_editor_property('default_value', v); L.append(e)
        c.set_editor_property('scalar_parameters', L); e = unreal.CollectionVectorParameter(); e.set_editor_property('parameter_name', 'Dark'); e.set_editor_property('default_value', unreal.LinearColor(0, 0, 0, 0)); c.set_editor_property('vector_parameters', [e]); EL.save_asset(q)
    MPC = unreal.load_asset(q); return MPC
def cp(m, *names): return {n: ex(m, 'CollectionParameter', collection=mpc(), parameter_name=n) for n in names}
def sp(m, **k): return {n: ex(m, 'ScalarParameter', parameter_name=n, default_value=v) for n, v in k.items()}
HEAT = 'struct Ht { float3 h(float h){ return lerp(lerp(float3(.5,.03,.004),float3(2.9,.62,.07),smoothstep(.1,.62,h)),float3(7.5,3.1,.62),smoothstep(.62,1,h))*smoothstep(0,.16,h); } } H;\n'
CRA = [('wall', .4, (.74, .62, .55), .5), ('pave', .42, (.5, .45, .43), .65), ('cliff', .34, (.32, .31, .33), .9), ('strata', .22, (.34, .295, .28), .72), ('cliff', .34, (.36, .34, .34), .92), ('cliff', .13, (.03, .032, .042), 1)]
ASH = """float idv=VC.r*5.1,glass=smoothstep(4.4,4.6,idv),ashy=smoothstep(3.4,3.6,idv)*smoothstep(4.6,4.4,idv);
float ash=smoothstep(.62,.93,up)*smoothstep(-.25,.5,n1+n2*.4+(1-ao)*.5)*(smoothstep(24,37,W.y)*.6+.25)*(1-glass); c=lerp(c,float3(.17,.162,.16)*(lum*.8+.7),ash*.75); float deep=smoothstep(.3,.62,ashy+n1*.22+n2*.16)*smoothstep(.5,.8,up); c=lerp(c,float3(.15,.141,.136)*(n1*.16+n2*.1+1),deep);
n=normalize(lerp(n,N,max(glass*.72,deep*.8))); r=lerp(r,n2*.09+.17,glass);
"""
RIM = HEAT + """float dy=W.y-Lv,crk=max(smoothstep(.02,.0,abs(E.gn(P*2.6)+E.gn(P*8.3)*.35+E.gn(P*21)*.12))*.8*smoothstep(-.1,.35,E.gn(P*.8+3)),smoothstep(.5,.18,a.r)*.8),flo=smoothstep(.35,.75,up)*smoothstep(.3,.6,dy),rim=Nr*smoothstep(1.5,.05,dy+n2*.35)*(1-flo); float bare=Nr*smoothstep(.25,-.5,W.y-Was)*smoothstep(-.3,.3,dy)*Hot,left=bare*smoothstep(.15,.95,Hot+crk*.45-n1*.35-.15)*lerp(1,smoothstep(.76,.9,Hot),flo);
float hh=max(rim*rim*(crk*.4+.24),left*(crk*.44+.1+Hot*.06)); GL=(H.h(rim*rim*(crk*.34+.02+lum*.12))*2.2+H.h(left*(crk*.5+.1+lum*.3))*.8)*(1-Cold*.8); c*=lerp(1,.5,rim);
"""
stone('cradle', CRA, ASH + RIM, outs=[('GL', P.MP_EMISSIVE_COLOR)], more=lambda m, i: {**cp(m, 'Lv', 'Was', 'Hot', 'Cold'), 'Nr': (i['VC'], 'A')}); stone('cradle_loose', CRA, ASH, loose=True)
if not want or 'lava' in want: # cold plates adrift, the cracks between them open and close; VC.r: nearness to a shore
    m = new('M_lava', **{**nan, 'two_sided': False}); i = {'WP': ex(m, 'WorldPosition'), 'VN': ex(m, 'VertexNormalWS'), 'VC': ex(m, 'VertexColor'), 'SA': texo(m, 'T_strata_arm'), 'SN': texo(m, 'T_strata_nor'), **cp(m, 'Cold', 'Dark')}
    done(m, custom(m, LIB + HEAT + """float2 p=P.xz-float2(1200,0); float t=View.GameTime; float2 w=float2(E.noise(float3(p*.15,t*.021)),E.noise(float3(p*.15+37.3,t*.021)))*2.6,q=p+w+float2(t*.05,t*.022); float a=E.noise(float3(q*.46,t*.03))*1.25,b=E.noise(float3(q*1.35,t*.05+9))*1.25,big=smoothstep(-.35,.6,E.noise(float3(p*.085+t*.006,t*.018+4))*1.25),r=abs(a+b*.36);
float3 tq=E.tx(SA,q*.21); float2 nx=E.nm(SN,q*.21).xy; float shore=smoothstep(.35,1,VC.r+b*.35),wd=lerp(.05,.21,big)+shore*.16,crk=smoothstep(wd,wd*.1,r+(tq.r-.6)*.09),skin=smoothstep(wd*3.6,wd,r); float h=max(crk*(big*.24+.68),skin*.27*(tq.r*.7+.45))+shore*.16;
float2 v=p-Dark.xy; float dc=cos(Dark.z),ds=sin(Dark.z),al=v.x*ds+v.y*dc,si=v.x*dc-v.y*ds,body=smoothstep(1,.35,length(float2(si/max(al*.1+1.7,.5),al/6.4))),wing=smoothstep(1,.4,length(float2(si/6.6,(al-1.2+abs(si)*.28)/1.5)));
GL=H.h(clamp(h,.04,1))*(1-max(body,wing)*Dark.w*.93)*(1-Cold)*2.6; ON=normalize(float3(nx.x*.8,1,nx.y*.8)).xzy; RG=clamp(tq.g*.35+.62,.2,1); AO=1; return float3(.013,.009,.008)*(tq.g*.9+.4);""", i, STDO + [('GL', F3)]), STD + [('GL', P.MP_EMISSIVE_COLOR)])
# the same for graphics cards with time to spare: plates of crust with their own grain, cracks that lie deeper than the crust, melt that flows in them. Pictures: ambientCG Lava001, Lava004 (CC0)
FIRE = """struct Fi { float2 h2(float2 i){ uint2 x=uint2(int2(i)+65536)*uint2(1664525u,1013904223u); x.x+=x.y*1664525u; x.y+=x.x*1664525u; x^=x>>16; x.x+=x.y*1664525u; x.y+=x.x*1664525u; x^=x>>16; return float2(x&0xffff)/65535.; }
 float2 c(float2 i,float t){ float2 h=h2(i); return .5+.36*sin(t+6.2832*h); }
 float4 vo(float2 x,float t,out float2 dir){ float2 n=floor(x),f=x-n,mg=0,mr=0; float md=9; [loop] for(int k=0;k<9;k++){ float2 g=float2(k%3-1,k/3-1),r=g+c(n+g,t)-f; float d=dot(r,r); if(d<md){ md=d; mr=r; mg=g; } } float e=9; dir=0; [loop] for(int j=0;j<25;j++){ float2 g=mg+float2(j%5-2,j/5-2),r=g+c(n+g,t)-f,v=r-mr; if(dot(v,v)>1e-5){ float l=dot(.5*(mr+r),normalize(v)); if(l<e){ e=l; dir=normalize(v); } } } return float4(e,sqrt(md),h2(n+mg+17)); }
 float3 col(float h){ h=saturate(h); return float3(.0,.0,.0)+float3(.55,.018,.0012)*smoothstep(.02,.3,h)+float3(2.6,.34,.018)*smoothstep(.25,.6,h)+float3(4.2,1.7,.16)*smoothstep(.55,.85,h)+float3(3.2,2.7,.7)*smoothstep(.82,1.,h); } } F;
"""
if not want or 'lava_hi' in want:
    m = new('M_lava_hi', **{**nan, 'two_sided': False}); i = {'WP': ex(m, 'WorldPosition'), 'VN': ex(m, 'VertexNormalWS'), 'VC': ex(m, 'VertexColor'), 'ME': texo(m, 'T_lava_melt_diff'), 'CA': texo(m, 'T_lava_crust_arm'), 'CN': texo(m, 'T_lava_crust_nor'), **cp(m, 'Cold', 'Dark')}
    done(m, custom(m, LIB + FIRE + """float2 p=P.xz-float2(1200,0); float t=View.GameTime; float2 dx=DDX(p),dy=DDY(p); float fw=max(length(dx),length(dy)); SamplerState S=E.S();
float big=E.gn(float3(p*.085,t*.012)),mid=E.gn(float3(p*.33,t*.02+7)),shore=smoothstep(.45,1,VC.r); float hot=smoothstep(-.18,.42,big+mid*.35); float wd=lerp(.008,.42,pow(hot,2.4))+shore*.12;
float3 V=normalize(View.TranslatedWorldCameraOrigin-(WP+DFHackToFloat(ResolvedView.PreViewTranslation))).xzy;
float2 w=float2(E.gn(float3(p*.27,t*.02)),E.gn(float3(p*.27+31,t*.02)))*1.5+float2(E.gn(float3(p*1.5,3)),E.gn(float3(p*1.5+17,3)))*.2+float2(E.gn(float3(p*5.2,5)),E.gn(float3(p*5.2+9,5)))*.055,dr=float2(t*.045,t*.02),dir; const float K=.46;
float4 v=F.vo((p+w+dr)*K,t*.05,dir); float e=v.x/K,hi=smoothstep(wd*.35,wd*1.5+.05,e); float2 sh=V.xz/max(V.y,.22)*(1-hi)*.17; float2 q=p-sh; v=F.vo((q+w+dr)*K,t*.05,dir); e=v.x/K; float wall=smoothstep(wd*.55,wd*1.2+.03,e);
float an=v.z*6.2832,cs=cos(an),sn=sin(an); float2x2 R=float2x2(cs,sn,-sn,cs); float2 u=mul(R,(q+dr)*.31)+v.zw*7; float2 ux=mul(R,dx)*.31,uy=mul(R,dy)*.31; float3 ca=Texture2DSampleGrad(CA,S,u,ux,uy).rgb,cn=UnpackNormalMap(Texture2DSampleGrad(CN,S,u,ux,uy)).xyz; float2 cg=mul(float2(cn.x,-cn.y),R);
float2 d2; float4 fv=F.vo((q+w*1.5+dr)*1.9+v.zw*3,0,d2); float fe=fv.x/1.9,fresh=smoothstep(.42,1.05,v.w*.75+hot*.6),hair=smoothstep(.022+fw,.0,fe)*saturate(.022/(.022+fw*.7))*smoothstep(-.05,.35,E.gn(float3(q*.8,9))+fresh*.3)*smoothstep(1.1,.15,e);
float2 fl=float2(E.gn(float3(q*.5,t*.05+2)),E.gn(float3(q*.5+13,t*.05+2)))*.8; float a0=frac(t*.09),a1=frac(t*.09+.5); float3 m0=Texture2DSampleGrad(ME,S,q*.27+fl*(a0-.5)*.55,dx*.27,dy*.27).rgb,m1=Texture2DSampleGrad(ME,S,q*.27+.37+fl*(a1-.5)*.55,dx*.27,dy*.27).rgb; float me=dot(lerp(m0,m1,abs(a0*2-1)),float3(.45,.5,.05)); me=smoothstep(.02,.4,me);
float melt=(1-wall),core=smoothstep(wd*.95,wd*.1,e); float heat=melt*(.3+me*.42+core*.24)+wall*max(max(hair*(.34+fresh*.2),ca.b*fresh*.5*(1-ca.r*.5)),exp(-max(e-wd,0)/.09)*.3*(.6+me*.6)); heat+=shore*.1*(.5+me);
float2 z=p-Dark.xy; float dc=cos(Dark.z),ds=sin(Dark.z),al=z.x*ds+z.y*dc,si=z.x*dc-z.y*ds,body=smoothstep(1,.35,length(float2(si/max(al*.1+1.7,.5),al/6.4))),wing=smoothstep(1,.4,length(float2(si/6.6,(al-1.2+abs(si)*.28)/1.5)));
#if LUMEN_CARD_CAPTURE
GL=float3(4.6,1.05,.12)*(1-Cold);
#else
GL=F.col(heat)*(1-max(body,wing)*Dark.w*.93)*(1-Cold)*2.1;
#endif
float bev=smoothstep(wd*2.2+.16,wd*.8,e)*wall; ON=normalize(float3(cg.x*1.3-dir.x*bev*-1.1,1,cg.y*1.3-dir.y*bev*-1.1)).xzy; ON=normalize(lerp(ON,float3(0,0,1),melt*.7)); RG=lerp(clamp(ca.g*.45+.42,.4,.95),.5,melt); AO=lerp(1,.55,bev); return lerp(float3(.0105,.0095,.0095)*(.3+ca.r*1.4)*(.6+v.z*.8),float3(.02,.01,.006),melt);""", i, STDO + [('GL', F3)]), STD + [('GL', P.MP_EMISSIVE_COLOR)])
# the lava of the crater while a sluice stands open (EmberMelt.cpp): heights, speed, crust, heat and where every bit came from are read from the computed liquid
if not want or 'melt' in want:
    any_ = unreal.load_asset('/Engine/EngineMaterials/DefaultNormal'); tob = lambda m, n: ex(m, 'TextureObjectParameter', parameter_name=n, texture=any_, sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    m = new('M_melt', **{**nan, 'two_sided': True, 'used_with_nanite': False, 'blend_mode': unreal.BlendMode.BLEND_MASKED}); uv = ex(m, 'TextureCoordinate'); ta = tob(m, 'TA'); w = custom(m, 'return float3(0,0,Texture2DSampleLevel(TA,Material.Clamp_WorldGroupSettings,UV,0).r*100);', {'UV': uv, 'TA': ta})
    ML.connect_material_property(w, '', P.MP_WORLD_POSITION_OFFSET); i = {'WP': ex(m, 'WorldPosition'), 'VN': ex(m, 'VertexNormalWS'), 'UV': uv, 'TA': ta, 'TB': tob(m, 'TB'), 'ME': texo(m, 'T_lava_melt_diff'), 'CA': texo(m, 'T_lava_crust_arm'), 'CN': texo(m, 'T_lava_crust_nor'), **sp(m, Cell=.1, Size=288, Cut=8, Gain=1, Rough=.42)}
    done(m, custom(m, LIB + FIRE + """SamplerState S=E.S(),C=Material.Clamp_WorldGroupSettings; float t=View.GameTime,o=1/Size; float4 a=Texture2DSampleLevel(TA,C,UV,0),b; { float2 st=UV*Size-.5,i0=floor(st),f=st-i0,w0=(1-f)*(1-f)*(1-f)/6,w1=(4-6*f*f+3*f*f*f)/6,w2=(1+3*f+3*f*f-3*f*f*f)/6,w3=f*f*f/6,g0=w0+w1,g1=w2+w3,h0=(i0-.5+w1/g0)*o,h1=(i0+1.5+w3/g1)*o; b=(Texture2DSampleLevel(TB,C,float2(h0.x,h0.y),0)*g0.x+Texture2DSampleLevel(TB,C,float2(h1.x,h0.y),0)*g1.x)*g0.y+(Texture2DSampleLevel(TB,C,float2(h0.x,h1.y),0)*g0.x+Texture2DSampleLevel(TB,C,float2(h1.x,h1.y),0)*g1.x)*g1.y; } /* smooth between the cells, or the stretched grain shows them */
float hx=Texture2DSampleLevel(TA,C,UV+float2(o,0),0).r-Texture2DSampleLevel(TA,C,UV-float2(o,0),0).r,hz=Texture2DSampleLevel(TA,C,UV+float2(0,o),0).r-Texture2DSampleLevel(TA,C,UV-float2(0,o),0).r; float2 g=float2(hx,hz)/(2*Cell); float3 Ng=normalize(float3(-g.x,1,-g.y)); float steep=smoothstep(1.1,2.6,length(g));
float2 p=P.xz-float2(1200,0),q=p-b.xy,vel=a.ba; float sp=length(vel); float2 dx=DDX(p),dy=DDY(p); float fw=max(length(dx),length(dy));
float big=E.gn(float3(q*.085,1)),cr=b.z; float wd=lerp(1.2,lerp(.02,.34,pow(smoothstep(-.18,.42,big),2.4)),smoothstep(.1,.95,cr));
float2 w=float2(E.gn(float3(q*.27,1)),E.gn(float3(q*.27+31,1)))*1.5+float2(E.gn(float3(q*1.5,3)),E.gn(float3(q*1.5+17,3)))*.2+float2(E.gn(float3(q*5.2,5)),E.gn(float3(q*5.2+9,5)))*.055,dir; const float K=.46; float4 v=F.vo((q+w)*K,0,dir); float e=v.x/K,wall=smoothstep(wd*.55,wd*1.2+.03,e)*(1-steep)*smoothstep(.12,.5,cr+v.w*.25);
float an=v.z*6.2832,cs=cos(an),sn=sin(an); float2x2 R=float2x2(cs,sn,-sn,cs); float2 u=mul(R,q*.31)+v.zw*7,ux=mul(R,dx)*.31,uy=mul(R,dy)*.31; float3 ca=Texture2DSampleGrad(CA,S,u,ux,uy).rgb,cn=UnpackNormalMap(Texture2DSampleGrad(CN,S,u,ux,uy)).xyz; float2 cg=mul(float2(cn.x,-cn.y),R);
float f0=frac(t*.8),f1=frac(t*.8+.5),l=abs(f0*2-1); float2 fl=vel/max(1,sp*.28)*1.25; float3 lum=float3(.45,.5,.05); float2 m0=p-fl*(f0-.5),m1=p-fl*(f1-.5)+3.7; /* the grain of the melt is drawn along its way */
float me=lerp(dot(Texture2DSampleGrad(ME,S,m0*.23,dx*.23,dy*.23).rgb,lum),dot(Texture2DSampleGrad(ME,S,m1*.23,dx*.23,dy*.23).rgb,lum),l),mf=lerp(dot(Texture2DSampleGrad(ME,S,m0*.71,dx*.71,dy*.71).rgb,lum),dot(Texture2DSampleGrad(ME,S,m1*.71,dx*.71,dy*.71).rgb,lum),l); me=smoothstep(.02,.4,me*.65+mf*.35);
float2 al=vel/max(sp,.01),ac=float2(-al.y,al.x); float st0=E.gn(float3(dot(m0,ac)*3.1,dot(m0,al)*.55,2)),st1=E.gn(float3(dot(m1,ac)*3.1,dot(m1,al)*.55,2)),streak=lerp(st0,st1,l)*smoothstep(.5,2.5,sp);
float skin=smoothstep(.05,.45,lerp(E.gn(float3(m0*1.3,t*.1)),E.gn(float3(m1*1.3,t*.1)),l)+streak*.7+(cr-.35)*.9); /* dark skin that tears on the melt */
float heat=.31+me*.2+streak*.18-skin*.42+smoothstep(1.5,7,sp)*.12+E.gn(float3(q*.35,4))*.12; float2 sd=normalize(float2(-g.y,g.x)+1e-4); float ac2=dot(p,sd); /* where it pours down */ float l0=dot(Texture2DSampleGrad(ME,S,float2(P.y*.09+t*.55,ac2*.5),float2(DDX(P.y)*.09,0),float2(DDY(P.y)*.09,0)).rgb,lum),l1=E.gn(float3(ac2*4.2,P.y*.5+t*3.1,3)),l2=E.gn(float3(ac2*1.4,P.y*.35+t*2.2,8)); float pour=.3+smoothstep(.03,.42,l0)*.2+l1*.28+l2*.25; heat=lerp(heat,pour,steep);
heat=lerp(heat,max(smoothstep(wd*2.2,wd*.9,e)*.42,ca.b*.1),wall); heat+=exp(-max(e-wd,0)/.09)*.22*wall; heat*=lerp(.42,1,b.w); float thin=smoothstep(.0,.05,a.g); heat*=lerp(.62,1,thin);
GL=F.col(heat)*2.1*Gain; float tear=E.gn(float3(ac2*3,P.y*.7+t*2.6,5))*.5+.5; OP=(a.g>.006+.02*(E.gn(float3(p*4,1))*.5+.5)*(1-steep)+steep*tear*.03&&length(g)<Cut)?1:0; /* no needles where one cell stands on a pillar and the next at its foot */
float3 n=normalize(Ng+float3(cg.x,0,cg.y)*1.2*wall+float3(-dir.x,0,-dir.y)*-.9*smoothstep(wd*2.2+.16,wd*.8,e)*wall+float3(E.gn(float3(m0*2.2,7)),0,E.gn(float3(m0*2.2+9,7)))*.25*(1-wall)); ON=n.xzy; RG=lerp(Rough,clamp(ca.g*.45+.42,.4,.95),wall); AO=1;
return lerp(float3(.02,.01,.006),float3(.0105,.0095,.0095)*(.3+ca.r*1.4)*(.6+v.z*.8),wall);""", i, STDO + [('GL', F3), ('OP', F1)]), STD + [('GL', P.MP_EMISSIVE_COLOR), ('OP', P.MP_OPACITY_MASK)])
if not want or 'slab' in want: # a plate that broke off the crust; VC.r: how near its broken side
    m = new('M_slab', **{**nan, 'two_sided': True, 'used_with_nanite': False}); i = {'WP': ex(m, 'WorldPosition'), 'VN': ex(m, 'VertexNormalWS'), 'VC': ex(m, 'VertexColor'), 'UV': ex(m, 'TextureCoordinate'), 'CA': texo(m, 'T_lava_crust_arm'), 'CN': texo(m, 'T_lava_crust_nor')}
    done(m, custom(m, LIB + FIRE + """float2 u=UV*.45+frac(WP.z*0)+.37; float3 ca=Texture2DSample(CA,E.S(),u).rgb,cn=UnpackNormalMap(Texture2DSample(CN,E.S(),u)).xyz; float e=VC.r,k=E.gn(float3(UV*5,1))*.5+E.gn(float3(UV*13,4))*.25; GL=F.col(smoothstep(.35,1,e+k*.35)*.5+ca.b*.06)*1.6; ON=normalize(N+float3(cn.x,0,-cn.y)*.9).xzy; RG=clamp(ca.g*.45+.42,.4,.95); AO=1; return float3(.0105,.0095,.0095)*(.35+ca.r*1.5);""", i, STDO + [('GL', F3)]), STD + [('GL', P.MP_EMISSIVE_COLOR)])
if not want or 'gob' in want: # a clot of it in the air: white-hot inside, a skin that darkens as it cools
    m = new('M_gob', **{**nan, 'two_sided': False, 'used_with_nanite': False}); kh = ex(m, 'PerInstanceCustomData', data_index=0, const_default_value=1); ks = ex(m, 'PerInstanceCustomData', data_index=1, const_default_value=0); L = ex(m, 'LocalPosition')
    w = custom(m, 'float3 q=L*.05+Sd*3.1; return VN*(sin(q.x*1.9+q.z)+sin(q.y*1.3+q.x*2.3)+sin(q.z*2.1-q.y))*1.1;', {'L': L, 'VN': ex(m, 'VertexNormalWS'), 'Sd': ks}); ML.connect_material_property(w, '', P.MP_WORLD_POSITION_OFFSET)
    vi = lambda e: (lambda v: (ML.connect_material_expressions(e, '', v, ''), v)[1])(ex(m, 'VertexInterpolator')); i = {'WP': ex(m, 'WorldPosition'), 'VN': ex(m, 'VertexNormalWS'), 'Ht': vi(kh), 'Sd': vi(ks), 'CV': ex(m, 'CameraVectorWS')}
    done(m, custom(m, LIB + FIRE + """float f=saturate(dot(VN,CV)),k=E.gn(float3(P*9+Sd*3)); GL=F.col(saturate(Ht*(.36+f*.3)+k*.3-.05))*1.9; ON=N.xzy; RG=.5; AO=1; return float3(.02,.01,.006);""", i, STDO + [('GL', F3)]), STD + [('GL', P.MP_EMISSIVE_COLOR)])
if not want or 'lavafall_hi' in want:
    m = new('M_lavafall_hi', **{**nan, 'blend_mode': unreal.BlendMode.BLEND_MASKED}); i = {'WP': ex(m, 'WorldPosition'), 'VN': ex(m, 'VertexNormalWS'), 'VC': ex(m, 'VertexColor'), 'ME': texo(m, 'T_lava_melt_diff'), 'CA': texo(m, 'T_lava_crust_arm'), **cp(m, 'Cold')}
    done(m, custom(m, LIB + FIRE + """float t=View.GameTime,u=VC.r-.5,e=abs(u)*2,x=u*VC.g*2,y=P.y; float id=floor(P.x*.13)+floor(P.z*.17)*3; float sway=E.gn(float3(id,y*.32+t*.55,t*.08))*.35; float2 a=float2(y*.07+t*.17,(x+sway*.5)*.55+id*.37),b=float2(y*.13+t*.29,(x+sway)*1.15+id*.71); float l0=dot(E.tx(ME,a),float3(.45,.5,.05)),l1=dot(E.tx(ME,b),float3(.45,.5,.05)); float st=smoothstep(.03,.42,l0)*.6+smoothstep(.03,.42,l1)*.4;
float3 c0=E.tx(CA,float2(y*.12+t*.21,(x+sway*.5)*.7+id*.2)); float raft=smoothstep(.5,.72,c0.r+E.gn(float3(x*1.6,y*.7+t*1.05,id))*.5)*smoothstep(.95,.3,st),way=E.gn(float3(sign(u)*3+id,y*.5+t*1.2,21))+E.gn(float3(sign(u)*5+id,y*1.6+t*3.2,4))*.22; float rag=e+way*.34+(st-.5)*.08;
float h=lerp(.82,.36,smoothstep(.0,.95,rag))*(.2+st*.85)-raft*.34; 
#if LUMEN_CARD_CAPTURE
GL=float3(4.6,1.05,.12)*(1-Cold); OP=1;
#else
GL=F.col(max(h,.14))*(1-Cold)*.8; OP=rag<.88?1:0;
#endif
float3 sd=normalize(cross(float3(0,1,0),N)); ON=normalize(N+sd*u*1.5+float3(0,(st-.5)*.7,0)).xzy; RG=.45+raft*.35; AO=1; return float3(.03,.018,.014);""", i, STDO + [('GL', F3), ('OP', F1)]), STD + [('GL', P.MP_EMISSIVE_COLOR), ('OP', P.MP_OPACITY_MASK)])
if not want or 'lavafall' in want: # VC.r: across, VC.g: half its width in metres
    m = new('M_lavafall', **{**nan, 'blend_mode': unreal.BlendMode.BLEND_MASKED}); i = {'WP': ex(m, 'WorldPosition'), 'VN': ex(m, 'VertexNormalWS'), 'VC': ex(m, 'VertexColor'), **cp(m, 'Cold')}
    done(m, custom(m, LIB + HEAT + """float t=View.GameTime,u=VC.r-.5,e=abs(u)*2; float2 p=float2(u*VC.g*2*1.9,P.y); float n=E.noise(float3(p.x*1.5,p.y*.34+t*.5,t*.05))*1.25,k=E.noise(float3(p.x*4.4,p.y*.8+t*1.15,5))*1.25; float h=smoothstep(-.6,.8,n+k*.55+.12),skin=smoothstep(.08,.5,E.noise(float3(p.x*2.1,p.y*.95+t*.85,11))*1.25+k*.25),way=E.noise(float3(sign(p.x)*3,p.y*.5+t*.42,21))*1.25;
GL=H.h(clamp(h*(e*e*-.55+1)*.58+.05-skin*.22-smoothstep(.7,1,e+k*.2)*.12,.13,.6))*(1-Cold)*2.6; OP=(e+k*.2+way*.34<.86)?1:0; ON=N.xzy; RG=.7; AO=1; return float3(.03,.02,.018);""", i, STDO + [('GL', F3), ('OP', F1)]), STD + [('GL', P.MP_EMISSIVE_COLOR), ('OP', P.MP_OPACITY_MASK)])
thing('crust', HEAT + """float3 w=E.w3(N),q=P*.3; float3 d=E.tri(SD,q,w),a=E.tri(SA,q,w); float k=abs(E.noise(P*1.5)*1.25+E.noise(P*4)*.38),e=VC.r; gl=H.h(max(smoothstep(.16,.02,k)*(Hot*.6+.24)*(e*.8+.25),e*e*(Hot*.4+.34)))*2.4; c=dot(d,.33)*float3(.3,.27,.26); n=E.triN(SN,q,w,N); r=a.g; ao=a.r;
""", {'S': 'strata'}, par=lambda m, i: sp(m, Hot=.3), glow=True)
thing('egg', HEAT + """float t=View.GameTime,k=E.noise(P*5)*1.25,cr=abs(E.noise(P*2.6+k*.25)*1.25),in_=E.noise(float3(P.x*1.8,P.y*1.8-t*.35,P.z*1.8+t*.2))*1.25; c=float3(.028,.024,.026)*(k*.4+1); r=clamp(k*.2+.26,.1,1); gl=H.h(smoothstep(.09,.01,cr)*.42*Lit+smoothstep(.05,.7,in_)*Lit*.3)*2.4;
""", par=lambda m, i: sp(m, Lit=.3), glow=True)
thing('bone', 'float k=smoothstep(-.3,.6,E.noise(P*3)*1.25); c=lerp(float3(.075,.06,.045),float3(.014,.012,.01),k); r=.85;\n')
thing('hotiron', HEAT + 'c=float3(.06,.055,.055); me=.5; r=.6; gl=H.h(Hot*(E.noise(P*6)*.22+.7))*2.4;\n', par=lambda m, i: sp(m, Hot=0), glow=True)
thing('pit', 'float2 p=P.xz; float k=length(p),q=E.noise(float3(p*1.6,View.GameTime*.4))*1.25; gl=lerp(float3(.004,.004,.005),float3(.8,.16,.02),pow(smoothstep(.95,.1,k+q*.35),1.6)*(1-Cold))*2.4; r=1; c=.005;\n', par=lambda m, i: cp(m, 'Cold'), glow=True)
thing('black', 'c=0; r=1; n=N;\n')
for name, fire in (('steam', 0), ('fire', 1)): # a strip that shows its broad side, u along it, v across; L length, Wd half width in metres. The mesh is as wide as the widest end
    if want and name not in want: continue
    m = new('M_plume_' + name, shading_model=unreal.MaterialShadingModel.MSM_UNLIT, blend_mode=unreal.BlendMode.BLEND_ALPHA_COMPOSITE, two_sided=True); i = {'UV': ex(m, 'TextureCoordinate'), 'SD': ex(m, 'SceneDepth'), 'PD': ex(m, 'PixelDepth'), 'WP': ex(m, 'WorldPosition'), 'VN': ex(m, 'VertexNormalWS'), **sp(m, K=0, Seed=0, L=6, Wd=1)}
    i['Sh'] = texo(m, 'T_fire_sheet' if fire else 'T_smoke_thick'); w = 2.2; N_ = 18 if fire else 16 # puffs that leave the mouth one after another, grow, turn and fade; each one of the sixteen pictures of the sheet
    done(m, custom(m, LIB + f"""float2 q=float2((UV.y*2-1)*{w}*Wd,UV.x*L); float so=saturate((SD-PD)/{90 if fire else 160})*saturate((PD-40)/160)*smoothstep(1,.72,abs(UV.y*2-1))*smoothstep(1,.6,UV.x+(E.gn(float3(q.x*1.1/Wd,q.y*.9-View.GameTime*1.4,Seed))*.5+E.gn(float3(q.x*2.7/Wd,q.y*2.1-View.GameTime*2.3,Seed+9))*.25)*.34) /* no puff may reach the rim of the strip: its end is torn, never a line */, tm=View.GameTime*{1.9 if fire else .62}+Seed*3.17; float2 gx=DDX(q),gy=DDY(q); float3 col=0; float al=0;
for(int i=0;i<{N_};i++){{ float u=tm+i/{N_}.0, ph=frac(u), id=floor(u)*{N_}+i; float3 h=float3(E.h1(float3(id,3.1,Seed)),E.h1(float3(id,7.7,Seed)),E.h1(float3(id,1.3,Seed+5))); float R=Wd*lerp({'.30,1.25,pow(ph,.75)' if fire else '.55,1.45,pow(ph,.7)'})*(.8+h.z*.4); float2 c=float2((h.x-.5)*R*{'.7' if fire else '.9'},ph*L*.95);
 float2 p=(q-c)/(R*1.5); if(dot(p,p)>1) continue; float an=h.y*6.283+(h.x-.5)*ph*{'5' if fire else '2.4'},sn,cs; sincos(an,sn,cs); float f=.5/4/(R*1.5); float2 v=float2(p.x*cs-p.y*sn,p.x*sn+p.y*cs); float cl=floor(h.x*15.99); float2 g=(float2(fmod(cl,4),floor(cl/4))+clamp(v*.5+.5,.01,.99))/4; float3 s=Texture2DSampleGrad(Sh,E.S(),g,float2(gx.x*cs-gx.y*sn,gx.x*sn+gx.y*cs)*f,float2(gy.x*cs-gy.y*sn,gy.x*sn+gy.y*cs)*f).rgb; float fd=smoothstep(0,.05,ph)*smoothstep(1,{'.55' if fire else '.35'},ph);
""" + ("""float lu=max(s.r,.0); s=max(s-(1-fd)*.35,0)*fd; float a=saturate(lu*1.6)*fd*.55; col=col*(1-a*.9)+s*lerp(float3(2.6,2.2,2.0),float3(2.4,1.7,1.4),ph); al=al*(1-a)+a; }
float y=UV.x,x=abs(UV.y*2-1)*2.2/lerp(.25,1.1,y); float co=smoothstep(1,.1,x+E.gn(float3(q.x*2.2,q.y*1.3-tm*4,tm))*.5)*smoothstep(1,.35,y)*smoothstep(0,.03,y); col+=co*lerp(float3(1.5,.55,.1),float3(.35,.07,.01),y); OP=saturate(al*K*so); return col*K*so;""" if fire else
"""float lu=dot(s,.333), a=saturate(lu*4.5-.03)*fd*.62; col=col*(1-a)+lerp(float3(1.25,.62,.36),float3(.62,.66,.74),smoothstep(0,.4,ph))*(.1+lu*1.5)*.34*a; al=al*(1-a)+a; }
OP=saturate(al*K*so); return col*K*so;"""), i, [('OP', F1)]), [('return', P.MP_EMISSIVE_COLOR), ('OP', P.MP_OPACITY)])
if not want or 'scorch' in want: # a black line on the floor, where the flame goes
    m = new('M_scorch', blend_mode=unreal.BlendMode.BLEND_TRANSLUCENT); i = {'UV': ex(m, 'TextureCoordinate'), 'WP': ex(m, 'WorldPosition'), 'VN': ex(m, 'VertexNormalWS')}
    done(m, custom(m, LIB + 'float2 e=abs(UV-.5)*2; float q=E.noise(P*3)*.35+E.noise(P*9)*.2; OP=.72*smoothstep(1,.45,e.y+q)*smoothstep(1,.86,e.x+q*.3); return float3(.006,.005,.005);', i, [('OP', F1)]), [('return', P.MP_BASE_COLOR), ('OP', P.MP_OPACITY)])

# ---------------------------------------------------------------- the liner Haemuri. How many parts of her are awake, night or morning, lamps that fail: MPC_Cruise
MPS = None
def mps():
    global MPS
    if MPS: return MPS
    q = D + '/MPC_Cruise'
    if not EL.does_asset_exist(q):
        c = AT.create_asset('MPC_Cruise', D, unreal.MaterialParameterCollection, unreal.MaterialParameterCollectionFactoryNew()); L = []
        for n, v in (('Power', 0), ('Dawn', 0), ('Flick', 1)): e = unreal.CollectionScalarParameter(); e.set_editor_property('parameter_name', n); e.set_editor_property('default_value', v); L.append(e)
        c.set_editor_property('scalar_parameters', L); EL.save_asset(q)
    MPS = unreal.load_asset(q); return MPS
def cs(m, *names): return {n: ex(m, 'CollectionParameter', collection=mps(), parameter_name=n) for n in names}
lin = lambda h: tuple(round(((v / 12.92) if v <= .04045 else ((v + .055) / 1.055) ** 2.4), 4) for v in (int(h[i:i + 2], 16) / 255 for i in (1, 3, 5)))
PAL = [lin(c) for c in '#7fb0c2 #f3f4f0 #cbbfab #d9cbb0 #d8a23f #b98c5e #ef7430 #8f999f #33566a #c9695a #e2b63c #ece3d4 #3f7f8f #a9b0b1 #6d4c4f #5d8f83 #4f7a70 #12304a #8a3a33 #37b4c6 #b98b3e #5f8c4c #2e9aa8 #6e5440'.split()]
SHIP = [(0, .4), (0, .4), (2, .42), (3, .9), (4, .42), (1, .5), (0, .5), (0, .2), (3, 1.4), (0, .4), (0, .2), (0, .2), (5, .4)]; SHSET = ['wallpaint', 'peel', 'deck', 'carpet', 'marble', 'strata']
# p: metres of the ship; N; Y0: height in the world; id, pal, part (0..1), ao
SHIPC = '''static const float2 SK[13]={''' + ','.join(f'float2({a},{b})' for a, b in SHIP) + '''}; static const float3 PA[24]={''' + ','.join('float3(%s,%s,%s)' % c for c in PAL) + '''};
int id=clamp(int(VC.r*12.75+.5),0,12),pal=clamp(int(Al*31.875+.5),0,23); if(N.y<-.5&&id>1&&id<5) id=9; /* under a deck it is painted */ float part=VC.b,ao0=VC.g; float2 K_=SK[id]; float3 C_=PA[pal]; int L_=int(K_.x+.5); float3 aN=abs(N); bool bY=aN.y>.6,bX=aN.x>aN.z; float3 q3=p*K_.y; float2 uu=bY?q3.xz:bX?q3.zy:q3.xy,dx_=DDX(uu),dy_=DDY(uu); float3 d=.5,tn=float3(0,0,1),pd,pn; SamplerState S_=E.S(); uu.y=bY?uu.y:-uu.y; dx_.y=bY?dx_.y:-dx_.y; dy_.y=bY?dy_.y:-dy_.y;
''' + ''.join(f'[branch] if(L_=={i}){{ d=Texture2DSampleGrad(T{i}D,S_,uu,dx_,dy_).rgb; tn=UnpackNormalMap(Texture2DSampleGrad(T{i}N,S_,uu,dx_,dy_)).xyz; }}\n' for i in range(6)) + '''float kp=.37/K_.y; pd=Texture2DSampleGrad(T1D,S_,uu*kp,dx_*kp,dy_*kp).rgb; pn=UnpackNormalMap(Texture2DSampleGrad(T1N,S_,uu*kp,dx_*kp,dy_*kp)).xyz;
#define IS(k) (id==k?1.0:0.0)
float up=N.y,wall=smoothstep(.75,.3,abs(up)),flo=smoothstep(.6,.9,up),lum=dot(d,float3(.3,.5,.2)),n1=E.gn(p*.23),n2=E.gn(p*float3(.9,.2,.9)+7),n3=E.gn(p*2.1);
float teak=IS(2),cloth=IS(3)+IS(8),glass=IS(7),gold=IS(6),steel=IS(0)+IS(5),fine=IS(1)+IS(9); static const float AV[6]={.37,.07,.06,.05,.36,.2}; float rel=L_==1?.35:L_==3?.8:1; c=C_*.6*lerp(1,clamp(lum/AV[L_],.3,1.9),rel); if(id==2) c=lerp(d*1.15,c,.35); if(id==4) c=lerp(c,d*.8,.45);
float bare=smoothstep(.012,.07,pd.r-pd.b),amt=smoothstep(.05,.6,n1*.8+n2*.7+(1-ao0)*.5-IS(0)*.28-fine*.3)*(steel+fine*.8+gold*.25)*(1-glass); float peel=bare*amt; float3 rusty=pd*float3(1.35,1.15,1); // paint gone, rust under it
float hs=frac((p.y+7.2)/3.6)*3.6,wood=step(hs,.96)*step(7,p.y)*step(p.y,21)*IS(1)*wall,rail=step(.9,hs)*wood; float along=bX?p.z:p.x,pu=frac(along/.9),pan=max(smoothstep(.045,.03,abs(pu-.5)*-1+.5),0),pf=max(abs(pu-.5)*.9,abs(hs-.46)*1.12); float gr=smoothstep(.36,.35,pf)*smoothstep(.33,.34,pf); // wainscot of a grand hotel
[branch] if(wood>.5){ float2 wu=float2(hs*.42,along*.42)+floor(along/.9)*.37; float3 wd=Texture2DSampleGrad(T2D,S_,wu.yx*float2(1,.35),dx_,dy_).rgb; c=lerp(wd*float3(.55,.5,.5),float3(.1,.035,.02),.35)*(1-gr*.6)*(1-pan*.5); c=lerp(c,float3(.45,.29,.1),rail); tn=lerp(tn,float3(0,0,1),.7); gold=max(gold,rail); peel*=.25; }
float joint=IS(1)*wall*(1-wood)*smoothstep(.008,.003,abs(frac(along/1.8)-.5)*1.8),weld=max(smoothstep(.018,.006,abs(frac(p.x/6)-.5)*6),smoothstep(.02,.008,abs(frac(p.y/2.9)-.5)*2.9))*IS(0)*wall; c*=1-max(joint*.55,weld*.35);
c=lerp(c,rusty,peel); float streak=smoothstep(.1,.7,E.gn(float3(p.x*2.3,p.y*.16,p.z*2.3))+n2*.4)*wall*(1-glass)*(1-wood*.6); c=lerp(c,c*float3(.5,.4,.3),streak*(steel*.8+fine*.45)*.8); c*=lerp(1,.6,smoothstep(-.1,.6,n1+n3*.3)*(1-glass)*(flo*.6+.4)); c=lerp(c,float3(.035,.05,.032),smoothstep(8,-4,Y0+n1*5)*smoothstep(0,.7,n2+n3*.4)*.5);
float wet=smoothstep(.12,.4,n1+n3*.1)*flo*(1-cloth); c*=lerp(.5,1,smoothstep(0,.5,ao0+.25))*(1-wet*.38); c=lerp(c,float3(.012,.02,.026),glass); if(id==11) c=float3(.01,.03,.036); c=max(c,0);
float2 t2=lerp(tn.xy*(id==0||fine>0?.8:id==3?1.3:1),pn.xy*1.2,peel); t2.y+=(joint+weld)*.0; float3 nn=normalize(N+(bY?float3(t2.x,0,t2.y):bX?float3(0,t2.y,t2.x):float3(t2.x,t2.y,0))); n=normalize(lerp(nn,N,max(glass,wet*.85)));
me=(gold*.85+IS(5)*.25)*(1-peel); r=lerp(.52,.8,1-saturate(lum/AV[L_]*.6)); r=lerp(r,.42,wood); r=lerp(r,.88,max(peel,cloth)); r=lerp(r,.34,gold*(1-peel)); r=lerp(r,.1,max(glass,wet*.85)); ao=lerp(.6,1,ao0);
'''
# windows: frame and bars, behind them a room with a picture of its far wall and drawn curtains, or, seen from within, the night over the sea
PANE = '''if(id==7){ float3 C0=Cam.xzy/100-float3(2400,0,0),v=normalize(p-C0); float az=abs(p.z),s=p.z<0?-1:1,bar=0,fr=0,dirt=saturate(bare*smoothstep(0,.6,n1+n2*.5)*.7+smoothstep(.2,.8,n3*.5+n1)*.25); int ty=0; bool lift=az<3.4&&p.x>19.8&&p.x<23.6; /* the two glass shafts of the hall: no rooms behind them */ float W=2.2,X0=0,y0=0,H=3,g0=0,g1=2.6,gw=1.1,hx=2,hy=1,seed=0; float3 far=0; float along=lift?atan2(p.z-s*1.7,p.x-21.7)*1.3:aN.z>.6?p.x:aN.x>.6?p.z:atan2(p.z-s*1.7,p.x-21.7)*1.3;
 if(aN.z>.6&&az<9){ ty=1; W=3; X0=-115.5; y0=10.8+3.6*floor((p.y-10.8)/3.6); H=3.5; g0=.35; g1=2.55; gw=1.4; hx=2; hy=1; }
 else if(aN.z>.6&&az>18.8&&az<19.35&&p.y<21){ ty=2; W=6; X0=-123; y0=14.4; H=6.9; bool lo=p.y<17.6; g0=lo?.8:4.2; g1=lo?2.6:6.1; gw=2.6; hx=4; hy=1; }
 else if(aN.z>.6&&az>23&&p.y<14){ ty=3; W=12; X0=-111; y0=3.4; H=10.5; g0=1.5; g1=10.3; gw=5.8; hx=8; hy=6; }
 else if(aN.z>.6&&p.y>21.5&&az<23){ ty=4; W=3; X0=-127.5; y0=21.6+3*floor((p.y-21.6)/3); H=2.75; g0=.02; g1=2.3; gw=1.3; hx=2; hy=1; }
 else if(aN.z>.6&&p.y>21.5) ty=5;
 if(lift) ty=0; float cu=(along-X0)/W+.5,ci=floor(cu),u=(cu-ci-.5)*W,y=p.y-y0; seed=E.h1(float3(ci,y0*3,s*7+ty)); float sd2=frac(seed*17.3),sd3=frac(seed*41.7);
 if(ty>0&&ty<5){ float ex=gw-abs(u),ey=min(y-g0,g1-y); fr=smoothstep(.075,.065,min(ex,ey)); float bx=abs(frac((u+gw)/(2*gw)*hx+.5)-.5)*2*gw/hx,by=abs(frac((y-g0)/(g1-g0)*hy+.5)-.5)*(g1-g0)/hy; bar=max(fr,max(hx>1?smoothstep(.03,.022,bx):0,hy>1?smoothstep(.03,.022,by):0)); if(ty==1) bar=max(bar,smoothstep(.03,.022,abs(y-2.0))); }
 else if(lift){ float fu=abs(frac(along/1.02)-.5)*1.02,fy=abs(frac((p.y-7.2)/3.6)-.5)*3.6; bar=max(smoothstep(.05,.04,fu),smoothstep(.09,.08,fy)); }
 else if(ty==0){ float fu=abs(frac(along/2.2)-.5)*2.2; bar=smoothstep(.04,.03,fu); }
 float inside=(ty==1)?0:(abs(C0.z)<az&&aN.z>.6)?1:0; float day=Dawn;
 if(ty==5){ c=lerp(float3(.1,.15,.16),float3(.3,.32,.3),dirt); r=.16; GL=0; }
 else { float3 sky=lerp(float3(.028,.046,.085),float3(.075,.1,.145),smoothstep(.45,0,abs(v.y)))*(1+E.gn(v*float3(5,14,5))*.5),sea=lerp(float3(.03,.05,.09),float3(.004,.011,.03),smoothstep(0,-.25,v.y))*(1+E.gn(float3(p.x*.4,v.y*60,3))*.3); far=lerp(sea,sky,smoothstep(-.004,.004,v.y))*2.2; far=lerp(far,far*float3(4,3,2.4),day);
  if(inside<.5&&ty>0&&ty!=3){ float D=ty==1?2.6:ty==4?3.6:4.5; float3 e=float3(u,y,0),dd=float3(v.x,v.y,max(abs(v.z),.02)); float tz=D/dd.z,tx=((dd.x>0?W*.5:-W*.5)-e.x)/(abs(dd.x)<1e-4?1e-4:dd.x),tyy=((dd.y>0?H:0)-e.y)/(abs(dd.y)<1e-4?1e-4:dd.y),tt=min(tz,min(tx,tyy)); float3 h=e+dd*tt; float2 cell=float2(step(.5,sd2),step(.5,sd3)),ru; float k=1; float vv=1-saturate(h.y/H);
   if(tt==tz) ru=float2(h.x/W+.5,vv); else if(tt==tx){ ru=float2(dd.x>0?.95-.4*(h.z/D):.05+.4*(h.z/D),vv); k=.55; } else { ru=float2(h.x/W+.5,dd.y>0?.02+.05*(h.z/D):.98-.05*(h.z/D)); k=.55; }
   if(ty==2) cell=float2(sd2>.5,1); if(ty==4) cell=float2(sd2>.5,0); ru=(clamp(ru,.015,.985)+cell)*.5; float3 rm=ty==1?Texture2DSampleLevel(Shops,S_,ru,1).rgb:Texture2DSampleLevel(Rooms,S_,ru,1).rgb; float lit=ty==1?(seed<.72?1:.12):ty==2?(seed<.6?1:.1):(seed<.3?1:.05); far=rm*k*lit*lerp(1,.65,h.z/D)*1.5*lerp(.35,1,step(1.5,Power+1))*lerp(1,Flick,step(.93,seed));
   if(ty==4){ float cov=sd3*1.15,ed=(gw-abs(u))/gw; float cur=step(ed,cov); float fold=sin(u*34+seed*9)*.5+.5; far=lerp(far,lerp(float3(.09,.06,.045),float3(.3,.22,.15),fold)*(lit*.5+.06),cur); } }
  else if(ty==0) far=float3(.02,.032,.045);
  if(lift) far=float3(.0010,.0017,.0021); GL=far*(1-dirt*.8)*(1-bar); c=lerp(c,float3(.12,.11,.095),dirt); r=lerp(.05,.5,dirt); }
 c=lerp(c,lerp(float3(.5,.48,.44),rusty,peel*.0+saturate(bare*smoothstep(-.1,.5,n1))),bar); r=lerp(r,.45,bar); me=bar*.2; n=N; if(lift){ c=lerp(lerp(float3(.022,.032,.034),float3(.12,.11,.095),dirt*.7),float3(.5,.33,.13)*(1-saturate(bare*.8)*.5),bar); r=lerp(lerp(.16,.6,dirt),.3,bar); me=lerp(0,.95,bar); if(dot(n,v)>0) n=-n; ao*=.5; } }
'''
def shipin(m): return {**{f'T{i}{q[0].upper()}': texo(m, f'T_{s}_{q}') for i, s in enumerate(SHSET) for q in ('diff', 'nor')}}
if not want or 'cruise' in want:
    m = new('M_cruise', **{**nan, 'two_sided': True}); vc = ex(m, 'VertexColor'); i = {'WP': ex(m, 'WorldPosition'), 'VN': ex(m, 'VertexNormalWS'), 'VC': vc, 'Al': (vc, 'A'), **shipin(m), **cs(m, 'Power', 'Flick', 'Dawn'), 'Cam': ex(m, 'CameraPositionWS'), 'Shops': texo(m, 'T_ship_shops'), 'Rooms': texo(m, 'T_ship_rooms')}
    done(m, custom(m, LIB + 'float3 p=P-float3(2400,0,0); float Y0=P.y,r,ao,me; float3 c,n;\n' + SHIPC + '''GL=0; if(id==10){ float zone=p.y>21?3:(p.x<15||(p.x>61&&p.x<99&&p.y>6.5))?1:2,on=step(zone,Power+.5),alive=step(part,.56),bad=step(part,.1),red=step(.9,part); GL=smoothstep(.2,-.4,up)*lerp(float3(2.4,.22,.1)*red,float3(4.6,3.5,2.3)*alive*lerp(1,Flick,bad),on)*3; }

''' + PANE + '''{ float zn=p.y>21?3:(p.x<15||(p.x>61&&p.x<99&&p.y>6.5))?1:2; GL+=(id==7?0:1)*c*ao*lerp(float3(.075,.05,.06),float3(.085,.072,.06),step(zn,Power+.5))*(.7+.3*up)*smoothstep(42.4,41,p.y); } /* what the eye finds in the dark */
ON=n.xzy; RG=clamp(r,.06,1); AO=ao; ME=me; return c;''', i, STDO + [('ME', F1), ('GL', F3)]), STD + [('ME', P.MP_METALLIC), ('GL', P.MP_EMISSIVE_COLOR)])
thing('cruise_loose', 'float3 p=P; float Y0=12;\n' + SHIPC, par=lambda m, i: {'Al': (i['VC'], 'A'), **shipin(m)})
thing('shutter', 'float a=E.noise(P*float3(1.4,.5,1.4))*1.25,b=E.noise(P*5)*1.25,k=smoothstep(.05,.5,a+b*.25),h=step(.5,frac((P.x+P.y+P.z)*1.6)),lo=step(P.y,.42)*step(.1,P.y); c=lerp(lerp(float3(.22,.235,.24),lerp(.03,float3(.5,.33,.05),h),lo),float3(.17,.065,.025),k*.75); me=.3; r=k*.3+.5;\n')
thing('bulb', 'c=float3(.2,.19,.17); r=.3; gl=(Col<.5?float3(5,3.7,2.2):Col<1.5?float3(4.2,.3,.12):float3(.5,3.6,1.1))*Hot*3;\n', par=lambda m, i: sp(m, Hot=1, Col=0), glow=True)
if not want or 'nightsea' in want: # black water at night, warm in the morning; foam on its crests near the eye
    m = new('M_nightsea', tangent_space_normal=False); i = {'WP': ex(m, 'WorldPosition'), 'VN': ex(m, 'VertexNormalWS'), 'Cam': ex(m, 'CameraPositionWS'), 'Tn': texo(m, 'T_beach_nor')}
    done(m, custom(m, LIB + '''float2 q=P.xz-float2(2400,0); float t=View.GameTime,ds=length(WP-Cam)/100,fade=smoothstep(500,30,ds);
#define DN(s,a,b) (E.nm(Tn,q*s+t*float2(a,b)).xy)
float2 k=(DN(.021,.004,.003)*1.2+DN(.09,-.011,.014)+DN(.27,.02,-.016))*lerp(.12,.42,fade); float f=smoothstep(.42,.75,E.noise(float3(q*.12,t*.12))*1.25+E.noise(float3(q*.7,t*.3))*.56)*fade; ON=normalize(float3(k.x,1,k.y)).xzy; RG=lerp(.16,.8,f); AO=1; return lerp(float3(.004,.011,.016),float3(.2,.22,.23),f*.4);''', i, STDO), STD)
if not want or 'puddle' in want: # Live 0..1.6: how close the blow is
    m = new('M_puddle', **{**nan, 'two_sided': False, 'blend_mode': unreal.BlendMode.BLEND_MASKED}); i = {'WP': ex(m, 'WorldPosition'), 'VN': ex(m, 'VertexNormalWS'), 'OP_': ex(m, 'ObjectPositionWS'), 'Tn': texo(m, 'T_beach_nor'), **sp(m, Live=0, Rad=2)}
    done(m, custom(m, LIB + '''float2 q=(P.xz-OP_.xy/100)/Rad; float t=View.GameTime,l=length(q),a=E.noise(float3(q*1.5+floor(OP_.xy*.0013),0))*1.25,w=abs(E.noise(float3(q*2.2,t*5))*1.25),v=smoothstep(.09,0,w)*smoothstep(.95,.4,l); float2 k=E.nm(Tn,q*.35+t*.01).xy*.09; OP=smoothstep(1,.86,l+a*.13)>.5?1:0; GL=float3(.5,1.7,5.4)*(v*Live*1.5+Live*Live*.05)*3; ON=normalize(float3(k.x,1,k.y)).xzy; RG=.05; AO=1; return float3(.012,.02,.024);''', i, STDO + [('OP', F1), ('GL', F3)]), STD + [('OP', P.MP_OPACITY_MASK), ('GL', P.MP_EMISSIVE_COLOR)])
if not want or 'bolt' in want: # one piece of lightning: a strip, bright along its middle; how bright: the piece's own number
    m = new('M_bolt', shading_model=unreal.MaterialShadingModel.MSM_UNLIT, blend_mode=unreal.BlendMode.BLEND_ADDITIVE, two_sided=True, used_with_instanced_static_meshes=True); i = {'UV': ex(m, 'TextureCoordinate'), 'I': ex(m, 'PerInstanceCustomData', data_index=0, const_default_value=1)}
    done(m, custom(m, 'float e=abs(UV.y*2-1),h=pow(max(1-e,0),2.4); return (float3(.5,1.9,6)*h*.5+float3(3.4,5.4,8)*smoothstep(.34,.06,e))*I*4;', i), [('return', P.MP_EMISSIVE_COLOR)])
if not want or 'arc' in want: # lightning as one ribbon: UV0 metres along it and 0..1 across, UV1 how bright, 1 = the wide glow round it
    m = new('M_arc', shading_model=unreal.MaterialShadingModel.MSM_UNLIT, blend_mode=unreal.BlendMode.BLEND_ADDITIVE, two_sided=True); i = {'UV': ex(m, 'TextureCoordinate'), 'U1': ex(m, 'TextureCoordinate', coordinate_index=1), 'WP': ex(m, 'WorldPosition'), 'VN': ex(m, 'VertexNormalWS'), 'SD': ex(m, 'SceneDepth'), 'PD': ex(m, 'PixelDepth')}
    done(m, custom(m, LIB + '''float e=abs(UV.y*2-1),t=View.GameTime,run=E.noise(float3(UV.x*1.7-t*19,t*3,1))*.45+E.noise(float3(UV.x*6-t*31,t*5,7))*.3+.95; if(U1.y>.5){ float g=exp(-e*e*6)*(1-e); return float3(.09,.42,1.75)*g*U1.x*run*saturate((SD-PD)/35)*1.5; }
return (float3(7,10,13)*smoothstep(.6,.12,e)+float3(.7,2.8,9)*pow(saturate(1-e),1.7))*U1.x*run*1.5;''', i), [('return', P.MP_EMISSIVE_COLOR)])
if not want or 'livedeck' in want: # the last deck when current runs in it: K how far it has spread, F the blow itself, A and W the turning spokes. Three places stay dry
    m = new('M_livedeck', shading_model=unreal.MaterialShadingModel.MSM_UNLIT, blend_mode=unreal.BlendMode.BLEND_ADDITIVE); i = {'WP': ex(m, 'WorldPosition'), 'VN': ex(m, 'VertexNormalWS'), **sp(m, K=0, F=0, A=0, W=0)}
    done(m, custom(m, LIB + '''float2 q=P.xz-float2(2462,0); float t=View.GameTime,r=length(q); if(r>12.7) return 0; float2 D[3]={float2(-7.4,-4.6),float2(6.8,-6),float2(0,7.8)}; float dry=1,rim=0; for(int k=0;k<3;k++){ float d=length(q-D[k]); dry*=smoothstep(1.9,2.15,d); rim+=smoothstep(.16,.02,abs(d-2.05)); }
float tk=floor(t*14); float2 w=float2(E.gn(float3(q*.9,t*.7)),E.gn(float3(q*.9+17,t*.7)))*.55; float a=abs(E.gn(float3((q+w)*.55,t*.35))),b=abs(E.gn(float3((q+w)*1.45,t*.6+5))),c=abs(E.gn(float3((q+w*.6)*3.8,tk))); float v=smoothstep(.035,.0,a)+smoothstep(.03,0,b)*.6+smoothstep(.05,0,c)*.35*smoothstep(.2,.02,a),g=smoothstep(.22,0,a)*.5+smoothstep(.16,0,b)*.3; float on=smoothstep(0,2.5,K*15.5-r-E.gn(float3(q*.8,2))*1.5); float3 o=(float3(1.4,3.6,8)*v*(.35+F*2.2)+float3(.05,.24,1)*g*(.5+F*2.6)+float3(.012,.05,.17)*(K*.7+F*3))*on*dry*saturate(K*2+F)+float3(.5,1.7,5)*rim*(K*.25+F*.8)*on;
float2 s=float2(sin(A),cos(A)); float off=abs(q.x*s.y-q.y*s.x); o+=(float3(.1,.45,1.8)*exp(-off*2.1)+float3(.8,2.6,7)*exp(-off*9)*(.5+v))*W*smoothstep(12.7,11.5,r); return o*(1.5-F*.35);''', i), [('return', P.MP_EMISSIVE_COLOR)])
if not want or 'nightsky' in want: # stars through rags of cloud, a moon with a halo round it; the morning after
    m = new('M_nightsky', shading_model=unreal.MaterialShadingModel.MSM_UNLIT, two_sided=True); i = {'WP': ex(m, 'WorldPosition'), 'VN': ex(m, 'VertexNormalWS'), 'Cam': ex(m, 'CameraPositionWS'), **cs(m, 'Dawn')}
    done(m, custom(m, LIB + '''float3 d=normalize(WP-Cam).xzy; float h=max(d.y,0),t=View.GameTime; float2 q=d.xz/(h+.18); float cl=E.noise(float3(q*.9+t*.004,1))*.9+E.noise(float3(q*2.3+t*.007,4))*.45+E.noise(float3(q*6,7))*.2; float cov=smoothstep(-.15,.75,cl)*smoothstep(.0,.16,h);
float3 M=normalize(float3(-.42,.66,.5)); float m=dot(d,M),an=degrees(acos(clamp(m,-1,1))); float moon=smoothstep(.95,.85,an),halo=exp(-abs(an-22)*.55)*.05+exp(-an*.16)*.16; float3 g=d*170,c0=floor(g); float st=0; float s=E.h1(c0); if(s>.992){ float3 f=g-c0-.5; st=smoothstep(.34,.05,length(f))*(s-.992)*125; }
float3 nite=lerp(float3(.012,.018,.028),float3(.003,.005,.011),smoothstep(0,.7,h))+(st*float3(.5,.6,.8)*.5+moon*float3(3,3.4,4)+halo*float3(.35,.5,.8)*.5)*(1-cov*.85)+cov*float3(.012,.016,.023)*(1+exp(-an*.05)*3);
float3 S=normalize(float3(.86,.1,.34)); float sa=saturate(dot(d,S)); float3 day=lerp(float3(1.05,.62,.4),float3(.2,.29,.46),smoothstep(0,.5,h))+pow(sa,6)*float3(1,.45,.16)+pow(sa,240)*float3(16,9,4); day=lerp(day,lerp(float3(.36,.31,.36),float3(1.6,.8,.45),pow(sa,3)),cov*.7); return lerp(nite,day,Dawn);''', i), [('return', P.MP_EMISSIVE_COLOR)])

thing('panel', 'float a=E.noise(P*2.1)*1.25,b=E.noise(P*9)*1.25,k=smoothstep(.35,.95,a+b*.5); c=lerp(float3(.085,.105,.105)*(1+b*.15),float3(.13,.055,.025),k*.7); me=.25; r=.5+k*.3;\n')
