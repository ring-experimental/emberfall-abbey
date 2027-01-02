# The liner's furniture into Unreal:  sh unreal/tools/ue.sh unreal/tools/furnish_ue.py [mesh [names | 1/3]] [map] [skin: after materials.py ship, or new SKIN values]      (pictures and models: prop_bake.py, where they stand: furnish.py -> Export/furnish/place.json; after stage.py cruise)
import unreal, json, os, struct, sys
R = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')).replace('\\', '/') + '/'; G = '/Game/Emberfall/'; D = G + 'Ship'; X = R + 'Export/furnish/'; EL = unreal.EditorAssetLibrary; AT = unreal.AssetToolsHelpers.get_asset_tools(); ML = unreal.MaterialEditingLibrary; V = unreal.Vector
J = json.load(open(X + 'place.json')); A = sys.argv[1:]; what = [a for a in A if a in ('mesh', 'map', 'skin')] or ['mesh', 'map']; only = [a for a in A if a not in ('mesh', 'map', 'skin')]; part = next((a for a in only if '/' in a), None); log = lambda *a: unreal.log('EMBER furnish ' + ' '.join(map(str, a)))
TC = unreal.TextureCompressionSettings; LEAF = J.get('leaf', [])
if 'mesh' in what:
    N = [n for n in J['props'] if part or not only or n in only]; N = N[int(part[0]) - 1::int(part[2])] if part else N; T = []
    def task(f, dst, name): t = unreal.AssetImportTask(); t.filename = f; t.destination_path = dst; t.destination_name = name; t.automated = True; t.replace_existing = True; t.save = False; return t
    for n in N: T += [task(f'{X}glb/T_{n}_{k}.png', f'{D}/Tex', f'T_{n}_{k}') for k in ('C', 'N', 'ORM')] + [task(f'{X}glb/{n}.glb', f'{D}/In/{n}', n)]
    AT.import_asset_tasks(T); SM = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
    for n in N:
        t = {k: EL.load_asset(f'{D}/Tex/T_{n}_{k}') for k in ('C', 'N', 'ORM')}
        t['C'].set_editor_property('srgb', True); t['N'].set_editor_property('compression_settings', TC.TC_NORMALMAP); t['N'].set_editor_property('srgb', False); t['N'].set_editor_property('flip_green_channel', True); t['ORM'].set_editor_property('compression_settings', TC.TC_MASKS); t['ORM'].set_editor_property('srgb', False)
        p = f'{D}/MF_{n}'; y = EL.load_asset(p) if EL.does_asset_exist(p) else AT.create_asset('MF_' + n, D, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew()); ML.set_material_instance_parent(y, EL.load_asset(G + 'Mat/' + ('M_shipleaf' if n in LEAF else 'M_shipprop')))
        for k, v in (('Color', 'C'), ('Normal', 'N'), ('Orm', 'ORM')): ML.set_material_instance_texture_parameter_value(y, k, t[v])
        for k, v in J.get('skin', {}).get(n, {}).items(): ML.set_material_instance_vector_parameter_value(y, k, unreal.LinearColor(*v, 1)) if isinstance(v, list) else ML.set_material_instance_scalar_parameter_value(y, k, v)
        ML.update_material_instance(y); m = next((EL.load_asset(q.split('.')[0]) for q in EL.list_assets(f'{D}/In/{n}') if isinstance(EL.load_asset(q.split('.')[0]), unreal.StaticMesh)), None)
        if not m: log('NO MESH', n); continue
        for i in range(len(m.static_materials)): m.set_material(i, y)
        s = m.get_editor_property('nanite_settings'); s.enabled = True; tri = m.get_num_triangles(0); s.fallback_target = unreal.NaniteFallbackTarget.PERCENT_TRIANGLES; s.fallback_percent_triangles = min(1., J.get('fallback', {}).get(n, 2500) / max(1, tri)); m.set_editor_property('nanite_settings', s)
        b = m.get_bounding_box(); log(n, tri, [round(v) for v in b.min.to_tuple()], [round(v) for v in b.max.to_tuple()])
    for n in N: [EL.save_asset(q, only_if_is_dirty=False) for q in (f'{D}/Tex/T_{n}_C', f'{D}/Tex/T_{n}_N', f'{D}/Tex/T_{n}_ORM', f'{D}/MF_{n}')]
    for p in [q for n in N for q in EL.list_assets(f'{D}/In/{n}')]:
        if EL.load_asset(p.split('.')[0]).get_class().get_name() == 'StaticMesh': EL.save_asset(p.split('.')[0], only_if_is_dirty=False)
    for p in [q for n in N for q in EL.list_assets(f'{D}/In/{n}')]:
        if EL.load_asset(p.split('.')[0]).get_class().get_name() != 'StaticMesh': EL.delete_asset(p.split('.')[0])
if 'skin' in what: # materials.py makes the parents anew; here the instances take them again, and the values of SKIN
    for n in [n for n in J['props'] if not only or n in only]:
        y = EL.load_asset(f'{D}/MF_{n}'); ML.set_material_instance_parent(y, EL.load_asset(G + 'Mat/' + ('M_shipleaf' if n in LEAF else 'M_shipprop')))
        for k, v in J.get('skin', {}).get(n, {}).items(): ML.set_material_instance_vector_parameter_value(y, k, unreal.LinearColor(*v, 1)) if isinstance(v, list) else ML.set_material_instance_scalar_parameter_value(y, k, v)
        ML.update_material_instance(y); EL.save_asset(f'{D}/MF_{n}', only_if_is_dirty=False)
    log('skins', len(J['props']))
if 'map' in what:
    AS = unreal.get_editor_subsystem(unreal.EditorActorSubsystem); LS = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem); LS.load_level(G + 'Maps/Cruise'); EV = unreal.EmberLevelTools; gone = 0; OX = 240000; mesh = {n: next((EL.load_asset(q.split('.')[0]) for q in EL.list_assets(f'{D}/In/{n}')), None) for n in J['props']}
    have = set(); b = open(R + 'Export/stages/flat/cruise.glb', 'rb').read(); KEEP = {m['name'] for m in json.loads(b[20:20 + struct.unpack('<I', b[12:16])[0]])['meshes']} # chunks of the ship that were all furniture are gone
    for a in AS.get_all_level_actors():
        l = a.get_actor_label()
        if l.startswith(('ship_', 'solid_ship')) or isinstance(a, unreal.RecastNavMesh) or KEEP and l.startswith('cruise_') and l not in KEEP: AS.destroy_actor(a); gone += 1
        elif l.startswith('cruise_'): have.add(l)
    log('taken out', gone, 'chunks', len(have), 'not in the map:', sorted(set(KEEP or []) - have))
    k = 0
    for n, L in J['props'].items():
        if not mesh[n]: log('NO MESH', n); continue
        by = {}
        for q in L: by.setdefault((round(q[0] / 60), round(q[1] / 9)), []).append(q) # by stretches of the ship and decks: what is far is not drawn
        size = mesh[n].get_bounding_box(); ext = max(b - a for a, b in zip(size.min.to_tuple(), size.max.to_tuple())) * max(L[0][6:9]); cull = 0 if ext > 250 else max(2500, ext * 90)
        for g, Q in by.items(): a = EV.make_instances(mesh[n], [unreal.Transform(V(OX + q[0] * 100, q[2] * 100, q[1] * 100), unreal.Rotator(roll=q[5], pitch=q[4], yaw=q[3]), V(*q[6:9])) for q in Q], [], ext > 25, cull, f'ship_{n}_{g[0]}_{g[1]}'); c = a.get_component_by_class(unreal.InstancedStaticMeshComponent); [c.set_editor_property(p, False) for p in ('affect_distance_field_lighting', 'visible_in_ray_tracing')]; k += len(Q) # Lumen has no light stored for them: in its scene they would shade themselves black
    cube = EL.load_asset('/Engine/BasicShapes/Cube')
    for i, (x, y, z, a, dx, dy, dz) in enumerate(J['solid']):
        s = AS.spawn_actor_from_class(unreal.StaticMeshActor, V(OX + x * 100, z * 100, y * 100 + dz * 50), unreal.Rotator(roll=0, pitch=0, yaw=a)); c = s.static_mesh_component; c.set_static_mesh(cube); s.set_actor_scale3d(V(dx, dy, dz)); s.set_actor_hidden_in_game(True); c.set_collision_profile_name('BlockAll'); c.set_visibility(False); c.set_editor_property('cast_shadow', False); s.set_actor_label(f'solid_ship_{i}')
        for p in ('visible_in_ray_tracing', 'affect_distance_field_lighting', 'affect_dynamic_indirect_lighting'): c.set_editor_property(p, False)
    log('laid', k, 'solid', len(J['solid'])); LS.save_current_level()
