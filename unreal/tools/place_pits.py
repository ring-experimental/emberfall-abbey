# lays the abbey's fire bowls into the earth:  ue.sh unreal/tools/place_pits.py [mesh]      (after build_level.py, place_crypt.py and place_cliffs.py; "mesh": first take in Export/props/firepit_set.glb of tools/firepit.py)
import unreal, os, json, math, sys, array
R = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')) + '/'; G = '/Game/Emberfall/'; EL = unreal.EditorAssetLibrary; V = unreal.Vector; EV = unreal.EmberLevelTools; OLD = G + 'Props/firepit/firepit/StaticMeshes/firepit'; NEW = G + 'Props/firepit_set/firepit_set/StaticMeshes/firepit_set'
if 'mesh' in sys.argv:
    t = unreal.AssetImportTask(); t.filename = R + 'Export/props/firepit_set.glb'; t.destination_path = G + 'Props/firepit_set'; t.automated = True; t.replace_existing = True; t.save = False; unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t]); unreal.log(f'EMBER pits {EL.list_assets(G + "Props/firepit_set")}')
    m = EL.load_asset(NEW); s = m.get_editor_property('nanite_settings'); s.enabled = True; m.set_editor_property('nanite_settings', s); st = EL.load_asset(OLD).get_material(0); A = G + 'Mat/MP_firepit_ash'; ash = EL.load_asset(A) if EL.does_asset_exist(A) else EL.duplicate_asset(st.get_path_name().split('.')[0], A); ML = unreal.MaterialEditingLibrary; ML.set_material_instance_texture_parameter_value(ash, 'Normal', unreal.load_asset('/Game/Emberfall/Tex/T_dirt_nor')); ML.set_material_instance_vector_parameter_value(ash, 'Tint', unreal.LinearColor(.42, .4, .4, 1)); ML.update_material_instance(ash); EL.save_loaded_asset(ash, False)
    for i, x in enumerate(m.static_materials): m.set_material(i, ash if 'ash' in str(x.material_slot_name) else st); unreal.log(f'EMBER pits skin {i} {x.material_slot_name}')
    b = m.get_bounding_box(); unreal.log(f'EMBER pits mesh {b.min.to_tuple()} {b.max.to_tuple()} {m.get_material(0).get_path_name()}'); EL.save_directory(G + 'Props/firepit_set', only_if_is_dirty=False)
    for p in EL.list_assets(G + 'Props/firepit_set'):
        if '/StaticMeshes/' not in p: EL.delete_asset(p.split('.')[0])
    if 'only' in sys.argv: raise SystemExit # the map stays as it is
exec(open(R + 'tools/layout_fix.py', encoding='utf8').read()); S = layout(R + 'Export/data/layout.json')['source']['shrines']; J = json.load(open(R + 'Export/terrain/landscape.json')); N = J['size']; H = array.array('H', open(R + 'Export/terrain/height_1009.r16', 'rb').read())
def height(x, y): # cm -> cm
    u = (x - J['location'][0]) / J['scale'][0]; v = (y - J['location'][1]) / J['scale'][1]; i, j = int(u), int(v); a, b = u - i, v - j; q = lambda p, r: H[r * N + p]; h = (q(i, j) * (1 - a) + q(i + 1, j) * a) * (1 - b) + (q(i, j + 1) * (1 - a) + q(i + 1, j + 1) * a) * b; return J['location'][2] + (h - 32768) / 128 * J['scale'][2]
T = []
for k, p in S.items(): # the plane of the earth under the ring: on the slope before the gate the bowl leans with it
    x, y = p[0] * 100, p[2] * 100; C = [(66 * math.cos(t * math.pi / 8), 66 * math.sin(t * math.pi / 8)) for t in range(16)]; h = [height(x + a, y + b) for a, b in C]; z = sum(h) / 16; a = sum(q * c[0] for q, c in zip(h, C)) / 8 / 66 ** 2; b = sum(q * c[1] for q, c in zip(h, C)) / 8 / 66 ** 2
    T.append(unreal.Transform(V(x, y, z), unreal.MathLibrary.make_rot_from_zx(V(-a, -b, 1), V(1, 0, a)), V(.92, .92, .92))); unreal.log(f'EMBER pit {k} at {z:.1f}, the shrine {p[1] * 100:.1f}, lean {math.degrees(math.atan(math.hypot(a, b))):.1f}')
AS = unreal.get_editor_subsystem(unreal.EditorActorSubsystem); LS = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem); LS.load_level(G + 'Maps/Abbey'); n = m = 0
for a in AS.get_all_level_actors():
    for c in a.get_components_by_class(unreal.InstancedStaticMeshComponent):
        q = c.static_mesh.get_path_name() if c.static_mesh else ''; l = a.get_actor_label()
        if '/firepit/' in q or '/firepit_set/' in q: unreal.log(f'EMBER pits old {l} {c.get_instance_count()}'); AS.destroy_actor(a); n += 1; break
        if l.startswith(('grass', 'fern', 'heath', 'nettle', 'shrub')): # nothing grows in the ash
            D = []
            for i in range(c.get_instance_count()):
                w = c.get_instance_transform(i, True).translation
                if any((w.x - t.translation.x) ** 2 + (w.y - t.translation.y) ** 2 < 85 ** 2 for t in T): D.append(i)
            if D: c.remove_instances(D); m += len(D)
assert n == 1, n
EV.make_instances(EL.load_asset(NEW), T, [], True, 0, 'firepit_set')
[AS.destroy_actor(x) for x in AS.get_all_level_actors() if isinstance(x, unreal.RecastNavMesh)] # see place_cliffs.py
unreal.log(f'EMBER pits {len(T)} laid, {m} plants taken out'); LS.save_current_level()
