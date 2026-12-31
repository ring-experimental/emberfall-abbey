# The rock of the coast: five scans of real sea cliffs (Quixel "Nordic Coastal Cliff", free on Fab) in place of the browser game's, laid along the land as it is -> tools/cliffs.json
#   ue.sh unreal/tools/cliffkit.py  (their shapes)      blender.exe -b -P unreal/tools/cliffs.py      ue.sh unreal/tools/place_cliffs.py      LOOK=1: only the numbers of the pieces
# Large ones first, from the sea upwards. A piece may not stand where one walks, its open back must lie in the hill, and no two alike stand side by side.
import bpy, os, json, math, random, time, numpy as np
from mathutils import Vector, Quaternion; from mathutils.bvhtree import BVHTree
R = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')) + '/'; rnd = random.Random(int(os.environ.get('SEED', 4))); T0 = time.time(); BUDGET = float(os.environ.get('BUDGET', 200))
J = json.load(open(R + 'Export/terrain/landscape.json')); N = J['size']; H = np.fromfile(R + 'Export/terrain/height_1009.r16', '<u2').reshape(N, N).astype(float); H = J['location'][2] / 100 + (H - 32768) / 128 * J['scale'][2] / 100; SX = J['scale'][0] / 100; OX, OY = J['location'][0] / 100, J['location'][1] / 100
def ground(x, y): # metres; also for arrays
    u = np.clip((np.asarray(x) - OX) / SX, 0, N - 1.01); v = np.clip((np.asarray(y) - OY) / SX, 0, N - 1.01); i, j = u.astype(int), v.astype(int); a, b = u - i, v - j; return (H[j, i] * (1 - a) + H[j, i + 1] * a) * (1 - b) + (H[j + 1, i] * (1 - a) + H[j + 1, i + 1] * a) * b
# ---- where one walks: the plan of before the change, without what stood on the old rock
P = np.fromfile(R + 'Export/cliffkit/plan_before.bin', np.float32); px, pz, ps, pn, pm = [float(q) for q in P[:5]]; pn, pm = int(pn), int(pm); W = P[7:7 + pn * pm].reshape(pm, pn).astype(float); S = np.zeros_like(W, bool); st = min((abs(y * ps + pz - 120) + abs(x * ps + px + 35), y, x) for y, x in zip(*np.nonzero(W > -900)))[1:]; Q = [st]; S[st] = True
while Q:
    y, x = Q.pop()
    for a, b in ((y - 1, x), (y + 1, x), (y, x - 1), (y, x + 1)):
        if 0 <= a < pm and 0 <= b < pn and W[a, b] > -900 and not S[a, b] and abs(W[a, b] - W[y, x]) < .6: S[a, b] = True; Q.append((a, b))
C_ = np.load(R + 'Export/clip/col_cliff.npy'); e = C_.mean(1); gone = np.full(W.shape, -99.); i = ((e[:, 0] - px) / ps).astype(int); j = ((e[:, 2] - pz) / ps).astype(int); ok = (i >= 0) & (i < pn) & (j >= 0) & (j < pm); near = np.zeros(W.shape, bool); near[j[ok], i[ok]] |= np.abs(e[ok, 1] - W[j[ok], i[ok]]) < .5
gx_, gy_ = np.meshgrid(px + np.arange(pn) * ps, pz + np.arange(pm) * ps); onrock = S & near & (W - ground(gx_, gy_) > .5); print(f'CLIFF walkable {S.sum()}, of it on old rock {onrock.sum()}', flush=True); W = np.where(S & ~onrock, W, -999)
def grown(A, r_): # a set of squares, r_ squares wider
    B = A.copy()
    for _ in range(r_): C2 = B.copy(); C2[1:] |= B[:-1]; C2[:-1] |= B[1:]; C2[:, 1:] |= B[:, :-1]; C2[:, :-1] |= B[:, 1:]; B = C2
    return B
rr = max(1, round(1.4 / ps)); inner = ~grown(W <= -900, rr); edge = (W > -900) & ~inner & grown(inner, rr + 1); print(f'CLIFF square {ps:.2f} m, margin that rock may take {edge.sum()}', flush=True); W = np.where(edge, -999, W) # the outermost step of wide places; narrow ways stay whole
def walk(x, y): i = ((x - px) / ps).astype(int); j = ((y - pz) / ps).astype(int); ok = (i >= 0) & (i < pn) & (j >= 0) & (j < pm); return np.where(ok, W[np.clip(j, 0, pm - 1), np.clip(i, 0, pn - 1)], -999)
# ---- the pieces
I = json.load(open(R + 'Export/cliffkit/info.json')); K = {}
for k, q in I.items():
    bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.wm.fbx_import(filepath=f'{R}Export/cliffkit/{k}.fbx'); o = max((o for o in bpy.data.objects if o.type == 'MESH'), key=lambda o: len(o.data.polygons)); m, w = o.data, o.matrix_world; V = np.array([(w @ v.co)[:] for v in m.vertices]); lo, hi = np.array(q['min']) / 100, np.array(q['max']) / 100
    f = (hi - lo)[2] / np.ptp(V[:, 2]); V *= f; best = min(((np.abs(np.sort(np.array([V[:, 0].min() * a if a > 0 else -V[:, 0].max(), V[:, 1].min() * b if b > 0 else -V[:, 1].max()])) - np.sort(lo[:2])).sum(), a, b) for a in (1, -1) for b in (1, -1))); V[:, 1] *= -1 # the editor's y runs the other way
    err = np.abs(V.min(0) - lo).max() + np.abs(V.max(0) - hi).max(); m.calc_loop_triangles(); T = np.array([t.vertices[:] for t in m.loop_triangles]); A = V[T]; n = np.cross(A[:, 1] - A[:, 0], A[:, 2] - A[:, 0]) * -1; ar = np.linalg.norm(n, axis=1) / 2; nm = n.sum(0) / 2; ed = np.sort(np.concatenate([T[:, [0, 1]], T[:, [1, 2]], T[:, [2, 0]]]), 1); weld = {}; idx = np.array([weld.setdefault(tuple(np.round(v, 3)), len(weld)) for v in V]); ed = np.sort(idx[ed], 1); u, c = np.unique(ed, axis=0, return_counts=True); rim = np.unique(u[c == 1]); first = np.zeros(len(weld), int); first[idx] = np.arange(len(V)); rim = V[first[rim]]
    if nm[2] < 0: nm = -nm
    nv = np.zeros_like(V); [np.add.at(nv, T[:, z], n) for z in range(3)]; nv = nv[:, 2] / (np.linalg.norm(nv, axis=1) + 1e-9); r2 = np.random.RandomState(1); pk = r2.permutation(len(V))[:1500]; K[k] = dict(t=BVHTree.FromPolygons([Vector(v) for v in V], T.tolist()), v=V[pk], under=nv[pk] < -.35, rim=rim[r2.permutation(len(rim))[:300]], lo=lo, hi=hi, a=math.atan2(nm[1], nm[0]), foot=V[V[:, 2] < lo[2] + 1.1])
    print(f'CLIFF {k} size {np.round(hi - lo, 1)} low {np.round(lo, 1)} error {err:.2f} faces {len(T)} looks to {math.degrees(K[k]["a"]):.0f} of strength {math.hypot(nm[0], nm[1]) / ar.sum():.2f}, rim {len(rim)} from {rim[:, 2].min() if len(rim) else 0:.1f} to {rim[:, 2].max() if len(rim) else 0:.1f}', flush=True)
if os.environ.get('LOOK'): raise SystemExit
class Piece:
    def __init__(s, k, c, a, sc, lean=0, q=None): s.k = k; s.c = np.array(c, float); s.a = a; s.s = sc; s.q = q or Quaternion((0, 0, 1), a) @ Quaternion((-math.sin(K[k]['a']), math.cos(K[k]['a']), 0), lean); s.M = np.array(s.q.to_matrix()); s.iq = s.q.inverted(); s.mid = s.at((K[k]['lo'] + K[k]['hi'])[None] / 2)[0]; s.r = np.linalg.norm(K[k]['hi'] - K[k]['lo']) * sc / 2 + 1
    def at(s, v): return v * s.s @ s.M.T + s.c
    def before(s, p, n, far=30.): h = K[s.k]['t'].ray_cast(s.iq @ (Vector(p - s.c)) / s.s, s.iq @ Vector(n), far / s.s); return h[0] is not None
    def top(s, x, y): h = K[s.k]['t'].ray_cast(s.iq @ (Vector((x, y, 90)) - Vector(s.c)) / s.s, s.iq @ Vector((0, 0, -1))); return 90 - h[3] * s.s if h[0] is not None else -99
# ---- the steep faces of the land that can be seen from where one walks, a point for each square metre
gy, gx = np.gradient(H, SX); r = 11; box = np.ones(2 * r + 1) / (2 * r + 1); sm = lambda A: np.apply_along_axis(lambda q: np.convolve(q, box, 'same'), 0, np.apply_along_axis(lambda q: np.convolve(q, box, 'same'), 1, A)); mx, my = sm(gx), sm(gy); F = []; FN = []
for j in range(2, N - 2, 2):
    for i in range(2, N - 2, 2):
        x, y = OX + i * SX, OY + j * SX; g = math.hypot(gx[j, i], gy[j, i])
        if not (-125 < x < 222 and -205 < y < 150) or g < 1.2 or H[j, i] < -.5: continue
        l = math.hypot(mx[j, i], my[j, i])
        if l < .45: continue
        if not ((x < -45 and mx[j, i] > 0) or (y > 55 and my[j, i] < 0)): continue # the outer coast, west and south
        up_ = H[max(0, j - 2):j + 3, max(0, i - 2):i + 3].max() - H[j, i]
        for t in range(max(1, int(min(g * .76, up_ / .8)))): F.append((x, y, H[j, i] + t * .8)); FN.append((-mx[j, i] / l, -my[j, i] / l, 0))
F = np.array(F); FN = np.array(FN); jj, ii = np.nonzero(W > -900); pick = np.random.RandomState(2).permutation(len(jj))[:700]; E = np.stack([px + ii[pick] * ps, pz + jj[pick] * ps, W[jj[pick], ii[pick]] + 1.8], 1); seen = np.zeros(len(F), bool)
for q in E:
    d = q - F; l = np.linalg.norm(d, axis=1); c = np.nonzero(~seen & (l < 170) & ((d * FN).sum(1) > .12 * l))[0]
    if len(c): t = np.linspace(.03, .97, 36)[None, :, None]; o = F[c][:, None] + FN[c][:, None] * .6 + d[c][:, None] * t; seen[c[(ground(o[..., 0], o[..., 1]) < o[..., 2] + .1).all(1)]] = True
print(f'CLIFF steep land {len(F)} m2, seen from the ways {seen.sum()}, {time.time() - T0:.0f} s', flush=True); val = np.where(seen, 1., .25); bare = np.ones(len(F), bool)
CL_ = K['ullqbb1ga']; w_, B_ = np.linalg.eigh(np.cov((CL_['v'] - CL_['v'].mean(0)).T)); THIN = Vector(B_[:, 0]) if B_[2, 0] > 0 else -Vector(B_[:, 0]); LONG = Vector(B_[:, 2]); MID = CL_['v'].mean(0); print('CLIFF slab', np.round(np.sqrt(w_) * 3.4, 1), 'thin along', np.round(THIN, 2), flush=True)
def plate(p, nn, s): # the closed scan is a slab: laid into the wall at the wall's own tilt, either face out, turned any way
    g = math.hypot((ground(p[0] + 2, p[1]) - ground(p[0] - 2, p[1])) / 4, (ground(p[0], p[1] + 2) - ground(p[0], p[1] - 2)) / 4); t = min(1.4, math.atan(max(g, 1.2))) + rnd.uniform(-.14, .14); out = Vector((nn[0] * math.sin(t), nn[1] * math.sin(t), math.cos(t))); side = rnd.choice((1, 1, -1)); q = (THIN * side).rotation_difference(out); q = Quaternion(out, rnd.uniform(0, 2 * math.pi)) @ q
    c = np.array(p) + np.array(out) * rnd.uniform(-1.6, .5) * s - np.array(q.to_matrix()) @ (MID * s); return Piece('ullqbb1ga', c, q.to_euler().z, s, q=q)
def free(e): # nothing of it where one walks or just over the heads
    v = e.at(K[e.k]['v']); g = [walk(v[:, 0] + a, v[:, 1] + b) for a, b in ((0, 0), (.4, 0), (-.4, 0), (0, .4), (0, -.4))]; return not any(((w > -900) & (v[:, 2] > w - .3) & (v[:, 2] < w + 7)).any() for w in g)
NEW = []
def cost(e):
    v = e.at(K[e.k]['v']); g = ground(v[:, 0], v[:, 1]); up = v[:, 2] - g; ri = e.at(K[e.k]['rim']) if len(K[e.k]['rim']) else np.zeros((0, 3)); open_ = ((ri[:, 2] > ground(ri[:, 0], ri[:, 1]) + .4) & (ri[:, 2] > -.6)) if len(ri) else np.zeros(1)
    if open_.any(): # a rim inside another rock does no harm
        for z in np.nonzero(open_)[0]:
            if any(np.linalg.norm(ri[z] - o.mid) < o.r and o.top(ri[z][0], ri[z][1]) > ri[z][2] for o in NEW): open_[z] = False
    twin = sum(max(0, 1 - np.linalg.norm(o.c - e.c) / 34) * (1 if abs((o.a - e.a + math.pi) % (2 * math.pi) - math.pi) < .5 else .5) for o in NEW if o.k == e.k); flat = np.hypot(ground(v[:, 0] + 1.5, v[:, 1]) - ground(v[:, 0] - 1.5, v[:, 1]), ground(v[:, 0], v[:, 1] + 1.5) - ground(v[:, 0], v[:, 1] - 1.5)) / 3 < .8; rise = flat & (g > 2.5) & (up > 1.6); return open_.mean(), twin, rise.mean(), (K[e.k]['under'] & (up > 1) & (v[:, 2] > 0)).mean()
SIZES = [('veqnci0db', .6, .95), ('vfmjadufa', 1.1, 2.3), ('ve3hahfcb', 1.1, 2.3), ('vefkehbva', 1.1, 2.4), ('ullqbb1ga', .9, 2.3)]
def lay(kinds, most, least): # most: how many; least: what it must newly hide
    n = miss = 0
    while n < most and miss < 16 and time.time() - T0 < BUDGET:
        B = np.nonzero(bare & seen)[0]
        if len(B) < 30: break
        best = (0,)
        for _ in range(130):
            i = B[rnd.randrange(len(B))]; k, s0, s1 = rnd.choice(kinds); p, nn = F[i], FN[i]; s = rnd.uniform(s0, s1); q = K[k]; a = math.atan2(nn[1], nn[0]) - q['a'] + rnd.uniform(-.45, .45); lean = rnd.uniform(-.06, .12); mid = (q['lo'] + q['hi']) / 2
            if k == 'ullqbb1ga': e = plate(p + np.array([rnd.uniform(-3, 3), 0, rnd.uniform(-3, 3)]), nn, s); FL = True
            else: FL = False
            if not FL:
                R_ = np.array(Quaternion((0, 0, 1), a).to_matrix()); half = abs((q['hi'] - q['lo'])[:2] @ np.abs([math.cos(q['a']), math.sin(q['a'])])) * s / 2; c = p + nn * rnd.uniform(-1.15, .1) * half - R_ @ (mid * s); c[2] = 0; e = Piece(k, c, a, s, lean)
                ft = e.at(q['foot']); dz = np.percentile(np.maximum(ground(ft[:, 0], ft[:, 1]), -.7) - ft[:, 2], 3) - .25; c = c.copy(); c[2] = dz - (0 if rnd.random() < .3 else rnd.uniform(0, .55) * (q['hi'] - q['lo'])[2] * s); e = Piece(k, c, a, s, lean) # the scans end in a flat strip of ground: it goes under the land or the sea all round
            if not free(e): continue
            c_ = np.nonzero(bare & (np.linalg.norm(F - e.mid, axis=1) < e.r))[0]
            if val[c_].sum() <= best[0]: continue
            if len(c_) > 60 and val[[z for z in c_[::7] if e.before(F[z] + FN[z] * .02, FN[z])]].sum() * 7 < best[0] * .7: continue # a seventh of them tells enough
            hid = [z for z in c_ if e.before(F[z] + FN[z] * .02, FN[z])]; g = val[hid].sum()
            if g <= best[0]: continue
            if FL: # held by the hill, or by the hill and the rocks round it
                v = e.at(K[k]['v'][:240]); inn = v[:, 2] < ground(v[:, 0], v[:, 1]); held = inn.mean()
                if held < .12: continue
                if held < .3:
                    for o_ in NEW:
                        if np.linalg.norm(o_.mid - e.mid) < o_.r + e.r and o_.k != 'ullqbb1ga': inn |= np.array([not i_ and o_.top(w_[0], w_[1]) > w_[2] for i_, w_ in zip(inn, v)])
                    if inn.mean() < .4: continue
            o, t, u, un = cost(e); g = g * max(0, 1 - (1.2 if FL else 5) * un) * max(0, 1 - 6 * o) * max(.15, 1 - .7 * t) * max(0, 1 - 7 * u)
            if g > best[0]: best = (g, e, hid)
        if best[0] < least: miss += 1; continue
        miss = 0; n += 1; NEW.append(best[1]); bare[best[2]] = False
    print(f'CLIFF {[k[0] for k in kinds]} laid {n}, bare and seen {(bare & seen).sum()}, {time.time() - T0:.0f} s', flush=True)
def lay_rest(): # then the faces one sees only from the sea
    global BUDGET
    seen[:] = True; val[:] = 1; BUDGET = time.time() - T0 + float(os.environ.get('REST', 120)); lay(SIZES[:1], 10, 130); lay(SIZES[1:4], 40, 45); lay(SIZES[4:], 60, 30); lay(SIZES[1:], 50, 14)
if __name__ == '__main__':
    if os.environ.get('KEEP'): # go on from the pieces that are there
        for q in json.load(open(R + 'tools/cliffs.json')):
            e = Piece(q['kind'], np.array(q['loc']) / 100, 0, q['scale'], q=Quaternion((q['rot'][3], *q['rot'][:3]))); e.a = e.q.to_euler().z; NEW.append(e)
            for z in np.nonzero(bare & (np.linalg.norm(F - e.mid, axis=1) < e.r))[0]:
                if e.before(F[z] + FN[z] * .02, FN[z]): bare[z] = False
    else: lay(SIZES[:1], 18, 130); lay(SIZES[1:3], 60, 45); lay(SIZES[1:4], 70, 25); lay(SIZES[4:], 60, 40); lay(SIZES[1:], 120, 12); lay(SIZES[4:], 60, 9)
    lay_rest()
    json.dump([{'kind': e.k, 'loc': [round(c * 100, 1) for c in e.c], 'rot': [round(v, 5) for v in (e.q.x, e.q.y, e.q.z, e.q.w)], 'scale': round(e.s, 3)} for e in NEW], open(os.environ.get('TO') or R + 'tools/cliffs.json', 'w')); B = F[bare & seen]; np.save(R + 'Export/cliffkit/bare.npy', B)
    print('CLIFF bare by x', np.histogram(B[:, 0], 12, (-125, 222))[0].tolist(), 'by z', np.histogram(B[:, 1], 12, (-205, 150))[0].tolist(), 'by height', np.histogram(B[:, 2], 8, (0, 32))[0].tolist(), f'{len(NEW)} pieces', {k: sum(e.k == k for e in NEW) for k in K})
