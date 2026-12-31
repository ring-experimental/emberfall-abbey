# The scanned cliffs are fronts only and stand a little before the ground: from above one looked into the gap behind them. Lays rock and earth over those gaps -> Export/cores/backfill.glb
# Blender's Python:  "C:/Program Files/Blender Foundation/Blender 5.2/blender.exe" -b -P unreal/tools/backfill.py      then ue.sh backfill_put.py (or build_level.py)
import bpy, os, json, array, math, numpy as np
from mathutils import Vector, Quaternion, noise; from mathutils.bvhtree import BVHTree
R = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')) + '/'; exec(open(R + 'tools/layout_fix.py', encoding='utf8').read()); L = layout(R + 'Export/data/layout.json')
G = .25; X0, Y0, X1, Y1 = -108, -108, 133, 142; NX, NY = int((X1 - X0) / G), int((Y1 - Y0) / G); gx, gy = X0 + (np.arange(NX) + .5) * G, Y0 + (np.arange(NY) + .5) * G # metres, y towards the south as in the browser
J = json.load(open(R + 'Export/terrain/landscape.json')); N = J['size']; T = np.array(array.array('H', open(R + 'Export/terrain/height_1009.r16', 'rb').read()), float).reshape(N, N); T = J['location'][2] / 100 + (T - 32768) / 128 * J['scale'][2] / 100
u = np.clip((gx * 100 - J['location'][0]) / J['scale'][0], 0, N - 1.001); v = np.clip((gy * 100 - J['location'][1]) / J['scale'][1], 0, N - 1.001); i, j = u.astype(int), v.astype(int); a, b = (u - i)[None], (v - j)[:, None]
H = (T[j][:, i] * (1 - a) + T[j][:, i + 1] * a) * (1 - b) + (T[j + 1][:, i] * (1 - a) + T[j + 1][:, i + 1] * a) * b
BODY = []; S = np.full((NY, NX), -99.)
for kind in ('cliff1', 'cliff2', 'crag', 'crag3', 'rocksB', 'rocksC'): # what one sees of them from above
    bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.gltf(filepath=f'{R}Export/props/{kind}.glb'); O = []
    for o in sorted((o for o in bpy.data.objects if o.type == 'MESH'), key=lambda o: o.name): m, w = o.data, o.matrix_world; m.calc_loop_triangles(); V = [w @ q.co for q in m.vertices]; V = [Vector((q.x, -q.y, q.z)) for q in V]; O.append((BVHTree.FromPolygons(V, [list(t.vertices) for t in m.loop_triangles]), V))
    for p in L['props'][kind]:
        t, V = O[min(p.get('v') or 0, len(O) - 1)] if not isinstance(p.get('v'), str) else O[0]; q = Quaternion((p['rot'][3], *p['rot'][:3])); c = Vector(p['loc']) / 100; s = p['scale']; iq = q.inverted(); lo = [min(z[k] for z in V) for k in range(3)]; hi = [max(z[k] for z in V) for k in range(3)]; C = [q @ (Vector((x, y, z)) * s) + c for x in (lo[0], hi[0]) for y in (lo[1], hi[1]) for z in (lo[2], hi[2])]
        a0, a1 = [int((f(z.x for z in C) - X0) / G) for f in (min, max)]; b0, b1 = [int((f(z.y for z in C) - Y0) / G) for f in (min, max)]; top = max(z.z for z in C) + 1; dr = iq @ Vector((0, 0, -1))
        for jj in range(max(0, b0), min(NY, b1 + 1)):
            for ii in range(max(0, a0), min(NX, a1 + 1)):
                h = t.ray_cast((iq @ (Vector((gx[ii], gy[jj], top)) - c)) / s, dr)
                if h[0] is not None: S[jj, ii] = max(S[jj, ii], top - h[3] * s)
    if os.path.exists(f'{R}Export/cores/{kind}_core.glb'): # and the body behind the shell
        bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.gltf(filepath=f'{R}Export/cores/{kind}_core.glb'); o = next(o for o in bpy.data.objects if o.type == 'MESH'); m, w = o.data, o.matrix_world; m.calc_loop_triangles(); V = [w @ q.co for q in m.vertices]; V = [Vector((q.x, -q.y, q.z)) for q in V]; t = BVHTree.FromPolygons(V, [list(z.vertices) for z in m.loop_triangles]); lo = [min(z[k] for z in V) for k in range(3)]; hi = [max(z[k] for z in V) for k in range(3)]
        for n_, p in enumerate(L['props'][kind]):
            q = Quaternion((p['rot'][3], *p['rot'][:3])); c = Vector(p['loc']) / 100; s = p['scale']; iq = q.inverted(); K = [q @ (Vector((x, y, z)) * s) + c for x in (lo[0], hi[0]) for y in (lo[1], hi[1]) for z in (lo[2], hi[2])]; a0, a1 = [int((f(z.x for z in K) - X0) / G) for f in (min, max)]; b0, b1 = [int((f(z.y for z in K) - Y0) / G) for f in (min, max)]; top = max(z.z for z in K) + 1; dr = iq @ Vector((0, 0, -1)); CB = []
            for jj in range(max(0, b0), min(NY, b1 + 1)):
                for ii in range(max(0, a0), min(NX, a1 + 1)):
                    h = t.ray_cast((iq @ (Vector((gx[ii], gy[jj], top)) - c)) / s, dr)
                    if h[0] is not None: S[jj, ii] = max(S[jj, ii], top - h[3] * s); CB.append((jj, ii, top - h[3] * s))
            BODY.append((kind, n_, CB))
    print('FILL', kind, len(L['props'][kind]), flush=True)
def disc(r): n = int(r / G); return [(y, x) for y in range(-n, n + 1) for x in range(-n, n + 1) if y * y + x * x <= (r / G) ** 2]
def sweep(A, D, f, edge):
    B = A.copy(); p = max(abs(y) for y, _ in D); Q = np.pad(A, p, constant_values=edge)
    for y, x in D: f(B, Q[p + y:p + y + NY, p + x:p + x + NX], out=B)
    return B
M = np.maximum(np.maximum(S, H), -2.5); D = disc(5); C = sweep(sweep(M, D, np.maximum, -99), D, np.minimum, 999)
P = np.fromfile(R + 'Emberfall/Saved/plan_abbey.bin', np.float32); px, pz, ps, pn, pm, pf = P[:6]; pn, pm = int(pn), int(pm); W = P[7:7 + pn * pm].reshape(pm, pn); wi = np.clip(((gx - px) / ps).astype(int), 0, pn - 1); wj = np.clip(((gy - pz) / ps).astype(int), 0, pm - 1); W = W[wj][:, wi] # where one walks, and how high
def pieces(on, z):
    k = -np.ones((NY, NX), int); n = 0
    for s in zip(*np.nonzero(on)):
        if k[s] >= 0: continue
        k[s] = n; q = [s]
        for y, x in q:
            for y2, x2 in ((y - 1, x), (y + 1, x), (y, x - 1), (y, x + 1)):
                if 0 <= y2 < NY and 0 <= x2 < NX and on[y2, x2] and k[y2, x2] < 0 and abs(z[y2, x2] - z[y, x]) < 1.3 * ps: k[y2, x2] = n; q.append((y2, x2))
        n += 1
    return k
wk = W > -900; K0 = pieces(wk, np.where(wk, W, 0)); cnt = np.bincount(K0[wk]); main = wk & (cnt[np.maximum(K0, 0)] > 40000) # the ground one really comes to; pockets at the bottom of a gap may vanish
print('FILL pieces', sorted(cnt)[::-1][:12], 'in the gap by the cliff path', [(int(K0[int((z - Y0) / G), int((x - X0) / G)]), round(float(M[int((z - Y0) / G), int((x - X0) / G)]), 1)) for x, z in ((24, 92), (26, 94), (28, 92), (22, 90))], flush=True)
for kind, n_, CB in BODY: # does a body stand where one walks?
    q = sum(1 for y, x, z in CB if main[y, x] and W[y, x] < z - .3 and z - W[y, x] < 30 and W[y, x] > H[y, x] - .5 and H[y, x] < z - .3)
    if q > 40: print('FILL body in the way', kind, n_, 'cells', q, 'near x %.0f z %.0f' % (np.mean([gx[x] for y, x, z in CB if main[y, x]]), np.mean([gy[y] for y, x, z in CB if main[y, x]])))
rock = S > H + .25; near = sweep(rock.astype(float), disc(6.5), np.maximum, 0) > 0
# blind coves: narrow ground between a rock and the slope that leads nowhere. They are filled as well if all other ground stays in one piece without them
slot = main & (C - M > 1.2) & near; ks = pieces(slot, np.where(wk, W, 0)); cs = np.bincount(ks[slot]); D_ = json.load(open(R + 'Export/data/layout.json', encoding='utf8')); cove = np.zeros((NY, NX), bool)
for s in np.nonzero(cs > 150)[0]:
    m_ = sweep((ks == s).astype(float), disc(.5), np.maximum, 0) > 0; ys, xs = np.nonzero(m_); a0, a1, b0, b1 = max(ys.min() - 120, 0), ys.max() + 120, max(xs.min() - 120, 0), xs.max() + 120 # the neighbourhood is enough: a passage would fall apart into two large pieces
    o_ = (main & ~m_); o2 = np.zeros((NY, NX), bool); o2[a0:a1, b0:b1] = o_[a0:a1, b0:b1]; c_ = np.sort(np.bincount(pieces(o2, np.where(wk, W, 0))[o2]))[::-1]; before = np.zeros((NY, NX), bool); before[a0:a1, b0:b1] = main[a0:a1, b0:b1]; c0 = np.sort(np.bincount(pieces(before, np.where(wk, W, 0))[before]))[::-1]; blind = (c_ > 300).sum() <= (c0 > 300).sum()
    print('FILL slot', int(cs[s] * G * G), 'm2 at x %.0f..%.0f z %.0f..%.0f' % (gx[xs.min()], gx[xs.max()], gy[ys.min()], gy[ys.max()]), 'height %.0f' % np.median(M[ks == s]), 'blind' if blind else 'PASSAGE', c0[:4].tolist(), c_[:4].tolist(), flush=True)
    if blind and np.median(M[ks == s]) < 10: cove |= m_
main &= ~cove
way = sweep(np.where(main & (np.abs(W - np.maximum(H, S)) < 1.2), 1., 0.), disc(.45), np.maximum, 0) > 0
F = (C - M > .18) & near & ~way; D1 = disc(.5); F = sweep(sweep(F.astype(float), D1, np.minimum, 0), D1, np.maximum, 0) > 0 # hairs and single cells away
# ---- the surface: between the rims, sagging a little, rough; round it a hem that dives under rock and earth
cone = np.where(rock, S - .12, -99.) # up to the rim of the shell, so that its hollow back does not show
for _ in range(12): Q = np.pad(cone, 1, constant_values=-99); cone = np.maximum(cone, np.maximum.reduce([Q[:-2, 1:-1], Q[2:, 1:-1], Q[1:-1, :-2], Q[1:-1, 2:]]) - .8 * G)
C = np.where(F, np.minimum(np.maximum(C, cone), C + .9), C)
env = np.where(F, 999., M) # and nowhere a wall of its own: it falls like scree to whatever lies open beside it
for _ in range(110):
    Q = np.pad(env, 1, constant_values=999); X_ = np.minimum.reduce([Q[:-2, 1:-1], Q[2:, 1:-1], Q[1:-1, :-2], Q[1:-1, 2:]]) + 1.05 * G; Y_ = np.minimum.reduce([Q[:-2, :-2], Q[2:, 2:], Q[2:, :-2], Q[:-2, 2:]]) + 1.48 * G; env = np.where(F, np.minimum(env, np.minimum(X_, Y_)), env)
C = np.where(F, np.maximum(np.minimum(C, env), M - .3), C); F = F & (C > M + .05); Z = np.where(F, C, M); d = np.zeros((NY, NX)); e = F.copy()
for _ in range(14): d += e; e = sweep(e.astype(float), disc(G), np.minimum, 0) > 0
for _ in range(16): Q = np.pad(Z, 1, mode='edge'); A = (Q[:-2, 1:-1] + Q[2:, 1:-1] + Q[1:-1, :-2] + Q[1:-1, 2:]) / 4; Z = np.where(F, np.minimum(A, C), Z)
Zo = sweep(sweep(np.where(F, Z, M), disc(1.6), np.minimum, 999), disc(1.6), np.maximum, -99); Z = np.where(F, np.minimum(Z, np.maximum(Zo, M - .3) + .2), Z) # no witches' hats
hem = (sweep(F.astype(float), disc(G * 1.5), np.maximum, 0) > 0) & ~F; on = F | hem
for jj, ii in zip(*np.nonzero(F)): q = Vector((gx[ii] * .8, gy[jj] * .8, 1)); Z[jj, ii] += (noise.fractal(q, .9, 2.1, 4) * .22 - .12) * min(1, d[jj, ii] / 3) - .03 - .3 * min(1, d[jj, ii] / 10)
top_ = sweep(np.where(F, Z, -99.), disc(G * 1.5), np.maximum, -99); Z = np.where(hem, np.minimum(np.minimum(M, C) - .35, top_ - .12), Z) # never up the side of a rock
ix = -np.ones((NY, NX), int); ix[on] = np.arange(on.sum()); vs = [(gx[ii] + .06 * noise.noise(Vector((gx[ii] * 3, gy[jj] * 3, 7))), -(gy[jj] + .06 * noise.noise(Vector((gx[ii] * 3, gy[jj] * 3, 19)))), Z[jj, ii]) for jj, ii in zip(*np.nonzero(on))]
fs = [(ix[y, x], ix[y + 1, x], ix[y + 1, x + 1], ix[y, x + 1]) for y, x in zip(*np.nonzero(on[:-1, :-1] & on[1:, :-1] & on[:-1, 1:] & on[1:, 1:])) if (F[y, x] or F[y + 1, x] or F[y, x + 1] or F[y + 1, x + 1]) and np.ptp(Z[y:y + 2, x:x + 2]) < 1.1] # nor down it
bpy.ops.wm.read_factory_settings(use_empty=True); m = bpy.data.meshes.new('backfill'); m.from_pydata(vs, [], fs); m.update(); 
import bmesh # the rim: cut from a grid it was a saw. Drawn smooth, and with a hem of rock hanging down from it, so that nobody looks under the sheet
bm = bmesh.new(); bm.from_mesh(m); bmesh.ops.delete(bm, geom=[v for v in bm.verts if not v.link_faces], context='VERTS')
for _ in range(10):
    q = {v: sum((e.other_vert(v).co for e in v.link_edges if e.is_boundary), Vector()) / 2 for v in bm.verts if sum(e.is_boundary for e in v.link_edges) == 2}
    for v, c in q.items(): v.co = v.co.lerp(c, .5)
for k in (.35, .45): # short: a long one hangs like a plank in the hollows below
    r_ = bmesh.ops.extrude_edge_only(bm, edges=[e for e in bm.edges if e.is_boundary and (k == .35 or e.tag)]); nv = [g for g in r_['geom'] if isinstance(g, bmesh.types.BMVert)]; ns = set(nv)
    for e in bm.edges: e.tag = False
    for v in nv: v.co.z -= k; v.co += Vector((noise.noise(v.co * .7), noise.noise(v.co * .7 + Vector((9, 0, 0))), 0)) * .22
    for g in r_['geom']:
        if isinstance(g, bmesh.types.BMEdge): g.tag = True
bmesh.ops.recalc_face_normals(bm, faces=bm.faces); bm.to_mesh(m); bm.free(); m.update()
o = bpy.data.objects.new('backfill', m); bpy.context.collection.objects.link(o); o.select_set(True); bpy.context.view_layer.objects.active = o
if sum(p.normal.z * p.area for p in m.polygons) < 0: m.flip_normals()
for p in m.polygons: p.use_smooth = True
bpy.ops.export_scene.gltf(filepath=R + 'Export/cores/backfill.glb', use_selection=True, export_materials='NONE')
# ---- does it open a way that was shut? pieces of the walkable ground before, and joined over the fill
k0 = K0; z1 = np.where(F, Z, np.where(wk, W, np.maximum(H, S))); ring = sweep(F.astype(float), disc(.75), np.maximum, 0) > 0; k1 = pieces(wk | F | ring, z1); J_ = {}
for a, b in zip(k1[wk], k0[wk]): J_.setdefault(int(a), {}).setdefault(int(b), 0); J_[int(a)][int(b)] += 1
print('FILL', int(F.sum() * G * G), 'm2,', len(fs), 'faces; walkable pieces joined:', [sorted(((n, q) for q, n in d.items()), reverse=True)[:5] for d in J_.values() if sum(n > 60 for n in d.values()) > 1])
np.save(R + 'Export/cores/backfill_mask.npy', F)
