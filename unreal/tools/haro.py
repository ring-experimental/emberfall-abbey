# The captain of the Haemuri: an old man drowned in his uniform. Head, cap, frock coat, waistcoat, boots (Objaverse, CC BY) and the hands and trousers of the Paladin set, laid on one skeleton; the skirts of the coat get bones of their own.
#   <Blender> -b --factory-startup -P haro.py       -> assets-src/fixed/f_haro.glb, then tools/build-chars.mjs haro; pictures in Export/haro/body
import bpy, sys, math, os, glob, numpy as np
from mathutils import Matrix, Vector, Quaternion
from mathutils.bvhtree import BVHTree
R = 'D:/fable-effect/maximum-quality/'; S_ = R + 'unreal/Export/haro/'; os.makedirs(S_ + 'body', exist_ok=True); OUT = R + 'assets-src/fixed/f_haro.glb'; PIC = S_ + 'body/'
UID = dict(coat='bb2d52721c394447904afa41f70ca56c', man='482befbbdb7342e1bad930d59f95abb1', hat='f7165dc833e648b9a40ee82c4e20c939', boots='988f94a8fc6945749e2b2ffdcce05e98', vest='2a270a2021df444b926fc68aa0ea2136'); DL = lambda k: R + f'assets-src/objaverse/{UID[k]}.glb' # 1830s Frock Coat, Old Man Bust, captains hat, Leather boots, A Fashionable Waistcoat; Export/haro/src: hands, trousers and mannequin out of the Polyphoria pack
bpy.ops.wm.read_factory_settings(use_empty=True); D = bpy.data
ss = lambda a, b, x: (lambda t: t * t * (3 - 2 * t))(np.clip((np.asarray(x, float) - a) / (b - a), 0, 1))
def load(f):
    old = set(D.objects); bpy.ops.import_scene.gltf(filepath=f); bpy.context.view_layer.update(); return [o for o in D.objects if o not in old]
def raw(objs, keep=lambda o: True): # meshes alone, places written into them
    L = []
    for o in objs:
        if o.type != 'MESH' or o.name.startswith('Icosphere') or not keep(o): continue
        m = o.data.copy(); m.transform(o.matrix_world); n = D.objects.new(o.name, m); bpy.context.scene.collection.objects.link(n)
        for g in o.vertex_groups: n.vertex_groups.new(name=g.name)
        L.append(n)
    for o in objs: D.objects.remove(o, do_unlink=True)
    return L
def kin(objs):
    for o in objs:
        if o.type == 'ARMATURE':
            for b in o.data.bones: par.setdefault(b.name, b.parent and b.parent.name)
    return objs
def V(o): a = np.empty(len(o.data.vertices) * 3); o.data.vertices.foreach_get('co', a); return a.reshape(-1, 3)
def put(o, a): o.data.vertices.foreach_set('co', np.asarray(a).ravel()); o.data.update()
def cut(o, mask): # keep these points
    import bmesh
    b = bmesh.new(); b.from_mesh(o.data); b.verts.ensure_lookup_table(); bmesh.ops.delete(b, geom=[v for v in b.verts if not mask[v.index]], context='VERTS'); b.to_mesh(o.data); b.free()
def thin(o, n):
    t = sum(len(p.vertices) - 2 for p in o.data.polygons)
    if t <= n: return
    m = o.modifiers.new('d', 'DECIMATE'); m.ratio = n / t; m.use_collapse_triangulate = True; bpy.context.view_layer.objects.active = o; bpy.ops.object.modifier_apply(modifier='d')
def join(L, name):
    bpy.ops.object.select_all(action='DESELECT'); [o.select_set(True) for o in L]; bpy.context.view_layer.objects.active = L[0]; bpy.ops.object.join(); L[0].name = L[0].data.name = name; return L[0]
def bsdf(m): return next(n for n in m.node_tree.nodes if n.type == 'BSDF_PRINCIPLED')
def image(m, sock): # the picture behind a socket
    q = bsdf(m).inputs[sock]; seen = 0
    while q.links and seen < 6:
        n = q.links[0].from_node; seen += 1
        if n.type == 'TEX_IMAGE': return n.image
        q = next((i for i in n.inputs if i.links), None)
        if q is None: return None
    return None
def px(im, size=None):
    if size and im.size[0] != size: im = im.copy(); im.scale(size, size)
    a = np.empty(im.size[0] * im.size[1] * 4, np.float32); im.pixels.foreach_get(a); return a.reshape(im.size[1], im.size[0], 4)
def img(name, a, col): i = D.images.new(name, a.shape[1], a.shape[0], alpha=False); i.colorspace_settings.name = 'sRGB' if col else 'Non-Color'; i.pixels.foreach_set(np.ascontiguousarray(a, np.float32).ravel()); i.pack(); return i
def mat(name, col, orm=None, nor=None, rgb=(1, 1, 1), rough=.8, metal=0):
    m = D.materials.new(name); m.use_nodes = True; b = bsdf(m); N, K = m.node_tree.nodes, m.node_tree.links; b.inputs['Base Color'].default_value = (*rgb, 1); b.inputs['Roughness'].default_value = rough; b.inputs['Metallic'].default_value = metal
    if col: t = N.new('ShaderNodeTexImage'); t.image = col; K.new(t.outputs[0], b.inputs['Base Color'])
    if orm: orm.colorspace_settings.name = 'Non-Color'; t = N.new('ShaderNodeTexImage'); t.image = orm; q = N.new('ShaderNodeSeparateColor'); K.new(t.outputs[0], q.inputs[0]); K.new(q.outputs['Green'], b.inputs['Roughness']); K.new(q.outputs['Blue'], b.inputs['Metallic'])
    if nor: nor.colorspace_settings.name = 'Non-Color'; t = N.new('ShaderNodeTexImage'); t.image = nor; q = N.new('ShaderNodeNormalMap'); K.new(t.outputs[0], q.inputs['Color']); K.new(q.outputs[0], b.inputs['Normal'])
    return m
def paint(o, m): o.data.materials.clear(); o.data.materials.append(m)
def spread(o, P, N_, size): # for every texel the place and the normal it has on the body
    me = o.data; me.calc_loop_triangles(); uv = np.empty(len(me.loops) * 2); me.uv_layers[0].data.foreach_get('uv', uv); uv = uv.reshape(-1, 2); T = np.zeros((size, size, 3), np.float32); H = np.zeros((size, size), bool); NN = np.zeros((size, size, 3), np.float32)
    for t in me.loop_triangles:
        u = uv[list(t.loops)] * size - .5; i = list(t.vertices); lo = np.floor(u.min(0)).astype(int) - 1; hi = np.ceil(u.max(0)).astype(int) + 2
        if (hi - lo).max() > size: continue
        X, Y = np.meshgrid(np.arange(lo[0], hi[0]), np.arange(lo[1], hi[1])); d = (u[1, 1] - u[2, 1]) * (u[0, 0] - u[2, 0]) + (u[2, 0] - u[1, 0]) * (u[0, 1] - u[2, 1])
        if abs(d) < 1e-9: continue
        a = ((u[1, 1] - u[2, 1]) * (X - u[2, 0]) + (u[2, 0] - u[1, 0]) * (Y - u[2, 1])) / d; b = ((u[2, 1] - u[0, 1]) * (X - u[2, 0]) + (u[0, 0] - u[2, 0]) * (Y - u[2, 1])) / d; c = 1 - a - b; e = 1.2 / max(1, math.sqrt(abs(d))); k = (a > -e) & (b > -e) & (c > -e)
        if not k.any(): continue
        y, x = Y[k] % size, X[k] % size; w = np.stack([a[k], b[k], c[k]], 1); T[y, x] = w @ P[i]; NN[y, x] = w @ N_[i]; H[y, x] = True
    return T, NN, H
def noise(p, s, seed=0): # soft lumps
    q = p / s + seed * 17.3; i = np.floor(q).astype(np.int64); f = q - i; f = f * f * (3 - 2 * f); r = 0
    for c in range(8):
        o = np.array([c & 1, c >> 1 & 1, c >> 2 & 1]); j = i + o; h = np.sin(j[..., 0] * 127.1 + j[..., 1] * 311.7 + j[..., 2] * 74.7) * 43758.5453; r = r + (h - np.floor(h)) * np.prod(np.where(o, f, 1 - f), -1)
    return r
# ---------------------------------------------------------------- skeleton: the joints of the mannequin all clips were made for
man = load(S_ + 'src/manny.glb'); ao = next(o for o in man if o.type == 'ARMATURE'); J = {b.name: ao.matrix_world @ b.head_local for b in ao.data.bones}; par = {b.name: b.parent and b.parent.name for b in ao.data.bones}
FING = ['thumb', 'index', 'middle', 'ring', 'pinky']; KEEP = ['pelvis', 'spine_01', 'spine_03', 'neck_01', 'head'] + [f'{b}_{s}' for s in 'lr' for b in ['clavicle', 'upperarm', 'lowerarm', 'hand', 'thigh', 'calf', 'foot', 'ball'] + [f'{f}_0{i}' for f in FING for i in (1, 2, 3)]]
def own(n): # the nearest bone above that is kept
    while n and n not in KEEP: n = par.get(n) or ({'spine_02': 'spine_01', 'spine_04': 'spine_03', 'spine_05': 'spine_03', 'neck_02': 'neck_01'}.get(n))
    return n or 'pelvis'
manny = raw(man)[0]; MV = V(manny)
mid = lambda z, w=.13: (lambda q: (q[:, 1].min() + q[:, 1].max()) / 2)(MV[(abs(MV[:, 2] - z) < .02) & (abs(MV[:, 0]) < w)])
ZM = np.arange(.90, 1.5, .03); YM = np.array([mid(z) for z in ZM]); yb = lambda z: np.interp(z, ZM, YM)
parts = []; WG = {} # object -> weights {bone: array}
def body_w(P): # torso by height
    z = P[:, 2]; a = ss(.99, 1.10, z); b = ss(1.12, 1.30, z); c = ss(1.49, 1.57, z); return {'pelvis': 1 - a, 'spine_01': a * (1 - b), 'spine_03': b * (1 - c), 'neck_01': c}
def add(o, W): parts.append(o); WG[o.name] = W
def from_groups(o):
    n = len(o.data.vertices); W = {}; G = [own(g.name) for g in o.vertex_groups]
    for v in o.data.vertices:
        for g in v.groups: W.setdefault(G[g.group], np.zeros(n))[v.index] += g.weight
    return W
A, E_, H_ = (np.array(J[n]) for n in ('upperarm_l', 'lowerarm_l', 'hand_l'))
def turn(a, b): return np.array(Vector(a).rotation_difference(Vector(b)).to_matrix())
def lay(P, a0, a1, t0, t1, fat=1.): # from one bone's length to another's
    d = a1 - a0; l = np.linalg.norm(d); d = d / l; r = P - a0; al = r @ d; f = np.linalg.norm(t1 - t0) / l; return t0 + (np.outer(al * f, d) + (r - np.outer(al, d)) * fat) @ turn(d, t1 - t0).T
def sleeves(P, body, sA, sE, sH, sl, fat): # arms of a garment onto the arms of the man
    X = body.copy(); W = body_w(body); W = {k: v * (1 - sl) for k, v in W.items()}
    for s, q in (('l', 1), ('r', -1)):
        M = np.array([q, 1, 1.]); k = (P[:, 0] * q > 0); p = P * M; d = (sE - sA) / np.linalg.norm(sE - sA); g = (sH - sE) / np.linalg.norm(sH - sE); n = d + g; n /= np.linalg.norm(n); el = ss(-.045, .045, (p - sE) @ n)
        cu = 1 + .22 * ss(.10, .2, (p - sE) @ g); x = lay(p, sA, sE, A, E_, fat) * (1 - el)[:, None] + lay(p, sE, sH, E_, H_, cu[:, None]) * el[:, None]; w = (sl * k)[:, None]; X = X * (1 - w) + x * M * w
        W[f'lowerarm_{s}'] = sl * k * el; W[f'upperarm_{s}'] = sl * k * (1 - el); c = ss(.06, .17, abs(body[:, 0])) * ss(1.30, 1.42, body[:, 2]) * (1 - sl) * k * .75
        for b in ('pelvis', 'spine_01', 'spine_03', 'neck_01'): W[b] = W[b] * (1 - c)
        W[f'clavicle_{s}'] = c
    return X, W
# ---------------------------------------------------------------- the coat
co = raw(load(DL('coat')))[0]; co.data.transform(Matrix.Scale(.01, 4)); co.name = 'coat'; P = V(co); ax = abs(P[:, 0])
sl = ss(.165, .27, ax) * ss(-.03, .05, P[:, 2] - (1.315 - .62 * ax)); ycoat = np.interp(P[:, 2], [.5, 1.0, 1.1, 1.2, 1.28, 1.36, 1.44, 1.6], [.0, .0, .0, .004, .018, .035, .057, .075]); B = P.copy(); B[:, 1] = (P[:, 1] - ycoat) * 1.03 + yb(np.maximum(P[:, 2], 1.0)) + .004; B[:, 0] *= 1.02
B[:, 2] = np.where(B[:, 2] < 1.0, 1.0 - (1.0 - B[:, 2]) * 1.2, B[:, 2])
X, W = sleeves(P, B, np.array([.19, .12, 1.425]), np.array([.38, .12, 1.236]), np.array([.56, .045, 1.10]), sl, 1.0)
# its skirts: eight chains from the left front edge round the back to the right one
CH = [28, 75, 122, 165, -165, -122, -75, -28]; ZL = [1.0, .845, .70, .565]; yc = float(yb(1.0)); ang = np.degrees(np.arctan2(X[:, 0], -(X[:, 1] - yc))); rad = np.hypot(X[:, 0], X[:, 1] - yc); low = (sl < .01)
SK = {}; C360 = [c % 360 for c in CH]; a360 = ang % 360
for k, c in enumerate(C360):
    for j, z in enumerate(ZL): q = low & (abs(X[:, 2] - z) < .035) & (abs((a360 - c + 180) % 360 - 180) < 16); r = np.median(rad[q]); t = math.radians(c); SK[f'coat_{k}_{j}'] = Vector((math.sin(t) * r, yc - math.cos(t) * r, z)); J[f'coat_{k}_{j}'] = SK[f'coat_{k}_{j}']; par[f'coat_{k}_{j}'] = f'coat_{k}_{j-1}' if j else 'pelvis'
n = len(X); ka = np.zeros((n, 8)); a_ = np.clip(a360, C360[0], C360[-1])
for k in range(7): f = np.clip((a_ - C360[k]) / (C360[k + 1] - C360[k]), 0, 1); i = (a_ >= C360[k]) & (a_ <= C360[k + 1]); f = f * f * (3 - 2 * f); ka[i, k] = 1 - f[i]; ka[i, k + 1] = f[i]
z = X[:, 2]; lv = np.zeros((n, 4)); top = (1 - ss(.965, 1.045, z)) * low; e = [1.0] + [1 - ss(ZL[j] - .06, ZL[j] + .06, z) for j in (1, 2, 3)] + [0]
for j in range(4): lv[:, j] = (e[j] if j else np.ones(n)) - e[j + 1]
for b in list(W): W[b] = W[b] * (1 - top)
for k in range(8):
    for j in range(4): W[f'coat_{k}_{j}'] = top * ka[:, k] * lv[:, j]
NV = np.empty(n * 3); co.data.vertices.foreach_get('normal', NV); NV = NV.reshape(-1, 3); m0 = co.data.materials[0]; SZ = 2048
T, NN, HIT = spread(co, P, NV, SZ); C = px(image(m0, 'Base Color'), SZ).copy(); O = px(image(m0, 'Roughness'), SZ).copy(); ta = np.stack([abs(T[..., 0]), T[..., 1], T[..., 2]], -1); E0, H0 = np.array([.38, .12, 1.236]), np.array([.56, .045, 1.10]); d = (H0 - E0) / np.linalg.norm(H0 - E0); al = (ta - E0) @ d; sleeve = (ta[..., 0] > .36)
lum = C[..., :3].mean(-1); knob = ss(.20, .27, lum); print("LUM", np.percentile(lum, (50, 90, 99, 99.5, 99.9)).round(3)); lum = np.minimum(lum, .085); navy = np.stack([lum * .62, lum * .76, lum * 1.10], -1) * 1.7 + np.array([.006, .008, .014]); C[..., :3] = navy
n1, n2, n3 = noise(T, .09, 1), noise(T, .028, 2), noise(T, .008, 3); zz = T[..., 2]
wet = ss(.98, .62, zz + (n1 - .5) * .32); tide = np.exp(-((zz + (n1 - .5) * .32 - .93) / .016) ** 2) * ss(.35, .75, n2) + .6 * np.exp(-((zz + (n1 - .5) * .32 - .99) / .010) ** 2) * ss(.45, .8, n2); salt = np.clip(tide + .55 * ss(.62, .9, n1 * .6 + n2 * .4) * ss(1.25, 1.5, zz), 0, 1) * (.55 + .45 * n3)
C[..., :3] = C[..., :3] * (1 - .45 * wet)[..., None]; C[..., :3] = C[..., :3] * (1 - salt * .34)[..., None] + np.array([.50, .52, .52]) * (salt * .34)[..., None]; green = ss(.55, .8, n1) * ss(.78, .6, zz); C[..., :3] = C[..., :3] * (1 - green * .35)[..., None] + np.array([.10, .13, .07]) * (green * .35)[..., None]
O[..., 1] = np.clip(O[..., 1] * (1 - .5 * wet) + salt * .2, .18, 1)
gold = np.zeros(T.shape[:2])
for a, b in ((.118, .130), (.139, .145), (.154, .160), (.169, .175)): gold = np.maximum(gold, ss(a - .0012, a + .0012, al) * ss(b + .0012, b - .0012, al))
knob = np.maximum(knob, 0); gold = gold * sleeve * (.75 + .25 * ss(.2, .5, n3)); weave = .8 + .25 * np.sin(al * 5200) ; C[..., :3] = C[..., :3] * (1 - gold)[..., None] + np.array([.66, .47, .17]) * (gold * weave * (.6 + .5 * n2))[..., None]; O[..., 1] = O[..., 1] * (1 - gold) + .42 * gold; O[..., 2] = np.maximum(O[..., 2] * .0, gold * .85)
C[..., :3] = C[..., :3] * (1 - knob)[..., None] + np.array([.66, .47, .18]) * knob[..., None]; O[..., 2] = np.maximum(O[..., 2], knob * .9); O[..., 1] = O[..., 1] * (1 - knob) + .35 * knob; print('KNOB', knob.mean(), (knob > .5).sum())
put(co, X); paint(co, mat('coat', img('coat_c', np.clip(C, 0, 1), True), img('coat_orm', np.clip(O, 0, 1), False), image(m0, 'Normal'))); add(co, W); tree = BVHTree.FromPolygons([Vector(v) for v in X], [tuple(p.vertices) for p in co.data.polygons])
# ---------------------------------------------------------------- waistcoat and shirt: only what the open coat shows
ve = raw(load(DL('vest'))); ve = join(ve, 'vest'); P = V(ve); k = .535; cut(ve, abs(P[:, 0]) < .315 + .06 * ss(.2, .35, P[:, 2])); P = V(ve); B = P * np.array([k * .96, k, k * 1.02]); B[:, 0] *= 1 - .10 * ss(-.2, .1, P[:, 2]); B[:, 2] += 1.565 - .57 * k * 1.02
yv = np.interp(P[:, 2], [-.57, -.3, -.07, .1, .33, .57], [-.045, -.037, .0, .045, .08, .118]) * k; B[:, 1] = (P[:, 1] * k - yv) * .93 + yb(np.maximum(B[:, 2], .95)) + np.interp(B[:, 2], [1.4, 1.5], [0, .012]); m0 = ve.data.materials[0]; C = px(image(m0, 'Base Color')).copy(); lum = C[..., :3].mean(-1); red = ss(.10, .25, C[..., 0] - C[..., 1]); C[..., :3] = np.where(red[..., None] > .5, np.stack([lum * .34, lum * .40, lum * .52], -1), C[..., :3] * np.array([.62, .64, .60]))
put(ve, B); paint(ve, mat('vest', img('vest_c', C, True), image(m0, 'Roughness'), image(m0, 'Normal'))); W = body_w(B); add(ve, W)
# ---------------------------------------------------------------- the old man
mn = raw(load(DL('man')), lambda o: o.name.split('.')[0] in ('Object_4', 'Object_8', 'Object_9')); K = .215; at = lambda P: np.stack([P[:, 0] * K, (P[:, 1] + .07) * K * .98 - .012, (P[:, 2] - .168) * K + 1.690], 1)
def head_w(P): h = ss(1.545, 1.60, P[:, 2] - (P[:, 1] + .02) * .35); c = ss(1.47, 1.53, P[:, 2]); return {'head': h, 'neck_01': c * (1 - h), 'spine_03': (1 - c) * (1 - h)}
for o in mn:
    P = V(o)
    if o.name.startswith('Object_4'):
        cut(o, (P[:, 2] > -1.12 + .74 * ss(.0, .35, P[:, 1])) & (abs(P[:, 0]) < .42) & (P[:, 2] < .46 - .10 * ss(-.2, .4, P[:, 1]))); P = V(o); X = at(P); m0 = o.data.materials[0]; C = px(image(m0, 'Base Color')).copy(); lum = (C[..., :3] * [.3, .5, .2]).sum(-1); g = lum[..., None] * np.array([.93, 1.0, 1.02]); C[..., :3] = np.clip((C[..., :3] * .38 + g * .62) * .80, 0, 1); T, _, _ = spread(o, X, np.zeros_like(X), 1024); ex_ = np.sqrt(((abs(T[..., 0]) - .032) / .024) ** 2 + ((T[..., 2] - 1.688) / .017) ** 2); hol = ss(1.5, .55, ex_) * (T[..., 1] < -.05); n1, n2 = noise(T, .012, 7), noise(T, .0016, 8); C[..., :3] *= (1 - .55 * hol)[..., None] * np.array([1, 1, 1]) + hol[..., None] * np.array([.0, .03, .07])
        beard = ss(1.668, 1.650, T[..., 2] - ss(.0, .05, T[..., 1]) * .03) * ss(1.575, 1.60, T[..., 2] - T[..., 1] * .25) * (1 - ss(.02, .012, np.hypot(T[..., 0] / 1.9, T[..., 2] - 1.630)) * (T[..., 1] < -.07)); scalp = ss(1.700, 1.716, T[..., 2] + ss(.0, .05, T[..., 1]) * .05) * (T[..., 1] > -.05); hair = np.clip(beard + scalp, 0, 1) * ss(.2, .8, n2) * .42; C[..., :3] = C[..., :3] * (1 - hair)[..., None] + np.array([.62, .64, .64]) * hair[..., None]; C[..., :3] *= (.86 + .25 * n1)[..., None]; o.name = 'skin'; put(o, X); paint(o, mat('skin', img('skin_c', C, True), image(m0, 'Roughness'), image(m0, 'Normal'), rough=.5)); add(o, head_w(X))
    else: thin(o, 1400); P = V(o); o.name = 'eye_' + ('l' if P[:, 0].mean() > 0 else 'r'); m0 = o.data.materials[0]; put(o, at(P)); paint(o, D.materials.get('eye') or mat('eye', image(m0, 'Base Color'), None, None, rough=.15)); add(o, {'head': np.ones(len(P))})
# ---------------------------------------------------------------- cap
ha = raw(load(DL('hat'))); tl = Quaternion((1, 0, 0), math.radians(7)).to_matrix()
for o in ha:
    gold_ = o.name.startswith('Object_3'); P = V(o); Y = P * np.array([-1, -1, 1]) * .0865; Y = Y @ np.array(tl).T; Y += np.array([0, -.022, 1.722]); m0 = o.data.materials[0]; put(o, Y); o.name = 'capgold' if gold_ else 'cap'; C = px(image(m0, 'Base Color'), 1024).copy()
    if not gold_:
        N_ = np.zeros_like(P); T, _, _ = spread(o, P, N_, 1024); n1, n2 = noise(T, .9, 4), noise(T, .22, 5); lum = C[..., :3].mean(-1); w = ss(.35, .6, lum); st = ss(.42, .78, n1 * .6 + n2 * .4); low_ = ss(.75, .25, T[..., 2] + (n1 - .5) * .5); dirt = np.clip(st * .55 + low_ * .6, 0, 1); ring = np.exp(-((T[..., 2] + (n1 - .5) * .6 - .55) / .03) ** 2) * .4
        t = np.array([.66, .66, .60]) * (1 - dirt[..., None]) + np.array([.33, .30, .21]) * dirt[..., None]; C[..., :3] = C[..., :3] * (1 - w[..., None]) + w[..., None] * t * (1 - ring[..., None])
    else: C[..., :3] = C[..., :3] * np.array([.75, .68, .5])
    paint(o, mat(o.name, img(o.name + '_c', C, True), image(m0, 'Roughness'), image(m0, 'Normal'))); thin(o, 9000); add(o, {'head': np.ones(len(o.data.vertices))})
# ---------------------------------------------------------------- hands and trousers were skinned for this skeleton already
h = raw(kin(load(S_ + 'src/hands.glb')))[0]; h.name = 'hands'; m0 = h.data.materials[0]; C = px(image(m0, 'Base Color'), 1024).copy(); lum = C[..., :3].mean(-1)[..., None]; C[..., :3] = np.clip((C[..., :3] * .35 + lum * np.array([.92, 1, 1.03]) * .65) * .36, 0, 1); W = from_groups(h); P = V(h)
for q in (1, -1): M_ = np.array([q, 1, 1.]); p = P * M_; g = (H_ - E_) / np.linalg.norm(H_ - E_); al_ = (p - H_) @ g; c_ = H_ + np.outer(al_, g); w_ = (1 - .30 * ss(.015, -.05, al_)) * 1.0; P = np.where((P[:, 0] * q > 0)[:, None], (c_ + (p - c_) * w_[:, None]) * M_, P)
put(h, P); paint(h, mat('hands', img('hands_c', C, True), image(m0, 'Roughness'), image(m0, 'Normal'))); add(h, W)
t = raw(kin(load(S_ + 'src/pants2.glb')))[0]; t.name = 'trousers'; P = V(t); W = from_groups(t); m0 = t.data.materials[0]; C = px(image(m0, 'Base Color'), 1024).copy(); lum = C[..., :3].mean(-1)[..., None]; C[..., :3] = np.clip(lum * np.array([.62, .70, .85]) * .8, 0, 1)
hp = ss(.98, 1.06, P[:, 2]); P[:, :2] = P[:, :2] * (1 - .07 * hp)[:, None] - np.outer(hp, [0, .002]); lz = ss(.48, .41, P[:, 2]); sx = np.where(P[:, 0] > 0, 1, -1); cz = np.clip((J['calf_l'].z - P[:, 2]) / (J['calf_l'].z - J['foot_l'].z), 0, 1); cxx = (J['calf_l'].x + (J['foot_l'].x - J['calf_l'].x) * cz) * sx; cyy = J['calf_l'].y + (J['foot_l'].y - J['calf_l'].y) * cz; P[:, 0] = cxx + (P[:, 0] - cxx) * (1 - .32 * lz); P[:, 1] = cyy + (P[:, 1] - cyy) * (1 - .32 * lz); kn = ss(.90, .60, P[:, 2]) * (1 - lz); tz = np.clip((J['thigh_l'].z - P[:, 2]) / (J['thigh_l'].z - J['calf_l'].z), 0, 1); tx = (J['thigh_l'].x + (J['calf_l'].x - J['thigh_l'].x) * tz) * sx; ty = J['thigh_l'].y + (J['calf_l'].y - J['thigh_l'].y) * tz; P[:, 0] = tx + (P[:, 0] - tx) * (1 - .24 * kn); P[:, 1] = ty + (P[:, 1] - ty) * (1 - .24 * kn); put(t, P); cut(t, P[:, 2] > .33); W = from_groups(t); paint(t, mat('trousers', img('trousers_c', C, True), image(m0, 'Roughness'), image(m0, 'Normal'))); add(t, W)
# ---------------------------------------------------------------- boots: the one that looks straight on, and its mirror
bo = raw(load(DL('boots')))
for o in bo: cut(o, V(o)[:, 0] > 18)
bo = [o for o in bo if len(o.data.vertices) > 50]; Q = np.concatenate([V(o) for o in bo]); print('BOOT box', Q.min(0).round(1), Q.max(0).round(1)); lo, hi = Q.min(0), Q.max(0); up = Q[(Q[:, 2] > lo[2] + 120) & (Q[:, 2] < lo[2] + 260)]; cx, cy = (up[:, 0].min() + up[:, 0].max()) / 2, (up[:, 1].min() + up[:, 1].max()) / 2; toe = Q[Q[:, 1] < lo[1] + 60]; tw = math.atan2(toe[:, 0].mean() - cx, cy - toe[:, 1].mean()); print('BOOT toe turned', round(math.degrees(tw), 1), 'shaft', cx, cy); KB = .29 / (hi[1] - lo[1]) * 1.0; tot = sum(len(p.vertices) - 2 for o in bo for p in o.data.polygons); boots = []
for o in bo:
    if o.type == 'MESH': thin(o, max(300, int(9000 * sum(len(p.vertices) - 2 for p in o.data.polygons) / tot)))
cal = J['calf_l']; fo = J['foot_l']; ba = J['ball_l']; want = math.atan2(ba.x - fo.x, fo.y - ba.y)
for s, q in (('l', 1), ('r', -1)):
    for i, o in enumerate(bo):
        n_ = o.copy(); n_.data = o.data.copy(); bpy.context.scene.collection.objects.link(n_); P = V(n_) - np.array([cx, cy, lo[2]]); P = P * KB * np.array([1.0, 1.0, 1.22]); a = want - tw; c_, s_ = math.cos(a), math.sin(a); P = np.stack([P[:, 0] * c_ - P[:, 1] * s_ * 1, P[:, 0] * s_ + P[:, 1] * c_, P[:, 2]], 1); l_ = np.clip(P[:, 2] / .42, 0, 1.2); P[:, 0] += fo.x + (cal.x - fo.x) * l_; P[:, 1] += fo.y - .004 + (cal.y - fo.y) * l_; P[:, 2] += -.006; P[:, 0] *= q; put(n_, P)
        if q < 0: n_.data.flip_normals()
        n_.name = f'boot_{s}{i}'; f = 1 - ss(.075, .135, P[:, 2]); yy = (fo.y - P[:, 1]); b = f * ss(.115, .175, yy); add(n_, {f'calf_{s}': 1 - f, f'foot_{s}': f - b, f'ball_{s}': b}); boots.append(n_)
for o in bo: D.objects.remove(o, do_unlink=True)
for m in {o.data.materials[0] for o in boots}: c_ = image(m, 'Base Color'); C = px(c_).copy(); C[..., :3] *= np.array([.9, .9, .95]) * min(1., .05 / max(.01, np.percentile(C[..., :3].mean(-1), 92))); print('BOOT lum', C[..., :3].mean()); i = image(m, 'Roughness'); nr = image(m, 'Normal'); q = mat('boot_' + m.name[:9], img('b_' + m.name[:9], C, True), None, nr, rough=.42); [paint(o, q) for o in boots if o.data.materials[0] == m]
# ---------------------------------------------------------------- brass buttons on the edges of the coat and on the cuffs
import bmesh
bm = bmesh.new(); WB = []; bones = []
def button(p, nrm, r, wts):
    q = Vector((0, 0, 1)).rotation_difference(nrm).to_matrix().to_4x4(); n0 = len(bm.verts); bmesh.ops.create_uvsphere(bm, u_segments=12, v_segments=7, radius=r, matrix=Matrix.Translation(p + nrm * r * .25) @ q @ Matrix.Diagonal((1, 1, .42, 1))); WB.extend([wts] * (len(bm.verts) - n0))
for q in (1, -1):
    for z_, x_ in ((1.30, .135), (1.22, .131), (1.14, .128), (1.06, .126)):
        hit = tree.ray_cast(Vector((x_ * q, -.6, z_)), Vector((0, 1, 0)))
        if hit[0]: nr = hit[1] if hit[1].y < 0 else -hit[1]; w = body_w(np.array([[x_, 0, z_]])); button(hit[0], nr, .0125, {k: float(v[0]) for k, v in w.items()})
me = D.meshes.new('buttons'); bm.to_mesh(me); bm.free(); o = D.objects.new('buttons', me); bpy.context.scene.collection.objects.link(o); [setattr(p, 'use_smooth', True) for p in me.polygons]; me.uv_layers.new(); paint(o, mat('brass', None, None, None, (.62, .42, .15), .34, 1)); add(o, {k: np.array([w.get(k, 0) for w in WB]) for k in {k for w in WB for k in w}})
# ---------------------------------------------------------------- bones and skin
D.objects.remove(manny, do_unlink=True); arm = D.armatures.new('rig'); rg = D.objects.new('rig', arm); bpy.context.scene.collection.objects.link(rg); bpy.context.view_layer.objects.active = rg; bpy.ops.object.mode_set(mode='EDIT'); NAMES = KEEP + sorted(SK)
for n in NAMES: b = arm.edit_bones.new(n); b.head = J[n]; b.tail = J[n] + Vector((0, 0, .05))
for n in NAMES:
    q = par[n]
    while q and q not in NAMES: q = par.get(q) if q != 'root' else None
    if n == 'spine_03': q = 'spine_01'
    if n == 'neck_01' or n.startswith('clavicle'): q = 'spine_03'
    if n == 'head': q = 'neck_01'
    if q: arm.edit_bones[n].parent = arm.edit_bones[q]
bpy.ops.object.mode_set(mode='OBJECT'); tri = 0
for o in parts:
    W = WG[o.name]; n = len(o.data.vertices); M = np.stack([np.broadcast_to(W.get(b, 0), n) for b in NAMES], 1).astype(float); M[M < .004] = 0; ix = np.argsort(-M, 1)[:, 4:]; np.put_along_axis(M, ix, 0, 1); M /= M.sum(1, keepdims=True); o.vertex_groups.clear(); G = [o.vertex_groups.new(name=b) for b in NAMES]
    for i, j in zip(*np.nonzero(M)): G[j].add([int(i)], float(M[i, j]), 'REPLACE')
    o.parent = rg; m = o.modifiers.new('a', 'ARMATURE'); m.object = rg; c = sum(len(p.vertices) - 2 for p in o.data.polygons); tri += c; print('PART', o.name, c)
print('TOTAL', tri, 'box', np.concatenate([V(o) for o in parts]).min(0).round(3), np.concatenate([V(o) for o in parts]).max(0).round(3))
bpy.ops.object.select_all(action='DESELECT'); [o.select_set(True) for o in parts + [rg]]; bpy.ops.export_scene.gltf(filepath=OUT, export_format='GLB', use_selection=True, export_animations=False, export_yup=True, export_normals=True, export_tangents=False, export_image_format='AUTO')
bpy.ops.wm.save_as_mainfile(filepath=S_ + 'body/haro.blend')
