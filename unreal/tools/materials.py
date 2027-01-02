# all materials of the abbey -> /Game/Emberfall/Mat. Same recipes as src/world/structures.js and terrain.js, written as HLSL in browser space (metres, Y up).
import unreal, sys, os
ML = unreal.MaterialEditingLibrary; EL = unreal.EditorAssetLibrary; AT = unreal.AssetToolsHelpers.get_asset_tools(); D = '/Game/Emberfall/Mat'; T = '/Game/Emberfall/Tex/'; P = unreal.MaterialProperty; want = sys.argv[1:]
R = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
LIB = '''struct Em {
 float h1(float3 p){ p=frac(p*.1031); p+=dot(p,p.zyx+31.32); return frac((p.x+p.y)*p.z); }
 float noise(float3 p){ float3 i=floor(p),f=p-i; f=f*f*(3-2*f); return (lerp(lerp(lerp(h1(i),h1(i+float3(1,0,0)),f.x),lerp(h1(i+float3(0,1,0)),h1(i+float3(1,1,0)),f.x),f.y),lerp(lerp(h1(i+float3(0,0,1)),h1(i+float3(1,0,1)),f.x),lerp(h1(i+float3(0,1,1)),h1(i+float3(1,1,1)),f.x),f.y),f.z)*2-1)*.8; }
 float3 h3(int3 v){ uint3 x=uint3(v+65536)*1664525u+1013904223u; x.x+=x.y*x.z; x.y+=x.z*x.x; x.z+=x.x*x.y; x^=x>>16; x.x+=x.y*x.z; x.y+=x.z*x.x; x.z+=x.x*x.y; return float3(x&0xffff)/32767.5-1; }
 float gg(int3 i,float3 f,int3 c){ return dot(h3(i+c),f-float3(c)); }
 float gn(float3 p){ int3 i=int3(floor(p)); float3 f=p-floor(p),u=f*f*f*(f*(f*6-15)+10); return lerp(lerp(lerp(gg(i,f,int3(0,0,0)),gg(i,f,int3(1,0,0)),u.x),lerp(gg(i,f,int3(0,1,0)),gg(i,f,int3(1,1,0)),u.x),u.y),lerp(lerp(gg(i,f,int3(0,0,1)),gg(i,f,int3(1,0,1)),u.x),lerp(gg(i,f,int3(0,1,1)),gg(i,f,int3(1,1,1)),u.x),u.y),u.z)*1.15; } // has no squares, unlike noise
 SamplerState S(){ return Material.Wrap_WorldGroupSettings; }
 float3 tx(Texture2D t,float2 u){ return Texture2DSample(t,S(),u).rgb; }
 float3 nm(Texture2D t,float2 u){ return UnpackNormalMap(Texture2DSample(t,S(),u)).xyz; }
 float3 w3(float3 N){ float3 w=pow(abs(N),4); return w/(w.x+w.y+w.z); }
 float3 tri(Texture2D t,float3 p,float3 w){ return tx(t,p.zy)*w.x+tx(t,p.xz)*w.y+tx(t,p.xy)*w.z; }
 float3 triN(Texture2D t,float3 p,float3 w,float3 N){ float3 a=nm(t,p.zy),b=nm(t,p.xz),c=nm(t,p.xy); return normalize(float3(N.x,a.y+N.y,a.x+N.z)*w.x+float3(b.x+N.x,N.y,b.y+N.z)*w.y+float3(c.x+N.x,c.y+N.y,N.z)*w.z); }
} E;
float3 P=WP.xzy/100, N=normalize(VN.xzy);
'''
def new(name, **k):
    p = f'{D}/{name}'
    if EL.does_asset_exist(p): EL.delete_asset(p)
    m = AT.create_asset(name, D, unreal.Material, unreal.MaterialFactoryNew())
    for a, v in k.items(): m.set_editor_property(a, v)
    return m
def ex(m, c, x=-600, y=0, **k):
    e = ML.create_material_expression(m, getattr(unreal, 'MaterialExpression' + c), x, y)
    for a, v in k.items(): e.set_editor_property(a, v)
    return e
F3 = unreal.CustomMaterialOutputType.CMOT_FLOAT3; F1 = unreal.CustomMaterialOutputType.CMOT_FLOAT1; F2 = unreal.CustomMaterialOutputType.CMOT_FLOAT2
def custom(m, code, inputs, outs=(), typ=F3):
    c = ex(m, 'Custom', -300, 0); c.set_editor_property('output_type', typ); L = []
    for n in inputs: i = unreal.CustomInput(); i.set_editor_property('input_name', n); L.append(i)
    c.set_editor_property('inputs', L); O = []
    for n, t in outs: o = unreal.CustomOutput(); o.set_editor_property('output_name', n); o.set_editor_property('output_type', t); O.append(o)
    c.set_editor_property('additional_outputs', O); c.set_editor_property('code', code)
    for k, (n, e) in enumerate(inputs.items()):
        e, pin = e if isinstance(e, tuple) else (e, '')
        if not ML.connect_material_expressions(e, pin, c, n): unreal.log_error(f'EM {m.get_name()}: input {n} is not connected')
    return c
def texo(m, name): return ex(m, 'TextureObject', -900, 0, texture=unreal.load_asset(T + name), sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL if name.endswith('_nor') else unreal.MaterialSamplerType.SAMPLERTYPE_MASKS if name.endswith('_arm') or name == 'T_splat' else unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR if name.endswith('_nrm') else unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
def world(m): return {'WP': ex(m, 'WorldPosition'), 'VN': ex(m, 'VertexNormalWS')}
def sets(m, **k):
    r = {}
    for a, s in k.items():
        for q in ('diff', 'arm', 'nor'): r[a + q[0].upper()] = texo(m, f'T_{s}_{q}')
    return r
def done(m, c, outs):
    for n, p in outs: # a node with one output calls it '', one with several calls it 'return'
        if not ML.connect_material_property(c, n, p) and not (n == 'return' and ML.connect_material_property(c, '', p)): unreal.log_error(f'EM {m.get_name()}: {n} is not connected to {p}')
    ML.recompile_material(m); EL.save_asset(m.get_path_name()); unreal.log(f'EM material {m.get_name()}')
STD = [('return', P.MP_BASE_COLOR), ('ON', P.MP_NORMAL), ('RG', P.MP_ROUGHNESS), ('AO', P.MP_AMBIENT_OCCLUSION)]; STDO = [('ON', F3), ('RG', F1), ('AO', F1)]
nan = dict(two_sided=True, tangent_space_normal=False, used_with_nanite=True, used_with_instanced_static_meshes=True)
AVG = {'wall': 'float3(.083,.070,.054)', 'blocks': 'float3(.189,.148,.098)', 'rubble': 'float3(.381,.246,.135)', 'cliff': '.22'} # mean colour of a set: divided by it a set only adds its stones to the colour of the scan
def scan(name, st, scale, detail, avg, tint, moss, dn=.8, macro=None, nrm=None, rot=0, glass=None, calm=0, seams=0):
    if want and 'scan' not in want and name not in want: return
    m = new('M_' + name, **nan); i = {**world(m), 'Cam': ex(m, 'CameraPositionWS'), **sets(m, S=st, M='moss')}; avg = AVG[st]
    if macro: i['Mac'] = texo(m, f'T_{macro}_albedo'); i['UV'] = ex(m, 'TextureCoordinate')
    if nrm: i['Nr'] = texo(m, f'T_{nrm}_nrm')
    if glass: i['Gl'] = texo(m, 'T_glass_saint')
    if seams: i['VC'] = ex(m, 'VertexColor'); i['VA'] = (i['VC'], 'A') # tools/seams.py: the colour read inside the pieces of the picture, and where they meet
    import math; c, s = math.cos(math.radians(rot)), math.sin(math.radians(rot)); tn = f'float3({tint[0]},{tint[1]},{tint[2]})'
    MACRO = 'float3 mb=max(' + ('VC.rgb*' if seams else 'Texture2DSampleBias(Mac,E.S(),UV,2.5).rgb*') + tn + ',.02); mb=lerp(mb,dot(mb,.333),.3); float ml=dot(ma,.333)/dot(mb,.333); ' + ('ml=lerp(ml,1,VA); ma=lerp(ma,mb,VA); ' if seams else '') + 'ma=lerp(ma,mb*lerp(1,clamp(ml,.6,1.25),.45),near);' if macro else '' # the picture of the scan has a few texels to a stone: from near only its colour counts
    code = LIB + 'float3 B=N;\n' + (f'float3 b=E.tx(Nr,UV)*2-1; B=normalize(float3(b.x*{c:.5f}-b.y*{s:.5f},b.z,-(b.x*{s:.5f}+b.y*{c:.5f}))); if(dot(B,N)<0) B=N;\n' if nrm else '') + f'''float near=smoothstep(26,7,length(WP-Cam)/100); float3 w=pow(abs(N),9); w/=w.x+w.y+w.z; float3 q=P*{scale}; float3 d=E.tri(SD,q,w), a=E.tri(SA,q,w), tn=E.triN(SN,q,w,N); float3 n=normalize(B+(tn-N)*{dn}); {f'float lean=length(tn-N)*{dn}; n=normalize(B+(tn-N)*{dn}*min(1,{calm}/max(lean,.001))*lerp(.35,1,smoothstep(.45,.85,a.r)));' if calm else ''} // calm: no steep sides in the joints, they flash where light grazes a dark wall
float3 mac={'E.tx(Mac,UV)*' if macro else ''}{tn}; float3 ma=max(mac,.012); {MACRO} float3 col=ma*lerp(1,d/{avg},{detail}); float r=a.g, ao=a.r; col*=lerp(1,smoothstep(0,.9,ao),.6)*(1+.22*E.gn(P*.7)+.14*E.gn(P*2.3));
''' + (f'''float3 gq=P*.55; float3 gd=E.tri(MD,gq,w), ga=E.tri(MA,gq,w), gn=E.triN(MN,gq,w,N); float gr=ma.g-max(ma.r,ma.b); float ns=E.gn(P*.35)*.6+E.gn(P*1.7)*.35+E.gn(P*6)*.15; float k=smoothstep(0,.09,gr+smoothstep(.35,.95,B.y)*.075+(1-ao)*.05+ns*.07-.035)*{moss};
col=lerp(col,gd*float3(.55,.62,.42),k); n=normalize(lerp(n,gn,k*.7)); r=lerp(r,ga.g,k);
''' if moss else '') + '''float st=smoothstep(.1,.7,E.gn(P*float3(1.3,.12,1.3))); col*=lerp(1,.72,st*smoothstep(.6,.2,abs(B.y)));
''' + ('EM=0; float gw=smoothstep(.62,.8,min(mac.r,min(mac.g,mac.b)))*smoothstep(.75,.55,abs(B.y)); float h=lerp(P.x,P.z,smoothstep(.4,.6,abs(N.x))); float3 g=E.tx(Gl,float2(h/2.6,(P.y-26)/4.6)); EM=g*g*float3(1.5,1.25,1.1)*gw*6; col*=1-gw; r=lerp(r,.25,gw);\n' if glass else '') + 'ON=n.xzy; RG=clamp(r,.08,1); AO=ao; return col;'
    e = custom(m, code, i, STDO + ([('EM', F3)] if glass else [])); done(m, e, STD + ([('EM', P.MP_EMISSIVE_COLOR)] if glass else []))
if not want or 'bay' in want: # stones built one by one (tools/bay.py): red says which stone (1: mortar), green how open it lies; the grain is a scan (tools/qstone.py), laid anew on every stone
    m = new('M_bay', **{**nan, 'two_sided': False}); vc = ex(m, 'VertexColor'); e = custom(m, LIB + '''float id=VC.r, op=VC.g, mo=step(.985,id); float3 w=E.w3(N); float3 off=frac(id*float3(17.31,41.77,29.13))*(1-mo)*5; float3 q=P*.8+off; float3 d=E.tri(SD,q,w)/float3(.0369,.032,.0228), a=E.tri(SA,q,w), tn=E.triN(SN,q,w,N); float3 n=normalize(N+(tn-N)*.85); float r=a.g, ao=lerp(1,a.r,.7)*lerp(.45,1,op);
float3 st=lerp(float3(.215,.165,.11),float3(.235,.198,.15),frac(id*7.7)); st=lerp(st,float3(.165,.145,.12),step(.7,frac(id*13.1))*.85); st*=lerp(.72,1.2,frac(id*23.9)); st=lerp(st,float3(.25,.225,.18),mo); float3 col=st*lerp(1,pow(max(d,.05),1.25),.95);
float big=E.gn(P*.7), mid=E.gn(P*2.6); col*=1+.38*big+.3*mid; col=lerp(col,col*float3(1.12,.92,.7),smoothstep(-.1,.5,E.gn(P*1.3+7))*.6); col*=lerp(.5,1,op);
float run=smoothstep(.05,.6,E.gn(P*float3(3.1,.22,3.1))+.25*mid); col*=lerp(1,float3(.5,.48,.45),run*smoothstep(.7,.2,abs(N.y))*.85); // rain
float li=smoothstep(.3,.62,E.gn(P*9)+.35*E.gn(P*27)+.3*big); col=lerp(col,float3(.31,.30,.255)*(.75+.35*d.g),li*.4*(1-mo)); // lichen
float k=smoothstep(.1,.55,(25.9-P.y)*.7+smoothstep(.4,.95,N.y)*.5+big*.35+mid*.3-.12); float3 gd=E.tri(MD,P*.9,w), ga=E.tri(MA,P*.9,w), gn=E.triN(MN,P*.9,w,N); col=lerp(col,gd*float3(.6,.62,.42),k*.7); n=normalize(lerp(n,gn,k*.6)); r=lerp(r,ga.g,k*.7);
ON=n.xzy; RG=clamp(r,.2,1); AO=ao; return col;''', {**world(m), 'VC': (vc, ''), **sets(m, S='qstone', M='moss')}, STDO); done(m, e, STD)
scan('riev', 'blocks', .42, .95, .1, (1, .97, .93), .75, 1, 'riev'); scan('clois', 'blocks', .5, .95, .1, (.82, .8, .8), 0, 1, 'clois', glass=1, calm=.45, seams=1); scan('alphage', 'wall', .42, .75, .1, (.92, .88, .84), .7, .9, 'alphage', 'alphage', 90); scan('olav', 'wall', .5, .7, .1, (.92, .88, .84), .6, .8, 'olav', 'olav', 12)
scan('bally', 'rubble', .3, .6, .4, (1, 1, 1), .6, .8, 'bally'); scan('shell', 'blocks', .42, 1, .1, (.12, .11, .1), .7, 1, calm=.45); scan('mend', 'blocks', .42, 1, .1, (.115, .1, .085), .7, 1, calm=.45); scan('roof', 'wall', .5, 1, .1, (.09, .085, .08), 1, 1); scan('core', 'cliff', .3, 1, .22, (.062, .078, .092), .8, 1.3)
if not want or 'rock' in want:
    m = new('M_mendrock', **nan); i = {**world(m), **sets(m, C='cliff', M='moss')}
    done(m, custom(m, LIB + '''float3 w=E.w3(N),q=P*.22,q2=P*.5; float3 d=E.tri(CD,q,w),a=E.tri(CA,q,w),g=E.tri(MD,q2,w); float k=smoothstep(.5,.9,N.y+E.noise(P*.45)*.35)*.75, wet=smoothstep(2.6,.3,P.y); float l=dot(d,.33), lg=dot(g,.33);
float3 c=lerp(lerp(d,l,.45)*float3(.62,.6,.6),lerp(lg,g,.55)*float3(.40,.41,.30),k)*lerp(1,.42,wet); ON=E.triN(CN,q,w,N).xzy; RG=lerp(a.g,.25,wet); AO=a.r; return c;''', i, STDO), STD)
if not want or 'terrain' in want:
    for nm_ in ('M_terrain', 'M_backfill'): # the second closes the gaps behind the cliffs (tools/backfill.py): bare rock wherever it is steep
        m = new(nm_, tangent_space_normal=False, used_with_nanite=True); i = {**world(m), **sets(m, G='grass', D='dirt', S='sand', Q='pave', C='cliff'), 'TD': texo(m, 'T_turf_diff'), 'Splat': texo(m, 'T_splat')}
        done(m, custom(m, LIB + '''struct Pl { float3 d,a,n; };
#define PLANAR(o,Dt,At,Nt,k1,k2) Pl o; { float2 u=P.xz*k1, v=float2(P.x*.819-P.z*.574,P.x*.574+P.z*.819)*k2; float ww=smoothstep(-.25,.25,nz); o.d=lerp(E.tx(Dt,u),E.tx(Dt,v),ww); o.a=lerp(E.tx(At,u),E.tx(At,v),ww); float3 n1=E.nm(Nt,u); o.n=float3(n1.x,n1.z,n1.y); }
float nz=E.noise(float3(P.xz*.11,0)); PLANAR(g,GD,GA,GN,.42,.31) PLANAR(d,DD,DA,DN,.5,.37) 
#if COMPILER_GLSL_ES3_1 // OpenGL of a telephone takes sixteen textures and no more: sand and paving borrow the roughness of the dirt
PLANAR(s0,SD,DA,SN,.3,.21) PLANAR(pv,QD,DA,QN,.42,.42)
#else
PLANAR(s0,SD,SA,SN,.3,.21) PLANAR(pv,QD,QA,QN,.42,.42)
#endif
float2 tv=float2(P.x*.819-P.z*.574,P.x*.574+P.z*.819)*.23; float3 tf=lerp(E.tx(TD,P.xz*.3),E.tx(TD,tv),smoothstep(-.25,.25,nz)); float hi=smoothstep(9,11,P.y); Pl s; s.d=lerp(lerp(dot(s0.d,.33),s0.d,.55)*float3(.8,.8,.8),pv.d*float3(.62,.6,.58),hi); s.a=lerp(s0.a,pv.a,hi); s.n=lerp(s0.n,pv.n,hi);
float3 w=E.w3(N),q2=P*.31,q=P*.085; float3 c2=E.tri(CD,q2,w), c1=E.tri(CD,q,w); float3 rd=lerp(dot(c2,float3(.21,.72,.07)),c2,.3)*lerp(.75,1.35,saturate(dot(c1,.33)*4)); float3 ra=E.tri(CA,q2,w), rn=E.triN(CN,q2,w,N);
float3 sp=Texture2DSampleLevel(Splat,View.MaterialTextureBilinearClampedSampler,((P.xz-float2(-160,-194))/.5+.5)/769,0).rgb;''' + ('sp=lerp(float3(sp.r,sp.g,0),float3(0,1,0),max(smoothstep(.94,.78,N.y),.35));' if nm_ == 'M_backfill' else '') + '''
float w0=max(1-sp.r-sp.g-sp.b,0)*(g.a.r*1.4+.15), w1=sp.r*(d.a.r*1.26+.15), w2=sp.g*(ra.r*1.4+.15), w3=sp.b*(s.a.r*1.4+.15); float mx=max(max(w0,w1),max(w2,w3))-.16; float4 k=max(float4(w0,w1,w2,w3)-mx,0); k/=dot(k,1);
float macro=E.noise(float3(P.xz*.035,3))*.5+.5, mic=E.noise(float3(P.xz*.4,5))*.5+.5, tk=smoothstep(.45,.62,E.noise(float3(P.xz*.075+7,1))*.5+.5); float3 gc=lerp(g.d,tf*1.5,tk)*lerp(float3(.34,.37,.22),float3(.52,.47,.3),macro)*lerp(.75,1.1,mic); float band=smoothstep(-.4,.6,E.noise(P*float3(.03,.42,.03))); rd*=lerp(float3(.62,.6,.58),float3(1,.95,.88),band);
float shore=smoothstep(2.2,.4,P.y), wet=max(shore,sp.r*smoothstep(.55,.8,mic)*.35); float3 col=(gc*k.x+d.d*float3(.72,.66,.6)*k.y+rd*k.z+s.d*k.w)*lerp(1,.5,wet); float3 n=normalize(float3(N.x+g.n.x,N.y,N.z+g.n.z)*k.x+float3(N.x+d.n.x,N.y,N.z+d.n.z)*k.y+rn*k.z+float3(N.x+s.n.x,N.y,N.z+s.n.z)*k.w);
ON=normalize(lerp(n,N,wet*.6)).xzy; RG=clamp(lerp(g.a.g*k.x+d.a.g*k.y+ra.g*k.z+s.a.g*k.w,.22,wet),.05,1); AO=dot(float4(g.a.r,d.a.r,ra.r,s.a.r),k); return col;''', i, STDO), STD)
if not want or 'sea' in want:
    m = new('M_sea', shading_model=unreal.MaterialShadingModel.MSM_SINGLE_LAYER_WATER, tangent_space_normal=False); tm = ex(m, 'Time')
    e = custom(m, LIB.replace('N=normalize(VN.xzy);', 'N=float3(0,1,0);') + '''float2 g=0; float t=Tm; for(int i=0;i<7;i++){ float a=i*2.4+.6, f=.35*pow(1.72,i); float2 d=float2(cos(a),sin(a)); float ph=dot(P.xz,d)*f+t*sqrt(f*9.8)*.55+E.noise(float3(P.xz*f*.23,i))*2.2; g+=d*cos(ph)*.045; }
float far=saturate(length(WP-Cam)/30000); g*=lerp(1,.35,far); ON=normalize(float3(-g.x,1,-g.y)).xzy; RG=lerp(.07,.18,far); float cr=smoothstep(.10,.2,length(g)); SC=float3(.0022,.0030,.0030); AB=float3(.0062,.0030,.0024); return .02+cr*.02;''', {'WP': ex(m, 'WorldPosition'), 'Tm': tm, 'Cam': ex(m, 'CameraPositionWS')}, [('ON', F3), ('RG', F1), ('SC', F3), ('AB', F3)])
    w = ex(m, 'SingleLayerWaterMaterialOutput', 0, 400); ok = [any(ML.connect_material_expressions(e, a, w, n) for n in N) for a, N in (('SC', ('ScatteringCoefficients', 'Scattering Coefficients', 'Scattering Coefficients (1/cm)')), ('AB', ('AbsorptionCoefficients', 'Absorption Coefficients', 'Absorption Coefficients (1/cm)')))]; unreal.log(f'EM water {ok} {ML.get_material_expression_input_names(w)}'); done(m, e, [('return', P.MP_BASE_COLOR), ('ON', P.MP_NORMAL), ('RG', P.MP_ROUGHNESS)])
if not want or 'sky' in want:
    m = new('M_sky', shading_model=unreal.MaterialShadingModel.MSM_UNLIT, two_sided=True)
    if not EL.does_asset_exist(T + 'T_sky'):
        k = unreal.AssetImportTask(); k.filename = R + '/Export/sky.exr'; k.destination_path = T.rstrip('/'); k.destination_name = 'T_sky'; k.automated = True; k.save = True; AT.import_asset_tasks([k]); got = [str(p) for p in k.imported_object_paths]; unreal.log(f'EM sky picture {got}')
        if not EL.does_asset_exist(T + 'T_sky'): EL.rename_asset(got[0].split('.')[0], T + 'T_sky')
        x = unreal.load_asset(T + 'T_sky'); x.set_editor_property('address_y', unreal.TextureAddress.TA_CLAMP); x.set_editor_property('srgb', False); EL.save_loaded_asset(x)
    e = custom(m, ('''float3 d=normalize(WP-Cam).xzy; float2 u=float2(atan2(d.z,d.x)/6.2831853+.5+SHIFT, .5-asin(clamp(max(d.y,.004),-1,1))/3.14159265); float3 c=Texture2DSampleLevel(Sky,Material.Wrap_WorldGroupSettings,u,0).rgb; return min(c,60)*K''' + os.environ.get('SKYDBG', '') + ';').replace('SHIFT', '__SHIFT__'.replace('__SHIFT__', str(float(os.environ.get('SKYSHIFT', '0'))))), {'WP': ex(m, 'WorldPosition'), 'Cam': ex(m, 'CameraPositionWS'), 'Sky': ex(m, 'TextureObject', texture=unreal.load_asset(T + 'T_sky'), sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR), 'K': ex(m, 'ScalarParameter', parameter_name='Bright', default_value=1.0)}); done(m, e, [('return', P.MP_EMISSIVE_COLOR)])
if not want or 'fx' in want:
    cd = lambda m: ex(m, 'PerInstanceCustomData3Vector', -500, 0, data_index=0); ca = lambda m: ex(m, 'PerInstanceCustomData', -500, 200, data_index=3)
    m = new('M_FxGlow', shading_model=unreal.MaterialShadingModel.MSM_UNLIT, used_with_instanced_static_meshes=True); done(m, custom(m, 'return C*18;', {'C': cd(m)}), [('return', P.MP_EMISSIVE_COLOR)])
    m = new('M_FxWet', used_with_instanced_static_meshes=True); done(m, custom(m, 'RG=.22; return C;', {'C': cd(m)}, [('RG', F1)]), [('return', P.MP_BASE_COLOR), ('RG', P.MP_ROUGHNESS)])
    m = new('M_FxDust', blend_mode=unreal.BlendMode.BLEND_TRANSLUCENT, used_with_instanced_static_meshes=True, two_sided=True, translucency_lighting_mode=unreal.TranslucencyLightingMode.TLM_VOLUMETRIC_NON_DIRECTIONAL); done(m, custom(m, LIB.replace('float3 P=WP.xzy/100, N=normalize(VN.xzy);', '') + 'float2 q=UV*2-1; float cl=floor(frac(Sd*7.31)*16); float2 g=(float2(fmod(cl,4),floor(cl/4))+clamp(q*.44+.5,.02,.98))/4; float l=dot(E.tx(Sh,g),float3(.3,.4,.3)); OP=saturate(l*4.5-.04)*smoothstep(1,.8,length(q))*saturate(A*1.5); return C*(.35+l*2.6);', {'C': cd(m), 'A': ca(m), 'Sd': ex(m, 'PerInstanceCustomData', -500, 300, data_index=4), 'Sh': texo(m, 'T_smoke_thick'), 'UV': ex(m, 'TextureCoordinate')}, [('OP', F1)]), [('return', P.MP_BASE_COLOR), ('OP', P.MP_OPACITY)])
    m = new('M_flame', shading_model=unreal.MaterialShadingModel.MSM_UNLIT, used_with_instanced_static_meshes=True); done(m, custom(m, 'float h=saturate((WP.z-OP.z)*.18+.5); return lerp(float3(1,.42,.09),float3(1,.75,.38),1-h)*22;', {'WP': ex(m, 'WorldPosition'), 'OP': ex(m, 'ObjectPositionWS')}), [('return', P.MP_EMISSIVE_COLOR)])
    m = new('M_hidden', used_with_skeletal_mesh=True, blend_mode=unreal.BlendMode.BLEND_MASKED); done(m, custom(m, 'return 0;', {}, typ=F1), [('return', P.MP_OPACITY_MASK)])
    m = new('M_overlay', blend_mode=unreal.BlendMode.BLEND_TRANSLUCENT, shading_model=unreal.MaterialShadingModel.MSM_UNLIT, used_with_skeletal_mesh=True); done(m, custom(m, 'float f=pow(1-saturate(dot(normalize(V),normalize(N))),2); OP=saturate(Flash*(.35+f)*.8+Glow*f); return float3(1,.55,.35)*Flash*1.1+GlowColor.rgb*Glow*f*1.7;', {'V': ex(m, 'CameraVectorWS'), 'N': ex(m, 'VertexNormalWS'), 'Flash': ex(m, 'ScalarParameter', parameter_name='Flash', default_value=0), 'Glow': ex(m, 'ScalarParameter', parameter_name='Glow', default_value=0), 'GlowColor': ex(m, 'VectorParameter', parameter_name='GlowColor')}, [('OP', F1)]), [('return', P.MP_EMISSIVE_COLOR), ('OP', P.MP_OPACITY)])
if not want or 'boss' in want: # the curtain of fire at the doors of an arena, and what is drawn on its floor
    NL = LIB.replace('float3 P=WP.xzy/100, N=normalize(VN.xzy);', ''); sp = lambda m, n, v: ex(m, 'ScalarParameter', parameter_name=n, default_value=v)
    m = new('M_veil', blend_mode=unreal.BlendMode.BLEND_ADDITIVE, shading_model=unreal.MaterialShadingModel.MSM_UNLIT, two_sided=True)
    done(m, custom(m, NL + 'float y=(WP.z-OP.z)/100+1.8, x=(WP.y-OP.y)/100; float h=y/2.7; float n1=1.3*E.gn(float3(x*.9,y*.55-Tm*1.0,Tm*.2)), n2=1.3*E.gn(float3(x*2.4,y*1.2-Tm*2.1,3)), n3=1.3*E.gn(float3(x*6,y*2.8-Tm*3.4,7)); float s=smoothstep(-.3,.85,n1+n2*.5+.5-h*1.15); float e=smoothstep(1.65,1.35,abs(x)); float v=s*(n3*.5+.75)*e*On; return lerp(float3(1,.16,.02),float3(1,.55,.16),saturate(v*1.3))*v*(v*1.6+.35)*.75;', {'WP': ex(m, 'WorldPosition'), 'OP': ex(m, 'ObjectPositionWS'), 'Tm': ex(m, 'Time'), 'On': sp(m, 'On', 1)}), [('return', P.MP_EMISSIVE_COLOR)])
    m = new('M_wall', blend_mode=unreal.BlendMode.BLEND_ADDITIVE, shading_model=unreal.MaterialShadingModel.MSM_UNLIT, two_sided=True, used_with_instanced_static_meshes=True) # long curtains that follow the ground: UV.y is the height
    done(m, custom(m, NL + 'float y=UV.y*H, x=(WP.x+WP.y)/100, h=UV.y; float n1=1.3*E.gn(float3(x*.45,y*.34-Tm*.8,Tm*.2)), n2=1.3*E.gn(float3(x*1.3,y*.8-Tm*1.6,3)), n3=1.3*E.gn(float3(x*3.6,y*1.9-Tm*3.0,7)); float s=smoothstep(-.25,.9,n1+n2*.5+.55-h*1.35); float v=s*(n3*.5+.75)*On*saturate(D/250); return lerp(float3(1,.16,.02),float3(1,.55,.16),saturate(v*1.3))*v*(v*1.4+.3)*.55;', {'UV': ex(m, 'TextureCoordinate'), 'WP': ex(m, 'WorldPosition'), 'Tm': ex(m, 'Time'), 'On': sp(m, 'On', 1), 'H': sp(m, 'H', 5), 'D': ex(m, 'PixelDepth')}), [('return', P.MP_EMISSIVE_COLOR)])
    m = new('M_circle', material_domain=unreal.MaterialDomain.MD_DEFERRED_DECAL, blend_mode=unreal.BlendMode.BLEND_TRANSLUCENT)
    done(m, custom(m, NL + '''float2 q=UV*2-1; float r=length(q), a=atan2(q.y,q.x); float line_=0, n=E.noise(float3(q*7,Tm*.6)); float3 c=Tint.rgb;
if(Kind<.5){ float g=saturate(K/.3), f=saturate((1-K)/.12); float t=a+Tm*.5; line_=smoothstep(.022,.006,abs(r-.965*g))+smoothstep(.014,.004,abs(r-.86*g))*.8; float sp_=frac(t/6.2831853*24); line_+=smoothstep(.12,.05,abs(sp_-.5))*step(.875*g,r)*step(r,.95*g); float2 u=float2(cos(t),sin(t))*r; float st=1; for(int i=0;i<3;i++){ float b=i*2.0943951; float d=dot(u,float2(cos(b),sin(b))); st=min(st,abs(d-.42*g)); st=min(st,abs(d+.42*g)); } line_+=smoothstep(.014,.003,st)*step(r,.84*g)*.8; line_=line_*(1+n)+smoothstep(1,.2,r)*.10*K; line_*=f*step(r,1); }
else if(Kind<1.5){ float w=sqrt(K); line_=smoothstep(.13,0,abs(r-w*.9))*(1-K)*(1.2+n); }
else { float w=E.noise(float3(q*3.1,2))*.5+E.noise(float3(q*8,5))*.25; float k=abs(frac(a/6.2831853*7+w*.55)-.5); line_=smoothstep(.10*(1-r)+.012,0,k)*smoothstep(1,.35,r+w*.3)*(Kind>2.5?(.35+K)*1.6:(1-K)*1.4); }
OP=saturate(line_)*.25; return c*min(max(line_,0),2)*1.5;''', {'UV': ex(m, 'TextureCoordinate'), 'Tm': ex(m, 'Time'), 'Kind': sp(m, 'Kind', 0), 'K': sp(m, 'K', 0), 'Tint': ex(m, 'VectorParameter', parameter_name='Tint', default_value=unreal.LinearColor(3.6, .95, .14, 1))}, [('OP', F1)]), [('return', P.MP_EMISSIVE_COLOR), ('OP', P.MP_OPACITY)])
if not want or 'char' in want:
    m = new('M_char', blend_mode=unreal.BlendMode.BLEND_MASKED, two_sided=True, used_with_skeletal_mesh=True); tp = lambda n, d, s: ex(m, 'TextureSampleParameter2D', -800, 0, parameter_name=n, texture=unreal.load_asset(d), sampler_type=s); ST = unreal.MaterialSamplerType; sc = lambda n, v: ex(m, 'ScalarParameter', parameter_name=n, default_value=v)
    c = tp('Color', '/Engine/EngineMaterials/DefaultDiffuse', ST.SAMPLERTYPE_COLOR); n = tp('Normal', '/Engine/EngineMaterials/DefaultNormal', ST.SAMPLERTYPE_NORMAL); o = tp('Orm', '/Engine/EngineMaterials/DefaultDiffuse', ST.SAMPLERTYPE_COLOR)
    o.set_editor_property('texture', unreal.load_asset('/InterchangeAssets/gltf/Textures/T_White_Linear') or o.get_editor_property('texture')); o.set_editor_property('sampler_type', ST.SAMPLERTYPE_LINEAR_COLOR)
    e = custom(m, LIB.replace('float3 P=WP.xzy/100, N=normalize(VN.xzy);', '') + 'float3 q=PS*.09; float d=E.noise(q)*.5+E.noise(q*2.7)*.3+.5; float D=Dissolve*1.35; MK=(A>.4||Solid>.5) && d>D-.15 ? 1 : 0; float ed=Dissolve>0? smoothstep(.12,0,d-D+.1):0; EM=float3(1,.28,.05)*ed*40+Shine.rgb*(Dissolve>0?0:1); RG=clamp(O.g*Rough,.12,1); MT=O.b*Metal; return C*Tint.rgb;', {'C': c, 'A': ex(m, 'ScalarParameter', parameter_name='_', default_value=1), 'O': o, 'PS': ex(m, 'LocalPosition'), 'Dissolve': sc('Dissolve', 0), 'Solid': sc('Solid', 1), 'Shine': ex(m, 'VectorParameter', parameter_name='Shine', default_value=unreal.LinearColor(0, 0, 0, 1)), 'Rough': sc('Rough', 1), 'Metal': sc('Metal', 1), 'Tint': ex(m, 'VectorParameter', parameter_name='Tint', default_value=unreal.LinearColor(1, 1, 1, 1))}, [('MK', F1), ('EM', F3), ('RG', F1), ('MT', F1)])
    ML.connect_material_expressions(c, 'A', e, 'A'); ML.connect_material_property(n, 'RGB', P.MP_NORMAL); done(m, e, [('return', P.MP_BASE_COLOR), ('MK', P.MP_OPACITY_MASK), ('EM', P.MP_EMISSIVE_COLOR), ('RG', P.MP_ROUGHNESS), ('MT', P.MP_METALLIC)])
    dr = new('M_dragon', blend_mode=unreal.BlendMode.BLEND_MASKED, two_sided=True, used_with_skeletal_mesh=True); tp = lambda n, d, s: ex(dr, 'TextureObjectParameter', -800, 0, parameter_name=n, texture=unreal.load_asset(d), sampler_type=s); sc = lambda n, v: ex(dr, 'ScalarParameter', parameter_name=n, default_value=v); vi = lambda e: (lambda v: (ML.connect_material_expressions(e, '', v, ''), v)[1])(ex(dr, 'VertexInterpolator'))
    e = custom(dr, LIB.replace('float3 P=WP.xzy/100, N=normalize(VN.xzy);', '') + '''float3 C=E.tx(Color,UV), nb=E.nm(Normal,UV); float lb=dot(Texture2DSampleBias(Color,E.S(),UV,2).rgb,.333), body=smoothstep(.055,.028,lb); float3 N=normalize(PN),P=PP/100; float3 w=pow(abs(N),6); w/=w.x+w.y+w.z; float k=1/Tile;
float2 ua=float2(P.y,-P.z)*k,ub=float2(P.x,-P.z)*k,uc=P.xy*k; float3 d=E.tx(SD,ua)*w.x+E.tx(SD,ub)*w.y+E.tx(SD,uc)*w.z; float3 a=E.nm(SN,ua),b=E.nm(SN,ub),c=E.nm(SN,uc); float3 dn=(float3(0,a.x,-a.y)*w.x+float3(b.x,0,-b.y)*w.y+float3(c.x,c.y,0)*w.z)*1.7; dn-=N*dot(dn,N);
float3 px=DDX(P),py=DDY(P); float2 ux=DDX(UV),uy=DDY(UV); float3 p2=cross(py,N),p1=cross(N,px); float3 T=p2*ux.x+p1*uy.x,B=p2*ux.y+p1*uy.y; float sg=dot(cross(px,py),N)<0?-1:1; float mx=sg*rsqrt(max(max(dot(T,T),dot(B,B)),1e-20)); T*=mx; B*=mx;
float l=dot(d,.333); float2 t=float2(dot(dn,T),dot(dn,B)); float wr=E.gn(P*3.2)*.5+E.gn(P*float3(9,9,3))*.35, vein=smoothstep(.10,.0,abs(E.gn(P*2.1+E.gn(P*5)*.25)));
ON=normalize(float3(nb.xy*lerp(1,.8,body)+t*body,nb.z)); RG=lerp(clamp(.62+wr*.2,.3,1),clamp(.62-l*2.2,.3,.8),body); float D=Dissolve*1.35, ds=E.noise(PS*.09)*.5+E.noise(PS*.243)*.3+.5; MK=ds-D+.15>0?1:0; float ed=Dissolve>0?smoothstep(.12,0,ds-D+.1):0; EM=float3(1,.28,.05)*ed*40;
float3 wing=C*float3(.62,.36,.29)*(1+wr*.7)*(1-vein*.35), skin=pow(d*2.2,1.35)*float3(.40,.36,.36)*lerp(.7,1.6,saturate(lb*22)); return lerp(wing,skin,body)*Tint.rgb;''', {'Color': tp('Color', '/Engine/EngineMaterials/DefaultDiffuse', ST.SAMPLERTYPE_COLOR), 'Normal': tp('Normal', '/Engine/EngineMaterials/DefaultNormal', ST.SAMPLERTYPE_NORMAL), 'UV': ex(dr, 'TextureCoordinate'), 'PP': vi(ex(dr, 'PreSkinnedPosition')), 'PN': vi(ex(dr, 'PreSkinnedNormal')), 'PS': ex(dr, 'LocalPosition'), 'SD': texo(dr, 'T_scales_diff'), 'SN': texo(dr, 'T_scales_nor'), 'Tile': sc('Tile', 2.7), 'Dissolve': sc('Dissolve', 0), 'Tint': ex(dr, 'VectorParameter', parameter_name='Tint', default_value=unreal.LinearColor(1, 1, 1, 1))}, [('ON', F3), ('RG', F1), ('EM', F3), ('MK', F1)])
    done(dr, e, [('MK', P.MP_OPACITY_MASK), ('return', P.MP_BASE_COLOR), ('ON', P.MP_NORMAL), ('RG', P.MP_ROUGHNESS), ('EM', P.MP_EMISSIVE_COLOR)])
    for who in sorted(os.listdir(R + '/Emberfall/Content/Emberfall/Chars')):
        for p in EL.list_assets('/Game/Emberfall/Chars/' + who):
            sk = EL.load_asset(p.split('.')[0]) if '/SkeletalMeshes/' in p and p.split('.')[-1] == who else None
            if not isinstance(sk, unreal.SkeletalMesh): continue
            L = list(sk.materials); bb = sk.get_bounds(); unreal.log(f'EM size {who} {bb.box_extent}')
            for k, s in enumerate(L):
                a = s.material_interface; b = a.get_editor_property('parent').get_name() if a and isinstance(a, unreal.MaterialInstanceConstant) else ''
                if who == 'dragon' and k == 0 and a and a.get_name().startswith('MC_'): ML.set_material_instance_parent(a, dr); ML.update_material_instance(a); EL.save_loaded_asset(a); unreal.log('EM the dragons have scales')
                if not b or a.get_name().startswith('MC_'): continue
                nme = f'MC_{who}_{k}'; q = f'{D}/{nme}'
                if EL.does_asset_exist(q): EL.delete_asset(q)
                y = AT.create_asset(nme, D, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew()); ML.set_material_instance_parent(y, dr if who == 'dragon' and k == 0 else m)
                g = lambda t: ML.get_material_instance_texture_parameter_value(a, t); f = lambda t: ML.get_material_instance_scalar_parameter_value(a, t); ML.set_material_instance_texture_parameter_value(y, 'Color', g('BaseColorTexture')); ML.set_material_instance_texture_parameter_value(y, 'Normal', g('NormalTexture')); ML.set_material_instance_texture_parameter_value(y, 'Orm', g('MetallicRoughnessTexture')); ML.set_material_instance_scalar_parameter_value(y, 'Rough', f('RoughnessFactor')); ML.set_material_instance_scalar_parameter_value(y, 'Metal', f('MetallicFactor')); col = ML.get_material_instance_vector_parameter_value(a, 'BaseColorFactor'); ML.set_material_instance_vector_parameter_value(y, 'Tint', col); ML.set_material_instance_vector_parameter_value(y, 'Shine', unreal.LinearColor(6, 60, 80, 1) if 'eye' in str(s.material_slot_name).lower() else unreal.LinearColor(1.3, .5, .08, 1) if 'lamp_orb' in str(s.material_slot_name) else unreal.LinearColor(.8, 3, 3.6, 1) if 'lamp_glass' in str(s.material_slot_name) else unreal.LinearColor(0, 0, 0, 1)); solid = 'Opaque' in b; ML.set_material_instance_scalar_parameter_value(y, 'Solid', 1 if solid else 0); ghost = 'Blend' in b and col.a < .05
                if ghost: y = unreal.load_asset(D + '/M_hidden')
                s.material_interface = y; L[k] = s; unreal.log(f'EM char {who} {k} {s.material_slot_name} {b}{" hidden" if ghost else ""}')
            sk.set_editor_property('materials', L); EL.save_loaded_asset(sk)
    EL.save_directory(D, only_if_is_dirty=True)
if not want or 'prop' in want: # things that stand around: the imported pictures on a material that instances and Nanite may use
    ST = unreal.MaterialSamplerType; W = '/InterchangeAssets/gltf/Textures/T_White_Linear'
    def prop(name, body, cut=False, moss=False):
        m = new(name, two_sided=True, used_with_nanite=True, used_with_instanced_static_meshes=True, blend_mode=unreal.BlendMode.BLEND_MASKED if cut else unreal.BlendMode.BLEND_OPAQUE)
        tp = lambda n, d, s: ex(m, 'TextureSampleParameter2D', -800, 0, parameter_name=n, texture=unreal.load_asset(d), sampler_type=s); c = tp('Color', '/Engine/EngineMaterials/DefaultDiffuse', ST.SAMPLERTYPE_COLOR); n = tp('Normal', '/Engine/EngineMaterials/DefaultNormal', ST.SAMPLERTYPE_NORMAL); o = tp('Orm', W, ST.SAMPLERTYPE_LINEAR_COLOR); sc = lambda n, v: ex(m, 'ScalarParameter', parameter_name=n, default_value=v)
        e = custom(m, (LIB if moss else '') + 'RG=clamp(O.g*Rough,.08,1); MT=O.b*Metal; MK=A; ' + body, {'C': c, 'A': c, 'O': o, 'Rough': sc('Rough', 1), 'Metal': sc('Metal', 1), 'Tint': ex(m, 'VectorParameter', parameter_name='Tint', default_value=unreal.LinearColor(1, 1, 1, 1)), **({**world(m), 'MD': texo(m, 'T_moss_diff')} if moss else {})}, [('RG', F1), ('MT', F1), ('MK', F1)])
        ML.connect_material_expressions(c, 'A', e, 'A'); ML.connect_material_property(n, 'RGB', P.MP_NORMAL); done(m, e, [('return', P.MP_BASE_COLOR), ('RG', P.MP_ROUGHNESS), ('MT', P.MP_METALLIC)] + ([('MK', P.MP_OPACITY_MASK)] if cut else [])); return m
    rock = 'float3 c=C*Tint.rgb, g=E.tri(MD,P*{q},E.w3(N)); float l=dot(c,.33), lg=dot(g,.33); float k={k}; float wet=smoothstep(2.6,.3,P.y); RG=lerp(RG,.25,wet); return lerp(lerp(c,l,{d})*{t},lerp(lg,g,.55)*float3(.42,.43,.31),k)*lerp(1,.42,wet);'
    PP = {'plain': prop('M_prop', 'return C*Tint.rgb;'), 'cut': prop('M_propcut', 'return C*Tint.rgb;', cut=True), 'rock': prop('M_proprock', rock.format(q='.5', k='smoothstep(.5,.9,N.y+E.noise(P*.45)*.35)*.75', d='.45', t='float3(.62,.6,.6)'), moss=True), 'grave': prop('M_propgrave', rock.format(q='.9', k='smoothstep(.45,.95,N.y*.8+E.noise(P*2.1)*.4+.12)*.7', d='.35', t='.62'), moss=True)}
    import re
    for d in ('Props', 'Weapons'):
        for path in EL.list_assets('/Game/Emberfall/' + d):
            if '/StaticMeshes/' not in path: continue
            sm = EL.load_asset(path.split('.')[0]); kind = path.split('/')[4]
            for k, s in enumerate(sm.static_materials):
                a = s.material_interface
                if str(s.material_slot_name) == 'flame': sm.set_material(k, unreal.load_asset(D + '/M_flame')); continue
                if not isinstance(a, unreal.MaterialInstanceConstant) : continue
                if a.get_name().startswith('MP_'):
                    if kind == 'highcross': ML.set_material_instance_vector_parameter_value(a, 'Tint', unreal.LinearColor(.17, .16, .145, 1)); EL.save_loaded_asset(a)
                    continue
                b = a.get_editor_property('parent').get_name(); q = 'cut' if 'Mask' in b or 'Blend' in b else 'rock' if re.match('cliff|crag|rocks|boulder|mossrock', kind) else 'grave' if re.match('grave|cross|highcross|menhir|mourner|statue|effigy|niche', kind) else 'plain'; nme = f'MP_{kind}_{a.get_name()}'; y = unreal.load_asset(f'{D}/{nme}') if EL.does_asset_exist(f'{D}/{nme}') else AT.create_asset(nme, D, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew()); ML.set_material_instance_parent(y, PP[q])
                for t, u in (('Color', 'BaseColorTexture'), ('Normal', 'NormalTexture'), ('Orm', 'MetallicRoughnessTexture')):
                    x = ML.get_material_instance_texture_parameter_value(a, u)
                    if x: ML.set_material_instance_texture_parameter_value(y, t, x)
                for t, u in (('Rough', 'RoughnessFactor'), ('Metal', 'MetallicFactor')): ML.set_material_instance_scalar_parameter_value(y, t, ML.get_material_instance_scalar_parameter_value(a, u))
                ML.set_material_instance_vector_parameter_value(y, 'Tint', ML.get_material_instance_vector_parameter_value(a, 'BaseColorFactor') if kind != 'highcross' else unreal.LinearColor(.17, .16, .145, 1)); sm.set_material(k, y); unreal.log(f'EM prop {kind} {a.get_name()} {b} -> {q}')
            EL.save_loaded_asset(sm)
    for n, src, v in (('grass', 'Grass_01/mi_Grass_01_01', dict(AlbedoBrightness=.42, Desaturation=.12, **{'Subsurface Brightness': 1.1})), ('fern', 'Fern_01/mi_Fern_01_01', dict(AlbedoBrightness=.5, **{'Subsurface Brightness': 1.2}))):
        nme = 'MG_' + n; EL.does_asset_exist(f'{D}/{nme}') and EL.delete_asset(f'{D}/{nme}'); y = AT.create_asset(nme, D, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew()); ML.set_material_instance_parent(y, unreal.load_asset('/Game/RuinedCrypt/Foliage/' + src)); [ML.set_material_instance_scalar_parameter_value(y, a, b) for a, b in v.items()]
    EL.save_directory(D, only_if_is_dirty=True)
if 'ship' in want: # what stands about on the liner (furnish.py): salt, dust on whatever lies open, and the damp of years
    ST = unreal.MaterialSamplerType; W = '/InterchangeAssets/gltf/Textures/T_White_Linear'
    for name, cut in (('M_shipprop', False), ('M_shipleaf', True)):
        m = new(name, two_sided=True, used_with_nanite=True, used_with_instanced_static_meshes=True, blend_mode=unreal.BlendMode.BLEND_MASKED if cut else unreal.BlendMode.BLEND_OPAQUE)
        tp = lambda n, d, s: ex(m, 'TextureSampleParameter2D', -800, 0, parameter_name=n, texture=unreal.load_asset(d), sampler_type=s); c = tp('Color', '/Engine/EngineMaterials/DefaultDiffuse', ST.SAMPLERTYPE_COLOR); n = tp('Normal', '/Engine/EngineMaterials/DefaultNormal', ST.SAMPLERTYPE_NORMAL); o = tp('Orm', '/Engine/EngineMaterials/DefaultDiffuse', ST.SAMPLERTYPE_COLOR); o.set_editor_property('texture', unreal.load_asset(W)); o.set_editor_property('sampler_type', ST.SAMPLERTYPE_LINEAR_COLOR); sc = lambda n, v: ex(m, 'ScalarParameter', parameter_name=n, default_value=v)
        e = custom(m, LIB + 'float3 c=lerp(C,dot(C,float3(.3,.45,.25)),Grey)*Tint.rgb; float g=saturate(.35+E.noise(P*1.3)*.5+E.noise(P*5.1)*.35)*Wear; float d=saturate(smoothstep(.45,.95,N.y)*(.6+E.noise(P*3.7)*.6))*Dust; RG=clamp(lerp(O.g*Rough,.8,max(d,g*.45)),.12,1); MT=O.b*Metal*(1-.7*d); AO=lerp(1,O.r,.8); MK=A; c=lerp(c,lerp(dot(c,.33),c,.7)*float3(.58,.52,.44),g); float ru=smoothstep(.1,.5,E.noise(P*2.3+4)*.9+E.noise(P*9.7)*.55+Rust*.5-.25)*saturate(Rust); c=lerp(c,float3(.17,.075,.032)*(.7+E.noise(P*17)*.6),ru); RG=lerp(RG,.9,ru); MT*=1-ru; c=max(lerp(c,float3(.21,.2,.185),d),0); float3 p=P-float3(2400,0,0); float zn=p.y>21?3:(p.x<15||(p.x>61&&p.x<99&&p.y>6.5))?1:2; EM=(c+.012)*AO*lerp(float3(.075,.05,.06),float3(.085,.072,.06),step(zn,Power+.5))*(.7+.3*N.y)*smoothstep(42.4,41,p.y)*Seen; /* what the eye finds in the dark: M_cruise has the same */ return c;', {'Power': ex(m, 'CollectionParameter', collection=unreal.load_asset(D + '/MPC_Cruise'), parameter_name='Power'), 'Seen': sc('Seen', .9), 'Grey': sc('Grey', 0), 'Rust': sc('Rust', 0), 'C': c, 'A': c, 'O': o, 'Rough': sc('Rough', 1), 'Metal': sc('Metal', 1), 'Wear': sc('Wear', .6), 'Dust': sc('Dust', .5), 'Tint': ex(m, 'VectorParameter', parameter_name='Tint', default_value=unreal.LinearColor(1, 1, 1, 1)), **world(m)}, [('RG', F1), ('MT', F1), ('AO', F1), ('MK', F1), ('EM', F3)])
        ML.connect_material_expressions(c, 'A', e, 'A'); ML.connect_material_property(n, 'RGB', P.MP_NORMAL); done(m, e, [('return', P.MP_BASE_COLOR), ('RG', P.MP_ROUGHNESS), ('MT', P.MP_METALLIC), ('AO', P.MP_AMBIENT_OCCLUSION), ('EM', P.MP_EMISSIVE_COLOR)] + ([('MK', P.MP_OPACITY_MASK)] if cut else []))
    EL.save_directory(D, only_if_is_dirty=True)
unreal.log('EM materials done')
if not want or 'nun' in want: # she has bones (nun.py): the same pictures on the same material, made for a skin
    for n in ('M_propskin', 'MC_nun_0', 'MC_nun_1'):
        if EL.does_asset_exist(f'{D}/{n}'): EL.delete_asset(f'{D}/{n}')
    m = EL.duplicate_asset(f'{D}/M_prop', f'{D}/M_propskin'); m.set_editor_property('used_with_skeletal_mesh', True); m.set_editor_property('used_with_nanite', False); ML.recompile_material(m); EL.save_loaded_asset(m)
    sk = unreal.load_asset('/Game/Emberfall/Chars/nun/nun/SkeletalMeshes/nun'); L = list(sk.materials)
    for k, s in enumerate(L):
        y = EL.duplicate_asset(f'{D}/MP_nun_{s.material_slot_name}', f'{D}/MC_nun_{k}'); ML.set_material_instance_parent(y, m); ML.update_material_instance(y); EL.save_loaded_asset(y); s.material_interface = y; L[k] = s; unreal.log(f'EMBER nun {k} {s.material_slot_name} {ML.get_material_instance_texture_parameter_value(y, "Color").get_name()}')
    sk.set_editor_property('materials', L); EL.save_loaded_asset(sk)
