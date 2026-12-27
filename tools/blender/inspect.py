# blender -b --factory-startup -P inspect.py -- outdir file.glb ...
import bpy, sys, os, math, json
from mathutils import Vector
a = sys.argv[sys.argv.index('--') + 1:]; out = a[0]; os.makedirs(out, exist_ok=True)
for f in a[1:]:
    bpy.ops.wm.read_factory_settings(use_empty=True); n = os.path.basename(f)[:8]
    try: bpy.ops.import_scene.gltf(filepath=f)
    except Exception as e: print('ERR', n, e); continue
    sc = bpy.context.scene; ms = [o for o in sc.objects if o.type == 'MESH' and not o.name.startswith('Icosphere')]
    for o in [o for o in sc.objects if o.name.startswith('Icosphere')]: bpy.data.objects.remove(o)
    ar = [o for o in sc.objects if o.type == 'ARMATURE']
    if bpy.data.actions: sc.frame_set(int(bpy.data.actions[0].frame_range[0]))
    dg = bpy.context.evaluated_depsgraph_get(); P = []
    tri = 0
    for o in ms:
        e = o.evaluated_get(dg); m = e.to_mesh(); st = max(1, len(m.vertices) // 3000); P += [o.matrix_world @ m.vertices[i].co for i in range(0, len(m.vertices), st)]; m.calc_loop_triangles(); tri += len(m.loop_triangles); e.to_mesh_clear()
    if not P: print('EMPTY', n); continue
    qs = lambda k, q: sorted(p[k] for p in P)[int(q * (len(P) - 1))]
    lo = Vector([qs(k, .005) for k in range(3)]); hi = Vector([qs(k, .995) for k in range(3)]); c = (lo + hi) / 2; r = (hi - lo).length / 2
    print('INFO', json.dumps(dict(id=n, tris=tri, meshes=len(ms), size=[round(x, 2) for x in hi - lo], bones=[len(x.data.bones) for x in ar], bone0=[b.name for x in ar for b in x.data.bones][:14], acts=[(x.name[:24], int(x.frame_range[1] - x.frame_range[0])) for x in bpy.data.actions][:14], mats=len(bpy.data.materials), tex=[tuple(i.size) for i in bpy.data.images if i.size[0]][:10])), flush=True)
    sc.render.engine = 'BLENDER_EEVEE' if 'BLENDER_EEVEE' in bpy.types.RenderSettings.bl_rna.properties['engine'].enum_items else 'BLENDER_EEVEE_NEXT'
    w = bpy.data.worlds.new('w'); sc.world = w; w.use_nodes = True; bg = next(x for x in w.node_tree.nodes if x.type == 'BACKGROUND'); bg.inputs[0].default_value = (.35, .4, .5, 1); bg.inputs[1].default_value = .7
    for rot, e, col in (((.9, .1, .7), 4, (1, .9, .78)), ((1.2, 0, -2.3), 2.5, (.7, .8, 1))):
        l = bpy.data.objects.new('l', bpy.data.lights.new('l', 'SUN')); l.data.energy = e; l.data.color = col; l.rotation_euler = rot; sc.collection.objects.link(l)
    cam = bpy.data.objects.new('c', bpy.data.cameras.new('c')); sc.collection.objects.link(cam); sc.camera = cam; cam.data.clip_end = 1e5; cam.data.lens = 60; cam.data.clip_start = r / 100
    sc.render.resolution_x = 620; sc.render.resolution_y = 620; sc.render.image_settings.file_format = 'JPEG'; sc.view_settings.view_transform = 'AgX'
    for tag, d in (('a', Vector((.35, -1, .18))), ('b', Vector((-.7, 1, .35)))):
        cam.location = c + d.normalized() * r * 3.6; cam.rotation_euler = (c - cam.location).to_track_quat('-Z', 'Y').to_euler(); sc.render.filepath = f'{out}/{n}_{tag}.jpg'; bpy.ops.render.render(write_still=True)
