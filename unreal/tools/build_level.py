# builds /Game/Emberfall/Maps/Abbey from the browser game's layout:  sh unreal/tools/ue.sh unreal/tools/build_level.py   (RHI="-AllowCommandletRendering")
import unreal, json, os, math, random, array
R = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')) + '/'; G = '/Game/Emberfall/'; EL = unreal.EditorAssetLibrary; random.seed(5); V = unreal.Vector; RO = unreal.Rotator; TF = unreal.Transform; EV = unreal.EmberLevelTools
LS = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem); AS = unreal.get_editor_subsystem(unreal.EditorActorSubsystem); load = unreal.load_asset; mat = lambda n: load(G + 'Mat/M_' + n)
MAP = G + 'Maps/Abbey'
if not EL.does_directory_exist(G + 'Maps'): EL.make_directory(G + 'Maps')
unreal.EditorLoadingAndSavingUtils.new_blank_map(False)
exec(open(R + 'tools/layout_fix.py', encoding='utf8').read()); L = layout(R + 'Export/data/layout.json'); J = json.load(open(R + 'Export/terrain/landscape.json')); N = J['size']; H = array.array('H', open(R + 'Export/terrain/height_1009.r16', 'rb').read())
def height(x, y): # cm -> cm
    u = min(N - 1.001, max(0, (x - J['location'][0]) / J['scale'][0])); v = min(N - 1.001, max(0, (y - J['location'][1]) / J['scale'][1])); i, j = int(u), int(v); a, b = u - i, v - j; q = lambda p, r: H[r * N + p]; h = (q(i, j) * (1 - a) + q(i + 1, j) * a) * (1 - b) + (q(i, j + 1) * (1 - a) + q(i + 1, j + 1) * a) * b; return J['location'][2] + (h - 32768) / 128 * J['scale'][2]
def slope(x, y): return math.hypot(height(x + 40, y) - height(x - 40, y), height(x, y + 40) - height(x, y - 40)) / 80
def put(mesh, loc=V(0, 0, 0), rot=RO(0, 0, 0), sc=1.0, m=None, col=False, label=None, shadow=True):
    a = AS.spawn_actor_from_class(unreal.StaticMeshActor, loc, rot); c = a.static_mesh_component; c.set_static_mesh(mesh); a.set_actor_scale3d(V(sc, sc, sc) if not isinstance(sc, V) else sc)
    if m: [c.set_material(i, m) for i in range(c.get_num_materials())]
    if not col: c.set_editor_property('use_default_collision', False); c.set_collision_profile_name('NoCollision'); c.set_editor_property('can_ever_affect_navigation', False)
    c.set_editor_property('cast_shadow', shadow)
    if label: a.set_actor_label(label)
    return a
meshes = lambda d: sorted((load(p.split('.')[0]) for p in EL.list_assets(d) if '/StaticMeshes/' in p), key=lambda m: m.get_name())
# ---- ground, buildings
EV.make_landscape(R + 'Export/terrain/height_1009.r16', N, V(*J['location']), V(*J['scale']), mat('terrain'))
for d in ('riev', 'clois', 'alphage', 'olav', 'bally', 'mend', 'mendrock', 'roof', 'shell'):
    for m in meshes(G + 'World/' + d):
        b = m.get_bounding_box()
        if (b.max.x - b.min.x) < 1: continue
        put(m, m=mat(d), label=m.get_name())
# ---- what stops feet, blades and the camera: the browser game's own triangles, not drawn
if not EL.does_directory_exist(G + 'Col'):
    t = unreal.AssetImportTask(); t.filename = R + 'Export/col.glb'; t.destination_path = G + 'Col'; t.automated = True; t.save = False; unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
    for m in meshes(G + 'Col'): m.get_editor_property('body_setup').set_editor_property('collision_trace_flag', unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE); m.set_editor_property('double_sided_geometry' if False else 'allow_cpu_access', True)
    EL.save_directory(G + 'Col')
for m in meshes(G + 'Col'):
    a = put(m, col=True, label='solid_' + m.get_name(), shadow=False); a.set_actor_hidden_in_game(True); c = a.static_mesh_component; c.set_collision_profile_name('BlockAll'); c.set_editor_property('visible_in_ray_tracing', False); c.set_editor_property('affect_distance_field_lighting', False); c.set_editor_property('affect_dynamic_indirect_lighting', False); c.set_visibility(False)
# ---- everything that stands around
ORDER = {'grave': ['Object_2', 'Object_3']}; BACK = {'cliff2': (4, 12, 18, 28, 29), 'crag3': (12, 13)} # these cliffs are fronts only and the path leads past their open backs (tools/holes.py finds them): a body of rock behind each closes it (tools/cores.py)
CORE = {}; count = 0; FAR = {'fern': 7000, 'nettle': 6000, 'heath': 5500, 'shrub': 10000}
for kind, items in L['props'].items():
    M = meshes(G + 'Props/' + kind)
    if not M: unreal.log_warning('EM no prop ' + kind); continue
    groups = {}
    for n, p in enumerate(items):
        v = p.get('v'); v = v if v is not None else 0; ms = [m for m in M if v in m.get_name()] if isinstance(v, str) else [M[min(v, len(M) - 1)]] if len(M) > 1 else M
        for m in ms: groups.setdefault(m.get_path_name(), []).append(TF(V(*p['loc']), unreal.Quat(*p['rot']).rotator(), V(p['scale'], p['scale'], p['scale'])))
        if n in BACK.get(kind, ()) or kind in ('cliff2', 'crag', 'crag3') and p['loc'][1] > 8500: CORE.setdefault(kind, []).append(TF(V(*p['loc']), unreal.Quat(*p['rot']).rotator(), V(p['scale'], p['scale'], p['scale'])))
    for path, T in groups.items(): EV.make_instances(load(path), T, [], True, FAR.get(kind, 0), f'{kind}_{path.split(".")[-1]}'); count += len(T)
for kind, T in CORE.items(): EV.make_instances(meshes(G + f'Cores/{kind}_core')[0], T, [mat('core')], True, 0, f'core_{kind}')
unreal.log(f'EM props {count}')
# ---- grass where the ground is grass
splat = open(R + 'Export/worldtex/splat.raw', 'rb').read() if os.path.exists(R + 'Export/worldtex/splat.raw') else None
def weights(x, y): i = min(768, max(0, int((x / 100 + 160) / .5))); j = min(768, max(0, int((y / 100 + 194) / .5))); k = (j * 769 + i) * 3; d, r, s = (c / 255 for c in splat[k:k + 3]); return max(0, 1 - d - r - s), d, r, s
RC = '/Game/RuinedCrypt/'; grass = load(RC + 'Foliage/Grass_01/sm_Grass_01_01'); fern = [load(RC + f'Foliage/Fern_01/sm_Fern_01_0{i}') for i in (1, 2)]; T = []; F = [[], []]
def lie(x, y, s, yaw=None, sink=2): # follows the ground
    nx, ny = height(x - 30, y) - height(x + 30, y), height(x, y - 30) - height(x, y + 30); n = V(nx, ny, 60).normal(); r = unreal.MathLibrary.make_rot_from_zx(n, V(math.cos(yaw or 0), math.sin(yaw or 0), 0)); return TF(V(x, y, height(x, y) - sink), r, V(s, s, s))
while len(T) < 46000 and splat:
    x, y = random.uniform(-9000, 9500), random.uniform(-7000, 13500); g = weights(x, y)[0]
    if height(x, y) < 380 or random.random() > g ** 1.5 or slope(x, y) > .9: continue
    s = random.uniform(.45, 1.0) * (.6 + .5 * g); T.append(lie(x, y, s, random.uniform(0, 6.28)))
    if random.random() < .012: F[random.randrange(2)].append(lie(x, y, random.uniform(.6, 1.1), random.uniform(0, 6.28)))
if T: EV.make_instances(grass, T, [load(G + 'Mat/MG_grass')], False, 5200, 'grass'); [EV.make_instances(fern[i], F[i], [load(G + 'Mat/MG_fern')], True, 8000, f'fern_rc_{i}') for i in (0, 1)]
unreal.log(f'EM grass {len(T)} fern {len(F[0]) + len(F[1])}')
# ---- candle flames, shrine light comes from the game itself
sph = load('/Engine/BasicShapes/Sphere'); EV.make_instances(sph, [TF(V(f[0] * 100, f[2] * 100, f[1] * 100 + 2.2 * f[3]), RO(0, 0, 0), V(.014 * f[3], .014 * f[3], .05 * f[3])) for f in L['source']['flames']], [mat('flame')], False, 9000, 'flames')
def light(x, y, z, col, cd, r, shadow=False):
    a = AS.spawn_actor_from_class(unreal.PointLight, V(x * 100, z * 100, y * 100)); c = a.point_light_component; c.set_editor_property('intensity_units', unreal.LightUnits.CANDELAS); c.set_intensity(cd); c.set_attenuation_radius(r * 100); c.set_light_color(unreal.LinearColor(*col)); c.set_cast_shadows(shadow); c.set_editor_property('max_draw_distance', 7000); c.set_editor_property('max_distance_fade_range', 1200); return a
S = L['source']['shrines'].values()
for q in L['source']['lights']:
    if any(math.dist(q[:3], s) < 2.5 for s in S): continue
    light(q[0], q[1], q[2], (q[3], q[4] , q[5]), q[6] * .55, q[7])
for x, z, dy, cd, r in ((85, -64, 3.2, 7, 12), (80, -67.5, 3.2, 7, 12), (90, -70, 3, 6, 11), (91, -63, 3, 6, 11), (90, -77, 3, 7, 12)): light(x, height(x * 100, z * 100) / 100 + dy, z, (.62, .70, .85), cd, r) # the hollow of the keep, where next to no light of the sky gets in
# ---- additions from Ruined Crypt along the first stretch (x, z in browser metres)
def rc(name, x, z, yaw=0, s=1.0, dz=0, tilt=(0, 0), col=True, flat=False):
    p = V(x * 100, z * 100, height(x * 100, z * 100) + dz); r = RO(tilt[0], tilt[1], yaw)
    a = put(load((RC + 'Environment/' + name).replace('Environment/../', '')), p, r, s, col=col, label='rc_' + name.split('/')[-1]); return a
exec(open(R + 'tools/dress.py', encoding='utf8').read())
# ---- sea, sky, sun, air
put(load('/Engine/BasicShapes/Plane'), V(0, 0, 0), sc=V(6000, 6000, 1), m=mat('sea'), shadow=False, label='sea')
k = put(load('/Engine/EngineSky/SM_SkySphere'), V(0, 0, 0), sc=V(100, 100, 100), m=mat('sky'), shadow=False, label='sky'); k.static_mesh_component.set_editor_property('visible_in_ray_tracing', False); k.static_mesh_component.set_editor_property('affect_distance_field_lighting', False); k.static_mesh_component.set_editor_property('affect_dynamic_indirect_lighting', False)
d = V(-.93, .30, .20).normal(); a = AS.spawn_actor_from_class(unreal.DirectionalLight, V(0, 0, 9000), unreal.MathLibrary.make_rot_from_x(V(-d.x, -d.y, -d.z))); a.set_mobility(unreal.ComponentMobility.MOVABLE) if hasattr(a, 'set_mobility') else a.root_component.set_mobility(unreal.ComponentMobility.MOVABLE); c = a.get_component_by_class(unreal.DirectionalLightComponent); c.set_intensity(11); c.set_light_color(unreal.LinearColor(1, .66, .40)); c.set_editor_property('light_source_angle', .9); c.set_editor_property('volumetric_scattering_intensity', 1.6); c.set_editor_property('dynamic_shadow_distance_movable_light', 16000)
a = AS.spawn_actor_from_class(unreal.SkyLight, V(0, 0, 6000)); c = a.get_component_by_class(unreal.SkyLightComponent); c.set_mobility(unreal.ComponentMobility.MOVABLE); c.set_editor_property('source_type', unreal.SkyLightSourceType.SLS_CAPTURED_SCENE); c.set_editor_property('sky_distance_threshold', 100000); c.set_intensity(.62); c.set_editor_property("lower_hemisphere_is_black", False); c.set_editor_property('volumetric_scattering_intensity', .8)
a = AS.spawn_actor_from_class(unreal.ExponentialHeightFog, V(0, 0, 200)); c = a.get_component_by_class(unreal.ExponentialHeightFogComponent)
for p, v in dict(fog_density=.007, fog_height_falloff=.055, fog_inscattering_luminance=unreal.LinearColor(.34, .27, .27), directional_inscattering_exponent=7, directional_inscattering_luminance=unreal.LinearColor(.9, .42, .19), fog_max_opacity=.93, fog_cutoff_distance=300000, start_distance=300, enable_volumetric_fog=True, volumetric_fog_scattering_distribution=.45, volumetric_fog_extinction_scale=1.2, volumetric_fog_distance=9000).items():
    try: c.set_editor_property(p, v)
    except Exception as e: unreal.log_warning(f'EM fog {p}: {e}')
a = AS.spawn_actor_from_class(unreal.PostProcessVolume, V(0, 0, 0)); a.set_editor_property('unbound', True); s = a.get_editor_property('settings')
for p, v in dict(auto_exposure_method=unreal.AutoExposureMethod.AEM_HISTOGRAM, auto_exposure_min_brightness=-1.6, auto_exposure_max_brightness=1.6, auto_exposure_bias=.35, auto_exposure_speed_up=3.0, auto_exposure_speed_down=1.6, bloom_intensity=.55, vignette_intensity=.45, film_slope=.86, film_toe=.52, color_saturation=unreal.Vector4(.94, .94, .94, 1), color_contrast=unreal.Vector4(1.05, 1.05, 1.05, 1), motion_blur_amount=.25, lumen_scene_lighting_quality=1.0, lumen_final_gather_quality=1.0).items():
    try: s.set_editor_property('override_' + p, True); s.set_editor_property(p, v)
    except Exception as e: unreal.log_warning(f'EM post {p}: {e}')
a.set_editor_property('settings', s)
EV.make_volume(unreal.NavMeshBoundsVolume, V(1500, 3300, 2100), V(9500, 11000, 3000)); AS.spawn_actor_from_class(unreal.PlayerStart, V(-4300, 12750, height(-4300, 12750) + 120))
W = unreal.EditorLevelLibrary.get_editor_world(); W.get_world_settings().set_editor_property('default_game_mode', unreal.load_class(None, '/Script/Emberfall.EmGameMode'))
if EL.does_asset_exist(MAP): EL.delete_asset(MAP)
unreal.EditorLoadingAndSavingUtils.save_map(W, MAP); unreal.log(f'EM level saved, {len(AS.get_all_level_actors())} actors')
