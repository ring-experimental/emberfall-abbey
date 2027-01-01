# what wakes at the end of the walking abbey: the heart, the eye, the beasts with their cities, hanging ice, broken sea ice.   blender.exe -b -P unreal/tools/wake.py -- heart | eye | beast | shards | link | drips | floes | tracks [look]      -> Export/wake/*.glb (1 = 1 m), then ue.sh unreal/tools/wake_ue.py
# Out of Objaverse (CC BY, credits.json): "Anatomical Heart (1)" AFcBigfoot, "Crocodile Head" jtuhtan, "Dürer's Rhinoceros" tashtego, "Low Poly Medieval Gothic Church" lexferreira89
# What the shaders need is baked into further UV sets:  heart UV1 = way of the fire from the crack 0..1, how much of a vessel;  eye UV1 = upper lid, lower lid;  beast UV1 = swing of the leg, its beat; UV2 = head
import bpy, sys, os, math, heapq, glob, random
import numpy as np
from mathutils import Vector as V, Matrix as M, noise
a = sys.argv[sys.argv.index('--') + 1:]; T = os.path.dirname(os.path.abspath(__file__)).replace('\\', '/'); SRC = os.path.normpath(T + '/../../assets-src/objaverse').replace('\\', '/') + '/'; OUT = os.path.normpath(T + '/../Export/wake').replace('\\', '/') + '/'; os.makedirs(OUT, exist_ok=True)
def load(k): bpy.ops.wm.read_factory_settings(use_empty=True); return more(k)
def more(k): old = set(bpy.data.objects); bpy.ops.import_scene.gltf(filepath=glob.glob(SRC + k + '*')[0]); return [o for o in bpy.data.objects if o not in old and o.type == 'MESH']
def one(L): # one mesh in the world's own measure, doubles welded
    for o in L: me = o.data.copy(); me.transform(o.matrix_world); o.parent = None; o.data = me; o.matrix_world = M()
    bpy.ops.object.select_all(action='DESELECT'); [o.select_set(True) for o in L]; bpy.context.view_layer.objects.active = L[0]
    if len(L) > 1: bpy.ops.object.join()
    o = L[0]; bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.mesh.remove_doubles(threshold=1e-4); bpy.ops.object.mode_set(mode='OBJECT'); return o
def co(me): q = np.empty(len(me.vertices) * 3); me.vertices.foreach_get('co', q); return q.reshape(-1, 3)
def put(me, q): me.vertices.foreach_set('co', q.ravel()); me.update()
def uv(me, name, q): # a value to every vertex -> its corners
    l = me.uv_layers.get(name) or me.uv_layers.new(name=name); i = np.empty(len(me.loops), int); me.loops.foreach_get('vertex_index', i); l.data.foreach_set('uv', q[i].ravel())
def edges(me): e = np.empty(len(me.edges) * 2, int); me.edges.foreach_get('vertices', e); return e.reshape(-1, 2)
def smooth(q, e, n): # the mean of the neighbours, n times
    d = np.bincount(e.ravel(), minlength=len(q)).astype(float); d[d == 0] = 1
    for _ in range(n):
        s = np.zeros_like(q)
        for k in range(q.shape[1]): s[:, k] = np.bincount(e[:, 0], q[e[:, 1], k], len(q)) + np.bincount(e[:, 1], q[e[:, 0], k], len(q))
        q = q * .4 + s / d[:, None] * .6
    return q
def far(q, e, seeds): # the way over the skin
    N = [[] for _ in q]; w = np.linalg.norm(q[e[:, 0]] - q[e[:, 1]], axis=1); [(N[i].append((j, k)), N[j].append((i, k))) for (i, j), k in zip(e.tolist(), w.tolist())]; d = [1e9] * len(q); h = [(0., s) for s in seeds]
    for _, s in h: d[s] = 0.
    while h:
        x, i = heapq.heappop(h)
        if x > d[i]: continue
        for j, k in N[i]:
            if x + k < d[j]: d[j] = x + k; heapq.heappush(h, (x + k, j))
    return np.array(d)
def shade(o): [setattr(p, 'use_smooth', True) for p in o.data.polygons]
def save(o, n): bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active = o; bpy.ops.export_scene.gltf(filepath=OUT + n + '.glb', use_selection=True, export_format='GLB', export_animations=False, export_image_format='NONE'); q = co(o.data); print('WAKE', n, len(o.data.polygons), q.min(0).round(2), q.max(0).round(2), [m and m.name for m in o.data.materials])
def look(n, views, size): # pictures of it: (azimuth, height, mm)
    s = bpy.context.scene; s.render.engine = 'BLENDER_WORKBENCH'; s.display.shading.light = 'STUDIO'; s.display.shading.show_cavity = True; s.display.shading.color_type = 'VERTEX' if bpy.context.active_object.data.color_attributes else 'MATERIAL'; s.render.resolution_x = 800; s.render.resolution_y = 600; cam = bpy.data.objects.new('c', bpy.data.cameras.new('c')); s.collection.objects.link(cam); s.camera = cam; cam.data.type = 'ORTHO'; q = co(bpy.context.active_object.data); c = V((q.min(0) + q.max(0)) / 2); cam.data.clip_end = 400
    for i, (az, el) in enumerate(views): d = V((math.sin(az) * math.cos(el), -math.cos(az) * math.cos(el), math.sin(el))); cam.data.ortho_scale = size; cam.location = c + d * 100; cam.rotation_euler = (-d).to_track_quat('-Z', 'Y').to_euler(); s.render.filepath = f'{OUT}look_{n}_{i}.png'; bpy.ops.render.render(write_still=True)
def seen(me, v): # a value as a colour, for the pictures only
    c = me.color_attributes.new('see', 'FLOAT_COLOR', 'POINT'); c.data.foreach_set('color', np.stack([v[:, 0], v[:, 1], v[:, 0] * 0 + .15, v[:, 0] * 0 + 1], 1).ravel()); me.color_attributes.active_color = c
if 'heart' in a:
    o = one(load('22e643e0')); me = o.data; q = co(me); q -= (q.min(0) + q.max(0)) / 2; q = q @ np.array(M.Rotation(math.radians(168), 3, 'X') @ M.Rotation(math.radians(-38), 3, 'Z')).T; q *= 5.4 / np.ptp(q[:, 2]); q -= (q.min(0) + q.max(0)) / 2; put(me, q); shade(o); e = edges(me); n = np.empty(len(q) * 3); me.vertices.foreach_get('normal', n); n = n.reshape(-1, 3)
    b = ((q - smooth(q, e, 26)) * n).sum(1); ves = np.clip((b - np.percentile(b, 62)) / (np.percentile(b, 95) - np.percentile(b, 62)), 0, 1); ves = smooth(ves[:, None], e, 2)[:, 0]
    s = int(np.argmin(np.linalg.norm(q - np.array([-.15, -3.4, -1.4]), axis=1))); d = far(q, e, [s]); m = d < 1e8; top = d[m].max(); d[~m] = np.linalg.norm(q[~m] - q[s], axis=1) * 1.2; print('WAKE crack', q[s].round(3), 'way', top, 'apart', (~m).sum()); v = np.stack([np.clip(d / top, 0, 1), ves], 1)
    while me.uv_layers: me.uv_layers.remove(me.uv_layers[0])
    uv(me, 'a', q[:, [0, 2]] / 5); uv(me, 'b', v); me.materials.clear(); me.materials.append(bpy.data.materials.new('heart'))
    save(o, 'heart'); 'look' in a and (seen(me, v), look('heart', [(0, 0), (.9, .1), (-.9, .1), (3.14, .2)], 7))
if 'beast' in a:
    L = load('68055038'); R = lambda o: o.name in ('Object_27', 'Object_28', 'Object_21', 'Object_24'); [bpy.data.objects.remove(o) for o in list(L) if not R(o)]; L = [o for o in bpy.data.objects if o.type == 'MESH']; o = one(L); me = o.data; q = co(me); q = np.stack([q[:, 1], -(q[:, 0] - .35), q[:, 2] + .34], 1); put(me, q); shade(o) # it looks to +x, 1 = 1/12 of its length
    for k in range(len(me.materials)): me.materials[k] = bpy.data.materials.new('hide') if k == 0 else me.materials[0]
    dg = bpy.context.evaluated_depsgraph_get(); dg.update(); from mathutils.bvhtree import BVHTree; bv = BVHTree.FromObject(o, dg); rs = random.Random(5)
    ch = one(more('b5eaf6f2')); k0 = co(ch.data); k0 -= np.array([(k0[:, 0].min() + k0[:, 0].max()) / 2, (k0[:, 1].min() + k0[:, 1].max()) / 2, k0[:, 2].min()]); put(ch.data, k0); cm = ch.data; cm.materials.clear(); cm.materials.append(bpy.data.materials.new('city')); town = []
    def house(x, y, k, yaw, tall):
        h = [bv.ray_cast(V((x + dx, y + dy, 20)), V((0, 0, -1)))[0] for dx in (-.4 * k * 27, 0, .4 * k * 27) for dy in (-.15 * k * 27, .15 * k * 27)]
        if any(p is None for p in h): return
        z = [p.z for p in h]
        if max(z) - min(z) > .8 or min(z) < 6.1: return
        c = bpy.data.objects.new('t', cm.copy()); bpy.context.scene.collection.objects.link(c); c.data.transform(M.Translation((x, y, min(z) - .12)) @ M.Rotation(yaw, 4, 'Z') @ M.Diagonal((k, k, k * tall, 1))); town.append(c)
    house(-1.1, 0, .105, math.pi, 1.25); # the abbey itself along the spine, its tower to the west
    for i in range(900):
        if len(town) > 52: break
        x, y = rs.uniform(-4.2, 2.6), rs.gauss(0, .85); k = rs.uniform(.028, .062)
        if all((x - c.data['x']) ** 2 + (y - c.data['y']) ** 2 > (k * 11 + c.data['k'] * 9) ** 2 for c in town if 'x' in c.data): n = len(town); house(x, y, k, rs.choice((0, .5, 1, 1.5)) * math.pi + rs.uniform(-.2, .2), rs.uniform(1.1, 2.1)); len(town) > n and [town[-1].data.__setitem__(a_, b_) for a_, b_ in (('x', x), ('y', y), ('k', k))]
    bpy.data.objects.remove(ch); print('WAKE houses', len(town)); nb = len(me.vertices); bpy.ops.object.select_all(action='DESELECT'); [c.select_set(True) for c in town]; o.select_set(True); bpy.context.view_layer.objects.active = o; bpy.ops.object.join(); me = o.data; q = co(me); hip = 2.9; body = np.arange(len(q)) < nb
    leg = np.clip((hip - q[:, 2]) / hip, 0, 1) * body; leg[(q[:, 0] > 3.6)] = 0; f = np.where(q[:, 0] > 0, .5, 0) + np.where(q[:, 1] > 0, .25, 0); hd = np.clip((q[:, 0] - 2.9) / 1.3, 0, 1) * body * (q[:, 2] > 1.2); hd = hd * hd * (3 - 2 * hd)
    while me.uv_layers: me.uv_layers.remove(me.uv_layers[0])
    uv(me, 'a', q[:, [0, 2]] / 12); uv(me, 'b', np.stack([leg, f], 1)); uv(me, 'c', np.stack([hd, body * 1.], 1)); save(o, 'beast'); 'look' in a and look('beast', [(0, .1), (-.9, .2), (.9, .3), (0, 1.5)], 14)
if 'eye' in a:
    # the scan gives the lie of the land about the eye - brow, folds, ridges; the lids themselves are laid fine enough for a picture that is filled by one eye
    sc = one(load('889ef015')); from mathutils.bvhtree import BVHTree; bv = BVHTree.FromObject(sc, bpy.context.evaluated_depsgraph_get()); E0 = V((-.2019, -3.6794, -1.8081)); az, el = 3.3, .3; d = V((math.sin(az) * math.cos(el), -math.cos(az) * math.cos(el), math.sin(el))); Q = (-d).to_track_quat('-Z', 'Y')
    NX, NZ = 1100, 700; X, Z = np.meshgrid(np.linspace(-6.2, 6.2, NX), np.linspace(-4, 4, NZ)); G = 64; gh = np.zeros((G, G)) # 12.4 m x 8 m about an eye of 2.1 m radius
    for i in range(G):
        for j in range(G):
            p = E0 + Q @ V(((j / (G - 1) - .5) * 2.9, (i / (G - 1) - .5) * 1.9, 0)) + d * 6; h = bv.ray_cast(p, -d); gh[i, j] = 6 - h[3] if h[0] else np.nan
    gh = np.where(np.isnan(gh), np.nanmedian(gh), gh); gh = np.clip(gh - np.median(gh), -.5, .5)
    for _ in range(7): g_ = np.pad(gh, 1, mode='edge'); gh = (gh + g_[2:, 1:-1] + g_[:-2, 1:-1] + g_[1:-1, 2:] + g_[1:-1, :-2]) / 5
    fx, fz = (X / 12.4 + .5) * (G - 1), (Z / 8 + .5) * (G - 1); i0, j0 = np.clip(fz.astype(int), 0, G - 2), np.clip(fx.astype(int), 0, G - 2); u, w = fx - j0, fz - i0; S_ = lambda t: t * t * (3 - 2 * t); land = (gh[i0, j0] * (1 - u) + gh[i0, j0 + 1] * u) * (1 - w) + (gh[i0 + 1, j0] * (1 - u) + gh[i0 + 1, j0 + 1] * u) * w
    for ax in (0, 1):
        for w_ in (13, 13, 13): g_ = np.cumsum(np.pad(land, [(w_ + 1, w_) if k_ == ax else (0, 0) for k_ in (0, 1)], mode='edge'), ax); land = (np.take(g_, range(2 * w_ + 1, g_.shape[ax]), ax) - np.take(g_, range(0, g_.shape[ax] - 2 * w_ - 1), ax)) / (2 * w_ + 1)
    land = np.tanh(land * 2.2) / 2.2
    R0 = 2.1; hw = 2.75; slit = -.18 - .30 * (1 - np.clip(np.abs(X) / hw, 0, 1) ** 2) + .1 * X / hw; dz = Z - slit; rr = np.sqrt(X ** 2 / 1.35 + Z ** 2); ball = np.sqrt(np.clip((R0 * 1.06) ** 2 - np.minimum(rr, R0 * 1.05) ** 2, 0, None)); k = 1 - S_(np.clip((rr - .9) / 2.3, 0, 1)); ball = np.where(rr < 1.9, ball, 1.16 * np.exp(-(rr - 1.9) * 1.64)); Y = ball * .92 * k + land * 2.4 * (1 - k * .8) + (1 - k) * (.55 + .55 * np.exp(-((Z - 2.3) / .8) ** 2) * np.exp(-(X / 4) ** 2)) # out of the picture's plane
    inn = np.clip(1 - np.abs(X) / hw, 0, 1); rim = np.exp(-(dz / .17) ** 2) * S_(np.clip(inn * 4, 0, 1)); Y += rim * .16
    for c_, g_ in ((.62, .13), (1.05, .15), (1.55, .17), (-.5, .11), (-.95, .14)): cv = c_ * (.55 + .45 * (1 - np.clip(np.abs(X) / 3.4, 0, 1) ** 2)); Y -= .13 * np.exp(-((dz - cv) / g_ * 1.6) ** 2) * np.exp(-(X / 3.1) ** 4) # the folds run with the lid
    # scales: cells drawn out along the lid, small at the rim and large towards the brow
    rs = np.random.default_rng(3); wob = sum(np.sin(X * a_ + Z * b_ + c_) * d_ for a_, b_, c_, d_ in ((1.1, .7, 0, .22), (-.8, 1.7, 2, .16), (2.3, -1.9, 4, .07))); s1 = X + wob * .6 * (1 - rim); s2 = dz + wob * .5 * (1 - rim); P = []; 
    while len(P) < 5200:
        x, z = rs.uniform(-6.4, 6.4), rs.uniform(-4.6, 4.6); g = (.075 + .05 * min(5, abs(z) + abs(x) * .25)) * rs.choice((.5, .75, 1, 1.15))
        if all(((x - p[0]) * .72) ** 2 + (z - p[1]) ** 2 > (g + p[2]) ** 2 * .62 for p in P): P.append((x, z, g))
        else: rs.bit_generator; globals().__setitem__('miss', globals().get('miss', 0) + 1)
        if globals().get('miss', 0) > 30000: break
    from mathutils.kdtree import KDTree; kd = KDTree(len(P)); [kd.insert((p[0] * .72, p[1], 0), i) for i, p in enumerate(P)]; kd.balance(); cell = np.zeros(X.shape); step = 2; sub = np.zeros((NZ // step + 1, NX // step + 1))
    for i in range(0, NZ, step):
        for j in range(0, NX, step): h = kd.find_n((s1[i, j] * .72, s2[i, j], 0), 2); f = (h[1][2] - h[0][2]) / (h[1][2] + h[0][2] + 1e-6); sub[i // step, j // step] = min(1, f * 2.6) * min(1.4, P[h[0][1]][2] * 4)
    sub = (sub + np.roll(sub, 1, 0) + np.roll(sub, 1, 1)) / 3; cell = np.kron(sub, np.ones((step, step)))[:NZ, :NX]; cell = (cell + np.roll(cell, 1, 0) + np.roll(cell, 1, 1) + np.roll(cell, -1, 0) + np.roll(cell, -1, 1)) / 5; tall = np.clip(np.sin(X * 3.1 + wob * 9) * np.sin(Z * 2.7 + 1), -1, 1) * .35 + .85; Y += (np.sqrt(np.clip(cell, 0, 2)) - .6) * .15 * tall * (1 - rim * .6); wr = sum(np.sin(s1 * a_ + s2 * b_ + 3 * np.sin(s2 * 3.3 + a_)) * d_ for a_, b_, d_ in ((3, 17, .012), (-7, 26, .008), (19, 9, .006), (31, -23, .004))); Y += wr
    # the lips of the slit turn in over the ball: two sheets that do not hang together
    up = S_(np.clip(1 - np.clip(dz, 0, None) / 2.5, 0, 1)) * (dz >= 0) * S_(np.clip(inn * 2.2, 0, 1)); lo = S_(np.clip(1 + np.clip(dz, None, 0) / 1.7, 0, 1)) * (dz < 0) * S_(np.clip(inn * 2.2, 0, 1)); idx = np.arange(NX * NZ).reshape(NZ, NX); q = np.stack([X, -Y, Z], -1).reshape(-1, 3); F = np.stack([idx[:-1, :-1], idx[:-1, 1:], idx[1:, 1:], idx[1:, :-1]], -1).reshape(-1, 4); sg = (dz >= 0).ravel(); on = (inn > .02).ravel(); s4 = sg[F]; cut = (s4.any(1) & ~s4.all(1)) & on[F].all(1); F = F[~cut]
    lip = []; W = np.stack([up, lo], -1).reshape(-1, 2); q = list(map(tuple, q)); W = list(map(tuple, W)); F = F.tolist() # each sheet gets a lip of its own, 35 cm inwards
    for side in (1, 0):
        prev = None
        for j in range(NX):
            if inn[0, j] <= .02: prev = None; continue
            c_ = np.where(dz[:, j] >= 0)[0][0] if side else np.where(dz[:, j] < 0)[0][-1]; v0 = int(idx[c_, j]); x, y, z = q[v0]; ids = [v0]
            for t_ in (.12, .35): q.append((x, y + t_, z + (.05 if side else -.05) * (t_ > .2))); W.append(W[v0]); ids.append(len(q) - 1)
            if prev: [F.append([prev[a_], ids[a_], ids[a_ + 1], prev[a_ + 1]] if not side else [prev[a_ + 1], ids[a_ + 1], ids[a_], prev[a_]]) for a_ in (0, 1)]
            prev = ids
    me = bpy.data.meshes.new('lids'); me.from_pydata(q, [], F); o = bpy.data.objects.new('lids', me); bpy.context.scene.collection.objects.link(o); bpy.data.objects.remove(sc); shade(o); W = np.array(W); q = np.array(q); uv(me, 'a', q[:, [0, 2]] / 12.4 + .5); uv(me, 'b', W); me.materials.append(bpy.data.materials.new('lids')); save(o, 'lids')
    if 'look' in a:
        A = .62; c_, s_ = np.cos, np.sin; th = W[:, 0] * A - W[:, 1] * .22; q2 = q.copy(); q2[:, 1] = q[:, 1] * c_(th) + q[:, 2] * s_(th); q2[:, 2] = -q[:, 1] * s_(th) + q[:, 2] * c_(th); look('lids0', [(0, 0), (.6, .1)], 12); put(me, q2); look('lids1', [(0, 0), (.6, .1)], 12)
if 'shards' in a: # splinters of her glass: thin, many-cornered, each another outline
    bpy.ops.wm.read_factory_settings(use_empty=True); rs = random.Random(9)
    for k in range(3):
        n = (3, 4, 5)[k]; A = sorted(rs.uniform(0, 6.283) * .25 + i * 6.283 / n for i in range(n)); p = [(math.cos(x) * rs.uniform(.3, .55), math.sin(x) * rs.uniform(.25, .5)) for x in A]; v = [(x, y, z) for z in (.012, -.012) for x, y in p]; f = [list(range(n)), list(range(2 * n - 1, n - 1, -1))] + [[i, i + n, (i + 1) % n + n, (i + 1) % n] for i in range(n)]; me = bpy.data.meshes.new(f's{k}'); me.from_pydata(v, [], f); o = bpy.data.objects.new(f's{k}', me); bpy.context.scene.collection.objects.link(o); q = co(me); uv(me, 'a', q[:, :2] + .5); me.materials.append(bpy.data.materials.new('glass')); save(o, f'shard{k}')
if 'link' in a: # two links of a chain, 56 cm together, hanging along z
    bpy.ops.wm.read_factory_settings(use_empty=True); L = []
    for k in range(2):
        bpy.ops.mesh.primitive_torus_add(major_segments=20, minor_segments=8, major_radius=.105, minor_radius=.030); o = bpy.context.object; q = co(o.data); q = np.stack([q[:, 0], q[:, 2], q[:, 1] + np.sign(q[:, 1]) * .065], 1); q = q if k == 0 else q[:, [1, 0, 2]]; q[:, 2] += .14 - .28 * k; put(o.data, q); L.append(o)
    o = one(L); shade(o); me = o.data; q = co(me); uv(me, 'a', q[:, [0, 2]]); me.materials.clear(); me.materials.append(bpy.data.materials.new('iron')); save(o, 'link')
if 'drips' in a: # the one scan of hanging ice (Fab "Ice Cliff" vd4hbizcb, out of the editor as Export/wake/src/*.obj), cut up: eight bunches, none as long as the next. Top at z = 0
    def cut(x0, x1, seed, grow, bend=0., thick=1., yaw=0., at=(0, 0), sc=1.): # its strip x0..x1 m, cut askew; grow: how far the drops are drawn out
        bpy.ops.wm.obj_import(filepath=OUT + 'src/vd4hbizcb_tier_1.obj', forward_axis='NEGATIVE_Z', up_axis='Y'); o = bpy.context.selected_objects[0]; me = o.data; me.transform(o.matrix_world @ M.Scale(.01, 4)); o.matrix_world = M(); rs = random.Random(seed); bm = bmesh.new(); bm.from_mesh(me); bmesh.ops.remove_doubles(bm, verts=bm.verts[:], dist=1e-4)
        for x, d in ((x0, -1), (x1, 1)): bmesh.ops.bisect_plane(bm, geom=bm.verts[:] + bm.edges[:] + bm.faces[:], plane_co=(x, 0, .5), plane_no=V((d, rs.uniform(-.5, .5), rs.uniform(-.10, .30) * -1)).normalized(), clear_outer=True)
        bm.verts.ensure_lookup_table(); todo = set(bm.verts); drop = [] # what the cut left hanging in the air goes
        while todo:
            st = [todo.pop()]; isl = list(st)
            while st:
                for e_ in st.pop().link_edges:
                    for v_ in e_.verts:
                        if v_ in todo: todo.discard(v_); st.append(v_); isl.append(v_)
            if max(v_.co.z for v_ in isl) < .30: drop += isl
        bmesh.ops.delete(bm, geom=drop, context='VERTS'); bm.to_mesh(me); bm.free(); q = co(me); m = (x0 + x1) / 2; w = (x1 - x0) / 2; top = q[:, 2].max(); d = np.maximum(top - q[:, 2], 0); k = np.array([noise.noise(V((x * 2.3, seed * 3.7, 0))) + .6 * noise.noise(V((x * 6.1, seed, 4))) for x in q[:, 0]]); u = np.clip((q[:, 0] - m) / w, -1, 1); g = grow * np.clip(1 + 1.1 * k, .25, 2.2) * (1 - .55 * u * u)
        q[:, 2] = -d * (1 + (g - 1) * smo(d / .9)); tp = 1 - .55 * smo(-q[:, 2] / max(1e-3, -q[:, 2].min())) * (grow > 1.5); q[:, 1] = (q[:, 1] - q[:, 1].mean()) * thick * tp; cx = m + np.round((q[:, 0] - m) / .35) * .35 if w > .3 else m; q[:, 0] = cx + (q[:, 0] - cx) * tp - m; q[:, 1] += bend * q[:, 0] ** 2; c, s_ = math.cos(yaw), math.sin(yaw); q[:, 0], q[:, 1] = (q[:, 0] * c - q[:, 1] * s_) * sc + at[0], (q[:, 0] * s_ + q[:, 1] * c) * sc + at[1]; q[:, 2] *= sc; put(me, q); return o
    smo = lambda x: np.clip(x, 0, 1) ** 2 * (3 - 2 * np.clip(x, 0, 1)); import bmesh
    KIT = [[(-1.68, -.5, 1, 1.0, .10)], [(-.55, .55, 2, 1.7, -.12)], [(.45, 1.35, 3, 2.3, .2, 1.4)], [(1.15, 2.08, 4, 1.5, 0, 1.5)], [(.9, 1.5, 5, 3.0, .5, 1.5, 0, (0, .10)), (-.2, .4, 6, 2.4, .5, 1.5, 2.1, (.16, -.06)), (1.5, 2.05, 7, 2.0, .4, 1.5, 4.2, (-.18, -.05))], [(1.12, 1.62, 8, 2.6, 0, 1.6)], [(-1.0, -.62, 9, 2.6, 0, 1.7), (.0, .30, 10, 3.6, 0, 1.5, 1.2, (.34, .12), .8)], [(-.2, .9, 11, 2.9, .3, 1.8, .3), (1.2, 2.0, 12, 2.2, .2, 1.5, 1.9, (.3, .3)), (-1.4, -.6, 13, 1.5, .2, 1.6, -.8, (-.5, .15))]]
    for k, L in enumerate(KIT):
        bpy.ops.wm.read_factory_settings(use_empty=True); o = [cut(*q) for q in L]; bpy.ops.object.select_all(action='DESELECT'); [x.select_set(True) for x in o]; bpy.context.view_layer.objects.active = o[0]; len(o) > 1 and bpy.ops.object.join(); o = o[0]; shade(o); me = o.data; q = co(me); print('drip', k, len(me.polygons), q.min(0).round(2), q.max(0).round(2)); me.materials.clear(); me.materials.append(bpy.data.materials.new('ice')); save(o, f'drip{k}')
if 'floes' in a: # the sea ice over a beast, 1 = its scale: an oval of plates that fit together, broken two ways; "hole" is the black water under them. Every plate keeps its place in the oval
    AX, BX, MX, TH = 7.6, 4.8, 1.1, .15; wig = lambda x, y: (noise.noise(V((x * .9, y * .9, 1))) * .30 + noise.noise(V((x * 2.7, y * 2.7, 5))) * .13 + noise.noise(V((x * 7, y * 7, 9))) * .045, noise.noise(V((x * .9, y * .9, 21))) * .30 + noise.noise(V((x * 2.7, y * 2.7, 25))) * .13 + noise.noise(V((x * 7, y * 7, 29))) * .045)
    oval = [(MX + AX * math.cos(t) , BX * math.sin(t)) for t in np.linspace(0, 2 * math.pi, 48, endpoint=False)]
    def clip(P, n, c): # the side of the polygon where n.p < c
        r = []
        for i, p in enumerate(P):
            q = P[(i + 1) % len(P)]; dp, dq = p[0] * n[0] + p[1] * n[1] - c, q[0] * n[0] + q[1] * n[1] - c
            if dp <= 0: r.append(p)
            if dp * dq < 0: t = dp / (dp - dq); r.append((p[0] + (q[0] - p[0]) * t, p[1] + (q[1] - p[1]) * t))
        return r
    def rim(P, h): # its outline in steps of h, bent as its neighbours are
        r = []
        for i, p in enumerate(P): q = P[(i + 1) % len(P)]; n = max(1, round(math.dist(p, q) / h)); r += [(p[0] + (q[0] - p[0]) * k / n, p[1] + (q[1] - p[1]) * k / n) for k in range(n)]
        r = [(x + wig(x, y)[0], y + wig(x, y)[1]) for x, y in r]; return [r[0]] + [r[i] for i in range(1, len(r)) if math.dist(r[i], r[i - 1]) > .03]
    for st in range(2):
        rs = random.Random(41 + st); S_ = []
        while len(S_) < 20: # seeds: small ones amidships, where the back comes through
            t, r = rs.uniform(0, 6.283), math.sqrt(rs.random()); p = (MX + AX * r * math.cos(t), BX * r * math.sin(t)); (all(math.dist(p, q) > .95 + 1.0 * r for q in S_)) and S_.append(p)
        for k, p in enumerate(S_):
            P_ = oval
            for q in S_:
                if q is not p: P_ = clip(P_, (q[0] - p[0], q[1] - p[1]), (q[0] ** 2 + q[1] ** 2 - p[0] ** 2 - p[1] ** 2) / 2)
            R = rim(P_, .22); n = len(R); cx, cy = sum(x for x, _ in R) / n, sum(y for _, y in R) / n; v, f = [], []; lv = ((.86, TH), (.972, TH * .98), (.988, TH * .55), (.965, TH * .1), (.975, -TH * .4), (.90, -TH * .95), (.6, -TH * 1.05))
            for j, (g, z) in enumerate(lv): v += [(cx + (x - cx) * (g + (.012 * noise.noise(V((x * 5, y * 5, z * 30))) if j else 0)), cy + (y - cy) * (g + (.02 * noise.noise(V((x * 4, y * 4, z * 24 + 3))) if j else 0)), z + .022 * noise.noise(V((x * 2, y * 2, j * .3)))) for x, y in R]
            f = [(j * n + i, (j + 1) * n + i, (j + 1) * n + (i + 1) % n, j * n + (i + 1) % n) for j in range(len(lv) - 1) for i in range(n)]; v += [(cx, cy, TH * 1.05), (cx, cy, -TH * 1.1)]; f += [(len(v) - 2, i, (i + 1) % n) for i in range(n)] + [(len(v) - 1, (len(lv) - 1) * n + (i + 1) % n, (len(lv) - 1) * n + i) for i in range(n)]
            bpy.ops.wm.read_factory_settings(use_empty=True); me = bpy.data.meshes.new('f'); me.from_pydata(v, [], f); o = bpy.data.objects.new('f', me); bpy.context.scene.collection.objects.link(o); q = co(me); uv(me, 'a', q[:, :2] / 16 + .5); me.materials.append(bpy.data.materials.new('floe')); save(o, f'floe{st}_{k}')
    bpy.ops.wm.read_factory_settings(use_empty=True); R = rim(oval, .22); me = bpy.data.meshes.new('h'); me.from_pydata([(MX + (x - MX) * .985, y * .98, 0) for x, y in R] + [(MX, 0, 0)], [], [(len(R), i, (i + 1) % len(R)) for i in range(len(R))]); o = bpy.data.objects.new('h', me); bpy.context.scene.collection.objects.link(o); uv(me, 'a', co(me)[:, :2] / 16 + .5); me.materials.append(bpy.data.materials.new('water')); save(o, 'hole')
if 'tracks' in a: # the frozen sea before the beach: a sheet of ice that begins on the sand, with the prints of something as large as a house going out over it. 1 = 1 m, its middle is the spot (-30, 150) of the abbey, blender's y runs against the plan's z. The prints: EmberWalk.cpp has the same list
    PR = [(-4, 0, 0), (7, 25, .10), (-6, 51, -.06), (8, 78, .12), (-3, 104, .0)]; st = .5; nx, nz = 270, 276; X = np.linspace(-68, 67, nx); Z = np.linspace(-18, 120, nz); xx, zz = np.meshgrid(X, Z)
    fb = lambda s, k: np.array([[noise.fractal(V((x * s, z * s, k)), 1., 2., 4) for x in X] for z in Z]); n0, n1, n2 = fb(.03, 1), fb(.11, 7), fb(.5, 13)
    cr = np.exp(-(np.abs(fb(.05, 31)) / .012) ** 2) * .22 + np.exp(-(np.abs(fb(.13, 41)) / .02) ** 2) * .10; top = 1.0 + .75 * np.clip((zz + 14) / 14, 0, 1) + .10 * n0 + .05 * n1 + .012 * n2 - cr
    for px, pz, yw in PR:
        u = (xx - px) * math.cos(yw) - (zz - pz) * math.sin(yw); w = (xx - px) * math.sin(yw) + (zz - pz) * math.cos(yw); u = u + .35 * n1 + .1 * n2; w = w + .35 * fb(.11, 19)
        el = lambda cx, cz, rx, rz, t=0.: (np.hypot(((u - cx) * math.cos(t) - (w - cz) * math.sin(t)) / rx, ((u - cx) * math.sin(t) + (w - cz) * math.cos(t)) / rz) - 1) * min(rx, rz) # metres outside of an oval
        d = np.minimum(el(0, -.6, 4.3, 4.6), np.minimum(el(0, 5.2, 1.5, 3.1), np.minimum(el(-3.5, 4.1, 1.35, 2.8, -.42), el(3.5, 4.1, 1.35, 2.8, .42)))) # the ball of the foot and three toes, out to sea
        heel = np.clip((-w - 1.5) / 3, 0, 1); wide = .45 + 3.2 * heel; k = np.clip(-d / wide, 0, 1); k = k * k * (3 - 2 * k); deep = np.minimum(top - .22 - .06 * n2, 1.55 + .15 * np.clip(-d / 3, 0, 1)); rim = np.exp(-((d - .5) / .7) ** 2) * (1 - heel) * (.42 + .25 * n1) * (d > -.2) + np.exp(-((d - 2.6) / 1.1) ** 2) * (1 - heel) * .12
        star = np.exp(-(np.abs(np.sin(np.arctan2(w, u) * 5.5 + n1 * 1.6)) / (.05 + .02 * np.clip(d, 0, 9))) ** 2) * np.exp(-np.clip(d, 0, 99) / 4) * (d > 0) * .3; top = np.where(d < 0, top - deep * k, top + rim - star)
    edge = np.minimum(np.minimum(xx + 62, 60 - xx) + 9 * n0 + 4 * n1, 114 - zz + 8 * n0 + 4 * n1) - 3; edge = np.where(zz < -11, 9., edge); top = np.where(edge > 0, top, np.maximum(-2., top - 3 * np.clip(-edge / .5, 0, 1))); top = np.where(zz < -15, top - (-15 - zz) * .9, top)
    me = bpy.data.meshes.new('t'); v = np.stack([xx, -zz, top], -1).reshape(-1, 3); i = (np.arange(nz - 1)[:, None] * nx + np.arange(nx - 1)[None]).ravel(); f = np.stack([i, i + nx, i + nx + 1, i + 1], -1); f = f[v[f, 2].max(1) > -1.9]; bpy.ops.wm.read_factory_settings(use_empty=True); me = bpy.data.meshes.new('t'); me.from_pydata(v.tolist(), [], f.tolist()); o = bpy.data.objects.new('t', me); bpy.context.scene.collection.objects.link(o); [setattr(p, 'use_smooth', True) for p in me.polygons]; uv(me, 'a', v[:, :2] / 16); me.materials.append(bpy.data.materials.new('ice')); save(o, 'tracks')
    if 'look' in a: look('tracks', [(0, 1.5), (.4, .5)], 90)
