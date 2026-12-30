# The people of the liner who are neither knights nor corpses: bones for models that came without any (Objaverse, CC BY).
#   <Blender> -b --factory-startup -P unreal/tools/foes.py -- <name>      assets-src/fixed/<id>.glb -> assets-src/fixed/f_<name>.glb, then tools/build-chars.mjs <name>
# Every model is stood up in metres (feet on 0, face to -Y). Joints are given as seen from the front: x to its left hand, z up; the depth is measured from the body unless given.
import bpy, sys, math, os
import numpy as np
from mathutils import Matrix, Vector
from mathutils.bvhtree import BVHTree
from mathutils.interpolate import poly_3d_calc
F = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '../../assets-src/fixed')).replace('\\', '/') + '/'
name = sys.argv[sys.argv.index('--') + 1]
ss = lambda a, b, x: (lambda t: t * t * (3 - 2 * t))(min(1, max(0, (x - a) / (b - a))))
# per model: file, height, turn, triangles, size of pictures, joints (the left side; the right one is its mirror), how thick the stand-in is
MAN = {
  'diver': dict(src='cf096d52', h=1.95, tris=24000, tex=1024, vox=.018, J=dict(hips=(0, .96), spine=(0, 1.1), chest=(0, 1.27), neck=(0, 1.5), head=(0, 1.62), top=(0, 1.95), shoulder=(.06, 1.42), arm=(.2, 1.42), elbow=(.355, 1.285), hand=(.505, 1.135), tip=(.65, .98), leg=(.1, .92), knee=(.15, .52), foot=(.17, .14), toe=(.175, .05))),
  'harpooner': dict(src='48a6cb8e', h=1.95, tris=20000, tex=2048, vox=.016, J=dict(hips=(0, .99), spine=(0, 1.12, -.1), chest=(0, 1.3, -.08), neck=(0, 1.55), head=(0, 1.62), top=(0, 1.95), shoulder=(.06, 1.42), arm=(.2, 1.43), elbow=(.375, 1.285), hand=(.5, 1.17), tip=(.58, 1.01), leg=(.1, .95), knee=(.165, .47), foot=(.2, .16), toe=(.21, .05))),
  'ironsuit': dict(src='f3e8c415', h=2.05, tris=26000, tex=2048, vox=.02, J=dict(hips=(0, .87), spine=(0, 1.02), chest=(0, 1.22), neck=(0, 1.5), head=(0, 1.6), top=(0, 2.05), shoulder=(.1, 1.4), arm=(.29, 1.4), elbow=(.45, 1.17), hand=(.48, .88), tip=(.53, .62), leg=(.14, .82), knee=(.17, .56), foot=(.18, .16), toe=(.18, .05))),
  'deepone': dict(src='a71d657f', h=1.8, rot=180, tris=99999, tex=2048, vox=.016, J=dict(hips=(0, .8, -.13), spine=(0, .93, -.12), chest=(0, 1.1, -.13), neck=(0, 1.29, -.27), head=(0, 1.38, -.36), top=(0, 1.6, -.5), shoulder=(.1, 1.17, -.16), arm=(.28, 1.17, -.17), elbow=(.53, .94, -.15), hand=(.645, .745, -.3), tip=(.70, .5, -.42), leg=(.15, .74, -.14), knee=(.25, .42, -.36), foot=(.25, .15, -.11), toe=(.32, .04, -.35))),
  'boiler': dict(src='dd1da8b3', h=2.2, tris=24000, tex=2048, J=dict(hips=(0, .6, 0), spine=(0, .75, 0), chest=(0, .98, 0), neck=(0, 1.36, 0), head=(0, 1.45, 0), top=(0, 1.6, 0), shoulder=(.3, 1.1, 0), arm=(.54, 1.1), elbow=(.915, .81), hand=(.87, .465), tip=(.77, .2), leg=(.4, .72), knee=(.4, .42), foot=(.4, .12), toe=(.4, .03, -.2))),
  'automaton': dict(src='577a6f05', h=1.9, tris=99999, tex=2048), 'mannequin': dict(src='50d43c5f', h=1.85, tris=99999, tex=2048), 'maestro': dict(src='50d43c5f', h=1.85, tris=99999, tex=2048)}
C = MAN[name]; bpy.ops.wm.read_factory_settings(use_empty=True); D = bpy.data
def load(f):
    old = set(D.objects); bpy.ops.import_scene.gltf(filepath=f); bpy.context.view_layer.update(); return [o for o in D.objects if o not in old]
def baked(objs, keep=lambda o: True): # meshes alone, places written into them
    dg = bpy.context.evaluated_depsgraph_get(); L = []
    for o in objs:
        if o.type != 'MESH' or o.name.startswith('Icosphere') or not keep(o): continue
        m = D.meshes.new_from_object(o.evaluated_get(dg)); m.transform(o.matrix_world); 
        if o.matrix_world.determinant() < 0: m.flip_normals()
        n = D.objects.new(o.name.split('_Mann')[0], m); n['part'] = o.name.split('_Mann')[0]; n['src'] = o.name; bpy.context.scene.collection.objects.link(n); L.append(n)
    for o in objs: D.objects.remove(o, do_unlink=True)
    return L
def box(L): P = np.concatenate([np.array([v.co for v in o.data.vertices]) for o in L]); return P.min(0), P.max(0)
def stand(L, h, rot=0): # feet on the ground, middle over the origin
    for o in L: o.data.transform(Matrix.Rotation(math.radians(rot), 4, 'Z'))
    a, b = box(L); k = h / (b[2] - a[2])
    for o in L: o.data.transform(Matrix.Scale(k, 4) @ Matrix.Translation((-(a[0] + b[0]) / 2, -(a[1] + b[1]) / 2, -a[2])))
    return k
def islands(o):
    n = len(o.data.vertices); p = list(range(n))
    def f(i):
        while p[i] != i: p[i] = p[p[i]]; i = p[i]
        return i
    seen = {} # seams in the picture part the vertices: the same place is the same piece
    for v in o.data.vertices:
        k = tuple(round(c, 5) for c in v.co); 
        if k in seen: p[f(v.index)] = f(seen[k])
        else: seen[k] = v.index
    for e in o.data.edges: p[f(e.vertices[0])] = f(e.vertices[1])
    G = {}
    for i in range(n): G.setdefault(f(i), []).append(i)
    return list(G.values())
def thin(L, most):
    t = sum(len(p.vertices) - 2 for o in L for p in o.data.polygons)
    if t <= most: return
    for o in L: m = o.modifiers.new('d', 'DECIMATE'); m.ratio = most / t; m.use_collapse_triangulate = True; bpy.context.view_layer.objects.active = o; bpy.ops.object.modifier_apply(modifier='d')
def plain(name, rgb, rough, metal=0, img=None, nor=None):
    m = D.materials.new(name); m.use_nodes = True; b = next(n for n in m.node_tree.nodes if n.type == 'BSDF_PRINCIPLED'); b.inputs['Base Color'].default_value = (*rgb, 1); b.inputs['Roughness'].default_value = rough; b.inputs['Metallic'].default_value = metal; N = m.node_tree.nodes; K = m.node_tree.links
    if img: t = N.new('ShaderNodeTexImage'); t.image = img; K.new(t.outputs[0], b.inputs['Base Color'])
    if nor: t = N.new('ShaderNodeTexImage'); t.image = nor; q = N.new('ShaderNodeNormalMap'); K.new(t.outputs[0], q.inputs['Color']); K.new(q.outputs[0], b.inputs['Normal'])
    return m
def paint(o, m): o.data.materials.clear(); o.data.materials.append(m)
SIDE = (('L', 'Left', 1), ('R', 'Right', -1)); LIMB = dict(shoulder='Shoulder', arm='Arm', elbow='ForeArm', hand='Hand', leg='UpLeg', knee='Leg', foot='Foot', toe='ToeBase'); MID = dict(hips='Hips', spine='Spine', chest='Spine2', neck='Neck', head='Head')
def skeleton(J): # J: every joint by its place, sides as 'arm.L'
    B = {MID[k]: J[k] for k in MID}; up = {'Spine': 'Hips', 'Spine2': 'Spine', 'Neck': 'Spine2', 'Head': 'Neck'}; tail = {'Hips': J['spine'], 'Spine': J['chest'], 'Spine2': J['neck'], 'Neck': J['head'], 'Head': J['top']}
    for s, W, q in SIDE:
        for k, n in LIMB.items(): B[W + n] = J[f'{k}.{s}']
        for a, b, t in (('Shoulder', 'Spine2', 'arm'), ('Arm', 'Shoulder', 'elbow'), ('ForeArm', 'Arm', 'hand'), ('UpLeg', 'Hips', 'knee'), ('Leg', 'UpLeg', 'foot'), ('Foot', 'Leg', 'toe')): up[W + a] = b if b in MID.values() else W + b; tail[W + a] = J[f'{t}.{s}']
        up[W + 'Hand'] = W + 'ForeArm'; up[W + 'ToeBase'] = W + 'Foot'; h, t = J[f'hand.{s}'], J[f'tip.{s}']; d = t - h; tail[W + 'ToeBase'] = J[f'toe.{s}'] + Vector((0, -.08, 0)); at = [J.get(f'mid{i+1}.{s}') or h + d * f for i, f in enumerate((.5, .7, .85, 1))]; tail[W + 'Hand'] = at[0]
        th = J.get(f'thumb.{s}') or h + d * .3 + Vector((0, -1, 0)) * d.length * .22; td = d.normalized() * .6 + Vector((0, -.8, 0)); tt = [th + td * d.length * f for f in (0, .14, .25, .36)]
        for i in range(3): B[f'{W}HandMiddle{i+1}'] = at[i]; tail[f'{W}HandMiddle{i+1}'] = at[i + 1]; up[f'{W}HandMiddle{i+1}'] = f'{W}HandMiddle{i}' if i else W + 'Hand'; B[f'{W}HandThumb{i+1}'] = tt[i]; tail[f'{W}HandThumb{i+1}'] = tt[i + 1]; up[f'{W}HandThumb{i+1}'] = f'{W}HandThumb{i}' if i else W + 'Hand'
    a = D.armatures.new('rig'); o = D.objects.new('rig', a); bpy.context.scene.collection.objects.link(o); bpy.context.view_layer.objects.active = o; bpy.ops.object.mode_set(mode='EDIT')
    for n, p in B.items(): e = a.edit_bones.new(n); e.head = p; e.tail = tail[n] if (tail[n] - p).length > .01 else p + Vector((0, 0, .03))
    for n, p in up.items(): a.edit_bones[n].parent = a.edit_bones[p]
    bpy.ops.object.mode_set(mode='OBJECT'); return o
def joints(L, J): # depth from the body itself
    P = np.concatenate([np.array([v.co for v in o.data.vertices]) for o in L]); out = {}
    def at(x, z, toe, r=.05):
        while True:
            q = P[(abs(P[:, 0] - x) < r) & (abs(P[:, 2] - z) < r)]
            if len(q) > 5: f = .75 if toe else .5; return q[:, 1].min() * f + q[:, 1].max() * (1 - f)
            r *= 1.4
    for k, v in J.items():
        for s, q in ((('', 1),) if k in MID or k == 'top' else (('.L', 1), ('.R', -1))): x, z = v[0] * q, v[1]; out[k + s] = Vector((x, v[2] if len(v) > 2 else at(x, z, k == 'toe'), z))
    for s in ('.L', '.R') if 'shoulder.L' in out else (): out['shoulder' + s].y = out['arm' + s].y
    return out
def heat(L, rig, vox): # a closed stand-in takes the warmth of the bones and hands it on
    import bmesh
    b = bmesh.new()
    for o in L: b.from_mesh(o.data)
    m = D.meshes.new('px'); b.to_mesh(m); b.free(); m.materials.clear(); x = D.objects.new('px', m); bpy.context.scene.collection.objects.link(x); bpy.context.view_layer.objects.active = x
    s = x.modifiers.new('s', 'SOLIDIFY'); s.thickness = vox * 1.2; s.offset = -1; r = x.modifiers.new('r', 'REMESH'); r.mode = 'VOXEL'; r.voxel_size = vox; [bpy.ops.object.modifier_apply(modifier=q) for q in ('s', 'r')]
    # only the outer skin: what lies inside keeps the warmth away
    G = sorted(islands(x), key=len); big = set(G[-1]); bm = bmesh.new(); bm.from_mesh(x.data); bm.verts.ensure_lookup_table(); bmesh.ops.delete(bm, geom=[v for v in bm.verts if v.index not in big], context='VERTS'); bm.to_mesh(x.data); bm.free()
    bpy.ops.object.select_all(action='DESELECT'); x.select_set(True); rig.select_set(True); bpy.context.view_layer.objects.active = rig; bpy.ops.object.parent_set(type='ARMATURE_AUTO')
    names = [g.name for g in x.vertex_groups]; W = np.zeros((len(x.data.vertices), len(names)))
    for v in x.data.vertices:
        for g in v.groups: W[v.index, g.group] = g.weight
    print('stand-in', len(W), 'without warmth', int((W.sum(1) < .01).sum())); V = [v.co.copy() for v in x.data.vertices]; T = [tuple(p.vertices) for p in x.data.polygons]; ok = [t for t in T if all(W[i].sum() > .01 for i in t)]; tree = BVHTree.FromPolygons(V, ok); D.objects.remove(x, do_unlink=True)
    def w(p):
        q, _, i, _ = tree.find_nearest(p); t = ok[i]; k = poly_3d_calc([V[j] for j in t], q); r = sum(W[j] * f for j, f in zip(t, k)); return r / r.sum()
    return names, w
def bind(o, rig, names, W):
    for n in names: o.vertex_groups.new(name=n)
    for i, r in enumerate(W):
        for j in np.argsort(-r)[:4]:
            if r[j] > .01: o.vertex_groups[int(j)].add([i], float(r[j]), 'REPLACE')
    o.parent = rig; m = o.modifiers.new('a', 'ARMATURE'); m.object = rig
def one(names, n): r = np.zeros(len(names)); r[names.index(n)] = 1; return r

if name in ('mannequin', 'maestro'): # a jointed doll in loose parts: every part hangs on one bone, the joints lie where two parts meet
    L = baked(load(F + C['src'] + '.glb'), lambda o: o.name.startswith('polySurface')); a, b = box(L); k = stand(L, C['h']); P = {o['part'][11:]: o for o in L}; V = {n: np.array([v.co for v in o.data.vertices]) for n, o in P.items()}
    legs = [('136', '151', '150'), ('154', '153', '152')]; arms = [('108', '116', '120', ('99', '100', '101', '102')), ('155', '159', '161', ('156', '157', '158', '160'))]; on = {'98': 'Head', '144': 'Neck', '129': 'Spine2', '113': 'Spine', '111': 'Hips'}
    def meet(p, q): # the middle of where they touch
        A, B = V[p], V[q]; d = np.linalg.norm(A[:, None] - B[None], axis=2); u, v = d.min(1), d.min(0); n = max(6, len(A) // 12), max(6, len(B) // 12); X = np.concatenate([A[np.argsort(u)[:n[0]]], B[np.argsort(v)[:n[1]]]]); return Vector((X.min(0) + X.max(0)) / 2)
    J = dict(hips=Vector(V['111'].mean(0)), spine=meet('111', '113'), chest=meet('113', '129'), neck=meet('129', '144'), head=meet('144', '98')); J['top'] = J['head'] + Vector((0, 0, .22))
    for f, s, t in legs: q = 'L' if V[t][:, 0].mean() > 0 else 'R'; W = dict(L='Left', R='Right')[q]; on.update({f: W + 'Foot', s: W + 'Leg', t: W + 'UpLeg'}); c = V[f]; J.update({'leg.' + q: meet(t, '111'), 'knee.' + q: meet(s, t), 'foot.' + q: meet(f, s), 'toe.' + q: Vector((c[:, 0].mean(), c[:, 1].min() * .7 + c[:, 1].max() * .3, .03))})
    for h, f, u, fi in arms:
        q = 'L' if V[u][:, 0].mean() > 0 else 'R'; W = dict(L='Left', R='Right')[q]; X = meet(h, f); far = max((Vector(v) for n in fi for v in V[n]), key=lambda v: (v - X).length); on.update({h: W + 'Hand', f: W + 'ForeArm', u: W + 'Arm'}); on.update({n: W + 'Hand' for n in fi}); J.update({'arm.' + q: meet(u, '129'), 'elbow.' + q: meet(f, u), 'hand.' + q: X, 'tip.' + q: far}); J['shoulder.' + q] = J['neck'].lerp(J['arm.' + q], .3)
        T = sorted(fi, key=lambda n: (Vector(V[n].mean(0)) - X).length); on.update({T[0]: W + 'HandThumb1', T[1]: W + 'HandThumb2', T[2]: W + 'HandMiddle1', T[3]: W + 'HandMiddle2'}); J['thumb.' + q] = meet(T[0], h); m1, m2 = meet(T[2], h), meet(T[3], T[2]); J.update({'mid1.' + q: m1, 'mid2.' + q: m2, 'mid3.' + q: m2.lerp(far, .5)})
    print({n: tuple(round(c, 2) for c in p) for n, p in J.items()}); rig = skeleton(J); names = [b.name for b in rig.data.bones]
    if name == 'maestro': # his coat, black trousers and shoes
        coat = baked(load(F + '668e21f0.glb')); stand(coat, 1.3); S = joints(coat, dict(arm=(.255, 1.06), elbow=(.47, .9), hand=(.66, .74))); y0 = np.mean([S['arm.L'].y, S['arm.R'].y])
        m = plain('trousers', (.012, .012, .016), .75); m2 = plain('shoes', (.01, .01, .01), .22)
        for n, w in on.items():
            if w.endswith('Leg') or w == 'Hips': paint(P[n], m)
            if w.endswith('Foot'): paint(P[n], m2)
            if w.startswith('Spine') or w.endswith('ForeArm'): # under the cloth: slimmer and dark, so nothing shows through
                paint(P[n], m); c = Vector((V[n].min(0) + V[n].max(0)) / 2); s = 'L' if w[0] == 'L' else 'R'; d = (J['hand.' + s] - J['elbow.' + s]).normalized() if 'Fore' in w else Vector((0, 0, 1))
                for v in P[n].data.vertices: q = v.co - c; al = d * q.dot(d); v.co = c + al + (q - al) * (.7 if 'Fore' in w else .84)
            if w.endswith('Arm') and 'Fore' not in w: L.remove(P[n]); D.objects.remove(P.pop(n), do_unlink=True) # the sleeve is all there is
        # laid on: the sleeves follow the arms of the doll, the rest goes with the body
        KX = np.linalg.norm(J['arm.L'] - J['arm.R']) / (2 * .255) * 1.06; KZ = 1.06; zt = (J['arm.L'].z + J['arm.R'].z) / 2 + .015; mid = (J['arm.L'] + J['arm.R']) / 2
        body = lambda p: Vector((mid.x + p.x * KX, mid.y + (p.y - y0) * 1.12, zt + (p.z - 1.06) * KZ)); src = {}
        for s, W, q in SIDE: src[s] = [body(S[f'{k}.{s}']) for k in ('arm', 'elbow', 'hand')]
        for o in coat:
            WW = []
            for v in o.data.vertices:
                p = v.co.copy(); s, W, q = SIDE[0] if p.x > 0 else SIDE[1]; ax = abs(p.x); b_ = body(p); A, E, H = src[s]; TA, TE, TH = (J[f'{k}.{s}'] for k in ('arm', 'elbow', 'hand'))
                sl = ss(.2, .31, ax) * ss(.36, .5, p.z + ax * .55 - .1) if p.z > .5 else 0
                def on_(a0, a1, t0, t1): R = (a1 - a0).rotation_difference(t1 - t0).to_matrix(); f = (t1 - t0).length / (a1 - a0).length; d = (a1 - a0).normalized(); r = b_ - a0; al = d * r.dot(d); return t0 + R @ (al * f + (r - al) * .95)
                u = on_(A, E, TA, TE); f = on_(E, H, TE, TH); e = ss(.41, .53, ax); v.co = b_.lerp(u.lerp(f, e), sl); r = np.zeros(len(names)); r[names.index(W + 'ForeArm')] += sl * e; r[names.index(W + 'Arm')] += sl * (1 - e); z = v.co.z; lo = (1 - sl); c = ss(J['spine'].z, J['chest'].z + .05, z); t = ss(J['hips'].z, J['hips'].z - .45, z) * .8; side = ss(-.05, .05, p.x); hp = lo * (1 - c)
                r[names.index('Spine2')] += lo * c; r[names.index('Hips')] += hp * (1 - t); r[names.index('LeftUpLeg')] += hp * t * side; r[names.index('RightUpLeg')] += hp * t * (1 - side); WW.append(r / r.sum())
            bind(o, rig, names, WW); L.append(o)
    for n, o in P.items(): bind(o, rig, names, [one(names, on[n])] * len(o.data.vertices))
elif name == 'automaton': # has bones (Blender's metarig) and iron parts that hang on them; both are read off as they stand (the pose of rest is empty in the file), the fingers go together
    O = load(F + C['src'] + '.glb'); A = next(o for o in O if o.type == 'ARMATURE'); import re; H = {re.sub(r'_\d+$', '', b.name): A.matrix_world @ b.head for b in A.pose.bones}; host = {}
    for o in O:
        q = o
        while q and q.type == 'MESH' and q.parent_type != 'BONE' and q.parent: q = q.parent
        if o.type == 'MESH':
            q = o
            while q and not (q.parent_type == 'BONE' and q.parent): q = q.parent
            host[o.name] = q.parent_bone if q else None
    L = baked(O); a, b = box(L); k = stand(L, C['h']); T = Matrix.Scale(k, 4) @ Matrix.Translation((-(a[0] + b[0]) / 2, -(a[1] + b[1]) / 2, -a[2])); H = {n: T @ v for n, v in H.items()}
    J = dict(hips=H['spine'], spine=H['spine.001'], chest=H['spine.003'], neck=H['spine.004'], head=H['spine.005']); J['top'] = J['head'] + Vector((0, 0, .2)); print({n: tuple(round(c, 2) for c in v) for n, v in H.items() if '.R' not in n and 'end' not in n}); fold = {'spine': 'Hips', 'pelvis': 'Hips', 'spine.001': 'Spine', 'spine.002': 'Spine', 'spine.003': 'Spine2', 'spine.004': 'Neck', 'spine.005': 'Head'}
    for q, W, _ in SIDE:
        J.update({f'{x}.{q}': H[f'{y}.{q}'] for x, y in dict(shoulder='shoulder', arm='upper_arm', elbow='forearm', hand='hand', leg='thigh', knee='shin', foot='foot', toe='toe', thumb='thumb.01', mid1='f_middle.01', mid2='f_middle.02', mid3='f_middle.03').items()}); J['tip.' + q] = J['mid3.' + q] + (J['mid3.' + q] - J['mid2.' + q]); fold.update({f'{x}.{q}': W + y for x, y in dict(pelvis='', shoulder='Shoulder', upper_arm='Arm', forearm='ForeArm', hand='Hand', thigh='UpLeg', shin='Leg', foot='Foot', toe='ToeBase').items()}); fold['pelvis.' + q] = 'Hips'
    def goes(b):
        b = re.sub(r'(_\d+)+$', '', b).replace('_end', ''); m = re.match(r'(?:f_)?(thumb|index|middle|ring|pinky)\.0(\d)\.(L|R)', b)
        if m: return dict(L='Left', R='Right')[m[3]] + 'Hand' + ('Thumb' if m[1] == 'thumb' else 'Middle') + m[2]
        if b[:4] in ('palm', 'heel'): return dict(L='Left', R='Right')[b[-1]] + ('Hand' if b[0] == 'p' else 'Foot')
        return fold[b]
    rig = skeleton(J); names = [b.name for b in rig.data.bones]
    for o in L:
        n = goes(host[o['src']]) if host.get(o['src']) else 'Hips'; a, b = box([o]); m = (a + b) / 2
        if n == 'Hips' and m[2] < J['leg.L'].z - .03 and abs(m[0]) > .05: n = ('Left' if m[0] > 0 else 'Right') + 'UpLeg' # the rods of the thighs hang on the pelvis there
        print(o['src'][:14], n, m.round(2)); bind(o, rig, names, [one(names, n)] * len(o.data.vertices))
elif name == 'boiler': # iron does not bend: every piece hangs on one bone. The raised arm gives way to a mirrored copy of the hanging one
    L = baked(load(F + C['src'] + '.glb')); stand(L, C['h']); body, li, ri = (next(o for o in L if o['part'].startswith(q)) for q in ('Body', 'Limbs L', 'Limbs R')); import bmesh
    def arm(o): G = islands(o); X = [np.array([o.data.vertices[i].co for i in g]) for g in G]; return G, X
    good = li if np.array([v.co for v in li.data.vertices])[:, 2].max() < 1.5 else ri; bad = ri if good is li else li; sx = np.sign(np.array([v.co for v in good.data.vertices])[:, 0].mean())
    D.objects.remove(bad, do_unlink=True); cp = D.objects.new('mirror', good.data.copy()); bpy.context.scene.collection.objects.link(cp); cp.data.transform(Matrix.Scale(-1, 4, (1, 0, 0))); cp.data.flip_normals(); L = [body, good, cp]; thin(L, C['tris'])
    J = joints([good, cp], C['J']); rig = skeleton(J); names = [b.name for b in rig.data.bones]
    for o in L:
        W = np.zeros((len(o.data.vertices), len(names)))
        for G in islands(o):
            c = np.array([o.data.vertices[i].co for i in G]); m = Vector((c.min(0) + c.max(0)) / 2)
            if o is body or m.y > .35 and m.z > .9: n = 'Spine2' # the bottles on the back too
            else:
                s, w_, q = SIDE[0] if m.x > 0 else SIDE[1]; S = [(w_ + b, J[f'{x}.{s}'], J[f'{y}.{s}']) for b, x, y in (('Arm', 'arm', 'elbow'), ('ForeArm', 'elbow', 'hand'), ('Hand', 'hand', 'tip'), ('UpLeg', 'leg', 'knee'), ('Leg', 'knee', 'foot'), ('Foot', 'foot', 'toe'))]; S = S[3:] if abs(m.x) < .56 and m.z < .75 else S[:3]
                def far(e): _, a, b = e; t = min(1, max(0, (m - a).dot(b - a) / (b - a).length_squared)); return (a + (b - a) * t - m).length
                n = min(S, key=far)[0]
            W[G, names.index(n)] = 1
        if o is body: lo = np.array([v.co.z < .69 for v in o.data.vertices]); W[lo] = one(names, 'Hips')
        print(o['part'] if 'part' in o else 'copy', {names[i]: int(c) for i, c in enumerate(W.sum(0)) if c}); bind(o, rig, names, W)
else:
    L = baked(load(F + C['src'] + '.glb')); stand(L, C['h'], C.get('rot', 0)); thin(L, C['tris']); J = joints(L, C['J']); print({n: tuple(round(c, 2) for c in p) for n, p in J.items()}); rig = skeleton(J); names, w = heat(L, rig, C['vox']); hd, ch = names.index('Head'), names.index('Spine2')
    for o in L:
        P = [v.co.copy() for v in o.data.vertices]; W = np.array([w(p) for p in P]); part = o['part']
        for G in islands(o):
            c = np.array([P[i] for i in G]); m = (c.min(0) + c.max(0)) / 2; size = np.ptp(c, 0).max()
            if name == 'harpooner':
                if m[1] > .13 and m[2] > 1: W[G] = one(names, 'Head' if m[2] > 1.62 else 'Spine2') # bottles, hoses
                elif m[2] > 1.58: W[G] = one(names, 'Head')
                elif size < .36: W[G] = W[G].mean(0) # plates stay stiff
            if name == 'diver' and 'helm' in part or name == 'ironsuit':
                for i in G:
                    z = P[i].z; k = ss(1.5, 1.6, z) if name == 'diver' else ss(1.44, 1.56, z + abs(P[i].x) * .1)
                    if name == 'diver': W[i] = one(names, 'Head') * k + one(names, 'Spine2') * (1 - k)
                    elif z > 1.42 and abs(P[i].x) < .34: W[i] = one(names, 'Head') * k + W[i] * (1 - k)
        bind(o, rig, names, W)
# ---- what they are made of
for m in {s.material for o in L for s in o.material_slots if s.material}:
    b = next((n for n in m.node_tree.nodes if n.type == 'BSDF_PRINCIPLED'), None); im = [n.image for n in m.node_tree.nodes if n.type == 'TEX_IMAGE' and n.image]
    for i in im:
        if max(i.size) > C['tex']: k = C['tex'] / max(i.size); i.scale(int(i.size[0] * k), int(i.size[1] * k))
    if m.name.endswith('.eye'): m.name = 'lamp_orb'
    if 'glass' in m.name.lower():
        g = plain('lamp_glass', (.02, .05, .06), .1)
        for o in L:
            for s in o.material_slots:
                if s.material == m: s.material = g
    elif b is None: # a scan with nothing but its colour: relief out of light and dark
        i = im[0]; w_, h_ = i.size; A = np.empty(w_ * h_ * 4, np.float32); i.pixels.foreach_get(A); l = A.reshape(h_, w_, 4)[:, :, :3].mean(2); dx = (np.roll(l, -1, 1) - np.roll(l, 1, 1)) * 1.6; dy = (np.roll(l, -1, 0) - np.roll(l, 1, 0)) * 1.6; n = np.stack([-dx, -dy, np.ones_like(l)], 2); n /= np.linalg.norm(n, axis=2, keepdims=True); q = D.images.new(m.name + '_n', w_, h_); q.colorspace_settings.name = 'Non-Color'; q.pixels.foreach_set(np.concatenate([n * .5 + .5, np.ones((h_, w_, 1))], 2).astype(np.float32).ravel()); q.pack(); g = plain('iron', (1, 1, 1), .42, .65, i, q)
        for o in L:
            for s in o.material_slots:
                if s.material == m: s.material = g
bpy.ops.object.select_all(action='DESELECT'); rig.select_set(True); [o.select_set(True) for o in L]
print('EXPORT', name, 'triangles', sum(len(p.vertices) - 2 for o in L for p in o.data.polygons), 'bones', len(rig.data.bones), {s.material.name for o in L for s in o.material_slots if s.material})
bpy.ops.export_scene.gltf(filepath=F + f'f_{name}.glb', export_format='GLB', use_selection=True, export_animations=False, export_image_format='AUTO', export_yup=True)
