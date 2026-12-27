# film strip of an action: blender -b -P strip.py -- file.glb out.jpg action|* startframe endframe count
import bpy, sys, os; from mathutils import Vector
f, out, act, a, b, n = sys.argv[sys.argv.index('--') + 1:][:6]; a, b, n = int(a), int(b), int(n)
bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.gltf(filepath=f); sc = bpy.context.scene
for o in [o for o in sc.objects if o.name.startswith('Icosphere')]: bpy.data.objects.remove(o)
arm = next(o for o in sc.objects if o.type == 'ARMATURE')
if act != '*':
    A = next(x for x in bpy.data.actions if act.lower() in x.name.lower()); arm.animation_data_create(); [setattr(t, 'mute', True) for t in arm.animation_data.nla_tracks]; arm.animation_data.action = A
    if hasattr(arm.animation_data, 'action_slot') and A.slots: arm.animation_data.action_slot = A.slots[0]
sc.render.engine = 'BLENDER_WORKBENCH'; sc.display.shading.light = 'STUDIO'; sc.display.shading.color_type = 'TEXTURE'; sc.display.shading.show_cavity = True
ms = [o for o in sc.objects if o.type == 'MESH']; dg = bpy.context.evaluated_depsgraph_get(); sc.frame_set(a); P = [o.matrix_world @ Vector(c) for o in ms for c in o.evaluated_get(bpy.context.evaluated_depsgraph_get()).bound_box]
lo = Vector([min(p[k] for p in P) for k in range(3)]); hi = Vector([max(p[k] for p in P) for k in range(3)]); c = (lo + hi) / 2; r = (hi - lo).length / 2
cam = bpy.data.objects.new('c', bpy.data.cameras.new('c')); sc.collection.objects.link(cam); sc.camera = cam; cam.data.clip_end = 1e6; cam.data.lens = 50; cam.data.clip_start = r / 100
cam.location = c + Vector((.55, -1, .15)).normalized() * r * 3.4; cam.rotation_euler = (c - cam.location).to_track_quat('-Z', 'Y').to_euler()
sc.render.resolution_x = 200; sc.render.resolution_y = 200; sc.render.image_settings.file_format = 'JPEG'; os.makedirs(out + '_f', exist_ok=True)
for i in range(n): sc.frame_set(int(a + (b - a) * i / max(1, n - 1))); sc.render.filepath = f'{out}_f/{i:03d}_{sc.frame_current}.jpg'; bpy.ops.render.render(write_still=True)
