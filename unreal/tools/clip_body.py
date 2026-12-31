# what the pilgrim's sword and shield do to his own body, step 2: how deep they go into it, clip by clip, on the real meshes, no engine needed (after clip_export.py)
#   <Blender>/python/bin/python.exe unreal/tools/clip_body.py [name] [fixed | now]      as retargeted, with the turns of clip_fix.py, or as it is in the game (clip_export.py now)
import json, os, struct, sys
for v in ('OPENBLAS_NUM_THREADS', 'MKL_NUM_THREADS'): os.environ[v] = '1'
import numpy as np
R = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')) + '/'; O = R + 'Export/clip/'
def mul(a, b): x, y, z, w = np.moveaxis(np.asarray(a), -1, 0); X, Y, Z, W = np.moveaxis(np.asarray(b), -1, 0); return np.stack([w * X + x * W + y * Z - z * Y, w * Y - x * Z + y * W + z * X, w * Z + x * Y - y * X + z * W, w * W - x * X - y * Y - z * Z], -1)
def rot(q, v): u = q[..., :3]; return v + 2 * np.cross(u, np.cross(u, v) + q[..., 3:] * v)
inv = lambda q: q * np.array([-1, -1, -1, 1.])
def glb(p):
    b = open(O + p + '.glb', 'rb').read(); L = struct.unpack('<I', b[12:16])[0]; g = json.loads(b[20:20 + L]); B = b[28 + L:]
    def acc(i): a = g['accessors'][i]; v = g['bufferViews'][a['bufferView']]; k = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4, 'MAT4': 16}[a['type']]; d = np.dtype({5126: np.float32, 5123: np.uint16, 5125: np.uint32, 5121: np.uint8}[a['componentType']]); o = v.get('byteOffset', 0) + a.get('byteOffset', 0); s = v.get('byteStride') or d.itemsize * k; return np.lib.stride_tricks.as_strided(np.frombuffer(B, np.uint8)[o:], (a['count'], s) if (a['count'] * s) <= len(B) - o else (a['count'], d.itemsize * k), (s, 1))[:, :d.itemsize * k].copy().view(d).reshape(-1, k)
    return g, acc
UE = lambda v: np.asarray(v, float)[..., [0, 2, 1]] * 100
def solid(p):
    g, acc = glb(p); V, F = [], []; n = 0
    for m in g['meshes']:
        for q in m['primitives']: v = UE(acc(q['attributes']['POSITION'])); V.append(v); F.append(acc(q['indices']).reshape(-1, 3).astype(int) + n); n += len(v)
    return np.concatenate(V), np.concatenate(F)
P = json.load(open(O + ('poses_now.json' if 'now' in sys.argv else 'poses.json'))); BN = P['bones']; IX = {b: i for i, b in enumerate(BN)}; CL = {k: np.array(v) for k, v in P['clips'].items()}
if 'fixed' in sys.argv: # with the turns of clip_fix.py
    for c, B in json.load(open(O + 'fixed.json')).items():
        for b, v in B.items(): CL[c][:, IX[b]] = v
def skin(p, cell):
    g, acc = glb(p); N = g['nodes']; J = [IX.get(N[j]['name'], 0) for j in g['skins'][0]['joints']]; V, F, W = [], [], []; n = 0
    for m in g['meshes']:
        for q in m['primitives']:
            v = UE(acc(q['attributes']['POSITION'])); w = np.zeros((len(v), len(BN)))
            for s in ('0', '1'):
                if 'JOINTS_' + s in q['attributes']:
                    j = acc(q['attributes']['JOINTS_' + s]); x = acc(q['attributes']['WEIGHTS_' + s]).astype(float)
                    for k in range(4): np.add.at(w, (np.arange(len(v)), np.array(J)[j[:, k]]), x[:, k])
            f = acc(q['indices']).reshape(-1, 3).astype(int); key = np.unique((v // cell).astype(int), axis=0, return_inverse=True)[1].ravel(); c = np.bincount(key)[:, None]; v2 = np.stack([np.bincount(key, v[:, i]) for i in range(3)], 1) / c; w2 = np.zeros((len(c), len(BN))); np.add.at(w2, key, w); f = key[f]; f = f[(f[:, 0] != f[:, 1]) & (f[:, 1] != f[:, 2]) & (f[:, 0] != f[:, 2])]
            V.append(v2); W.append(w2 / w2.sum(1, keepdims=True)); F.append(f + n); n += len(v2)
    par = {c: i for i, x in enumerate(N) for c in x.get('children', [])}; T = np.zeros((len(BN), 7)); T[:, 6] = 1
    for i, x in enumerate(N): 
        if x.get('name') in IX and 'mesh' not in x: t = np.array(x.get('translation', [0, 0, 0.])); q = np.array(x.get('rotation', [0, 0, 0, 1.])); T[IX[x['name']]] = [*(t[[0, 2, 1]] * 100), -q[0], -q[2], -q[1], q[3]]
    pa = [IX.get(N[par[i]].get('name'), -1) if i in par else -1 for i in (next(i for i, x in enumerate(N) if x.get('name') == b and 'mesh' not in x) for b in BN)]
    return np.concatenate(V), np.concatenate(F), np.concatenate(W), T, pa
BV, BF, BW, REF, PA = skin('body', 3.); HV, HF, HW, _, _ = skin('helm', 3.); BF = np.concatenate([BF, HF + len(BV)]); BV = np.concatenate([BV, HV]); BW = np.concatenate([BW, HW])
ORD = sorted(range(len(BN)), key=lambda i: (lambda d, j: d(d, j))(lambda d, j: 0 if PA[j] < 0 else 1 + d(d, PA[j]), i))
def fk(L): # frames x bones x 7, local -> component space
    G = L.copy()
    for i in ORD:
        if PA[i] >= 0: p = G[..., PA[i], :]; G[..., i, :3] = p[..., :3] + rot(p[..., 3:], L[..., i, :3]); G[..., i, 3:] = mul(p[..., 3:], L[..., i, 3:])
    return G
G0 = fk(REF[None])[0]
def under(*b): s = set(IX[x] for x in b); return np.array([(lambda f, j: f(f, j))(lambda f, j: j in s or (PA[j] >= 0 and f(f, PA[j])), i) for i in range(len(BN))])
UP = under('spine_03'); PART = {'arm_l': under('upperarm_l'), 'arm_r': under('upperarm_r'), 'head': under('neck_01'), 'leg_l': under('thigh_l'), 'leg_r': under('thigh_r')}; PART['trunk'] = ~np.any(list(PART.values()), 0); PN = list(PART); VP = np.argmax(np.stack([BW[:, PART[p]].sum(1) for p in PN], 1), 1)
def body(g): # skinned vertices of one frame
    q = mul(g[:, 3:], inv(G0[:, 3:])); t = g[:, :3] - rot(q, G0[:, :3]); x, y, z, w = q.T
    M = np.stack([1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w), 2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w), 2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)], 1); A = (BW @ M).reshape(-1, 3, 3); return np.einsum('nij,nj->ni', A, BV) + BW @ t
GR = json.load(open(R + 'Emberfall/Content/Emberfall/Data/grip.json')); GRIP = {s: np.array(GR[s]['p'] + GR[s]['q']) for s in 'RL'}
# the shield is worn on the forearm, not held in the hand: the arm goes through the handle and lies against the board, the point 30 degrees off it. In the space of lowerarm_l; EmberFighter.cpp (Equip) has the same numbers
SHOFF = np.array([21.34, .33, -4.12]); SHQ = np.array([.21083, .67429, .69056, .15493]); SHQ /= np.linalg.norm(SHQ)
def pts(p, n, seed=1): # points spread evenly on a surface
    V, F = solid(p); a = V[F]; ar = np.linalg.norm(np.cross(a[:, 1] - a[:, 0], a[:, 2] - a[:, 0]), axis=1); r = np.random.default_rng(seed); i = r.choice(len(F), n * 12, p=ar / ar.sum()); u = r.random((n * 12, 2)); m = u.sum(1) > 1; u[m] = 1 - u[m]; x = a[i, 0] + u[:, :1] * (a[i, 1] - a[i, 0]) + u[:, 1:] * (a[i, 2] - a[i, 0]); k = [0]; d = np.linalg.norm(x - x[0], axis=1)
    for _ in range(n - 1): j = int(d.argmax()); k.append(j); d = np.minimum(d, np.linalg.norm(x - x[j], axis=1))
    return x[k]
def worn(g): h = g[..., IX['lowerarm_l'], :]; return h[..., :3] + rot(h[..., 3:], SHOFF), mul(h[..., 3:], SHQ) # where the shield is
def held(g, side, x, off=None):
    if off is not None: p, q = worn(g); return rot(q, x) + p
    h = g[IX['hand_' + side.lower()]]; gr = GRIP[side]; y = rot(gr[3:], x) + gr[:3]; return rot(h[3:], y) + h[:3]
def exact(X, V, F): # winding number: works on the many open, overlapping pieces of the armour too
    a = V[F].astype(np.float32); A = a[None] - X[:, None, None].astype(np.float32); return angle(A).sum(1)
def angle(A):
    l = np.sqrt((A ** 2).sum(-1)); u, v, w = A[..., 0, :], A[..., 1, :], A[..., 2, :]; n = u[..., 0] * (v[..., 1] * w[..., 2] - v[..., 2] * w[..., 1]) + u[..., 1] * (v[..., 2] * w[..., 0] - v[..., 0] * w[..., 2]) + u[..., 2] * (v[..., 0] * w[..., 1] - v[..., 1] * w[..., 0])
    return np.arctan2(n, l[..., 0] * l[..., 1] * l[..., 2] + (u * v).sum(-1) * l[..., 2] + (v * w).sum(-1) * l[..., 0] + (w * u).sum(-1) * l[..., 1]) / (2 * np.pi)
def inside(X, V, F): # the same, far triangles taken as points
    a = V[F].astype(np.float32); X = X.astype(np.float32); c = a.mean(1); n = np.cross(a[:, 1] - a[:, 0], a[:, 2] - a[:, 0]) / (8 * np.pi); r = np.sqrt(((a - c[:, None]) ** 2).sum(-1).max(1)); d2 = np.maximum((X ** 2).sum(1)[:, None] + (c ** 2).sum(1)[None] - 2 * X @ c.T, 1e-6); near = d2 < (3.5 * r) ** 2
    w = np.where(near, 0, ((c * n).sum(1)[None] - X @ n.T) / (d2 * np.sqrt(d2))).sum(1); i, j = np.nonzero(near); np.add.at(w, i, angle(a[j] - X[i, None])); return np.abs(w)
SKIP = {'R': under('hand_r', 'lowerarm_r'), 'L': under('hand_l', 'lowerarm_l')}; KEEP = {s: BW[:, SKIP[s]].sum(1) < .3 for s in 'RL'}; TRI = {s: BF[KEEP[s][BF].all(1)] for s in 'RL'}
def deep(v, side, X): # per point: cm below the skin (0 outside), and the part of the body
    k = np.flatnonzero(KEEP[side]); d = np.sqrt(((X[:, None].astype(np.float32) - v[k][None].astype(np.float32)) ** 2).sum(-1)); j = d.argmin(1); m = d.min(1); o = np.zeros(len(X)); c = m < 16
    if c.any(): o[c] = np.where(inside(X[c], v, TRI[side]) > .5, m[c], 0)
    return o, VP[k[j]]
HANDL = np.flatnonzero(BW[:, under('hand_l')].sum(1) > .6)
def backs(): # the back of the board as heights over its plane, 2 cm apart; 99 where there is no board
    V, F = solid('palashield'); T = V[F]; T = T[T[:, :, 1].mean(1) > 6.2]; a, b, c = T[:, 0], T[:, 1], T[:, 2]; X, Z = np.meshgrid(np.arange(-54, 50, 2.) + .13, np.arange(-30, 31, 2.) + .17, indexing='ij'); X, Z = X[..., None], Z[..., None]
    d = (b[:, 2] - c[:, 2]) * (a[:, 0] - c[:, 0]) + (c[:, 0] - b[:, 0]) * (a[:, 2] - c[:, 2]); d = np.where(np.abs(d) < 1e-9, 1e-9, d); u = ((b[:, 2] - c[:, 2]) * (X - c[:, 0]) + (c[:, 0] - b[:, 0]) * (Z - c[:, 2])) / d; w = ((c[:, 2] - a[:, 2]) * (X - c[:, 0]) + (a[:, 0] - c[:, 0]) * (Z - c[:, 2])) / d; return np.where((u >= 0) & (w >= 0) & (u + w <= 1), u * a[:, 1] + w * b[:, 1] + (1 - u - w) * c[:, 1], 99).min(-1)
BACKY = backs()
def knuckles(g, v): # cm the hand is in the board
    p, q = worn(g); l = rot(inv(q), v[HANDL] - p); i = np.round((l[:, 0] + 54) / 2).astype(int); j = np.round((l[:, 2] + 30) / 2).astype(int); k = (i >= 0) & (i < BACKY.shape[0]) & (j >= 0) & (j < BACKY.shape[1]); return float(max(0, (l[k, 1] - BACKY[i[k], j[k]]).max(initial=-9)))
def mix(base, up): n = len(base); L = base.copy(); u = up[np.arange(n) % len(up)]; L[:, UP] = u[:, UP]; return L
LOCO = ['idle', 'walk', 'back', 'left', 'right', 'crouch', 'sneak']
ONE = ['idle', 'idle_relax', 'walk', 'jog', 'sprint', 'back', 'left', 'right', 'hit', 'hit2', 'knock', 'rise', 'l1', 'l1r', 'l2', 'l2r', 'l3', 'h1', 'dash', 'jumpatk', 'slash2', 'guardbreak', 'roll', 'dback', 'interact', 'chest', 'pickup', 'kneel', 'pray', 'cast', 'blast', 'powerup', 'air', 'land', 'death_a', 'crouch', 'sneak', 'stab']
TWO = ['idle2h', 'walk', 'jog', 'sprint', 'swing', 'ov_wide', 'slam', 'dash', 'jumpatk', 'hit', 'roll', 'dback', 'air', 'crouch', 'sneak', 'stab']
def jobs(): 
    J = [(c, CL[c], 'one') for c in ONE] + [(f'guard/{b}', mix(CL[b], CL['guard']), 'one') for b in LOCO[:5]] + [(f'{u}/{b}', mix(CL[b][:len(CL[u])] if len(CL[b]) >= len(CL[u]) else CL[b][np.arange(len(CL[u])) % len(CL[b])], CL[u]), 'one') for u in ('guardhit', 'drink') for b in ('idle', 'walk')]
    return J + [('2h ' + c, CL[c], 'two') for c in TWO] + [(f'2h guard/{b}', mix(CL[b], CL['guard']), 'two') for b in ('idle', 'walk')]
PT = {'shield': pts('palashield', 220), 'sword': pts('rustsword', 45), 'great': pts('bastard', 55)}
SHT = (lambda V, F: V[F][(V[F][:, :, 1] > 6).all(1)])(*solid('palashield'))
def pierce(g): # does the blade (as long as the longest sword) go through the board, or the arm that swings it?
    T = held(g, 'L', SHT.reshape(-1, 3), SHOFF).reshape(-1, 3, 3); s, e, h, k = (g[IX[b], :3] for b in ('upperarm_r', 'lowerarm_r', 'hand_r', 'middle_01_r')); return any(hits(A, B, T) for A, B in (held(g, 'R', np.array([[0, 0, -12.], [0, 0, 100.]])), (s, e), (e, h), (h, k)))
def hits(A, B, T):
    D = B - A; e1, e2 = T[:, 1] - T[:, 0], T[:, 2] - T[:, 0]; h = np.cross(D, e2); a = (e1 * h).sum(1); a = np.where(np.abs(a) < 1e-9, 1e-9, a); s = A - T[:, 0]; u = (s * h).sum(1) / a; q = np.cross(s, e1); v = (q @ D) / a; t = (e2 * q).sum(1) / a; return bool(((u >= 0) & (v >= 0) & (u + v <= 1) & (t >= 0) & (t <= 1)).any())
def run(job, fix=None, step=2):
    n, L, kind = job; L = L[::step]; g = fk(L); g = fix(n, L, g, kind) if fix else g; r = []
    for f in range(len(g)):
        v = body(g[f]); o = {}
        for w, s in ((('shield', 'L'), ('sword', 'R')) if kind == 'one' else (('great', 'R'),)):
            d, p = deep(v, s, held(g[f], s, PT[w], SHOFF if w == 'shield' else None)); i = int(d.argmax()); o[w] = (float(d[i]), PN[p[i]] if d[i] > 0 else '', int((d > 1).sum()))
        if kind == 'one': o['through'] = (9. * pierce(g[f]), 'shield', 0); o['hand'] = (knuckles(g[f], v), 'board', 0)
        r.append(o)
    return n, r
def table(res, lim=1.5):
    for n, r in res:
        for w in r[0]: d = np.array([x[w][0] for x in r]); 
        t = []
        for w in r[0]:
            d = np.array([x[w][0] for x in r]); b = d > lim; ps = [x[w][1] for x, y in zip(r, b) if y]; t.append(f'{w:6} {b.mean() * 100:4.0f} % max {d.max():4.1f} @{int(d.argmax()) * 2 / 30:4.2f}s {",".join(sorted(set(ps), key=lambda p: -ps.count(p))[:3]):22}')
        print(f'{n:18}', ' | '.join(x.rstrip() if x.startswith('through') else x for x in t))
if __name__ == '__main__':
    from multiprocessing import Pool
    J = jobs()
    with Pool(12) as p: res = p.map(run, J, chunksize=1)
    table(res); a = [x[w][0] for n, r in res for x in r for w in x if w != 'through']; print('blade through the shield in', sum(x['through'][0] > 0 for n, r in res for x in r if 'through' in x), 'of', sum('through' in x for n, r in res for x in r), 'frames'); print('sum over all frames', round(sum(a)), 'share deeper than 1.5 cm %.1f %%' % (np.mean(np.array(a) > 1.5) * 100)); json.dump(res, open(O + (sys.argv[1] if len(sys.argv) > 1 else 'before') + '_depth.json', 'w'))
