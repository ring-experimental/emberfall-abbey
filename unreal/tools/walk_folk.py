# the people on the benches, baked out of the jointed doll as still figures:  blender -b -P unreal/tools/walk_folk.py  -> Export/kit/w_*.glb and, on the screen, where each crown is (for walk.py)
import bpy, math, os
from mathutils import Matrix, Vector
R = os.path.normpath(os.path.dirname(os.path.abspath(__file__)) + '/../Export') + '/'
P = {'sit': dict(sit=1, neck=8, arms=52, bend=62), 'bow': dict(sit=1, spine=16, neck=34, arms=56, bend=66), 'turn': dict(sit=1, neck=4, look=52, arms=52, bend=60), 'ask': dict(clip='idle_relax', neck=-12, arms=42, bend=38, spine=-3), 'rise': dict(clip='idle_relax', neck=10, arms=10, bend=14)}
for n, q in P.items():
    bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.gltf(filepath=R + 'chars/mannequin.glb'); A = next(o for o in bpy.data.objects if o.type == 'ARMATURE'); A.data.pose_position = 'POSE'
    a = next(x for x in bpy.data.actions if x.name.split('_char')[0] == q.get('clip', 'idle') or x.name == q.get('clip', 'idle')); A.animation_data_create(); [A.animation_data.nla_tracks.remove(t) for t in list(A.animation_data.nla_tracks)]; A.animation_data.action = a
    if hasattr(a, 'slots') and a.slots: A.animation_data.action_slot = a.slots[0]
    bpy.context.scene.frame_set(int(a.frame_range[0])); bpy.context.view_layer.update(); keep = {b.name: b.matrix_basis.copy() for b in A.pose.bones}; A.animation_data_clear(); [setattr(b, 'matrix_basis', keep[b.name]) for b in A.pose.bones]; bpy.context.view_layer.update()
    up = (A.matrix_world @ A.pose.bones['Head'].head) - (A.matrix_world @ A.pose.bones['Hips'].head); left = (A.matrix_world @ A.pose.bones['LeftUpLeg'].head) - (A.matrix_world @ A.pose.bones['RightUpLeg'].head); Z = up.normalized(); X = (left - Z * left.dot(Z)).normalized(); F = X.cross(Z) # forward
    def turn(b, axis, d): # about a direction of the world, through the joint
        b = A.pose.bones[b]; W = A.matrix_world; h = W @ b.head; M = Matrix.Translation(h) @ Matrix.Rotation(math.radians(d), 4, axis) @ Matrix.Translation(-h); b.matrix = W.inverted() @ M @ W @ b.matrix; bpy.context.view_layer.update()
    if q.get('sit'):
        for s, e in (('Left', 1), ('Right', -1)):
            leg = lambda: ((A.matrix_world @ A.pose.bones[s + 'Leg'].head) - (A.matrix_world @ A.pose.bones[s + 'UpLeg'].head)).normalized(); shin = lambda: ((A.matrix_world @ A.pose.bones[s + 'Foot'].head) - (A.matrix_world @ A.pose.bones[s + 'Leg'].head)).normalized()
            def to(b, now, want): r = now.rotation_difference(want); ax, an = r.to_axis_angle(); turn(b, ax, math.degrees(an))
            to(s + 'UpLeg', leg(), (F + X * e * .12 - Z * .06).normalized()); to(s + 'Leg', shin(), (-Z + F * .08).normalized()); foot = ((A.matrix_world @ A.pose.bones[s + 'ToeBase'].head) - (A.matrix_world @ A.pose.bones[s + 'Foot'].head)).normalized(); to(s + 'Foot', foot, (F * .9 - Z * .42 + X * e * .1).normalized())
    for b in ('Spine', 'Spine2'): turn(b, X, q.get('spine', 4) / 2)
    turn('Neck', X, q['neck'] / 2); turn('Head', X, q['neck'] / 2)
    if q.get('look'): turn('Neck', Z, q['look'] / 2); turn('Head', Z, q['look'] / 2)
    for s, e in (('Left', 1), ('Right', -1)):
        seg = lambda a_, b_: ((A.matrix_world @ A.pose.bones[s + b_].head) - (A.matrix_world @ A.pose.bones[s + a_].head)).normalized()
        def to(b, now, want): r = now.rotation_difference(want); ax, an = r.to_axis_angle(); turn(s + b, ax, math.degrees(an))
        k = math.radians(q['arms']); to('Arm', seg('Arm', 'ForeArm'), (-Z * math.cos(k * .62) + F * math.sin(k * .62) + X * e * .16).normalized()); k = math.radians(q['arms'] * .62 + q['bend'] * .62); to('ForeArm', seg('ForeArm', 'Hand'), (-Z * math.cos(k) + F * math.sin(k) - X * e * .34).normalized())
    D = bpy.context.evaluated_depsgraph_get(); O = []
    for o in [o for o in bpy.data.objects if o.type == 'MESH' and o.find_armature()]:
        m = bpy.data.meshes.new_from_object(o.evaluated_get(D)); m.transform(o.matrix_world); k = bpy.data.objects.new('p', m); bpy.context.collection.objects.link(k); O.append(k)
    [bpy.data.objects.remove(o) for o in list(bpy.data.objects) if o not in O]; bpy.ops.object.select_all(action='DESELECT'); [o.select_set(True) for o in O]; bpy.context.view_layer.objects.active = O[0]; bpy.ops.object.join(); o = O[0]; o.name = o.data.name = 'w_' + n; o.data.materials.clear(); m = bpy.data.materials.new('walk_wax'); o.data.materials.append(m)
    T = Matrix((X, -F, Z)).to_4x4(); o.data.transform(T); lo = Vector([min(v.co[i] for v in o.data.vertices) for i in range(3)]); hi = Vector([max(v.co[i] for v in o.data.vertices) for i in range(3)]) # looks along -y of blender = +z of the plan
    top = max(o.data.vertices, key=lambda v: v.co.z).co.copy(); hips = 0; o.data.transform(Matrix.Translation((0, 0, -lo.z))); 
    while o.data.uv_layers: o.data.uv_layers.remove(o.data.uv_layers[0])
    o.data.uv_layers.new(name='uv'); [setattr(p, 'use_smooth', True) for p in o.data.polygons]; [o.data.color_attributes.remove(c) for c in list(o.data.color_attributes)]
    bpy.ops.export_scene.gltf(filepath=R + f'kit/w_{n}.glb', export_format='GLB', use_selection=True, export_animations=False, export_skins=False, export_morph=False)
    print('FOLK', n, 'crown x y z', round(top.x, 3), round(top.z - lo.z, 3), round(-top.y, 3), 'box', [round(v, 2) for v in lo], [round(v, 2) for v in hi], 'faces', len(o.data.polygons))
    if n in ('sit', 'bow', 'ask', 'turn'):
        S = bpy.context.scene; c = bpy.data.objects.new('c', bpy.data.cameras.new('c')); S.collection.objects.link(c); S.camera = c; c.location = (2.6, -2.6, 1.5); c.rotation_euler = (Vector((0, 0, .75)) - c.location).to_track_quat('-Z', 'Y').to_euler(); S.render.engine = 'BLENDER_WORKBENCH'; S.render.resolution_x = S.render.resolution_y = 420; S.render.filepath = R + f'walk/folk_{n}.png'; bpy.ops.render.render(write_still=True)
