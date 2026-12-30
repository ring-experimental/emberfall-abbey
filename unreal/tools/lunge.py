# The blows of the spearmen. sweep: two level cuts to and fro at the height of the chest, in place of the clip 'spin' (a staff twirled upright: in front of the body its point looked at the sky).
# lunge: the stab, made anew from the clip 'thrust' (which showed the stretched spear for .07 s only and never straight): drawn far back, driven home with a step, held, taken back slowly.
#   1. <Blender>/python/bin/python.exe unreal/tools/lunge.py      Export/chars_ue/guard.glb -> Export/anim/<lunge|sweep>.json (keys of every bone, Unreal's axes) + Data by data.py
#   2. sh unreal/tools/ue.sh unreal/tools/lunge.py                -> <guard|captain><lunge|sweep> beside their other clips
import json, os, struct, sys
R = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')) + '/'; OUT = lambda w: f'{R}Export/anim/{w}.json'
try: import unreal
except ImportError: unreal = None
if unreal:
    EL = unreal.EditorAssetLibrary
    for n, w in ((n, w) for w in (sys.argv[1:] or ('lunge', 'sweep')) for n in ('guard', 'captain')):
        J = json.load(open(OUT(w))); d = f'/Game/Emberfall/Chars/{n}/{n}/SkeletalMeshes/{n}'
        if EL.does_asset_exist(d + w): EL.delete_asset(d + w)
        a = EL.duplicate_asset(d + 'thrust', d + w); c = a.controller; c.open_bracket(w, False); c.set_number_of_frames(unreal.FrameNumber(J['frames'] - 1), False); bad = 0
        for b, (p, q) in J['bones'].items():
            if not c.set_bone_track_keys(b, [unreal.Vector(*v) for v in p], [unreal.Quat(*v) for v in q], [unreal.Vector(1, 1, 1)] * len(p), False): bad += 1
        c.close_bracket(False); EL.save_loaded_asset(a, False); unreal.log(f'EMBER {n}{w} {a.get_play_length():.3f} s, {len(J["bones"])} bones, {bad} refused')
    raise SystemExit
import numpy as np
b = open(R + 'Export/chars_ue/guard.glb', 'rb').read(); L = struct.unpack('<I', b[12:16])[0]; g = json.loads(b[20:20 + L]); B = b[28 + L:]; N = g['nodes']; nm = {x['name']: i for i, x in enumerate(N)}; par = {c: i for i, x in enumerate(N) for c in x.get('children', [])}
def acc(i): a = g['accessors'][i]; k = {'SCALAR': 1, 'VEC3': 3, 'VEC4': 4}[a['type']]; return np.frombuffer(B, np.float32, a['count'] * k, g['bufferViews'][a['bufferView']]['byteOffset']).reshape(-1, k).astype(float)
bones = [i for i, x in enumerate(N) if 'mesh' not in x]; order = sorted(bones, key=lambda i: (lambda d, j: d(d, j))(lambda d, j: 0 if j not in par else 1 + d(d, par[j]), i)); an = next(a for a in g['animations'] if a['name'] == 'thrust'); K = {}
for c in an['channels']: s = an['samplers'][c['sampler']]; K[c['target']['node'], c['target']['path']] = acc(s['output'])
def mul(a, b): x, y, z, w = a; X, Y, Z, W = b; return np.array([w * X + x * W + y * Z - z * Y, w * Y - x * Z + y * W + z * X, w * Z + x * Y - y * X + z * W, w * W - x * X - y * Y - z * Z])
inv = lambda q: q * np.array([-1, -1, -1, 1]); unit = lambda v: v / np.linalg.norm(v)
def rot(q, v): u = q[:3]; return v + 2 * np.cross(u, np.cross(u, v) + q[3] * v)
def axis(a, t): return np.append(unit(np.asarray(a, float)) * np.sin(t / 2), np.cos(t / 2))
def between(a, b): a, b = unit(a), unit(b); return unit(np.append(np.cross(a, b), 1 + a @ b))
def nl(a, b, k): return unit(a * (1 - k) + (b if a @ b >= 0 else -b) * k)
def base(t): # local pose of the old clip
    f = min(max(t * 30, 0), 39.999); i = int(f); k = f - i; T = {}; Q = {}
    for n in bones: p, q = K.get((n, 'translation')), K.get((n, 'rotation')); T[n] = p[i] * (1 - k) + p[i + 1] * k if p is not None else np.array(N[n].get('translation', [0, 0, 0.])); Q[n] = nl(q[i], q[i + 1], k) if q is not None else np.array(N[n].get('rotation', [0, 0, 0, 1.]))
    return T, Q
def glob(T, Q):
    W = {}
    for n in order: W[n] = (T[n], Q[n]) if n not in par else (W[par[n]][0] + rot(W[par[n]][1], T[n]), mul(W[par[n]][1], Q[n]))
    return W
def curve(P): t, v = np.array([p[0] for p in P]), np.array([p[1] for p in P], float); return lambda x: (lambda i: v[i] + (v[i + 1] - v[i]) * (lambda s: s * s * (3 - 2 * s))((x - t[i]) / (t[i + 1] - t[i])))(int(np.clip(np.searchsorted(t, x, 'right') - 1, 0, len(t) - 2))) if x < t[-1] else v[-1]
D = 1.9; F = int(D * 30) + 1
old = lambda t: float(np.interp(t, [0, .36, .4, .56, .8, 1.14, 1.9], [0, .2, .205, .42, .45, .62, 1.333])) # which moment of the old clip is shown
back = curve([(0, 0), (.36, 1), (.4, 1), (.52, 0), (1.9, 0)]); far = curve([(0, 0), (.4, 0), (.55, 1), (.6, 1.06), (.68, 1), (.8, .97), (1.25, 0), (1.9, 0)]); aim = curve([(0, 0), (.36, 1), (.8, 1), (1.3, 0), (1.9, 0)]); hop = curve([(0, 0), (.4, 0), (.48, 1), (.57, 0), (1.9, 0)])
I = lambda s: nm[s]; T0, Q0 = base(0); G0 = glob(T0, Q0); REL = (rot(inv(G0[I('sock_R')][1]), G0[I('Hand_L')][0] - G0[I('sock_R')][0]), mul(inv(G0[I('sock_R')][1]), G0[I('Hand_L')][1])) # how the left hand lies on the shaft
def turn(T, Q, n, r): p = glob(T, Q)[par[n]][1]; Q[n] = unit(mul(mul(mul(inv(p), r), p), Q[n]))
def reach(T, Q, a, e, h, at, gq): # shoulder / elbow / hand (or hip / knee / foot): the bend changes, then the whole limb is aimed
    W = glob(T, Q); A, E, H = (W[n][0] for n in (a, e, h)); u, l = np.linalg.norm(E - A), np.linalg.norm(H - E); d = min(np.linalg.norm(at - A), (u + l) * .992); n = np.cross(A - E, H - E); n = unit(n) if np.linalg.norm(n) > 1e-5 else np.array([1., 0, 0])
    now = np.arccos(np.clip(unit(A - E) @ unit(H - E), -1, 1)); to = np.arccos(np.clip((u * u + l * l - d * d) / (2 * u * l), -1, 1)); turn(T, Q, e, axis(n, to - now)); W = glob(T, Q); turn(T, Q, a, between(W[h][0] - A, at - A)); W = glob(T, Q); Q[h] = unit(mul(inv(W[par[h]][1]), gq)); return max(0, np.linalg.norm(at - A) - d)
keys = {n: ([], []) for n in bones}; miss = 0; show = []
for f in range(F):
    t = f / 30; T, Q = base(old(t)); W = glob(T, Q); ba, fa, ai = back(t), far(t), aim(t); S, Sq = W[I('sock_R')]; feet = {s: W[I('Foot_' + s)] for s in 'LR'}; hold = (mul(inv(W[I('Hand_R')][1]), Sq), T[I('sock_R')]); lrel = (rot(inv(Sq), W[I('Hand_L')][0] - S), mul(inv(Sq), W[I('Hand_L')][1]))
    pe = I('Pelvis'); T[pe] = T[pe] + np.array([0, -.05 * fa - .03 * ba, .17 * fa - .05 * ba]); turn(T, Q, I('Torso'), axis([1, 0, 0], .16 * fa - .06 * ba)); turn(T, Q, I('Torso'), axis([0, 1, 0], .16 * ba)); turn(T, Q, I('Neck'), axis([1, 0, 0], -.13 * fa)); turn(T, Q, I('Neck'), axis([0, 1, 0], -.12 * ba))
    pt = S * (1 - min(fa, 1)) + np.array([-.13, 1.27, .77]) * min(fa, 1) + np.array([0, 0, .77 * max(0, fa - 1)]) + np.array([.0, -.01, -.11]) * ba; dr = unit(np.array([.045, -.05, 1])); d0 = rot(Sq, np.array([0, 1., 0])); sq = mul(nl(np.array([0, 0, 0, 1.]), between(d0, dr), ai), Sq) # the shaft goes straight along itself
    rl = lrel[0] * (1 - ai) + REL[0] * ai; rl = rl * np.array([1, 1 - .36 * min(fa, 1), 1]); rq = nl(lrel[1], REL[1], ai); hq = mul(sq, inv(hold[0])); hp = pt - rot(hq, hold[1])
    m = [reach(T, Q, I('Upperarm_R'), I('Bone_001'), I('Hand_R'), hp, hq), reach(T, Q, I('Upperarm_L'), I('Bone'), I('Hand_L'), pt + rot(sq, rl), mul(sq, rq))]
    for s, e, dz in (('L', 'Bone_002', .2), ('R', 'Bone_003', .15)): p, q = feet[s]; m.append(reach(T, Q, I('Thigh_' + s), I(e), I('Foot_' + s), p + np.array([0, (.03 * fa + .05 * hop(t)) if s == 'R' else 0, dz * fa]), q if s == 'L' else mul(axis([1, 0, 0], .3 * fa), q)))
    miss = max(miss, *m); W = glob(T, Q)
    for n in bones: keys[n][0].append(T[n]); q = Q[n]; keys[n][1].append(-q if keys[n][1] and keys[n][1][-1] @ q < 0 else q)
    tip = W[I('sock_R')][0] + rot(W[I('sock_R')][1], np.array([0, 1.75, 0])); show.append((t, tip, W[I('sock_R')][0], W[I('Foot_L')][0], W[I('Foot_R')][0], m))
for t, tip, s, l, r, m in show[::2]: print('%.2f tip %s hand %s feet L %s R %s short %s' % (t, tip.round(2), s.round(2), l.round(2), r.round(2), np.round(m, 2)))
c = json.load(open(R + 'Export/data/chars.json', encoding='utf8'))['guard']['clips']['thrust']; root = lambda k: [round(float(np.interp(old(f / 30) * 30, range(len(c[k])), c[k])), 3) for f in range(F)]
def save(w, F, keys, x, z): os.makedirs(R + 'Export/anim', exist_ok=True); json.dump({'frames': F, 'clip': {'d': round((F - 1) / 30, 3), **({'x': x, 'z': z} if x else {})}, 'bones': {N[n]['name']: ([[round(float(v), 4) for v in (p[0] * 100, p[2] * 100, p[1] * 100)] for p in k[0]], [[round(float(v), 6) for v in (-q[0], -q[2], -q[1], q[3])] for q in k[1]]) for n, k in keys.items()}}, open(OUT(w), 'w'))
save('lunge', F, keys, root('x'), root('z')); print(F, 'frames, farthest a limb falls short', round(miss, 3))
# ---- the sweep: the whole body winds up to his right, the shaft goes level past the front to the left and back again, the eyes stay on the enemy
D = 2.1; F = int(D * 30) + 1; deg = np.pi / 180; up = np.array([0, 1., 0])
way = curve([(0, 5), (.34, -98), (.42, -104), (.74, 84), (.84, 100), (1.0, 104), (1.32, -80), (1.42, -96), (1.55, -96), (2.1, -20)]); tilt = curve([(0, 0), (.36, 7), (.5, -3), (.75, -3), (.95, 5), (1.1, -3), (1.35, -3), (1.6, 6), (2.1, 30)]); lean = curve([(0, 0), (.36, -.04), (.56, .12), (.95, .03), (1.15, .13), (1.6, .02), (2.1, 0)]); low = curve([(0, 0), (.36, .07), (.95, .09), (1.5, .06), (2.1, 0)]); out = curve([(0, 0), (.42, .3), (.56, 1), (.72, .8), (.95, .3), (1.15, 1), (1.32, .8), (1.55, .2), (2.1, 0)]); stepR = curve([(0, 0), (.42, 0), (.52, 1), (.64, 0), (2.1, 0)]); stepL = curve([(0, 0), (1.02, 0), (1.12, 1), (1.24, 0), (2.1, 0)]); home = curve([(0, 0), (1.5, 0), (2.1, 1)])
idle = next(a for a in g['animations'] if a['name'] == 'idle2h'); IK = {(c['target']['node'], c['target']['path']): acc(idle['samplers'][c['sampler']]['output'])[0] for c in idle['channels']}
keys = {n: ([], []) for n in bones}; miss = 0; show = []; HOLD = (mul(inv(G0[I('Hand_R')][1]), G0[I('sock_R')][1]), T0[I('sock_R')]); Sq0 = G0[I('sock_R')][1]; sh0 = rot(Sq0, up); feet = {s: G0[I('Foot_' + s)] for s in 'LR'}
for f in range(F):
    t = f / 30; T = {n: v.copy() for n, v in T0.items()}; Q = {n: v.copy() for n, v in Q0.items()}; a = way(t) * deg; ph = a * .56; pe = I('Pelvis')
    T[pe] = T[pe] + np.array([-.05 * np.sin(ph), -low(t), .1 * out(t)]); turn(T, Q, pe, axis(up, ph * .4)); turn(T, Q, I('Torso'), axis(up, ph * .6)); turn(T, Q, I('Torso'), axis([1, 0, 0], lean(t))); turn(T, Q, I('Neck'), axis(up, -ph * .85)); turn(T, Q, I('Neck'), axis([1, 0, 0], -lean(t) * .8))
    W = glob(T, Q); mid = (W[I('Upperarm_L')][0] + W[I('Upperarm_R')][0]) / 2; b_ = a - ph; Y = axis(up, ph); off = np.array([-.04 - .16 * np.sin(b_), -.2, .27 + .1 * out(t)]); pt = mid + rot(Y, off); p_ = tilt(t) * deg; dr = np.array([np.sin(a) * np.cos(p_), np.sin(p_), np.cos(a) * np.cos(p_)])
    sq = mul(axis(np.cross(dr, up), -p_ * 0), mul(between(np.array([dr[0], 0, dr[2]]), dr), mul(axis(up, a - np.arctan2(sh0[0], sh0[2])), mul(between(sh0, np.array([sh0[0], 0, sh0[2]])), Sq0)))); hq = mul(sq, inv(HOLD[0])); hp = pt - rot(hq, HOLD[1])
    m = [reach(T, Q, I('Upperarm_R'), I('Bone_001'), I('Hand_R'), hp, hq)]
    for k in np.linspace(1, .3, 15): # the left hand slides along the shaft where the arm is too short
        rl = REL[0] * np.array([1, k, 1]); at = pt + rot(sq, rl); A = glob(T, Q)
        if np.linalg.norm(at - A[I('Upperarm_L')][0]) < .985 * (np.linalg.norm(A[I('Bone')][0] - A[I('Upperarm_L')][0]) + np.linalg.norm(A[I('Hand_L')][0] - A[I('Bone')][0])): break
    m.append(reach(T, Q, I('Upperarm_L'), I('Bone'), I('Hand_L'), at, mul(sq, REL[1])))
    for s, e, h_ in (('L', 'Bone_002', stepL(t)), ('R', 'Bone_003', stepR(t))): p, q = feet[s]; m.append(reach(T, Q, I('Thigh_' + s), I(e), I('Foot_' + s), p + np.array([0, .07 * h_, 0]), q))
    miss = max(miss, *m); W = glob(T, Q); tip = W[I('sock_R')][0] + rot(W[I('sock_R')][1], np.array([0, 1.36, 0])); show.append((t, a / deg, tip, W[I('sock_R')][0], k, m)); hm = home(t)
    for n in bones: q = Q[n]; i_ = IK.get((n, 'rotation')); q = nl(q, i_, hm) if i_ is not None else q; j_ = IK.get((n, 'translation')); keys[n][0].append(T[n] * (1 - hm) + j_ * hm if j_ is not None else T[n]); keys[n][1].append(-q if keys[n][1] and keys[n][1][-1] @ q < 0 else q)
for t, a, tip, s, k, m in show[::2]: print('%.2f yaw %4.0f tip %s hand %s slide %.2f short %s' % (t, a, tip.round(2), s.round(2), k, np.round(m, 2)))
save('sweep', F, keys, None, None); print('sweep', F, 'frames, short', round(miss, 3))
