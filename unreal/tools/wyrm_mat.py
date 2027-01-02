# the dragon's skin -> /Game/Emberfall/Mat/M_wyrm, MC_wyrm (solid: the mother), MC_wyrm_cut (can come apart: the young).   sh unreal/tools/ue.sh unreal/tools/wyrm_mat.py
import os, sys
sys.argv = [sys.argv[0], 'wyrm'] # a name keeps the head of materials.py from making its own again
exec(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'materials.py'), encoding='utf8').read().split("\nscan('riev'")[0])
B = '/Game/QuadrapedCreatures/MountainDragon/Textures/T_MOUNTAIN_DRAGON_'; ST = unreal.MaterialSamplerType
m = new('M_wyrm', two_sided=True, used_with_skeletal_mesh=True, used_with_nanite=True, shading_model=unreal.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
EYE = (.6767, .9167, .0125)   # both eyes lie on the same spot of the picture, one of them upside down: the lids close evenly from both sides. A lid is a piece of the skin behind the eye
lid = custom(m, 'float2 e=(UV-Eye.xy)/Eye.z; float open=(1-Shut)*1.5*sqrt(saturate(1-e.x*e.x/5)); return length(e)<2.25&&abs(e.y)>=open&&Shut>.01?float2(.893,.283)+e*.008:UV;', {'UV': ex(m, 'TextureCoordinate'), 'Shut': ex(m, 'ScalarParameter', parameter_name='Shut', default_value=0), 'Eye': ex(m, 'VectorParameter', parameter_name='Eye', default_value=unreal.LinearColor(*EYE, 1))}, [], unreal.CustomMaterialOutputType.CMOT_FLOAT2)
def tp(f, s): q = ex(m, 'TextureSample', -900, 0, texture=unreal.load_asset(f), sampler_type=s); ML.connect_material_expressions(lid, '', q, 'UVs'); return q
def kind(f): # what the seller's picture is saved as decides how it has to be read
    a = unreal.load_asset(f); c = a.get_editor_property('compression_settings'); K = unreal.TextureCompressionSettings; return ST.SAMPLERTYPE_NORMAL if c == K.TC_NORMALMAP else ST.SAMPLERTYPE_MASKS if c == K.TC_MASKS else ST.SAMPLERTYPE_COLOR if a.get_editor_property('srgb') else ST.SAMPLERTYPE_LINEAR_COLOR if c != K.TC_GRAYSCALE else ST.SAMPLERTYPE_LINEAR_GRAYSCALE
t = {k: tp(f, kind(f)) for k, f in (('C', B + 'ALBEDO'), ('N', B + 'NRM'), ('R', B + 'RoughnessSpecularMetallic'), ('O', B + 'AO'), ('M', '/Game/Emberfall/Chars/wyrm/wyrm/Textures/T_wyrm_mask'), ('F', '/Game/Emberfall/Chars/wyrm/wyrm/Textures/T_wyrm_fire'))}
sc = lambda n, v: ex(m, 'ScalarParameter', parameter_name=n, default_value=v); ve = lambda n, *v: ex(m, 'VectorParameter', parameter_name=n, default_value=unreal.LinearColor(*v, 1))
e = custom(m, LIB.replace('float3 P=WP.xzy/100, N=normalize(VN.xzy);', '') + '''float memb=M.r, way=M.g, gap=M.b, horn=MA*(1-M.r), body=saturate(1-memb-horn); float3 u3=float3(UV*float2(1,1),0);
float big=E.noise(u3*9)*.5+E.noise(u3*23+7)*.3, l=dot(C,.333);
// stone-dark scales with a rust breath in them, tips lighter than the gaps; the membrane keeps its blood
float3 skin=pow(C*1.55,1.28)*lerp(float3(.60,.50,.46),float3(.74,.50,.38),saturate(.5+big))*(1-gap*.72); float3 mem=C*float3(.86,.40,.27)*(.72+.35*big); float3 hor=C*float3(.78,.68,.56)*lerp(.55,1,saturate(l*1.5)); float3 c=skin*body+mem*memb+hor*horn;
// wounds: scales burst open along ragged lines, the more the less life is left
float wl=abs(E.noise(u3*31+3)+E.noise(u3*83)*.45), wz=smoothstep(.30,-.15,E.noise(u3*9+11)+.55-Wound*1.0)*smoothstep(.04,.25,Wound); float cut=smoothstep(.055,.008,wl)*wz*(1-horn)*(1-memb*.8)*(.35+.65*smoothstep(.05,.5,gap)); float soot=smoothstep(.30,.03,wl)*wz*(1-horn);
c*=lerp(1,float3(.30,.16,.13),soot*.8); c=lerp(c,float3(.10,.008,.004),cut*.7);
// the fire climbs from the belly to the lips: between the scales first, then through the skin
float on=FM.r*(1-horn*.8); float bulge=exp(-pow((way-Way)/.17,2))*Heat*on, trail=smoothstep(Way+.05,Way-.5,way)*Heat*on*.35, slow=.6+.4*sin(Tm*1.7+way*9), rest=Rage*on*smoothstep(1,.1,way)*slow*.5; float h=bulge+trail+rest; float flick=.78+.3*E.noise(float3(UV*55,Tm*2.3));
float3 fire=lerp(float3(1,.13,.012),float3(1,.46,.12),saturate(h*gap*1.4)); EM=fire*(pow(gap,1.3)*h*15*flick+h*h*(.15+.55*bulge)*(1-gap*.5)) + float3(1,.17,.02)*cut*(.25+.5*slow)*(.25+Rage);
float2 ei=(UV-Eye.xy)/Eye.z; float eo=(1-Shut)*1.5*sqrt(saturate(1-ei.x*ei.x/5)), ea=abs(ei.y), el=length(ei), shut=Shut>.01&&el<2.25&&ea>=eo?1:0; float iris=smoothstep(1,.82,el)*(1-shut); c*=lerp(1,float3(1.05,.96,.88)*lerp(1,.6,smoothstep(.7,1.8,el))*lerp(.03,1,smoothstep(.05,.2,ea-eo))*lerp(.6,1,smoothstep(0,.13,abs(ea-eo-.5)))*lerp(.7,1,smoothstep(0,.1,abs(ea-eo-.95))),shut); EM+=C*float3(1,.62,.28)*iris*(2.2+Rage*9+Heat*6)*Lid; 
EM+=GlowColor.rgb*Glow*(pow(gap,1.4)*2.2+.02)*body*.13+float3(1,.35,.12)*Flash*(.012+gap*.10);
float lidR=shut; RG=clamp(lerp(RT.r*.95+.10,.50,memb*.5)-horn*.10+soot*.15-cut*.35,.24,.95); RG=lerp(RG,.85,lidR); SP=lerp(.5,.2,lidR)*lerp(1,.25,gap)*AO_; OC=lerp(1,AO_,.85)*(1-gap*.35); SS=C*float3(.95,.26,.10)*memb*.85; ON=normalize(float3(NT.xy*lerp(1.12,1.3,body),NT.z));
float D=Dissolve*1.35, ds=E.noise(float3(UV*26,1))*.5+E.noise(float3(UV*70,4))*.3+.5; MK=ds-D+.15>0?1:0; if(Dissolve>0) EM+=float3(1,.28,.05)*smoothstep(.12,0,ds-D+.1)*40; return c*Tint.rgb;''',
 {'C': t['C'], 'NT': t['N'], 'RT': t['R'], 'AO_': t['O'], 'M': t['M'], 'FM': t['F'], 'MA': ex(m, 'ScalarParameter', parameter_name='_', default_value=0), 'UV': ex(m, 'TextureCoordinate'), 'Tm': ex(m, 'Time'), 'Heat': sc('Heat', 0), 'Way': sc('Way', 0), 'Rage': sc('Rage', .15), 'Wound': sc('Wound', 0), 'Flash': sc('Flash', 0), 'Glow': sc('Glow', 0), 'Lid': sc('Lid', 1), 'Shut': sc('Shut', 0), 'Dissolve': sc('Dissolve', 0), 'GlowColor': ve('GlowColor', 1, .4, .1), 'Tint': ve('Tint', 1, 1, 1), 'Eye': ve('Eye', .6767, .9167, .0125)},
 [('EM', F3), ('RG', F1), ('SP', F1), ('OC', F1), ('SS', F3), ('ON', F3), ('MK', F1)])
ML.connect_material_expressions(t['M'], 'A', e, 'MA'); ML.connect_material_expressions(t['O'], 'R', e, 'AO_')
done(m, e, [('return', P.MP_BASE_COLOR), ('EM', P.MP_EMISSIVE_COLOR), ('RG', P.MP_ROUGHNESS), ('SP', P.MP_SPECULAR), ('OC', P.MP_AMBIENT_OCCLUSION), ('SS', P.MP_SUBSURFACE_COLOR), ('ON', P.MP_NORMAL), ('MK', P.MP_OPACITY_MASK)])
for n in ('MC_wyrm', 'MC_wyrm_cut'):
    q = f'{D}/{n}'; y = EL.load_asset(q) if EL.does_asset_exist(q) else AT.create_asset(n, D, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew()); ML.set_material_instance_parent(y, m)
    if n.endswith('cut'): o = y.get_editor_property('base_property_overrides'); o.set_editor_property('override_blend_mode', True); o.set_editor_property('blend_mode', unreal.BlendMode.BLEND_MASKED); y.set_editor_property('base_property_overrides', o); ML.set_material_instance_scalar_parameter_value(y, 'Rage', .05)
    ML.update_material_instance(y); EL.save_loaded_asset(y); unreal.log(f'EM material {n}')
