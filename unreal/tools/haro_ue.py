# The captain's own surfaces -> /Game/Emberfall/Mat (M_haro, M_harosteel, MC_haro_*, MP_harosaber_*), his meshes, lower levels of detail:  sh unreal/tools/ue.sh unreal/tools/haro_ue.py [mesh] [mat]      (body: haro.py, clips: build-chars.mjs haro, export.mjs chars, chars.py haro)
# Cloth that is never dry, skin of a drowned man, and the charge he carries: Volt lets lightning crawl over him, Dawn is how far the morning has eaten him.
import unreal, sys, os
EL = unreal.EditorAssetLibrary; ML = unreal.MaterialEditingLibrary; AT = unreal.AssetToolsHelpers.get_asset_tools(); R = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')).replace('\\', '/') + '/'; X = os.environ.get('EM_EXPORT', R + 'Export/'); G = '/Game/Emberfall/'; D = G + 'Mat'; what = sys.argv[1:] or ['mesh', 'mat']; P = unreal.MaterialProperty; ST = unreal.MaterialSamplerType
F1, F3 = unreal.CustomMaterialOutputType.CMOT_FLOAT1, unreal.CustomMaterialOutputType.CMOT_FLOAT3; log = lambda *a: unreal.log('EMBER haro ' + ' '.join(str(q) for q in a))
if 'mesh' in what:
    for f, dst in ((X + 'chars_ue/haro.glb', G + 'Chars/haro'), (X + 'weapons/harosaber.glb', G + 'Weapons/harosaber')):
        if EL.does_directory_exist(dst): EL.delete_directory(dst)
        t = unreal.AssetImportTask(); t.filename = f; t.destination_path = dst; t.automated = True; t.replace_existing = True; t.save = True; AT.import_asset_tasks([t]); k = {}
        for p in EL.list_assets(dst): k.setdefault(EL.load_asset(p).get_class().get_name(), []).append(p.split('.')[-1])
        log(dst, {a: len(b) for a, b in k.items()}, k.get('SkeletalMesh'), k.get('StaticMesh'))
    sk = EL.load_asset(G + 'Chars/haro/haro/SkeletalMeshes/haro'); log('lods', unreal.EditorSkeletalMeshLibrary.regenerate_lod(sk, 4, True, False), [unreal.EditorSkeletalMeshLibrary.get_num_verts(sk, i) for i in range(unreal.EditorSkeletalMeshLibrary.get_lod_count(sk))]); EL.save_loaded_asset(sk)
LIB = '''struct Em {
 float3 h3(int3 v){ uint3 x=uint3(v+65536)*1664525u+1013904223u; x.x+=x.y*x.z; x.y+=x.z*x.x; x.z+=x.x*x.y; x^=x>>16; x.x+=x.y*x.z; x.y+=x.z*x.x; x.z+=x.x*x.y; return float3(x&0xffff)/32767.5-1; }
 float gg(int3 i,float3 f,int3 c){ return dot(h3(i+c),f-float3(c)); }
 float gn(float3 p){ int3 i=int3(floor(p)); float3 f=p-floor(p),u=f*f*f*(f*(f*6-15)+10); return lerp(lerp(lerp(gg(i,f,int3(0,0,0)),gg(i,f,int3(1,0,0)),u.x),lerp(gg(i,f,int3(0,1,0)),gg(i,f,int3(1,1,0)),u.x),u.y),lerp(lerp(gg(i,f,int3(0,0,1)),gg(i,f,int3(1,0,1)),u.x),lerp(gg(i,f,int3(0,1,1)),gg(i,f,int3(1,1,1)),u.x),u.y),u.z)*1.15; }
} E;
'''
def pin(c, **k):
    p = c(); [p.set_editor_property(a, v) for a, v in k.items()]; return p
def made(name, skin):
    p = f'{D}/{name}'
    if EL.does_asset_exist(p): EL.delete_asset(p)
    m = AT.create_asset(name, D, unreal.Material, unreal.MaterialFactoryNew()); m.set_editor_property('two_sided', True)
    if skin: m.set_editor_property('used_with_skeletal_mesh', True); m.set_editor_property('blend_mode', unreal.BlendMode.BLEND_MASKED)
    def ex(c, **k):
        e = ML.create_material_expression(m, getattr(unreal, 'MaterialExpression' + c), -700, 0); [e.set_editor_property(a, v) for a, v in k.items()]; return e
    tp = lambda n, d, s: ex('TextureSampleParameter2D', parameter_name=n, texture=unreal.load_asset(d), sampler_type=s); sc = lambda n, v: ex('ScalarParameter', parameter_name=n, default_value=v); ve = lambda n, *v: ex('VectorParameter', parameter_name=n, default_value=unreal.LinearColor(*v, 1))
    c = tp('Color', '/Engine/EngineMaterials/DefaultDiffuse', ST.SAMPLERTYPE_COLOR); n = tp('Normal', '/Engine/EngineMaterials/DefaultNormal', ST.SAMPLERTYPE_NORMAL); o = tp('Orm', '/InterchangeAssets/gltf/Textures/T_White_Linear', ST.SAMPLERTYPE_LINEAR_COLOR)
    if skin: q = ex('PreSkinnedPosition'); pos = ex('VertexInterpolator'); ML.connect_material_expressions(q, '', pos, '')
    else: pos = ex('LocalPosition')
    I = {'C': c, 'O': o, 'Nt': n, 'PS': pos, 'Tm': ex('Time'), 'Dissolve': sc('Dissolve', 0), 'Volt': sc('Volt', 0), 'Wet': sc('Wet', .5), 'Rough': sc('Rough', 1), 'Metal': sc('Metal', 1), 'Tint': ve('Tint', 1, 1, 1), 'Shine': ve('Shine', 0, 0, 0), 'Blade': sc('Blade', 0), 'Dawn': ve('Dawn', 1., .62, .34)}
    e = ex('Custom', code=LIB + '''float3 p=PS/100; // water runs down him in ropes; what is wet is dark and smooth
float run=E.gn(float3(p.x*26,p.y*26,p.z*2.3+Tm*.16))*.6+E.gn(float3(p.x*61,p.y*61,p.z*6+Tm*.42))*.4; float w=saturate(Wet*(.55+run*1.5)); float3 col=C.rgb*Tint.rgb*lerp(1,.62,w*(1-O.b*Metal)); RG=clamp(lerp(O.g*Rough,.16,w*.8),.07,1); MT=O.b*Metal; NO=normalize(float3(Nt.xy*lerp(1.15,.8,w)+float2(ddx(run),ddy(run))*Wet*.5,Nt.z));
float tk=floor(Tm*17); float3 q=p*float3(5.2,5.2,3.4)+float3(0,0,-Tm*1.3)+frac(tk*float3(.61,.37,.83))*.35; float a=abs(E.gn(q+E.gn(p*13+tk)*.22)), b=abs(E.gn(q*2.3+7)); float gate=smoothstep(1.02-Volt*.42,1.22-Volt*.42,E.gn(float3(p.xy*1.9,p.z*1.5-Tm*2.3)+frac(tk*.37)*5)*.9+.5); float fw=max(fwidth(a),.0012); float v=(smoothstep(.006+fw,.001,a)+.4*smoothstep(.012+fw,.002,b)+.05*smoothstep(.11,0,a))*gate*min(1,Volt*1.2)*(1-Blade); v+=Blade*Volt*(.006+.11*smoothstep(.05,.0,a)*step(.35,frac(tk*.31+p.y)));
float D=Dissolve*1.25, ds=E.gn(p*7)*.45+E.gn(p*19)*.22+.5-(1-p.z*.5)*.22; MK=Dissolve>0?(ds-D+.12>0?1:0):1; float ed=Dissolve>0?smoothstep(.13,0,ds-D+.12):0;
EM=float3(.34,.72,1.)*v*15+Shine.rgb*(Dissolve>0?1-Dissolve:1)+Dawn.rgb*ed*ed*3.2; return col*(1-ed*.5);''', inputs=[pin(unreal.CustomInput, input_name=k) for k in I], output_type=F3, additional_outputs=[pin(unreal.CustomOutput, output_name=a, output_type=t) for a, t in (('RG', F1), ('MT', F1), ('NO', F3), ('MK', F1), ('EM', F3))])
    for k, v in I.items(): ML.connect_material_expressions(v, 'RGB' if k in ('C', 'O', 'Nt') else '', e, k)
    for a, b in (('return', P.MP_BASE_COLOR), ('RG', P.MP_ROUGHNESS), ('MT', P.MP_METALLIC), ('NO', P.MP_NORMAL), ('EM', P.MP_EMISSIVE_COLOR)) + ((('MK', P.MP_OPACITY_MASK),) if skin else ()): log(a, ML.connect_material_property(e, a, b)) if not ML.connect_material_property(e, a, b) else None
    ML.recompile_material(m); EL.save_loaded_asset(m); return m
LOOK = dict(coat=dict(Wet=.48), vest=dict(Wet=.35), skin=dict(Wet=.16), hands=dict(Wet=.16), cap=dict(Wet=.4), trousers=dict(Wet=.6), boot=dict(Wet=.25), capgold=dict(Wet=.2), brass=dict(Wet=.2), eye=dict(Wet=0, Rough=.2))
if 'mat' in what:
    def inst(m, name, a, slot):
        q = f'{D}/{name}'
        if EL.does_asset_exist(q): EL.delete_asset(q)
        y = AT.create_asset(name, D, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew()); ML.set_material_instance_parent(y, m)
        for t, u in (('Color', 'BaseColorTexture'), ('Normal', 'NormalTexture'), ('Orm', 'MetallicRoughnessTexture')):
            x = ML.get_material_instance_texture_parameter_value(a, u)
            if x: ML.set_material_instance_texture_parameter_value(y, t, x)
        for t, u in (('Rough', 'RoughnessFactor'), ('Metal', 'MetallicFactor')): ML.set_material_instance_scalar_parameter_value(y, t, ML.get_material_instance_scalar_parameter_value(a, u))
        ML.set_material_instance_vector_parameter_value(y, 'Tint', ML.get_material_instance_vector_parameter_value(a, 'BaseColorFactor'))
        for k, v in next((v for k, v in LOOK.items() if slot == k or (slot.startswith(k) and k in ('eye', 'boot'))), {}).items(): ML.set_material_instance_scalar_parameter_value(y, k, v)
        if slot.startswith('eye'): ML.set_material_instance_vector_parameter_value(y, 'Shine', unreal.LinearColor(.25, .7, 1.05, 1)); ML.set_material_instance_vector_parameter_value(y, 'Tint', unreal.LinearColor(.75, .95, 1.05, 1))
        return y
    sk = EL.load_asset(G + 'Chars/haro/haro/SkeletalMeshes/haro'); L = list(sk.materials); SRC = [EL.load_asset(p) for p in EL.list_assets(G + 'Chars/haro') if '/Materials/' in p]; by = {a.get_name(): a for a in SRC}; m = made('M_haro', True)
    for k, s in enumerate(L): n = str(s.material_slot_name); a = by.get(n) or by.get('MI_' + n) or next((v for q, v in by.items() if n in q), None); log(k, n, a and a.get_name()); s.material_interface = inst(m, f'MC_haro_{k}', a, n); L[k] = s
    sk.set_editor_property('materials', L); EL.save_loaded_asset(sk)
    w = EL.load_asset(G + 'Weapons/harosaber/harosaber/StaticMeshes/harosaber'); m = made('M_harosteel', False); by = {a.get_name(): a for a in (EL.load_asset(p) for p in EL.list_assets(G + 'Weapons/harosaber') if '/Materials/' in p)}
    for k, s in enumerate(w.static_materials):
        a = s.material_interface if s.material_interface and s.material_interface.get_name() in by else by.get(str(s.material_slot_name)); log('saber', k, s.material_slot_name, a and a.get_name()); y = inst(m, f'MP_harosaber_{k}', a, 'saber'); ML.set_material_instance_scalar_parameter_value(y, 'Wet', .15); ML.set_material_instance_scalar_parameter_value(y, 'Blade', 1); w.set_material(k, y)
    EL.save_loaded_asset(w); EL.save_directory(D, only_if_is_dirty=True)
log('done')
