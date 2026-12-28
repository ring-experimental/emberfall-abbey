# blender -b -P unreal/tools/check.py -- out.png file.glb [clip] : opens an exported model in Blender, prints what is in it and renders a picture
import bpy, sys, mathutils as M
out, src, *rest = sys.argv[sys.argv.index('--') + 1:]
bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.gltf(filepath=src); S = bpy.context.scene
if rest:
    a = next(a for a in bpy.data.actions if a.name.split('_')[0] == rest[0] or a.name == rest[0])
    for o in S.objects:
        if o.type == 'ARMATURE' and o.animation_data:
            o.animation_data.action = a
            for t in o.animation_data.nla_tracks: t.mute = True
            if a.slots: o.animation_data.action_slot = a.slots[0]
    S.frame_set(int(sum(a.frame_range) / 2))
bpy.context.view_layer.update(); dg = bpy.context.evaluated_depsgraph_get(); lo, hi, tri = [1e9] * 3, [-1e9] * 3, 0
for o in S.objects:
    if o.type != 'MESH' or o.name.startswith('Icosphere'): continue
    e = o.evaluated_get(dg); m = e.to_mesh(); tri += len(m.loop_triangles) or sum(len(p.vertices) - 2 for p in m.polygons)
    for v in list(m.vertices)[::7]:
        w = e.matrix_world @ v.co; lo = [min(a, b) for a, b in zip(lo, w)]; hi = [max(a, b) for a, b in zip(hi, w)]
print('CHECK', src.split('/')[-1], 'tris', tri, 'size', [round(b - a, 2) for a, b in zip(lo, hi)], 'min', [round(a, 2) for a in lo], 'clips', len(bpy.data.actions), 'images', len(bpy.data.images))
c = M.Vector([(a + b) / 2 for a, b in zip(lo, hi)]); r = (M.Vector(hi) - M.Vector(lo)).length
cam = bpy.data.objects.new('c', bpy.data.cameras.new('c')); S.collection.objects.link(cam); S.camera = cam; cam.data.clip_end = r * 10; d = M.Vector((.8, -1.3, .7)).normalized(); cam.location = c + d * r * 1.35; cam.rotation_euler = d.to_track_quat('Z', 'Y').to_euler()
S.render.engine = 'BLENDER_WORKBENCH'; S.display.shading.color_type = 'TEXTURE' if '/stages/' not in src and '/world/' not in src else 'MATERIAL'; S.display.shading.show_cavity = True
S.render.resolution_x, S.render.resolution_y = 640, 480; S.render.filepath = out; bpy.ops.render.render(write_still=True)
