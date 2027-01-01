# the stones of the walking abbey -> /Game/Emberfall/Maps/Walk (its own map: no other map is opened or changed)     ue.sh unreal/tools/place_walk.py [mat]
import unreal, os, sys, json
arg = sys.argv[1:]; T = os.path.dirname(os.path.abspath(__file__)); R = os.path.normpath(T + '/..') + '/Export/'; G = '/Game/Emberfall/'; RC = '/Game/RuinedCrypt/Environment/'; EL = unreal.EditorAssetLibrary; V = unreal.Vector
if 'mat' in arg or not EL.does_asset_exist(G + 'Mat/M_walk_floor'):
    sys.argv = ['x', 'none']; exec(open(T + '/mat_deep.py', encoding='utf8').read().split("BEL = [")[0]); want = []
    SNOW = '''float ou=max(step(83.2,W.z),step(3633,W.x)); float sn=ou*smoothstep(.72,.95,up)*smoothstep(-.75,.1,n1+n2*.5); c=lerp(c,float3(.5,.56,.64)*(lum*.5+.75),sn*.9); r=lerp(r,.72,sn); n=normalize(lerp(n,N,sn*.7));
'''
    stone('walk_floor', [('pave', .42, (.66, .66, .68), .6)], 'c*=.68;' + SNOW); stone('walk_wall', [('wall', .4, (1.25, 1.28, 1.36), .6)], 'c*=.62;' + SNOW)
    stone('walk_chunk', [('pave', .42, (.66, .66, .68), .6)], 'c*=lerp(.5,.68,smoothstep(.6,.9,up));', loose=True) # the broken floor
    stone('walk_sea', [('cliff', .02, (.5, .62, .78), .9)], 'float ice_=E.noise(P*.021),q=smoothstep(.05,.0,abs(E.noise(P*.05+3)+.4*E.noise(P*.13))); float3 sn=float3(.42,.48,.56); c=lerp(float3(.05,.085,.12),sn,smoothstep(-.35,.25,ice_)); c=lerp(c,float3(.02,.04,.06),q*.7); r=lerp(.18,.75,smoothstep(-.35,.25,ice_)); n=N;')
    stone('walk_ice', [('cliff', .3, (.5, .62, .78), .85)], 'float k=smoothstep(.1,.7,n1+n2*.4); c=lerp(c*.75,float3(.09,.14,.2),k); r=lerp(r,.12,k); n=normalize(lerp(n,N,k*.75));')
    exec(open(os.path.dirname(os.path.abspath(__file__)) + '/mat_deep.py', encoding='utf8').read().split("# ---- bronze, iron")[1].split("# bronze that many hands")[0].split('\n', 1)[1])
    lit = lambda m, i: {'Li': ex(m, 'PerInstanceCustomData', const_default_value=0)}
    thing('walk_wax', 'float v=E.gn(P*5)*.5+.5,q=E.gn(P*float3(9,1.6,9))*.5+.5; c=lerp(float3(.27,.175,.09),float3(.40,.29,.165),v*.6)*(.82+.18*q); r=.36+.2*q; gl=Li*float3(.17,.062,.014)*(.55+.45*v);\n', par=lit, glow=True)
    thing('walk_heart', 'P=(WP.xzy-float3(360000,0,0))/100; float a=E.gn(P*.9)+E.gn(P*2.3)*.5,k=smoothstep(.09,.0,abs(a)),f=smoothstep(-.2,.7,E.gn(P*3.7)); c=lerp(float3(.055,.03,.026),float3(.10,.055,.045),f*.6); r=.55; gl=Glow*(k*float3(5,1.1,.16)+float3(.05,.008,.002));\n', par=lambda m, i: {'Glow': ex(m, 'ScalarParameter', parameter_name='Glow', default_value=.1)}, glow=True)
T = os.path.dirname(os.path.abspath(__file__)); R = os.path.normpath(T + '/..') + '/Export/'; J = json.load(open(R + 'walk.json')); unreal.EditorLoadingAndSavingUtils.new_blank_map(False); AS = unreal.get_editor_subsystem(unreal.EditorActorSubsystem); EV = unreal.EmberLevelTools; K = {}; cube = EL.load_asset('/Engine/BasicShapes/Cube')
for b, m, l, r, s in J['pieces']: K.setdefault((b, m), []).append(unreal.Transform(V(*l), unreal.Rotator(roll=r[2], pitch=r[0], yaw=r[1]), V(*s)))
for (b, m), t in K.items():
    c = EV.make_instances(EL.load_asset(RC + m), t, [], True, 14000, f'walk_{b}_{m.split("_", 1)[1]}').get_component_by_class(unreal.InstancedStaticMeshComponent); c.set_collision_profile_name('NoCollision'); c.set_editor_property('can_ever_affect_navigation', False)
def cubes(L, name, mat, cull): # boxes in heaps
    if not L: return
    t = [unreal.Transform(V(o[0] * 100, o[2] * 100, o[1] * 100), unreal.Rotator(0, 0, y), V(s[0], s[2], s[1])) for o, s, y, _ in L]; a = EV.make_instances(cube, t, [mat] if mat else [], bool(mat), cull, name); return a, a.get_component_by_class(unreal.InstancedStaticMeshComponent)
for k in ('floor', 'wall', 'ice'): a, c = cubes([q for q in J['seen'] if q[3] == k], 'walk_seen_' + k, EL.load_asset(f'{G}Mat/M_walk_{k}'), 0); c.set_collision_profile_name('BlockAll'); c.set_editor_property('can_ever_affect_navigation', True) # make_instances leaves it off: without it nobody here knew a way round a corner
post = lambda q: q[1][0] < .85 and q[1][2] < .85 and not q[2]
for n, L in (('wall', [q for q in J['solid'] if not post(q)]), ('post', [q for q in J['solid'] if post(q)])): # a post stops bodies, not the camera
    a, c = cubes(L, 'walk_solid_' + n, None, 0); a.set_actor_hidden_in_game(True); c.set_visibility(False); c.set_collision_profile_name('BlockAll' if n == 'wall' else 'BlockAllDynamic'); c.set_editor_property('can_ever_affect_navigation', True); [c.set_editor_property(q, False) for q in ('cast_shadow', 'visible_in_ray_tracing', 'affect_distance_field_lighting', 'affect_dynamic_indirect_lighting')]
def prop(n): return EL.load_asset([q for q in EL.list_assets(f'{G}Props/{n}') if '/StaticMeshes/' in q][0].split('.')[0])
FL = {}
for n, x, y, z, w, size in J['flank']:
    m = prop(n); b = m.get_bounding_box(); k = size * 100 / max((b.max - b.min).to_tuple()); FL.setdefault(n, []).append(unreal.Transform(V(x * 100, z * 100, y * 100 - b.min.z * k * .35), unreal.Rotator(0, 0, w), V(k, k, k)))
for n, t in FL.items(): c = EV.make_instances(prop(n), t, [], True, 0, 'walk_flank_' + n).get_component_by_class(unreal.InstancedStaticMeshComponent); c.set_collision_profile_name('NoCollision'); c.set_editor_property('can_ever_affect_navigation', False)
c = EV.make_instances(EL.load_asset('/Engine/BasicShapes/Plane'), [unreal.Transform(V(360000 + 400, 4000, J['ice'] * 100), unreal.Rotator(0, 0, 0), V(1600, 1600, 1))], [EL.load_asset(G + 'Mat/M_walk_sea')], False, 0, 'walk_sea').get_component_by_class(unreal.InstancedStaticMeshComponent); c.set_collision_profile_name('NoCollision'); c.set_editor_property('can_ever_affect_navigation', False)
lo = [min(q[0][i] - q[1][i] / 2 for q in J['seen']) * 100 for i in range(3)]; hi = [max(q[0][i] + q[1][i] / 2 for q in J['seen']) * 100 for i in range(3)]
EV.make_volume(unreal.NavMeshBoundsVolume, V((lo[0] + hi[0]) / 2, (lo[2] + hi[2]) / 2, (lo[1] + hi[1]) / 2), V((hi[0] - lo[0]) / 2 + 50, (hi[2] - lo[2]) / 2 + 50, (hi[1] - lo[1]) / 2 + 50))
a, c = cubes(J['eye'], 'walk_eye', None, 0); a.set_actor_hidden_in_game(True); c.set_visibility(False); c.set_collision_profile_name('Custom'); c.set_collision_object_type(unreal.CollisionChannel.ECC_WORLD_STATIC); c.set_collision_response_to_all_channels(unreal.CollisionResponseType.ECR_IGNORE); c.set_collision_enabled(unreal.CollisionEnabled.QUERY_ONLY); [c.set_editor_property(q, False) for q in ('cast_shadow', 'visible_in_ray_tracing', 'affect_distance_field_lighting', 'affect_dynamic_indirect_lighting')] # door shafts: only the camera looks for kinds of things, so only it is stopped
M = G + 'Maps/Walk'; W = unreal.EditorLevelLibrary.get_editor_world(); EL.does_asset_exist(M) and EL.delete_asset(M); unreal.EditorLoadingAndSavingUtils.save_map(W, M); unreal.log(f'EMBER map {M}: {len(J["pieces"])} stones in {len(K)} heaps, {len(J["seen"])} slabs, {len(J["solid"])} walls')
