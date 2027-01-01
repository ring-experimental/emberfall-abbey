# the moth into the game: pictures, body with its clips, two materials.   sh unreal/tools/ue.sh unreal/tools/moth_ue.py [char] [tex] [mat]     (nothing named: all three)
# See 0..1 how much of her can be seen while no fire falls on her; Reveal 0..1 how far fire has woken the glass; Heat how hard it burns
import os, sys
part = sys.argv[1:] or ['tex', 'char', 'mat']; sys.argv = sys.argv[:1]; HERE = os.path.dirname(os.path.abspath(__file__))
exec(open(os.path.join(HERE, 'materials.py'), encoding='utf8').read().split("\nscan('riev'")[0]); X = os.path.normpath(HERE + '/..') + '/Export/'; C = unreal.TextureCompressionSettings
def task(f, dst, n=''): t = unreal.AssetImportTask(); t.filename = f; t.destination_path = dst; t.destination_name = n; t.automated = True; t.replace_existing = True; t.save = True; return t
if 'tex' in part:
    N = ('T_moth_glass', 'T_moth_mask', 'T_moth_fur'); AT.import_asset_tasks([task(f'{X}tex/{n}.png', '/Game/Emberfall/Tex', n) for n in N])
    for n in N: t = EL.load_asset('/Game/Emberfall/Tex/' + n); t.set_editor_property('compression_settings', C.TC_BC7); t.set_editor_property('srgb', n != 'T_moth_mask'); EL.save_loaded_asset(t); unreal.log(f'EMBER picture {n} {t.blueprint_get_size_x()}')
if 'char' in part: sys.argv = ['x', 'moth']; exec(open(os.path.join(HERE, 'import_chars.py'), encoding='utf8').read())
if 'char' in part:
    d = '/Game/Emberfall/Props/mothling'
    if EL.does_directory_exist(d): EL.delete_directory(d)
    AT.import_asset_tasks([task(X + 'moth/mothling.glb', d)]); [unreal.log(f'EMBER {q}') for q in EL.list_assets(d)]
if 'mat' in part:
    D = '/Game/Emberfall/Mat'; ST = unreal.MaterialSamplerType
    def make(name, code, tex, outs, props):
        m = new(name, blend_mode=unreal.BlendMode.BLEND_MASKED, two_sided=True, used_with_skeletal_mesh=True, used_with_instanced_static_meshes=True); sc = lambda n, v: ex(m, 'ScalarParameter', parameter_name=n, default_value=v)
        i = {n: ex(m, 'TextureObject', -900, 0, texture=EL.load_asset('/Game/Emberfall/Tex/' + t), sampler_type=s) for n, t, s in tex}; i.update({'UV': ex(m, 'TextureCoordinate'), 'PS': ex(m, 'LocalPosition'), 'VN': ex(m, 'VertexNormalWS'), 'CV': ex(m, 'CameraVectorWS'), 'Tm': ex(m, 'Time'), 'SP': ex(m, 'ScreenPosition'), 'See': sc('See', 1), 'Reveal': sc('Reveal', 0), 'Heat': sc('Heat', 1), 'Dissolve': sc('Dissolve', 0), 'Flash': sc('Flash', 0), 'Un': sc('Un', 0), 'Jewel': sc('Jewel', 0), 'Vary': sc('Vary', 0), 'PR': ex(m, 'PerInstanceRandom'), 'Tint': ex(m, 'VectorParameter', parameter_name='Tint', default_value=unreal.LinearColor(1, 1, 1, 1))})
        head = LIB.replace('float3 P=WP.xzy/100, N=normalize(VN.xzy);', '') + 'float ds=E.noise(PS*.09)*.5+E.noise(PS*.243)*.3+.5, D=Dissolve*1.35, ed=Dissolve>0?smoothstep(.12,0,ds-D+.1):0; float ig=InterleavedGradientNoise(Parameters.SvPosition.xy,View.StateFrameIndexMod8); float rim=1-abs(dot(normalize(VN),CV));\n'
        done(m, custom(m, head + code, i, outs), props); return m
    G1 = [('MK', F1), ('EM', F3), ('RG', F1), ('MT', F1)]; PR = [('return', P.MP_BASE_COLOR), ('MK', P.MP_OPACITY_MASK), ('EM', P.MP_EMISSIVE_COLOR), ('RG', P.MP_ROUGHNESS), ('MT', P.MP_METALLIC)]
    wing = make('M_moth_wing', '''float4 g=Texture2DSample(Glass,E.S(),UV); float3 k=Texture2DSample(Mask,E.S(),UV).rgb; float n1=E.gn(float3(UV*9,1)), n2=E.gn(float3(UV*float2(46,46),4)), n3=E.gn(float3(UV*3.1,7));
if(Un>0){ ds=max(0,1-k.b+n1*.12); D=saturate(Un/.7)*1.35; ed=smoothstep(.1,0,ds-D+.13); } // in death she comes undone from the hem inwards
float wake=smoothstep(0,.1,Reveal*1.12-k.b-.02), burn=Reveal>0&&Reveal<.995?smoothstep(.16,0,abs(Reveal*1.12-k.b-.03)):0;
float band=smoothstep(.1,.5,n1*.5+n3)*.34; float3 pale=lerp(float3(.74,.72,.68),float3(.30,.27,.25),saturate(k.g*1.15+k.r*.30+band*.8))*(.9+n2*.22)*lerp(1,.22+.95*frac(PR*3.71),Vary);
float fl=.86+.14*sin(Tm*5.3+n3*6)*sin(Tm*3.1+n1*3)+n1*.2; float hem=smoothstep(.8,.95,k.b), gm=dot(g.rgb,.333); float3 c=pow(max(0,lerp(gm,g.rgb,1.35)),1.75)*lerp(1,float3(1,.42,.14),hem*.8); if(Jewel>0){ float h=frac(PR*7.13)*5; float3 j=h<1?float3(1,.07,.05):h<2?float3(.06,.5,.14):h<3?float3(.07,.2,1):h<4?float3(1,.45,.06):float3(.42,.1,.85); c=lerp(c,j*j*(.3+gm*.8),Jewel); } float3 glass=c*(1-k.r)*(1.3*Heat*fl)*(1+n2*.18);
EM=lerp(pale*float3(.016,.02,.027),glass,wake)+float3(1,.32,.05)*burn*7*(1-k.r*.6)+(Un>0?float3(1,.72,.42)*2.2:float3(1,.28,.05)*40)*ed+(pale*.4+c)*Flash*2; RG=lerp(.92,lerp(.22,.5,k.r),wake); MT=wake*k.r*.7;
float ghost=saturate(See*(.72+band)+saturate(k.g*1.2+k.r*.35)*See*1.1+pow(rim,4)*.25*See); float v=max(ghost,max(wake,burn)); MK=(g.a>.45&&v>ig*.98+.01&&ds>D-.15)?1:0; return lerp(pale,lerp(c*.10,float3(.035,.034,.036),k.r),wake)*Tint.rgb;''', (('Glass', 'T_moth_glass', ST.SAMPLERTYPE_COLOR), ('Mask', 'T_moth_mask', ST.SAMPLERTYPE_LINEAR_COLOR)), G1, PR)
    fur = make('M_moth_fur', '''float4 t=Texture2DSample(Fur,E.S(),UV); bool eye=UV.y>.88&&UV.x<.25, belly=UV.y>.249&&UV.y<.4955, tuft=UV.y>.5&&UV.y<.876; float q=frac((UV.y-.25)/.245*7), gap=belly?pow(saturate(1-sin(q*3.14159)),5):0; float pulse=.75+.25*sin(Tm*2.6);
if(Un>0){ D=saturate((Un-.38)/.6)*1.35; ed=D>0?smoothstep(.1,0,ds-D+.12):0; }
float heart=belly?saturate(E.gn(PS*.05+Tm*.3)*.8+.35)*.35:0; float r=smoothstep(.1,.9,Reveal); EM=float3(1,.30,.045)*(gap*5+heart*.8)*pulse*r*Heat+(eye?float3(1,.22,.03)*(.35+rim*1.6)*r*2.5:0)+t.rgb*float3(.012,.015,.02)*(eye?0:1)+(Un>0?float3(1,.72,.42)*2.2:float3(1,.28,.05)*40)*ed+t.rgb*Flash*1.2;
RG=eye?.16:.88; MT=0; float v=max(See*(eye?2.2:1.25)+pow(rim,3)*.3*See,r); MK=((!tuft||t.a>.33)&&v>ig*.98+.01&&ds>D-.15)?1:0; float3 c=t.rgb*t.rgb*1.15+t.rgb*.08; return (eye?t.rgb*.6:c*lerp(1,float3(.34,.22,.13),r)*(belly?1-gap*.6:1))*Tint.rgb;''', (('Fur', 'T_moth_fur', ST.SAMPLERTYPE_COLOR),), G1, PR)
    sk = EL.load_asset('/Game/Emberfall/Chars/moth/moth/SkeletalMeshes/moth'); L = list(sk.materials)
    for k, s in enumerate(L):
        who = str(s.material_slot_name); q = f'{D}/MC_moth_{k}'
        if EL.does_asset_exist(q): EL.delete_asset(q)
        y = AT.create_asset(f'MC_moth_{k}', D, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew()); ML.set_material_instance_parent(y, wing if 'wing' in who else fur); ML.update_material_instance(y); EL.save_loaded_asset(y); s.material_interface = y; L[k] = s; unreal.log(f'EMBER moth slot {k} {who}')
    sk.set_editor_property('materials', L); EL.save_loaded_asset(sk)
    s = EL.load_asset('/Game/Emberfall/Props/mothling/mothling/StaticMeshes/mothling'); ns = s.get_editor_property('nanite_settings'); ns.enabled = False; s.set_editor_property('nanite_settings', ns); s.set_material(0, wing); EL.save_loaded_asset(s)
