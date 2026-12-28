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
    code = LIB + GRAD + ('float3 W=P; P=LP.xzy/100; N=normalize(LN.xzy);\n' if loose else 'float3 W=P;\n') + f'int id=int(VC.r*{kinds[0][4] if len(kinds[0]) > 4 else 5.1}+.5); float3 w=E.w3(N),d=0,a=0,tn=N,tint=1; float grey=.5; float3 dX=ddx(P),dY=ddy(P);\n'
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
thing('bronze', 'float q=E.noise(P*1.3)*1.25+E.noise(P*float3(6,1.2,6))*.62,k=smoothstep(-.35,.5,q); c=lerp(float3(.42,.25,.11),float3(.085,.19,.155),k); me=lerp(.95,.35,k); r=lerp(.34,.82,k);\n')
thing('iron', 'float k=smoothstep(-.2,.45,E.noise(P*5)*1.25); c=lerp(float3(.12,.118,.12),float3(.16,.08,.04),k); me=lerp(.8,.15,k); r=lerp(.45,.92,k);\n')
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
    done(m, custom(m, LIB + '''float2 d=(WP.xy-OP.xy)/100; float a=atan2(d.y,d.x),R=length(d),h=saturate((WP.z-Tint.a)/100/H),t=View.GameTime; float n=E.noise(float3(cos(a)*R*2.2,h*2.6-t*3.4,sin(a)*R*2.2))*1.25; float k=smoothstep(h*1.25-.35,h*1.25+.25,n*.5+.62-h*.35); return Tint.rgb*k*(1-h)*On*3.2;''', i), [('return', P.MP_EMISSIVE_COLOR)])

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
RIM = HEAT + """float dy=W.y-Lv,crk=smoothstep(.17,.015,abs(E.noise(P*1.55)*1.25+n2*.4)),flo=smoothstep(.35,.75,up)*smoothstep(.3,.6,dy),rim=Nr*smoothstep(1.5,.05,dy+n2*.35)*(1-flo); float bare=Nr*smoothstep(.25,-.5,W.y-Was)*smoothstep(-.3,.3,dy)*Hot,left=bare*smoothstep(.15,.95,Hot+crk*.45-n1*.35-.15)*lerp(1,smoothstep(.76,.9,Hot),flo);
float hh=max(rim*rim*(crk*.4+.24),left*(crk*.44+.1+Hot*.06)); GL=(H.h(rim*rim*(crk*.4+.24))*2.2+H.h(left*(crk*.5+.3))*.8)*(1-Cold*.8); c*=lerp(1,.5,rim);
"""
stone('cradle', CRA, ASH + RIM, outs=[('GL', P.MP_EMISSIVE_COLOR)], more=lambda m, i: {**cp(m, 'Lv', 'Was', 'Hot', 'Cold'), 'Nr': (i['VC'], 'A')}); stone('cradle_loose', CRA, ASH, loose=True)
if not want or 'lava' in want: # cold plates adrift, the cracks between them open and close; VC.r: nearness to a shore
    m = new('M_lava', **{**nan, 'two_sided': False}); i = {'WP': ex(m, 'WorldPosition'), 'VN': ex(m, 'VertexNormalWS'), 'VC': ex(m, 'VertexColor'), 'SA': texo(m, 'T_strata_arm'), 'SN': texo(m, 'T_strata_nor'), **cp(m, 'Cold', 'Dark')}
    done(m, custom(m, LIB + HEAT + """float2 p=P.xz-float2(1200,0); float t=View.GameTime; float2 w=float2(E.noise(float3(p*.15,t*.021)),E.noise(float3(p*.15+37.3,t*.021)))*2.6,q=p+w+float2(t*.05,t*.022); float a=E.noise(float3(q*.46,t*.03))*1.25,b=E.noise(float3(q*1.35,t*.05+9))*1.25,big=smoothstep(-.35,.6,E.noise(float3(p*.085+t*.006,t*.018+4))*1.25),r=abs(a+b*.36);
float3 tq=E.tx(SA,q*.21); float2 nx=E.nm(SN,q*.21).xy; float shore=smoothstep(.35,1,VC.r+b*.35),wd=lerp(.05,.21,big)+shore*.16,crk=smoothstep(wd,wd*.1,r+(tq.r-.6)*.09),skin=smoothstep(wd*3.6,wd,r); float h=max(crk*(big*.24+.68),skin*.27*(tq.r*.7+.45))+shore*.16;
float2 v=p-Dark.xy; float dc=cos(Dark.z),ds=sin(Dark.z),al=v.x*ds+v.y*dc,si=v.x*dc-v.y*ds,body=smoothstep(1,.35,length(float2(si/max(al*.1+1.7,.5),al/6.4))),wing=smoothstep(1,.4,length(float2(si/6.6,(al-1.2+abs(si)*.28)/1.5)));
GL=H.h(clamp(h,.04,1))*(1-max(body,wing)*Dark.w*.93)*(1-Cold)*2.6; ON=normalize(float3(nx.x*.8,1,nx.y*.8)).xzy; RG=clamp(tq.g*.35+.62,.2,1); AO=1; return float3(.013,.009,.008)*(tq.g*.9+.4);""", i, STDO + [('GL', F3)]), STD + [('GL', P.MP_EMISSIVE_COLOR)])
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
    w = 1.5 if fire else 1.75
    done(m, custom(m, LIB + f"""float y=UV.x,x=(UV.y*2-1)*{w}/(1+y*{w - 1}); float t=View.GameTime*{1 if fire else .62}+Seed; float2 q=float2(x*Wd,y*L); float n1=E.noise(float3(q.x*.9,q.y*.42-t*{3.6 if fire else 2.6},t*.5+Seed))*1.25,n2=E.noise(float3(q.x*2.6,q.y*1.1-t*{6 if fire else 4.2},t+Seed))*1.25,e=abs(x)+n1*.28+n2*.16; float body=smoothstep(1,.12,e)*smoothstep(1,.55,y+n1*.22)*smoothstep(0,.05,y),so=saturate((SD-PD)/{140 if fire else 180})*saturate((PD-40)/160);
""" + ("float h=body*(n2*.45+.75)*K*so; OP=saturate(h*.3); return lerp(float3(1.9,.34,.04),float3(6.4,2.9,.75),smoothstep(.35,.95,h))*h*2.6;" if fire else "float h=saturate(body*(n2*.4+.62)*K*so*.56); OP=h; return lerp(float3(.62,.4,.3),float3(.44,.47,.53),smoothstep(0,.5,y))*h*.22;"), i, [('OP', F1)]), [('return', P.MP_EMISSIVE_COLOR), ('OP', P.MP_OPACITY)])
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
SHIP = [(0, .22, .5), (0, .3, .4), (1, .5, .3), (2, .9, .45), (3, .5, .5), (0, .35, .5), (0, .3, .3), (0, .2, .1), (2, 1.2, .4), (0, .25, .25), (0, .2, .1), (0, .2, .1), (4, .4, .5)]; SHSET = ['plaster', 'bark', 'moss', 'pave', 'strata']
# p: metres of the ship; N; Y0: height in the world; id, pal, part (0..1), ao
SHIPC = '''static const float3 SK[13]={''' + ','.join(f'float3({a},{b},{c})' for a, b, c in SHIP) + '''}; static const float3 PA[24]={''' + ','.join('float3(%s,%s,%s)' % c for c in PAL) + '''};
int id=clamp(int(VC.r*12.75+.5),0,12),pal=clamp(int(Al*31.875+.5),0,23); float part=VC.b,ao0=VC.g; float3 K_=SK[id],C_=PA[pal]; int L_=int(K_.x+.5); float3 aN=abs(N); bool bY=aN.y>.6,bX=aN.x>aN.z; float3 q3=p*K_.y; float2 uu=bY?q3.xz:bX?q3.zy:q3.xy,dx_=ddx(uu),dy_=ddy(uu); float3 d,tn; SamplerState S_=E.S();
''' + ''.join(f'[branch] if(L_=={i}){{ d=Texture2DSampleGrad(T{i}D,S_,uu,dx_,dy_).rgb; tn=UnpackNormalMap(Texture2DSampleGrad(T{i}N,S_,uu,dx_,dy_)).xyz; }}\n' for i in range(5)) + '''float2 t2=tn.xy*(id==1||id==0?.28:.6); float3 nn=normalize(N+(bY?float3(t2.x,0,t2.y):bX?float3(0,t2.y,t2.x):float3(t2.x,t2.y,0)));
#define IS(k) (id==k?1.0:0.0)
float lum=dot(d,float3(.3,.5,.2)),n1=E.noise(p*.23)*1.25,n2=E.noise(p*float3(1.7,.35,1.7))*1.25,n3=E.noise(p*4.3)*1.25,n5=E.noise(p*11)*1.25,up=N.y,wall=smoothstep(.75,.3,abs(up)),flo=smoothstep(.6,.9,up),rel=K_.z*max(flo,1-IS(4)); c=C_*lerp(1,min(lum*2.6+.35,1.6),rel)*.62;
float teak=IS(2),cloth=IS(3)+IS(8),glass=IS(7),gold=IS(6),steel=IS(0)+IS(5),board=frac(p.z*7.2),bi=floor(p.z*7.2),en=frac(p.x*.36+frac(bi*.618)); float seam=max(smoothstep(.07,.02,board),smoothstep(.012,.004,en))*teak*flo; c*=(1-seam*.65)*(frac(bi*.754+floor(p.x*.36)*.37)*.34*teak+1-teak*.2);
float weld=max(smoothstep(.018,.006,abs(frac(p.x/6)-.5)),smoothstep(.03,.01,abs(frac(p.y/2.9)-.5)))*IS(0)*wall,tile=max(smoothstep(.024,.01,abs(frac(p.x*.8)-.5)),smoothstep(.024,.01,abs(frac(p.z*.8)-.5)))*IS(4)*flo; c*=1-max(weld*.3,tile*.45);
float wet=smoothstep(.02,.42,n1+n3*.12)*flo*(1-cloth),rust=smoothstep(.12,.5,n2+n1*.55+weld*.16)*(wall*.6+.25)*(steel*.75+.2)*(1-max(glass,gold)*.75);
c=lerp(c,lerp(float3(.13,.045,.016),float3(.26,.1,.035),n3*.5+.5),rust*.86); c=lerp(c,float3(.035,.05,.032),smoothstep(8,-4,Y0+n1*5)*smoothstep(-.1,.75,n2+n3*.35+n5*.25)*.5); c=lerp(c,c*float3(.42,.44,.42),smoothstep(-.35,.55,n1*.7+n3*.3+flo*.12)); c=lerp(c,float3(.42,.44,.43),smoothstep(.35,.95,n3*.35+n1*.55+n5*.3)*.2*(1-cloth*.7)); c*=lerp(.55,1,smoothstep(0,.5,ao0+.25))*(1-wet*.38);
c=lerp(c,float3(.012,.02,.026),glass); if(id==11) c=float3(.01,.03,.036); c=max(c,0); n=normalize(lerp(nn,N,max(glass,max(wet*.85,max((1-rel)*.75,teak*.7))))); me=(gold*.85+IS(5)*.25)*(1-rust); r=lerp(lerp(.56,.86,1-lum),.12,max(glass,wet*.85))-gold*.28+rust*.25+cloth*.3; ao=lerp(.6,1,ao0);
'''
def shipin(m): return {**{f'T{i}{q[0].upper()}': texo(m, f'T_{s}_{q}') for i, s in enumerate(SHSET) for q in ('diff', 'nor')}}
if not want or 'cruise' in want:
    m = new('M_cruise', **{**nan, 'two_sided': True}); vc = ex(m, 'VertexColor'); i = {'WP': ex(m, 'WorldPosition'), 'VN': ex(m, 'VertexNormalWS'), 'VC': vc, 'Al': (vc, 'A'), **shipin(m), **cs(m, 'Power', 'Flick')}
    done(m, custom(m, LIB + 'float3 p=P-float3(2400,0,0); float Y0=P.y,r,ao,me; float3 c,n;\n' + SHIPC + '''GL=0; if(id==10){ float zone=p.y>21?3:(p.x<15||(p.x>61&&p.x<99&&p.y>6.5))?1:2,on=step(zone,Power+.5),alive=step(part,.56),bad=step(part,.1),red=step(.9,part); GL=smoothstep(.2,-.4,up)*lerp(float3(2.4,.22,.1)*red,float3(4.6,3.5,2.3)*alive*lerp(1,Flick,bad),on)*3; }
{ float zn=p.y>21?3:(p.x<15||(p.x>61&&p.x<99&&p.y>6.5))?1:2; GL+=c*ao*lerp(float3(.075,.05,.06),float3(.085,.072,.06),step(zn,Power+.5))*(.7+.3*up)*smoothstep(42.4,41,p.y); } /* what the eye finds in the dark */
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
if not want or 'nightsky' in want: # stars through rags of cloud, a moon with a halo round it; the morning after
    m = new('M_nightsky', shading_model=unreal.MaterialShadingModel.MSM_UNLIT, two_sided=True); i = {'WP': ex(m, 'WorldPosition'), 'VN': ex(m, 'VertexNormalWS'), 'Cam': ex(m, 'CameraPositionWS'), **cs(m, 'Dawn')}
    done(m, custom(m, LIB + '''float3 d=normalize(WP-Cam).xzy; float h=max(d.y,0),t=View.GameTime; float2 q=d.xz/(h+.18); float cl=E.noise(float3(q*.9+t*.004,1))*.9+E.noise(float3(q*2.3+t*.007,4))*.45+E.noise(float3(q*6,7))*.2; float cov=smoothstep(-.15,.75,cl)*smoothstep(.0,.16,h);
float3 M=normalize(float3(-.42,.66,.5)); float m=dot(d,M),an=degrees(acos(clamp(m,-1,1))); float moon=smoothstep(.95,.85,an),halo=exp(-abs(an-22)*.55)*.05+exp(-an*.16)*.16; float3 g=d*170,c0=floor(g); float st=0; float s=E.h1(c0); if(s>.992){ float3 f=g-c0-.5; st=smoothstep(.34,.05,length(f))*(s-.992)*125; }
float3 nite=lerp(float3(.012,.018,.028),float3(.003,.005,.011),smoothstep(0,.7,h))+(st*float3(.5,.6,.8)*.5+moon*float3(3,3.4,4)+halo*float3(.35,.5,.8)*.5)*(1-cov*.85)+cov*float3(.012,.016,.023)*(1+exp(-an*.05)*3);
float3 S=normalize(float3(.86,.1,.34)); float sa=saturate(dot(d,S)); float3 day=lerp(float3(1.05,.62,.4),float3(.2,.29,.46),smoothstep(0,.5,h))+pow(sa,6)*float3(1,.45,.16)+pow(sa,240)*float3(16,9,4); day=lerp(day,lerp(float3(.36,.31,.36),float3(1.6,.8,.45),pow(sa,3)),cov*.7); return lerp(nite,day,Dawn);''', i), [('return', P.MP_EMISSIVE_COLOR)])

thing('panel', 'float a=E.noise(P*2.1)*1.25,b=E.noise(P*9)*1.25,k=smoothstep(.35,.95,a+b*.5); c=lerp(float3(.085,.105,.105)*(1+b*.15),float3(.13,.055,.025),k*.7); me=.25; r=.5+k*.3;\n')
