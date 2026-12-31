# what the pilgrim's sword and shield do to his own body, step 3: the arms make way. Every clip is gone through frame by frame: where a weapon is in the body (or the sword in the shield, or either in the ground), shoulder, elbow and wrist turn
# by as little as takes it out again, evenly over time; while a blow lands the sword arm is left as it is.
#   1. <Blender>/python/bin/python.exe unreal/tools/clip_fix.py     Export/clip/poses.json -> Export/clip/fixed.json (local rotations of the arm bones), then clip_body.py fixed (measures again)
#   2. sh unreal/tools/ue.sh unreal/tools/clip_fix.py               -> into A_<clip> (after retarget.py: run clip_export.py and both steps again)
import json, os, sys
R = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')) + '/'; O = R + 'Export/clip/'
try: import unreal
except ImportError: unreal = None
if unreal:
    EL = unreal.EditorAssetLibrary; J = json.load(open(O + 'fixed.json')); bad = 0
    for n, B in J.items():
        a = unreal.load_asset(f'/Game/Emberfall/Chars/pilgrim/A_{n}'); c = a.controller; k = a.get_play_length(); F = len(next(iter(B.values()))); c.open_bracket('clip_fix', False)
        if a.data_model_interface.get_number_of_keys() != F: unreal.log_error(f'EMBER {n}: {a.data_model_interface.get_number_of_keys()} keys, not {F}'); bad += 1; continue
        for b, K in B.items():
            if not c.set_bone_track_keys(b, [unreal.Vector(*v[:3]) for v in K], [unreal.Quat(*v[3:]) for v in K], [unreal.Vector(1, 1, 1)] * F, False): bad += 1
        c.close_bracket(False); EL.save_loaded_asset(a, False)
    unreal.log(f'EMBER {len(J)} clips written, {bad} refused'); raise SystemExit
from clip_body import *
import clip_body as cb
MOVES = json.load(open(R + 'Emberfall/Content/Emberfall/Data/game.json', encoding='utf8'))['MOVES']; HITS = {}
for k in MOVES.values():
    for m in k.values(): HITS.setdefault(m['clip'], []).extend(m['win'])
HITS['stab'] = []; HITS['crouch'] = []
LOOP = {'idle', 'idle_relax', 'walk', 'jog', 'sprint', 'back', 'left', 'right', 'guard', 'idle2h', 'air', 'crouch', 'sneak'}
CTX = {'guard': ['idle', 'walk', 'right'], 'guardhit': ['idle', 'walk'], 'drink': ['idle', 'walk', 'crouch']}
GROUPS = [('l1', 'l1r'), ('l2', 'l2r')] + [(c,) for c in ['guard', 'guardhit', 'drink'] + [x for x in ONE if x[:2] not in ('l1', 'l2')]]; HEAVY = [('idle2h',), ('swing',), ('ov_wide',), ('slam',)]
CV, CF, CW, coarse = BV, BF, BW, body
CT = {s: CF[(CW[:, SKIP[s]].sum(1) < .3)[CF].all(1)] for s in 'RL'}
SHP = pts('palashield', 80); LONG = np.concatenate([pts('estoc', 30), pts('bastard', 40)]); GREAT = pts('bastard', 45); BLADE = np.stack([np.zeros(16), np.zeros(16), np.linspace(-8, 103, 16)], 1)
SV, _ = solid('palashield'); SV = SV[SV[:, 1] > 7]; XS = np.arange(-54, 49, 6.); HALF = np.array([np.abs(SV[np.abs(SV[:, 0] - x) < 6, 2]).max(initial=0) for x in XS]); MIDY = np.array([SV[np.abs(SV[:, 0] - x) < 6, 1].mean() if (np.abs(SV[:, 0] - x) < 6).any() else 12 for x in XS]); HALF[-1] = max(HALF[-1], 6)
def expq(a): t = np.linalg.norm(a, axis=-1, keepdims=True); return np.concatenate([a * np.where(t > 1e-8, np.sin(t / 2) / np.maximum(t, 1e-8), .5), np.cos(t / 2)], -1)
def arms(s): return [IX[b + '_' + s.lower()] for b in ('upperarm', 'lowerarm', 'hand')]
def apply(L, th, s): # frames x 9 small turns, each in its own bone's axes
    L = L.copy()
    for k, b in enumerate(arms(s)): L[:, b, 3:] = mul(L[:, b, 3:], expq(th[:, 3 * k:3 * k + 3]))
    return L
def hinge(s): # the elbow bends about one axis and the forearm twists about itself, nothing else
    u, l, h = arms(s); g = fk(CL['idle'][::8]); a = np.cross(g[:, u, :3] - g[:, l, :3], g[:, h, :3] - g[:, l, :3]); a = rot(inv(g[:, l, 3:]), a / np.linalg.norm(a, axis=1, keepdims=True)).mean(0); t = CL['idle'][0, h, :3]; t = t / np.linalg.norm(t); a = a - t * (a @ t); return a / np.linalg.norm(a), t
HG = {s: hinge(s) for s in 'RL'}
def basis(s): # 9 turns out of 8 free ones; the length of a column says how willingly it moves
    B = np.zeros((9, 8)); B[:3, :3] = np.eye(3); B[3:6, 3] = HG[s][0]; B[3:6, 4] = HG[s][1] * .7; B[6:, 5:] = np.eye(3) * (.8 if s == 'R' else 0); return B # the wrist does not move a shield worn on the forearm
BS = {s: basis(s) for s in 'RL'}
def bar(g): # where the right arm is on the wrong side of the board, or its flesh in it: points, and the way the arm should go (the shield goes the other way)
    p, q = worn(g); s, e, h, k = (g[IX[b], :3] for b in ('upperarm_r', 'lowerarm_r', 'hand_r', 'middle_01_r')); t = np.linspace(0, 1, 8)[:, None]; X = np.concatenate([s + (e - s) * t, e + (h - e) * t[1:], h + (k - h) * 1.7 * np.array([[.35], [.7], [1.]])]); R = np.concatenate([np.full(8, 6.5), np.full(7, 5.5), np.full(3, 4.5)])
    l = rot(inv(q), X - p); hw = np.interp(l[:, 0], XS, HALF, 0, 0); d = l[:, 1] - np.interp(l[:, 0], XS, MIDY); on = hw + R - np.abs(l[:, 2]); side = np.sign(d[0]) or -1; w = np.zeros_like(X); f = d * side; bad = (on > 0) & (hw > 0) & (f < R + 3)
    if not (bad & (np.abs(f) < R + 3)).any(): return X, w # wholly beyond it: round the rim
    for i in np.flatnonzero(bad): a = R[i] + 3.5 - f[i]; w[i] = rot(q, np.array([0, side * a, 0]) if a <= on[i] * 1.6 else np.array([0, 0, (np.sign(l[i, 2]) or 1) * on[i]]))
    return X, w
def cross(g): # where the blade is on the wrong side of the board: points and the way out
    p, q = worn(g); X = held(g, 'R', BLADE); l = rot(inv(q), X - p); hl = rot(inv(q), held(g, 'R', np.zeros((1, 3))) - p)[0]; hw = np.interp(l[:, 0], XS, HALF, 0, 0); my = np.interp(l[:, 0], XS, MIDY); side = np.sign(hl[1] - np.interp(hl[0], XS, MIDY)) or 1; d = (l[:, 1] - my) * side; e = hw - np.abs(l[:, 2]); bad = (e > -1) & (d < 3)
    # a blade that lies wholly beyond the board, seen from the hand, went round the rim: only one that pierces it counts
    pierce = bad & (d > -22) & (bad & (d < 0)).any(); w = np.zeros_like(X); a = 3.5 - d; o = e + 3
    for i in np.flatnonzero(pierce): w[i] = rot(q, np.array([0, side * a[i], 0]) if a[i] <= o[i] * 1.6 else np.array([0, 0, (np.sign(l[i, 2]) or 1) * o[i]]))
    return X, w, pierce
CP = np.argmax(np.stack([CW[:, PART[p]].sum(1) for p in PN], 1), 1)
CP[CP == PN.index('head')] = PN.index('trunk') # one body for the ways out
DIRS = np.array([(x, y, z) for x in (-1, 0, 1) for y in (-1, 0, 1) for z in (-1, 0, 1) if x or y or z], float); DIRS /= np.linalg.norm(DIRS, axis=1, keepdims=True); FAR = np.array([2, 5, 8, 12, 16, 21, 27.])
def touch(g, v, s, P, off): # which points are in the body, how deep, where the skin is nearest
    X = held(g, s, P, off); T = CT[s]; k = np.unique(T); q = v[k]; pt = CP[k]; d = np.sqrt(((X[:, None].astype(np.float32) - q[None].astype(np.float32)) ** 2).sum(-1)); j = d.argmin(1); m = d.min(1); n = np.zeros(len(X), bool); c = m < 17
    if c.any(): n[c] = inside(X[c], v, T) > .5
    return X, q[j], m, n, pt[j]
def ways(V, TC, s, loop): # one way out for every stay of the weapon in a part of the body: the shortest that serves all its frames
    U = [{} for _ in V]
    for p in range(len(PN)):
        on = np.array([(t[3] & (t[4] == p)).any() for t in TC])
        if not on.any(): continue
        e = []; 
        for f in np.flatnonzero(on): 
            if e and f - e[-1][-1] <= 2: e[-1].append(f)
            else: e.append([f])
        if loop and len(e) > 1 and e[0][0] <= 1 and e[-1][-1] >= len(V) - 2: e[0] = e.pop() + e[0]
        for r in e:
            C = np.zeros(len(DIRS)); pick = r if len(r) < 7 else [r[i] for i in np.linspace(0, len(r) - 1, 7).astype(int)]
            for f in pick:
                X, _, m, n, pt = TC[f]; i = np.flatnonzero(n & (pt == p))
                if not len(i): continue
                i = i[np.argsort(-m[i])[:6]]; Y = X[i][:, None, None] + DIRS[None, :, None] * FAR[None, None, :, None]; b = inside(Y.reshape(-1, 3), V[f], CT[s]).reshape(len(i), len(DIRS), len(FAR)) > .5; out = np.where(b.all(2), 40, FAR[np.argmin(b, 2)]); C += out.max(0) ** 2 * (1 + .5 * (DIRS[:, 2] < -.5))
            a = np.argsort(C)[:3]; w = 1 / (C[a] + 1) ** 2; u = DIRS[C.argmin()] if C[a[0]] < .5 * C[a[1]] or (DIRS[a] @ DIRS[a[0]]).min() < .5 else (w[:, None] * DIRS[a]).sum(0)
            for f in r: U[f][p] = u / np.linalg.norm(u)
    return U
def push(T, U, marg):
    X, q, m, n, pt = T; w = np.zeros_like(X)
    for i in np.flatnonzero((m < 17) & (n | (m < marg))):
        o = (q[i] - X[i]) / max(m[i], .1) * (1 if n[i] else -1); u = U.get(pt[i])
        if u is None: w[i] = o * (marg + (m[i] if n[i] else -m[i]))
        elif n[i]: w[i] = u * min(16, (m[i] + marg) / np.clip(o @ u, .4, 1))
        elif o @ u > 0: w[i] = o * (marg - m[i])
    lo = X[:, 2] < 1; w[lo, 2] += np.minimum(12, 1 - X[lo, 2]); return X, w
def smooth(th, loop, sig, mask):
    r = int(3 * sig) + 1; k = np.exp(-np.arange(-r, r + 1) ** 2 / (2 * sig * sig)); k /= k.sum(); n = len(th)
    if loop: x = np.concatenate([th[:-1]] * 5); o = np.stack([np.convolve(x[:, i], k, 'same') for i in range(9)], 1)[2 * (n - 1):3 * (n - 1) + 1]
    else: x = np.concatenate([np.repeat(th[:1], r, 0), th, np.repeat(th[-1:], r, 0)]); o = np.stack([np.convolve(x[:, i], k, 'valid') for i in range(9)], 1)
    return o * mask[:, None]
LIM = np.radians([65, 65, 65, 60, 60, 60, 38, 38, 38])
def solve(cx, s, P, off, loop, mask, shield, its, st, keep=True):
    n = len(cx[0]); th = np.zeros((n, 9)); B = BS[s]; A = arms(s)
    for it in range(its):
        dl = np.zeros((n, 9)); G = [fk(apply(L, th, s)) for L in cx]
        if it % 4 == 0: V = [[coarse(g) for g in g_] for g_ in G]
        TC = [[touch(g, v, s, P, off) for g, v in zip(g_, v_)] for g_, v_ in zip(G, V)]
        if it % 4 == 0: # a way once chosen is kept, or he would sway between two
            N = [ways(v_, t_, s, loop) for v_, t_ in zip(V, TC)]; U = [[{**b, **a} for a, b in zip(x, y)] for x, y in zip(U, N)] if it and keep else N
        for f in range(n):
            if mask[f] < .05: continue
            H = np.zeros((8, 8)); y = np.zeros(8)
            for g_, t_, u_ in zip(G, TC, U):
                g = g_[f]; X, w = push(t_[f], u_[f], 1.8); C = [(X, w)]
                if shield: a, b, _ = cross(g); C.append((a, b)); C.append(bar(g))
                if s == 'L': a, b, _ = cross(g); C.append((a, -b)); a, b = bar(g); C.append((a, -b))
                for X, w in C:
                    i = np.flatnonzero((w ** 2).sum(1) > .01)
                    if not len(i): continue
                    Jm = np.zeros((len(i), 3, 9))
                    for k, b in enumerate(A):
                        for e in range(3): Jm[:, :, 3 * k + e] = np.cross(rot(g[b, 3:], np.eye(3)[e]), X[i] - g[b, :3])
                    # only the way along the push counts, a slide beside it is free
                    l = np.linalg.norm(w[i], axis=1); u = w[i] / l[:, None]; j = np.einsum('ni,nij->nj', u, Jm) @ B; W = l / l.max(); H += (j * W[:, None]).T @ j; y += (j * W[:, None]).T @ l
            if y.any(): dl[f] = B @ np.linalg.solve(H + np.eye(8) * (60 + .04 * np.trace(H)), y)
        th = np.clip(smooth(th + np.clip(dl, -.35, .35), loop, st if it < its - 1 else st * .7, mask), -LIM, LIM)
    return th
HANDX = rot(inv(G0[IX['hand_l'], 3:]), G0[IX['middle_01_l'], :3] - G0[IX['hand_l'], :3]) # along the hand
def unbend(L, loop): # the wrist bends no further back than the board lets it
    h = IX['hand_l']; G = fk(L); n = len(L); w = np.zeros(n); CS = np.zeros((n, 3))
    for f in range(n):
        g = G[f]; q = g[h, 3:]; y = rot(worn(g)[1], np.array([0, 1., 0])); x = rot(q, HANDX); c = np.cross(x, -y); c = rot(inv(q), c / np.linalg.norm(c));  CS[f] = c
        def at(t):
            M = L[f:f + 1].copy(); M[0, h, 3:] = mul(M[0, h, 3:], expq(c * t)); m = fk(M)[0]; return knuckles(m, coarse(m))
        if at(0) > .3: w[f] = next((t for t in np.radians(np.arange(4, 61, 4)) if at(t) <= .3), np.radians(60))
    r = 3; k = np.concatenate([w[-1 - r:-1], w, w[1:1 + r]]) if loop else np.pad(w, r, 'edge'); m = np.array([k[i:i + 2 * r + 1].max() for i in range(n)]); e = np.exp(-np.arange(-r, r + 1) ** 2 / 5.); e /= e.sum(); k = np.concatenate([m[-1 - r:-1], m, m[1:1 + r]]) if loop else np.pad(m, r, 'edge'); m = np.convolve(k, e, 'valid')
    for f in range(n): L[f, h, 3:] = mul(L[f, h, 3:], expq(CS[f] * m[f]))
    return L
def masked(names, n, step):
    m = np.ones(n); o = 0
    for c in names:
        t = (np.arange(n) * step - o) / 30; d = len(CL[c]) - 1
        for a, b in HITS.get(c, []): m = np.minimum(m, np.clip(np.maximum(a - .02 - t, t - b - .02) / .14, 0, 1))
        o += len(CL[c])
    return m
def spread(th, n, step): x = np.arange(len(th)) * step; return np.stack([np.interp(np.arange(n), x, th[:, i]) for i in range(9)], 1)
def follow(L0, L): # two-handed: the left hand stays where it was on the hilt
    g0, g = fk(L0), fk(L); u, l, h = arms('L'); r = IX['hand_r']; D = L.copy(); q = mul(g[:, r, 3:], inv(g0[:, r, 3:])); to = g[:, r, :3] + rot(q, g0[:, h, :3] - g0[:, r, :3]); tq = mul(q, g0[:, h, 3:])
    hold = np.array([np.linalg.norm(held(g0[f], 'R', np.stack([np.zeros(12), np.zeros(12), np.linspace(-25, 25, 12)], 1)) - g0[f, h, :3], axis=1).min() for f in range(len(L))]); k = np.clip((22 - hold) / 8, 0, 1); k = k * k * (3 - 2 * k); unit = lambda v: v / np.linalg.norm(v)
    for f in np.flatnonzero(k > .01):
        G = g[f].copy(); a, e, w = G[u, :3], G[l, :3], G[h, :3]; T = w + (to[f] - w) * k[f]; U, V = np.linalg.norm(e - a), np.linalg.norm(w - e); d = min(np.linalg.norm(T - a), (U + V) * .995); ax = unit(np.cross(a - e, w - e)); now = np.arccos(np.clip(unit(a - e) @ unit(w - e), -1, 1)); want = np.arccos(np.clip((U * U + V * V - d * d) / (2 * U * V), -1, 1)); q1 = expq(ax * (want - now)); w2 = e + rot(q1, w - e); c = np.cross(unit(w2 - a), unit(T - a)); q2 = np.append(c, 1 + unit(w2 - a) @ unit(T - a)); q2 /= np.linalg.norm(q2)
        pa = G[PA[u], 3:]; nu = mul(q2, G[u, 3:]); nl = mul(q2, mul(q1, G[l, 3:])); y = tq[f] if tq[f] @ G[h, 3:] >= 0 else -tq[f]; nh = G[h, 3:] * (1 - k[f]) + y * k[f]; nh /= np.linalg.norm(nh); D[f, u, 3:] = mul(inv(pa), nu); D[f, l, 3:] = mul(inv(nu), nl); D[f, h, 3:] = mul(inv(nl), nh)
    return D, hold
# how a clip is solved: ways once chosen are kept or not, rounds, whose left arm it takes first (clip, start, end in s; None = all of it; a fourth number: that one frame, held) where its own holds no shield. Found with the word 'more', which tries them all
ID, CR, L3 = ('idle', None, None), ('crouch', None, None), ('l3', -1, .8, 0)
HOW = {'sneak': (True, 12, CR), 'rise': (False, 24, CR), 'l1': (True, 24, ID), 'l2': (True, 24, ('jog', -1, .8, 0)), 'l3': (False, 12, None), 'roll': (False, 24, CR), 'jumpatk': (True, 24, CR), 'land': (True, 24, CR), 'guardbreak': (False, 12, ID), 'kneel': (True, 12, ID), 'interact': (True, 24, ID), 'pickup': (False, 24, None), 'stab': (False, 24, ID), 'slash2': (False, 12, ID), 'slam': (False, 12, None), 'death_a': (False, 12, None), 'guard': (False, 24, None), 'guardhit': (False, 24, None), 'walk': (False, 24, None), 'pray': (False, 24, None), 'blast': (False, 24, None), 'sprint': (False, 24, None), 'jog': (True, 24, None), 'dash': (True, 24, None), 'dback': (True, 24, None)}
def seeded(seed, L):
    if not seed: return L
    (c, a, b), hold = seed[:3], seed[3:]; t = np.arange(len(L)) / 30; k = np.ones(len(L)) if a is None else np.clip(np.minimum(t - a, b - t) / .2, 0, 1); k = (k * k * (3 - 2 * k))[:, None]; L = L.copy(); S = CL[c][np.linspace(0, len(CL[c]) - 1, len(L)).round().astype(int)] if not hold else CL[c][[hold[0]] * len(L)]
    for i in arms('L'): q = np.where((S[:, i, 3:] * L[:, i, 3:]).sum(1, keepdims=True) < 0, -1, 1) * S[:, i, 3:]; q = L[:, i, 3:] * (1 - k) + q * k; L[:, i, 3:] = q / np.linalg.norm(q, axis=1, keepdims=True)
    return L
def group(a):
    names, heavy, (keep, its, seed) = a; L0 = seeded(seed, np.concatenate([CL[c] for c in names])); n = len(L0); step = 1 if n < 45 else 2; loop = names[0] in LOOP
    if loop and (n - 1) % step: step = 1
    ix = np.arange(0, n, step); ix = ix if ix[-1] == n - 1 else np.append(ix, n - 1); cx = lambda L: [mix(CL[b][np.arange(n) % len(CL[b])], L)[ix] for b in CTX[names[0]]] if names[0] in CTX else [L[ix]]; st = 2.2 / step; L = L0
    def full(th): return np.stack([np.interp(np.arange(n), ix, th[:, i]) for i in range(9)], 1)
    if not heavy: tl = solve(cx(L), 'L', SHP, SHOFF, loop, np.ones(len(ix)), False, its, st, keep); L = unbend(apply(L, full(tl), 'L'), loop)
    tr = solve(cx(L), 'R', GREAT if heavy else LONG, None, loop, masked(names, n, 1)[ix], not heavy, its, st, keep); L = apply(L, full(tr), 'R')
    if heavy: L, _ = follow(L0, L)
    if loop: L[-1] = L[0]
    o = {}; k = 0
    for c in names: o[c] = L[k:k + len(CL[c])]; k += len(CL[c])
    return o, names, 0 if heavy else np.degrees(np.abs(tl).max(0).reshape(3, 3).max(1)).round(), np.degrees(np.abs(tr).max(0).reshape(3, 3).max(1)).round()
def rate(o, names, heavy): # what is left, seen with all bodies it is played on; a big change of the arm costs a little too
    c0 = 0; old = {c: CL[c] for c in names}
    for c in names: CL[c] = o[c]
    for j in jobs():
        if j[0].replace('2h ', '').split('/')[0] in names and (not heavy or j[2] == 'two'): c0 += np.mean([sum(max(0, d[0] - .7) ** 1.5 for d in x.values()) for x in run(j)[1]])
    CL.update(old); return c0 + sum(np.degrees(2 * np.arccos(np.clip(np.abs((o[c][:, b, 3:] * old[c][:, b, 3:]).sum(-1)), 0, 1))).mean() for c in names for s in 'RL' for b in arms(s)) * .004
def work(a): r = group(a); return a, r, rate(r[0], a[0], a[1])
if __name__ == '__main__':
    from multiprocessing import Pool
    J = [(g, False) for g in GROUPS] + [(g, True) for g in HEAVY]; w = [x for x in sys.argv[1:] if x != 'more']; more = 'more' in sys.argv; J = [j for j in J if not w or j[0][0] in w]; D = json.load(open(O + 'fixed.json')) if w and os.path.exists(O + 'fixed.json') else {}; B = json.load(open(O + 'rates.json')) if D else {}
    V = lambda j: [(k, i, sd) for k, i in ((True, 24), (False, 24), (False, 12)) for sd in ([L3, ('jog', -1, .8, 0), ('hit', -1, .8, 0)] if j[0][0] == 'l2' else [CR] if j[0][0] == 'sneak' else [None] if j[1] or j[0][0] in LOOP else [None, CR, ID])] if more else [HOW.get(j[0][0], (True, 12, None))]
    J = [(*j, v) for j in J for v in V(j)]; J.sort(key=lambda j: -sum(len(CL[c]) for c in j[0]) * len(CTX.get(j[0][0], [0])) * j[2][1])
    with Pool(14) as p:
        for a, (o, n, l, r), q in p.imap_unordered(work, J):
            q += .01 * float(np.sum(l) + np.sum(r)); best = q < B.get(n[0], 1e9); print(n, a[2], 'left shoulder/elbow/wrist', l, 'right', r, 'left over %.2f' % q, '*' if best else '', flush=True)
            if best: B[n[0]] = q; D.update({c: {BN[b]: L[:, b].round(6).tolist() for s in 'RL' for b in arms(s)} for c, L in o.items()})
    json.dump(D, open(O + 'fixed.json', 'w')); json.dump(B, open(O + 'rates.json', 'w')); print('left over', {k: round(v, 2) for k, v in sorted(B.items(), key=lambda x: -x[1])})
