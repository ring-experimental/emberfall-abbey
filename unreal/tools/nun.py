# Sister Adel can look at whom she speaks to: the scan of her is one stiff piece whose eyes are painted askance, so she gets bones for the head and both eyes.
#   <Blender> -b --factory-startup -P unreal/tools/nun.py       Export/props/nun.glb -> Export/chars_ue/nun.glb; prints the numbers AEmNun in EmberRpg.cpp needs; pictures in Export/clip
#   sh unreal/tools/ue.sh unreal/tools/import_chars.py nun, then materials.py nun
import bpy, numpy as np, math, os, mathutils, collections
R = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')) + '/'
bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.gltf(filepath=R + 'Export/props/nun.glb')
o = next(o for o in bpy.data.objects if o.type == 'MESH'); bpy.context.view_layer.objects.active = o; o.select_set(True); bpy.ops.object.parent_clear(type='CLEAR_KEEP_TRANSFORM'); bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
for e in [x for x in bpy.data.objects if x is not o]: bpy.data.objects.remove(e)
me = o.data; V = np.array([v.co for v in me.vertices]); uv = me.uv_layers[0].data
# the pieces the scan is made of (corners at one place belong together)
key = {}; p = list(range(len(V)))
def f(a):
    while p[a] != a: p[a] = p[p[a]]; a = p[a]
    return a
for i, v in enumerate(V): p[f(i)] = f(key.setdefault(tuple(np.round(v, 5)), i))
for e in me.edges: p[f(e.vertices[0])] = f(e.vertices[1])
C = collections.defaultdict(list); [C[f(i)].append(i) for i in range(len(V))]
eyes = sorted((k for k in C.values() if len(k) == 33 and V[k][:, 2].min() > 1.5), key=lambda k: V[k][:, 0].mean()); assert len(eyes) == 2
im = next(n for n in me.materials[0].node_tree.nodes if n.type == 'BSDF_PRINCIPLED').inputs['Base Color']
while im.links and im.links[0].from_node.type != 'TEX_IMAGE': im = next(i for i in im.links[0].from_node.inputs if i.links)
im = im.links[0].from_node.image; W, H = im.size; px = np.array(im.pixels[:]).reshape(H, W, 4); vu = {l.vertex_index: np.array(uv[l.index].uv) for l in me.loops}; G = []
for k in eyes:
    q = V[k]; A = np.c_[2 * q, np.ones(len(q))]; s = np.linalg.lstsq(A, (q ** 2).sum(1), rcond=None)[0]; c = s[:3]; r = math.sqrt(s[3] + c @ c); err = np.abs(np.linalg.norm(q - c, axis=1) - r).max()
    # the iris: the reddest and darkest place of the painted ball; from the picture back onto the ball
    U = np.array([vu[i] for i in k]); lo, hi = U.min(0), U.max(0); best = []; T = [t for t in (list(x.vertices) for x in me.polygons) if set(t) <= set(k)]
    for t in T:
        a, b, d = (vu[i] for i in t); M = np.c_[b - a, d - a]
        if abs(np.linalg.det(M)) < 1e-12: continue
        for x in np.linspace(0, 1, 9):
            for y in np.linspace(0, 1 - x, 9): u = a + M @ (x, y); g = px[int(u[1] % 1 * H) % H, int(u[0] % 1 * W) % W]; best.append((g[0] + g[1] * 2 + g[2], V[t[0]] * (1 - x - y) + V[t[1]] * x + V[t[2]] * y))
    v = np.array([b[0] for b in best]); X = np.array([b[1] for b in best]); m = v < np.percentile(v, 12); i = np.median(X[m], 0); g = (i - c) / np.linalg.norm(i - c); G.append((c, g, r)); print('NUN eye centre', c.round(4), 'radius %.4f off %.4f' % (r, err), 'gaze', g.round(3), 'yaw %.1f pitch %.1f' % (math.degrees(math.atan2(g[0], -g[1])), math.degrees(math.asin(g[2]))), 'ball', q.min(0).round(3), q.max(0).round(3))
sm = lambda a, b, x: (lambda t: t * t * (3 - 2 * t))(np.clip((x - a) / (b - a), 0, 1))
mid = (G[0][0] + G[1][0]) / 2; ax = np.array([mid[0], mid[1] + .075, 1.46]); rad = np.hypot(V[:, 0] - ax[0], V[:, 1] - ax[1]); w = sm(1.35, 1.50, V[:, 2]) * np.maximum(sm(.27, .15, rad), sm(1.44, 1.52, V[:, 2])); print('NUN head turns about', ax.round(4))
arm = bpy.data.armatures.new('nun'); ao = bpy.data.objects.new('nun_rig', arm); bpy.context.collection.objects.link(ao); bpy.context.view_layer.objects.active = ao; bpy.ops.object.mode_set(mode='EDIT')
def bone(n, at, pa=None): b = arm.edit_bones.new(n); b.head = at; b.tail = (at[0], at[1], at[2] + .1); b.parent = arm.edit_bones[pa] if pa else None
bone('root', (0, 0, 0)); bone('head', ax, 'root'); bone('eye_r', G[0][0], 'head'); bone('eye_l', G[1][0], 'head'); bpy.ops.object.mode_set(mode='OBJECT')
g = {n: o.vertex_groups.new(name=n) for n in ('root', 'head', 'eye_r', 'eye_l')}; E = {i: n for k, n in zip(eyes, ('eye_r', 'eye_l')) for i in k}
for i in range(len(V)):
    if i in E: g[E[i]].add([i], 1, 'REPLACE')
    else:
        if w[i] > 0: g['head'].add([i], float(w[i]), 'REPLACE')
        if w[i] < 1: g['root'].add([i], float(1 - w[i]), 'REPLACE')
o.parent = ao; m = o.modifiers.new('a', 'ARMATURE'); m.object = ao; o.name = me.name = 'nun'
bpy.ops.export_scene.gltf(filepath=R + 'Export/chars_ue/nun.glb', export_format='GLB', export_animations=False, export_yup=True, export_image_format='NONE', export_normals=True)
# ---- how it looks: as painted | straight on | head and eyes to both sides
sc = bpy.context.scene; cam = bpy.data.cameras.new('c'); cam.type = 'ORTHO'; co = bpy.data.objects.new('c', cam); bpy.context.collection.objects.link(co); sc.camera = co; sc.render.engine = 'BLENDER_WORKBENCH'; sc.display.shading.color_type = 'TEXTURE'; sc.render.resolution_x = sc.render.resolution_y = 500; Q = mathutils.Quaternion; Ve = mathutils.Vector
for n, (hy, ey, any_) in enumerate(((0, 0, 0), (0, 0, 1), (35, 15, 1), (-35, -15, 1), (45, 0, 1))):
    for b, d in (('head', Q((0, 0, 1), math.radians(hy))), *((x, (Ve(G[j][1]).rotation_difference(Q((0, 0, 1), math.radians(ey)) @ Ve((0, -1, 0))) if any_ else Q())) for j, x in enumerate(('eye_r', 'eye_l')))):
        pb = ao.pose.bones[b]; pb.rotation_mode = 'QUATERNION'; r0 = pb.bone.matrix_local.to_quaternion(); pb.rotation_quaternion = r0.inverted() @ d @ r0
    for s, z, t in ((.22, 1.54, 'e'), (.75, 1.38, 'h')):
        cam.ortho_scale = s; a = math.radians(hy + ey if t == 'e' else 0); co.location = (mid[0] + math.sin(a) * 6, mid[1] - math.cos(a) * 6, z); co.rotation_euler = (math.pi / 2, 0, a); sc.render.filepath = R + f'Export/clip/adel_{t}{n}.png'; bpy.ops.render.render(write_still=True)
