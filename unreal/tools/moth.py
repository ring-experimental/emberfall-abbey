# The moth: body, wings, bones and clips built from nothing but numbers.   python unreal/tools/moth_art.py, then <Blender>/python/bin/python.exe unreal/tools/moth.py
# -> Export/chars_ue/moth.glb (as chars.py writes them: one skeleton, metres, y up, looking along +z), Export/moth/mothling.glb, Data/moth.json (clips and the numbers of the fight); the pictures are drawn by moth_art.py
import json, math, os, struct
import numpy as np
H = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')); O = H + '/Export/moth/'; W = json.load(open(O + 'wing.json')); rng = np.random.default_rng(5); FPS = 30; Y0 = 1.62; rad = math.radians
# ---- bones: name, parent, place in the bind pose (turned like the world, so that a clip may speak in plain angles)
B = [('root', None, (0, 0, 0)), ('body', 'root', (0, Y0, 0)), ('head', 'body', (0, Y0 + .4, .05)), ('abdA', 'body', (0, Y0 - .24, -.02)), ('abdB', 'abdA', (0, Y0 - .62, -.05)), ('abdC', 'abdB', (0, Y0 - .98, -.03)), ('tongueA', 'head', (0, Y0 + .42, .24)), ('tongueB', 'tongueA', (0, Y0 + .24, .3))]
for s, k in ((1, 'L'), (-1, 'R')):
    B += [(f'fore{k}A', 'body', (s * .16, Y0 + .17, -.1)), (f'fore{k}B', f'fore{k}A', (s * 1.1, Y0 + .5, -.1)), (f'fore{k}C', f'fore{k}B', (s * 2.1, Y0 + .85, -.1)), (f'hind{k}A', 'body', (s * .14, Y0 - .06, -.05)), (f'hind{k}B', f'hind{k}A', (s * .95, Y0 - .6, -.05)),
          (f'ant{k}A', 'head', (s * .08, Y0 + .62, .1)), (f'ant{k}B', f'ant{k}A', (s * .36, Y0 + .98, .2))]
    for n, (y, z, kx, ky, kz) in enumerate(((.24, .16, .42, .16, .3), (.08, .17, .46, -.06, .24), (-.1, .13, .4, -.28, .18))): B += [(f'leg{k}{"abc"[n]}A', 'body', (s * .13, Y0 + y, z)), (f'leg{k}{"abc"[n]}B', f'leg{k}{"abc"[n]}A', (s * kx, Y0 + ky, z + kz))]
ID = {b[0]: i for i, b in enumerate(B)}; AT = np.array([b[2] for b in B], float); PA = [ID[b[1]] if b[1] else -1 for b in B]
# ---- the flesh. Every part: places, uv, bones (4), weights (4), triangles
parts = {0: [], 1: []}
def add(mat, P, UV, J, WT, I, N=None):
    P, I = np.asarray(P, float), np.asarray(I, int).reshape(-1, 3)
    if N is None: # smooth over places that coincide
        f = np.cross(P[I[:, 1]] - P[I[:, 0]], P[I[:, 2]] - P[I[:, 0]]); _, inv = np.unique(np.round(P, 5), axis=0, return_inverse=True); inv = inv.ravel(); A = np.zeros((inv.max() + 1, 3))
        for k in range(3): np.add.at(A, inv[I[:, k]], f)
        N = A[inv]; N /= np.maximum(np.linalg.norm(N, axis=1, keepdims=True), 1e-9)
    parts[mat].append((P, N, np.asarray(UV, float), np.asarray(J, int), np.asarray(WT, float), I))
def soft(v, C): # weights along a chain of (bone, middle): at most two at once
    v = np.asarray(v, float); J = np.zeros((len(v), 4), int); T = np.zeros((len(v), 4)); c = [q[1] for q in C]
    k = np.clip(np.searchsorted(c, v) - 1, 0, len(C) - 2) if len(C) > 1 else np.zeros(len(v), int)
    if len(C) == 1: J[:, 0] = ID[C[0][0]]; T[:, 0] = 1; return J, T
    c = np.array(c); f = np.clip((v - c[k]) / (c[k + 1] - c[k]), 0, 1); f = f * f * (3 - 2 * f); b = np.array([ID[q[0]] for q in C]); J[:, 0] = b[k]; J[:, 1] = b[k + 1]; T[:, 0] = 1 - f; T[:, 1] = f; return J, T
def grid(n, m): a = np.arange(n * m).reshape(n, m); q = np.stack([a[:-1, :-1], a[1:, :-1], a[1:, 1:], a[:-1, :-1], a[1:, 1:], a[:-1, 1:]], -1); return q.reshape(-1, 3)
S, PX = W['size'], W['px']
for w, bones, z in (('fore', ('A', 'B', 'C'), -.1), ('hind', ('A', 'B'), -.05)):
    E = np.array(W['wings'][w]['edge']); a = W['wings'][w]['at']; m, r = 45, 15; e = E[np.linspace(0, len(E) - 1, m).round().astype(int)]; g = np.concatenate([[.0], np.linspace(.1, 1.015, r - 1)]); rt = np.stack([np.zeros(m), np.linspace(.1, -.1, m)], 1)
    P2 = rt[None] + (e - rt)[None] * g[:, None, None]; P2 = P2.reshape(-1, 2); uv = np.stack([(a[0] + P2[:, 0] * PX) / S, (a[1] - P2[:, 1] * PX) / S], 1); d = np.hypot(P2[:, 0], P2[:, 1]); k = np.tile(np.linspace(0, 1, m), r)
    camber = -.1 * np.sin(np.clip(d / 3, 0, 1) * 3.1) * (1 - k) + .05 * np.sin(k * 3.14) * np.clip(d, 0, 1) + .012 * np.sin(k * 44) * np.clip(d - .3, 0, 1)
    for s, K in ((1, 'L'), (-1, 'R')):
        A = AT[ID[f'{w}{K}A']]; P = np.stack([A[0] + s * (P2[:, 0] - .06), A[1] + P2[:, 1], z + camber], 1); J, T = soft(d, [(f'{w}{K}{q}', c) for q, c in zip(bones, (.5, 1.55, 2.5) if w == 'fore' else (.35, 1.25))]); I = grid(r, m); add(0, P, uv, J, T, I if s > 0 else I[:, ::-1])
# picture of the body (T_moth_fur, v down): lying fur 0..5, standing tufts .5...875, eye | horn below
def ring(L, n, chain, along, uv0=(0, 0), uv1=(1, .5), mat=1, flat=1.): # L: (y, z, half width, half depth, v)
    L = np.array(L, float); m = len(L); t = np.linspace(0, 2 * math.pi, n + 1); P = np.stack([np.outer(L[:, 2], np.sin(t)), np.repeat(L[:, :1], n + 1, 1), L[:, 1:2] + np.outer(L[:, 3], np.cos(t))], -1).reshape(-1, 3); V = L[:, 4]; V = (V - V.min()) / (V.max() - V.min())
    UV = np.stack([np.tile(uv0[0] + (uv1[0] - uv0[0]) * np.linspace(0, 1, n + 1), m), np.repeat(uv0[1] + (uv1[1] - uv0[1]) * V, n + 1)], 1); J, T = soft(np.repeat(along(L), n + 1), chain); add(mat, P, UV, J, T, grid(m, n + 1)[:, ::-1]); return L
# abdomen: seven rings, thinning out; v .25...5 of the picture belongs to it, the glow between the rings is drawn by the material from v alone
ab = []; n = 7
for i in range(n * 7 + 1):
    u = i / (n * 7); q = (u * n) % 1; big = .285 * (1 - u) ** .42 * (1 + .25 * math.sin(u * 3.1)) * (.78 if u < .02 else 1); r = big * (.86 + .14 * math.sin(math.pi * q) ** .6) if 0 < i < n * 7 else big * .8; ab.append((Y0 - .16 - 1.22 * u, -.03 - .06 * math.sin(u * 3) + .12 * u * u, max(r, .012), max(r * .96, .012), u))
ring(ab, 22, [('body', .0), ('abdA', .26), ('abdB', .6), ('abdC', 1.02)], lambda L: Y0 - .16 - L[:, 0], (0, .25), (2, .495))
th = [(Y0 - .24 + .62 * u, .0 + .05 * math.sin(u * 3), .335 * math.sin(math.pi * (.13 + .77 * u)) ** .7, .31 * math.sin(math.pi * (.13 + .77 * u)) ** .7, u) for u in np.linspace(0, 1, 14)]; ring(th[::-1], 22, [('body', 0)], lambda L: L[:, 0], (0, .01), (3, .24))
hd = [(Y0 + .33 + .4 * u, .1 - .02 * u, .185 * math.sin(math.pi * (.04 + .92 * u)) ** .62, .2 * math.sin(math.pi * (.04 + .92 * u)) ** .62, u) for u in np.linspace(0, 1, 12)]; ring(hd[::-1], 18, [('head', 0)], lambda L: L[:, 0], (0, .01), (2, .24))
def ball(c, r, bone, uv, n=12, m=9, sq=(1, 1, 1)):
    t, p = np.meshgrid(np.linspace(0, 2 * math.pi, n + 1), np.linspace(0, math.pi, m)); D = np.stack([np.sin(p) * np.sin(t), np.cos(p), np.sin(p) * np.cos(t)], -1).reshape(-1, 3); J, T = soft(np.zeros(len(D)), [(bone, 0)])
    add(1, np.array(c) + D * r * np.array(sq), np.stack([uv[0] + (uv[2] - uv[0]) * t.ravel() / (2 * math.pi), uv[1] + (uv[3] - uv[1]) * p.ravel() / math.pi], 1), J, T, grid(m, n + 1)[:, ::-1], D / np.array(sq) / np.linalg.norm(D / np.array(sq), axis=1, keepdims=True))
for s in (1, -1): ball((s * .135, Y0 + .53, .17), .105, 'head', (.01, .885, .24, .99), 16, 11, (.86, 1.12, .95))
def tube(P, R, chain, along, n=7, uv=(.26, .885, .49, .99), caps=True): # a bent tube through P
    P = np.array(P, float); m = len(P); T = np.gradient(P, axis=0); T /= np.linalg.norm(T, axis=1, keepdims=True); up = np.array([0, 0, 1.]) if abs(T[0][2]) < .8 else np.array([1., 0, 0]); Q = []
    for i in range(m): a = np.cross(T[i], up); a /= np.linalg.norm(a); b = np.cross(a, T[i]); up = b; t = np.linspace(0, 2 * math.pi, n + 1); Q.append(P[i] + R[i] * (np.outer(np.cos(t), a) + np.outer(np.sin(t), b)))
    J, Tw = soft(np.repeat(along, n + 1), chain); UV = np.stack([np.tile(np.linspace(uv[0], uv[2], n + 1), m), np.repeat(np.linspace(uv[1], uv[3], m), n + 1)], 1); add(1, np.concatenate(Q), UV, J, Tw, grid(m, n + 1))
def bend(*P, n=6): # Catmull-Rom
    P = [np.array(p, float) for p in P]; P = [2 * P[0] - P[1]] + P + [2 * P[-1] - P[-2]]; R = []
    for a, b, c, d in zip(P, P[1:], P[2:], P[3:]): R += [.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3) for t in np.linspace(0, 1, n, endpoint=False)]
    return np.array(R + [P[-2]])
for s, K in ((1, 'L'), (-1, 'R')):
    a, b = AT[ID[f'ant{K}A']], AT[ID[f'ant{K}B']]; C = bend(a - np.array([0, .03, .02]), (a + b) / 2 + np.array([0, .05, .02]), b, b + np.array([s * .26, .17, .06]), b + np.array([s * .52, .2, .02]), n=8); m = len(C); l = np.linspace(0, 1, m); tube(C, .017 * (1 - .75 * l), [(f'ant{K}A', .3), (f'ant{K}B', .6)], l, 5)
    T = np.gradient(C, axis=0); T /= np.linalg.norm(T, axis=1, keepdims=True); f = np.linspace(.1, .995, 46) # the barbs, like a feather
    P, U, I, L = [], [], [], []
    for q in f:
        c = np.array([np.interp(q, l, C[:, k]) for k in range(3)]); t = np.array([np.interp(q, l, T[:, k]) for k in range(3)]); side = np.cross(t, [0, 0, 1.]); side /= np.linalg.norm(side); ln = .27 * math.sin(math.pi * min(1, .1 + q * .92)) ** .8 + .02
        for h in (1, -1): d = side * h * .85 + t * .55 + np.array([0, 0, .28]); e1, e2 = c + d * ln * .55 + np.array([0, 0, .02]), c + d * ln + t * ln * .25; k = len(P); P += [c - t * .006, c + t * .006, e1 - t * .005, e1 + t * .005, e2]; U += [(.3, .9), (.34, .9), (.3, .95), (.34, .95), (.32, .985)]; I += [(k, k + 2, k + 1), (k + 1, k + 2, k + 3), (k + 2, k + 4, k + 3)]; L += [q] * 5
    J, Tw = soft(L, [(f'ant{K}A', .3), (f'ant{K}B', .6)]); add(1, P, U, J, Tw, I, np.tile([0, .25, .97], (len(P), 1)))
    for n_ in 'abc':
        a, b = AT[ID[f'leg{K}{n_}A']], AT[ID[f'leg{K}{n_}B']]; q = 'abc'.index(n_); e = b + np.array([-s * (.1 + .05 * q), -.46 - .05 * q, .06 - .02 * q]); h = e + np.array([-s * .05, -.09, .07]); C = np.concatenate([bend(a, a + (b - a) * .5 + np.array([0, .05, 0]), b, n=4), bend(b, (b + e) / 2 + np.array([s * .03, 0, .02]), e, h, n=4)[1:]]); m = len(C); l = np.linspace(0, 1, m); hinge = 8 / (m - 1)
        r = np.interp(l, [0, .2, hinge - .02, hinge + .03, .8, 1], [.05, .044, .026, .03, .015, .004]); tube(C, r, [(f'leg{K}{n_}A', hinge - .06), (f'leg{K}{n_}B', hinge + .06)], l, 6)
    # feelers beside the mouth
    C = bend((s * .06, Y0 + .4, .24), (s * .09, Y0 + .36, .33), (s * .07, Y0 + .44, .39), n=4); tube(C, np.linspace(.035, .008, len(C)), [('head', 0)], np.zeros(len(C)), 6)
C = bend((0, Y0 + .43, .25), (0, Y0 + .33, .33), (0, Y0 + .24, .3), (0, Y0 + .13, .3), (0, Y0 + .02, .34), n=5); tube(C, np.linspace(.016, .007, len(C)), [('tongueA', .35), ('tongueB', .6)], np.linspace(0, 1, len(C)), 5)
# tufts: cards standing on the skin, leaning down and out
def tuft(p, nrm, down, ln, wd, bone, lift):
    nrm = nrm / np.linalg.norm(nrm); side = np.cross(nrm, down); side /= np.linalg.norm(side) + 1e-9; tw = rng.uniform(-.5, .5); side = side * math.cos(tw) + nrm * math.sin(tw) * .4; d = down * (1 - lift) + nrm * lift; d /= np.linalg.norm(d); k = rng.integers(4); u0, u1 = k / 4 + .004, k / 4 + .246
    a, b, c = p - nrm * .015, p + d * ln * .55 + nrm * .012, p + d * ln + down * ln * .2 - nrm * ln * .08; P = [a - side * wd * .5, a + side * wd * .5, b - side * wd * .62, b + side * wd * .62, c - side * wd * .5, c + side * wd * .5]; UV = [(u, v) for v in (.505, .69, .872) for u in (u0, u1)]; N = nrm * .8 + d * .2
    J, T = soft(np.zeros(6), [(bone, 0)]); add(1, P, UV, J, T, [(0, 2, 1), (1, 2, 3), (2, 4, 3), (3, 4, 5)], np.tile(N / np.linalg.norm(N), (6, 1)))
dn = np.array([0, -1., 0])
for _ in range(330): # thorax, thickest as a collar
    u = rng.beta(2.2, 1.5); t = rng.uniform(0, 2 * math.pi); r = .32 * math.sin(math.pi * (.13 + .77 * u)) ** .7; n_ = np.array([math.sin(t), (u - .5) * 1.1, math.cos(t)]); front = abs(math.sin(t / 2)) < .5; tuft(np.array([math.sin(t) * r, Y0 - .24 + .62 * u, .03 + math.cos(t) * r]), n_, dn, rng.uniform(.16, .3) * (1.25 if u > .6 else 1), rng.uniform(.1, .17), 'body', .34)
for _ in range(90):
    u = rng.uniform(.1, .95); t = rng.uniform(0, 2 * math.pi); r = .18 * math.sin(math.pi * (.04 + .92 * u)) ** .62; x = math.sin(t) * r; z = .1 + math.cos(t) * r
    if z > .15 and abs(x) > .05 and .3 < u < .75: continue
    tuft(np.array([x, Y0 + .33 + .4 * u, z]), np.array([math.sin(t), (u - .4) * 1.5, math.cos(t)]), np.array([0, -.8, -.45]) if u > .6 else dn, rng.uniform(.09, .17), rng.uniform(.07, .11), 'head', .4)
for k in range(1, n): # a fringe at the lower edge of every ring
    u = k / n; y, z, r = Y0 - .16 - 1.22 * u, -.03 - .06 * math.sin(u * 3) + .12 * u * u, .285 * (1 - u) ** .42 * (1 + .25 * math.sin(u * 3.1)); m = int(9 + 15 * (1 - u)); b = 'abdA' if u < .35 else 'abdB' if u < .68 else 'abdC'
    for i in range(m): t = (i + rng.uniform(-.3, .3)) / m * 2 * math.pi; tuft(np.array([math.sin(t) * r * .93, y + .05, z + math.cos(t) * r * .9]), np.array([math.sin(t), 0, math.cos(t)]), dn, rng.uniform(.09, .14), rng.uniform(.07, .11), b, .2)
for i in range(16): t = i / 16 * 2 * math.pi; tuft(np.array([math.sin(t) * .03, Y0 - 1.34, .06 + math.cos(t) * .03]), np.array([math.sin(t), -.6, math.cos(t)]), dn, .2, .09, 'abdC', .3)
low = min(q[0][:, 1].min() for v in parts.values() for q in v)
# ---- clips. A pose: bone -> (x, y, z) degrees; 'at' -> shift of the body. fore/hind: (beat forward, raise, twist) for the left wing, mirrored for the right
def ease(t, *K): # keys (time, value ...) with soft ends
    K = [(k[0], np.array(k[1:], float)) for k in K]
    if t <= K[0][0]: return K[0][1]
    for (a, p), (b, q) in zip(K, K[1:]):
        if t <= b: f = (t - a) / (b - a); f = f * f * (3 - 2 * f); return p + (q - p) * f
    return K[-1][1]
def wings(P, beat, up=0, tw=0, lag=0, fold=0, only=None, hind=None, droop=0): # lag: how far the tips trail; fold: the tips turned further in
    for s, K in ((1, 'L'), (-1, 'R')):
        if only and K not in only: continue
        f = lambda b, a, r, k: P.__setitem__(b + K + a, (k, -s * b_, s * r))
        for w, a, m_, l_ in (('fore', 'A', 1, 0), ('fore', 'B', .1, 1), ('fore', 'C', .06, 1.3), ('hind', 'A', .86, 0), ('hind', 'B', .08, 1.1)):
            b0, u0 = (beat, up) if w == 'fore' or not hind else hind; b_ = b0 * m_ - lag * l_ * (.5 if w == 'fore' else .4) + fold * ((0 if a == 'A' else 1) if w == 'fore' else 0 if a == 'A' else .55); f(w, a, u0 * (1 if a == 'A' else .15) * (1 if w == 'fore' else .6) - droop * (0 if a == 'A' else 1), tw * (1 if a == 'A' else .3))
def cloak(P, k): # at rest as in life: stiff wings turned back about their roots, the fore wings over the hind wings, the left pair over the right. Four layers, ever further from the body: hind R, hind L, fore R, fore L
    for s, K in ((1, 'L'), (-1, 'R')):
        for n, b, u in ((f'fore{K}A', 46 + 5 * s, -91), (f'fore{K}B', 0, 0), (f'fore{K}C', 0, 0), (f'hind{K}A', 28, -25), (f'hind{K}B', 0, 0)): P[n] = tuple(p + (q - p) * f for p, q, f in zip(P[n], (0, s * b, s * u), (k, min(1, k * 2.5), k)))
    P['over'] = (k, 0, 0)
def legs(P, tuck, t=0, reach=0):
    for s, K in ((1, 'L'), (-1, 'R')):
        for q, n_ in enumerate('abc'): j = 3 * math.sin(t * 6.28 * 1 + q * 1.7 + s); P[f'leg{K}{n_}A'] = (-35 * tuck + j - 42 * reach * (q == 0) - 24 * reach * (q == 1), s * 14 * tuck, -s * (18 * tuck - 14 * reach)); P[f'leg{K}{n_}B'] = (45 * tuck - 30 * reach + j, 0, s * 30 * tuck)
def trail(P, a, b=0, side=0): P['abdA'] = (a, 0, side); P['abdB'] = (a * 1.1 + b, 0, side); P['abdC'] = (a * 1.1 + b * 1.2, 0, side * 1.2)
def feel(P, t, back=0, k=1): # antennae; the tongue lies rolled up
    for s, K in ((1, 'L'), (-1, 'R')): P[f'ant{K}A'] = (-back * 40 + 5 * k * math.sin(t * 6.28 + s), 0, s * (5 * k * math.sin(t * 12.57 + s * .6) + 12 * back)); P[f'ant{K}B'] = (-back * 18 + 6 * k * math.sin(t * 6.28 - 1 + s), 0, s * 4 * math.sin(t * 6.28 - .7))
    P['tongueA'] = (-60, 0, 0); P['tongueB'] = (-120, 0, 0)
def beat(P, ph, A, mid, up=0, k=1): c = 6.2832 * ph; wings(P, mid + A * math.sin(c), up + 9 * k * math.cos(c), 10 * k * math.cos(c), A * .62 * math.cos(c)); P['at'] = (0, -.07 * k * math.cos(c - .5), .04 * k * math.sin(c)); trail(P, 6 * math.sin(c - 1) + 4, 5 * math.sin(c - 1.8))
def idle(t, d): P = {}; beat(P, 2 * t / d, 34, 6, 4); P['body'] = (4 + 2 * math.sin(6.28 * t / d), 0, 1.6 * math.sin(6.28 * t / d)); P['head'] = (4 * math.sin(6.28 * t / d + 1), 5 * math.sin(6.28 * t / d), 0); legs(P, .5, t / d); feel(P, t / d); return P
def glide(t, d): P = {}; beat(P, 2 * t / d, 44, 2, 8, 1.2); P['body'] = (26, 0, 0); P['head'] = (-18, 0, 0); legs(P, 1, t / d); feel(P, t / d, .5); trail(P, 14 + 5 * math.sin(12.57 * t / d - 1)); return P
def blend(a, b, f):
    P = {}
    for k in set(a) | set(b): p, q = (np.array(x.get(k, (0, 0, 0)), float) for x in (a, b)); P[k] = tuple(p + (q - p) * f)
    return P
def framed(fn, d, i=.22, o=.45): # starts from the hovering pose and goes back to it
    def f(t, _):
        P = fn(t); h = idle(t % 1.4, 1.4); k = min(1, t / i) if i else 1; e = min(1, (d - t) / o) if o else 1; k = min(k, e); k = max(0, k); return blend(h, P, k * k * (3 - 2 * k))
    return f
def sweep(t): # both wings drawn back, then clapped together before her
    P = {}; b, u, tw, lag, by, pi = ease(t, (0, 6, 4, 0, 0, 0, 4), (.62, -58, 14, -8, 10, .1, -16), (.96, -66, 18, -10, 4, .14, -20), (1.14, 72, -4, 14, 46, -.04, 24), (1.32, 86, -10, 10, 0, -.12, 27), (1.95, 10, 4, 0, 0, 0, 4)); wings(P, b, u, tw, lag, 14 if 1.1 < t < 1.5 else 0); P['body'] = (pi, 0, 0); P['at'] = (0, by, pi * .012); P['head'] = (-pi * .5, 0, 0); trail(P, *ease(t, (0, 4, 0), (.9, -14, -6), (1.25, 26, 10), (1.95, 4, 0))); legs(P, .4, t, ease(t, (.3, 0), (.95, .6), (1.3, 1), (1.7, 0))[0]); feel(P, t, ease(t, (0, 0), (.8, .9), (1.4, .2))[0]); return P
def rake(t): # one wing after the other, the body turning with it
    P = {}; r = ease(t, (0, 6, 4), (.7, -62, 34), (.92, -68, 38), (1.12, 78, -22), (1.45, 60, -16), (1.95, 0, 4)); l = ease(t, (0, 6, 4), (.7, 28, 2), (1.18, -44, 26), (1.42, -66, 36), (1.62, 78, -22), (1.85, 70, -18), (2.45, 6, 4)); yw = ease(t, (0, 0), (.85, 30), (1.14, -34), (1.42, -40), (1.65, 32), (2.4, 0))[0]
    wings(P, r[0], r[1], 6, 30 if .95 < t < 1.12 else 0, only='R'); wings(P, l[0], l[1], 6, 30 if 1.45 < t < 1.62 else 0, only='L'); P['body'] = (10, yw, -yw * .4); P['head'] = (-6, -yw * .7, 0); P['at'] = (0, 0, .1 if t > .95 else 0); trail(P, 8, 0, yw * .3); legs(P, .6, t, .3); feel(P, t, .5); return P
def dive(t): # rises, folds, falls upon him feet first, pulls out
    P = {}; b, u, tw, lag, pi = ease(t, (0, 6, 4, 0, 0, 4), (.45, 20, 40, 0, -10, -18), (.95, -48, 58, 0, 0, -26), (1.15, -70, 34, 24, 10, 48), (1.5, -52, 26, 20, 6, 42), (1.7, 56, 10, 0, 40, -14), (2.3, 6, 4, 0, 0, 4)); wings(P, b, u, tw, lag); P['body'] = (pi, 0, 0); P['at'] = (0, 0, 0); P['head'] = (-pi * .6, 0, 0); trail(P, *ease(t, (0, 4, 0), (.95, 20, 14), (1.2, -16, -8), (1.6, 26, 12), (2.3, 4, 0))); legs(P, .3, t, ease(t, (.6, 0), (1.1, 1), (1.55, .8), (2, 0))[0]); feel(P, t, ease(t, (0, 0), (1, .6), (1.2, 1.3), (2, .1))[0]); return P
def dust(t): # three great slow beats that send the powder off
    P = {}; b = ease(t, (0, 6), (.55, -56), (.8, -60), (1.0, 62), (1.4, -52), (1.6, 62), (2.0, -56), (2.2, 70), (2.9, 6))[0]; s = ease(t, (0, 0), (.4, 1), (2.3, 1), (2.9, 0))[0]; v = (ease(t + .03, (0, 6), (.55, -56), (.8, -60), (1.0, 62), (1.4, -52), (1.6, 62), (2.0, -56), (2.2, 70), (2.9, 6))[0] - b); wings(P, b, 10 * s, -v * .7, max(-34, min(34, v * 1.6))); P['body'] = (-14 * s + b * .12, 0, 0); P['head'] = (10 * s, 0, 0); P['at'] = (0, .06 * s, -b * .001); trail(P, 6 + b * .22, b * .1); legs(P, .7, t); feel(P, t, .4 + b * .006); return P
def drink(t, d): # hangs over the bowl, the tongue let down into the fire
    P = {}; c = 6.2832 * t / d; wings(P, -22 + 9 * math.sin(c * 4), 22 + 4 * math.sin(c), 0, 8 * math.cos(c * 4)); P['body'] = (34 + 2 * math.sin(c), 0, 0); P['head'] = (16 + 3 * math.sin(c * 2), 0, 0); P['at'] = (0, .03 * math.sin(c), 0); trail(P, -18 + 5 * math.sin(c * 2), -7 + 5 * math.sin(c * 2 - 1)); legs(P, .1, t / d, .8); feel(P, t / d, -.2, 1.5); P['tongueA'] = (8 + 5 * math.sin(c * 2), 0, 0); P['tongueB'] = (-6, 0, 4 * math.sin(c)); return P
def dark(t): # shuts her wings over her back and draws all light in; then everything bursts open
    P = {}; b, u, pi, by = ease(t, (0, 6, 4, 4, 0), (.9, -14, 10, 16, -.04), (1.62, -20, 14, 22, -.1), (1.84, -34, 26, -20, .16), (2.3, -20, 20, -12, .1), (3.0, 6, 4, 4, 0)); q = 1.4 * math.sin(t * 60) * (1 < t < 1.7); wings(P, b, u + q, 0, 0); cloak(P, ease(t, (.1, 0), (.95, 1), (1.6, 1), (1.84, 0))[0]); P['body'] = (pi, 0, q); P['at'] = (0, by, 0); P['head'] = (pi * .8, 0, 0); trail(P, *ease(t, (0, 4, 0), (1.5, 14, 8), (1.86, -16, -10), (3, 4, 0))); legs(P, *([ease(t, (0, .5), (1, 1.2), (1.8, .1), (3, .5))[0], t])); feel(P, t, ease(t, (0, 0), (1.4, 1.2), (1.9, -.3), (3, 0))[0]); return P
def roar(t): # she sits on the bell with her back to the hall, wings laid one over the other; opens them, the eyes of the hind wings flash, turns about
    P = {}; b, u, by = ease(t, (0, -30, 26, .06), (2.6, -30, 26, .06), (3.3, 14, 12, .14), (3.8, -20, 20, .08), (4.4, 6, 4, 0)); q = 1.5 * math.sin(t * 52) * ease(t, (2.2, 0), (2.5, 1), (2.8, 1), (3.0, 0))[0] + 1.3 * math.sin(t * 40) * ease(t, (.5, 0), (.8, 1), (1.3, 0))[0]; wings(P, b, u); cloak(P, ease(t, (1.2, 1), (2.4, 0))[0]); yw = ease(t, (0, 180), (2.75, 180), (3.8, 0))[0]
    for n, s in (('foreLA', 1), ('foreRA', -1), ('hindLA', 1), ('hindRA', -1)): P[n] = (P[n][0], P[n][1], P[n][2] + s * q)
    P['body'] = (ease(t, (0, 6), (2.6, -4), (3.4, 12), (4.4, 4))[0], yw, 14 * math.sin(rad(yw))); P['at'] = (0, by, 0); P['head'] = (*ease(t, (0, 16), (1.6, 10), (2.6, -10), (3.6, -14), (4.4, 0)), 0, 0); trail(P, *ease(t, (0, 2, 0), (1.6, 2, 0), (3, -10, -8), (4.4, 4, 0))); legs(P, ease(t, (0, .1), (2.5, .1), (3.2, 1), (4.4, .5))[0], t * (t > 2.4), ease(t, (0, .5), (2.4, .5), (2.9, 0))[0]); feel(P, t, ease(t, (0, 1), (1.6, .8), (2.6, -.3), (4.4, 0))[0]); return P
def hit(t): k = ease(t, (0, 0), (.09, 1), (.5, 0))[0]; P = {}; wings(P, 6 + 46 * k, 4 + 12 * k, 0, 16 * k); P['body'] = (-20 * k, 0, 7 * k); P['head'] = (24 * k, 0, 0); trail(P, 4 + 26 * k, 12 * k); legs(P, .5 + .6 * k, t); feel(P, t, k); P['at'] = (0, .05 * k, -.14 * k); return P
def hit2(t): k = ease(t, (0, 0), (.12, 1), (.35, .8), (.9, 0))[0]; P = {}; wings(P, 6 + 60 * k, 4 + 24 * k, 0, 26 * k, only='L'); wings(P, 6 - 40 * k, 4 - 18 * k, 0, -16 * k, only='R'); P['body'] = (-26 * k, 24 * k, 22 * k); P['head'] = (26 * k, -20 * k, 0); trail(P, 4 + 30 * k, 16 * k, -10 * k); legs(P, .5 + .7 * k, t); feel(P, t, 1.2 * k); P['at'] = (0, -.06 * k, -.3 * k); return P
def fallen(t): # on the ground, wings spread like a torn window
    q = math.sin(t * 34) * (.4 + .6 * (math.sin(t * 2.6) > .2)); b, u, dr, pi, ro = ease(t, (0, 6, 4, 0, 4, 0), (.2, 40, 44, -10, -24, 14), (.55, -26, 30, 0, 58, 6), (.75, -4, 6, 4, 72, 0), (2.5, -2, 4, 5, 72, 0), (2.9, 40, 30, 0, 30, 0), (3.2, 6, 4, 0, 4, 0)); m = ease(t, (.6, 0), (.8, 1), (2.4, 1), (2.6, 0))[0]; P = {}; wings(P, b + 2.6 * q * m, u + 1.5 * q * m, 0, 0, 0, None, None, dr); P['body'] = (pi, 0, ro); P['head'] = (-34 * m + 6 * q * m, 10 * math.sin(t * 3) * m, 0); trail(P, -16 * m + 5 * math.sin(t * 5) * m, -4 * m); legs(P, .2 + .3 * m * abs(math.sin(t * 7)), t * 2, .5 * m); feel(P, t, .8 * m); P['at'] = (0, 0, 0); return P
def die(t): # the wings close over her for the last time
    b, u, fo, pi, by = ease(t, (0, 6, 4, 0, 4, 0), (.3, -50, 40, 0, -34, .12), (1.0, -30, 30, 0, -22, .05), (1.6, -8, 14, 0, 40, 0), (2.2, -22, 8, 0, 66, 0), (3.4, -72, -4, 6, 74, 0)); q = 3 * math.sin(t * 48) * ease(t, (.2, 0), (.5, 1), (1.3, .5), (2.4, 0))[0]; P = {}; wings(P, b + q, u, 0, 0, fo); P['body'] = (pi, 0, 5 * math.sin(t * 9) * (t < 1.2)); P['head'] = (*ease(t, (0, 0), (.4, -30), (1.6, -20), (3, 24)), 0, 0); trail(P, *ease(t, (0, 4, 0), (.5, -16, -10), (2.2, -8, -6), (3.4, -24, -22))); legs(P, ease(t, (0, .5), (.5, 0), (3, 1.5))[0], t * (t < 2)); feel(P, t if t < 2.4 else 2.4, ease(t, (0, 0), (.5, -.2), (3.2, 1.2))[0]); P['at'] = (0, by, 0); return P
CL = {'idle': (idle, 1.4, 1), 'walk': (glide, 1.0, 1), 'drink': (drink, 2.0, 1), 'sweep': (framed(sweep, 1.95), 1.95, 0), 'rake': (framed(rake, 2.45), 2.45, 0), 'dive': (framed(dive, 2.3), 2.3, 0), 'dust': (framed(dust, 2.9), 2.9, 0), 'dark': (framed(dark, 3.0), 3.0, 0), 'roar': (framed(roar, 4.4, 0), 4.4, 0), 'hit': (framed(hit, .5, .05, .2), .5, 0), 'hit2': (framed(hit2, .9, .05, .3), .9, 0), 'guardbreak': (framed(fallen, 3.2, .1, .3), 3.2, 0), 'death': (framed(die, 3.6, .1, 0), 3.6, 0)}
def quat(e): # turn about x, then y, then z of the parent
    q = np.array([0, 0, 0, 1.])
    for k, a in enumerate(e): h = rad(a) / 2; r = np.zeros(4); r[k] = math.sin(h); r[3] = math.cos(h); q = np.array([r[3] * q[0] + r[0] * q[3] + r[1] * q[2] - r[2] * q[1], r[3] * q[1] - r[0] * q[2] + r[1] * q[3] + r[2] * q[0], r[3] * q[2] + r[0] * q[1] - r[1] * q[0] + r[2] * q[3], r[3] * q[3] - r[0] * q[0] - r[1] * q[1] - r[2] * q[2]])
    return q
# ---- wings are glass: no pose may drive one through another. Every picture of every clip goes through here: a wing stays on its own side of the middle (but when laid over the back, see cloak), a hind wing on the belly side of its fore wing
def rot(e): a, b, c = (rad(q) for q in e); X = np.array([[1, 0, 0], [0, math.cos(a), -math.sin(a)], [0, math.sin(a), math.cos(a)]]); Y = np.array([[math.cos(b), 0, math.sin(b)], [0, 1, 0], [-math.sin(b), 0, math.cos(b)]]); Z = np.array([[math.cos(c), -math.sin(c), 0], [math.sin(c), math.cos(c), 0], [0, 0, 1]]); return Z @ Y @ X
CH = {'fore': ['foreLA', 'foreLB', 'foreLC'], 'hind': ['hindLA', 'hindLB']}; SK = {'fore': parts[0][0], 'hind': parts[0][2]}; GN, GM = 15, 45
AT0 = AT.copy()
def lay(w, E): # the left wing in the frame of the body
    P, _, _, J, T, _ = SK[w]; V = np.zeros_like(P); R, o = np.eye(3), np.zeros(3); at = np.zeros(3)
    for k, e in zip(CH[w], E):
        i = ID[k]; o = o + R @ (AT0[i] - at); at = AT0[i]; R = R @ rot(e); V += ((P - AT0[i]) @ R.T + o) * (T * (J == i)).sum(1)[:, None]
    return V
def keep(w, E, gap=.012, free=False): # opened until nothing of it lies beyond the middle
    if free: return E
    b = E[0][1]; f = 1 - min(1, max(0, (abs(b) - 35) / 40)) ** 1; E = [(x * f, y, z * f) for x, y, z in E]; ok = lambda s: lay(w, [(x, y * s, z) for x, y, z in E])[:, 0].min() > gap
    if ok(1): return E
    lo, hi = 0, 1
    for _ in range(9):
        m = (lo + hi) / 2
        if ok(m): lo = m
        else: hi = m
    return [(x, y * lo, z) for x, y, z in E]
RIM = np.zeros((GN, GM), bool); RIM[-1] = RIM[:, 0] = RIM[:, -1] = True; RIM = RIM.ravel(); FAR = np.hypot(*(SK['hind'][0] - AT[ID['hindLA']])[:, :2].T) > .3
def behind(F, Hd): # how far the hind wing keeps behind the fore wing where they cover each other
    G = F.reshape(GN, GM, 3); n = np.cross(np.gradient(G, axis=0), np.gradient(G, axis=1)).reshape(-1, 3); n /= np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-9); n *= BACK; Q = Hd[FAR]; D = ((Q[:, None] - F[None]) ** 2).sum(-1); j = D.argmin(1); d = ((Q - F[j]) * n[j]).sum(1); ok = ~RIM[j] & (np.abs(d) < .8); return d[ok].min() if ok.any() else 1
_ = np.array([(0, 0, 0)] * 3); BACK = 1; F0 = lay('fore', _).reshape(GN, GM, 3); BACK = np.sign(np.cross(np.gradient(F0, axis=0), np.gradient(F0, axis=1))[8, 22, 2])
MEM = {}
def give(H0, m, free): return keep('hind', [(H0[0][0], H0[0][1] - m, H0[0][2]), (H0[1][0], H0[1][1] - m * .15, H0[1][2])], free=free)
def side(E, free): # E: fore A B C, hind A B of a left wing -> the fore wing kept to its side, and by how many degrees the hind wing has to give way
    k = (free, *(round(q, 2) for e in E for q in e))
    if k not in MEM:
        F = keep('fore', E[:3], .012 + .04 * min(1, max(0, (-E[0][1] - 30) / 40)), free); V = lay('fore', F); q = lambda m: behind(V, lay('hind', give(E[3:], m, free))); best = (-9, 0)
        for m in range(0, 49, 4):
            c = q(m); best = max(best, (c - m * .003, m))
            if c > .01: best = (c, next((n for n in range(max(0, m - 3), m) if q(n) > .01), m)); break
        MEM[k] = (F, best[1])
    return MEM[k]
def part(L, loop): # all pictures of a clip at once: the hind wing gives way in time and comes back softly
    top = 0
    for s, K in ((1, 'L'), (-1, 'R')):
        N = [f'fore{K}A', f'fore{K}B', f'fore{K}C', f'hind{K}A', f'hind{K}B']; E = [[(P[n][0], s * P[n][1], s * P[n][2]) for n in N] for P in L]; O = [P.get('over', (0,))[0] > .01 for P in L]; R = [side(e, o) for e, o in zip(E, O)]; m = np.array([r[1] for r in R], float); n = len(m); at = (lambda i: i % (n - 1)) if loop else (lambda i: min(max(i, 0), n - 1))
        m = np.array([max(m[at(i + k)] for k in range(-3, 4)) for i in range(n)]); w = np.array([1, 2, 3, 4, 3, 2, 1]) / 16; m = np.array([sum(w[k + 3] * m[at(i + k)] for k in range(-3, 4)) for i in range(n)]); top = max(top, m.max())
        for P, e, r, a, o in zip(L, E, R, m, O):
            for q, x in zip(N, list(r[0]) + give(e[3:], a, o)): P[q] = (x[0], s * x[1], s * x[2])
    return top
# ---- write
SH = np.array([0, -low, 0]); blob = bytearray(); views, accs = [], []; AT = AT + SH * (np.arange(len(B)) > 0)[:, None]
def put(A, ty, ct, target=None, mm=False):
    A = np.ascontiguousarray(A); blob.extend(b'\0' * (-len(blob) % 4)); v = {'buffer': 0, 'byteOffset': len(blob), 'byteLength': A.nbytes}
    if target: v['target'] = target
    views.append(v); blob.extend(A.tobytes()); a = {'bufferView': len(views) - 1, 'componentType': ct, 'count': len(A), 'type': ty}
    if mm: a['min'] = np.atleast_2d(A.T).min(1).tolist(); a['max'] = np.atleast_2d(A.T).max(1).tolist()
    accs.append(a); return len(accs) - 1
loc = np.array([AT[i] - (AT[PA[i]] if PA[i] >= 0 else 0) for i in range(len(B))]); nodes = []
for i, b in enumerate(B):
    q = {'name': b[0], 'translation': loc[i].tolist(), 'rotation': [0, 0, 0, 1]}; c = [j for j in range(len(B)) if PA[j] == i]
    if c: q['children'] = c
    nodes.append(q)
mp = []; F4 = np.float32; tris = 0
for m, v in parts.items():
    off = np.cumsum([0] + [len(q[0]) for q in v]); P, N, UV, J, T = (np.concatenate([q[k] for q in v]) for k in range(5)); I = np.concatenate([q[5] + o for q, o in zip(v, off)]).astype(np.uint32); tris += len(I)
    mp.append({'attributes': {'POSITION': put((P + SH).astype(F4), 'VEC3', 5126, 34962, True), 'NORMAL': put(N.astype(F4), 'VEC3', 5126, 34962), 'TEXCOORD_0': put(UV.astype(F4), 'VEC2', 5126, 34962), 'JOINTS_0': put(J.astype(np.uint16), 'VEC4', 5123, 34962), 'WEIGHTS_0': put(T.astype(F4), 'VEC4', 5126, 34962)}, 'indices': put(I.ravel(), 'SCALAR', 5125, 34963), 'material': m})
nodes.append({'name': 'moth', 'mesh': 0, 'skin': 0}); an = []
for name, (fn, d, lp) in CL.items():
    F = int(round(d * FPS)) + 1; ti = put((np.arange(F) / FPS).astype(F4), 'SCALAR', 5126, mm=True); R = np.zeros((F, len(B), 4)); R[..., 3] = 1; T = np.repeat(loc[None], F, 0); sm, ch = [], []
    L = [fn(f / FPS, d) for f in range(F)]; gave = part(L, lp)
    for f, P in enumerate(L):
        T[f, 1] += P.pop('at', (0, 0, 0)); P.pop('over', 0)
        for k, e in P.items(): R[f, ID[k]] = quat(e)
    sg = np.cumprod(np.where((R[1:] * R[:-1]).sum(-1) < 0, -1, 1), 0); R[1:] *= sg[..., None]; dq = 2 * np.degrees(np.arccos(np.clip((R[1:] * R[:-1]).sum(-1), -1, 1))); wg = [i for i, b in enumerate(B) if b[0][:4] in CH]; z = np.unravel_index(dq[:, wg].argmax(), dq[:, wg].shape); print(f'{name:11s} hind wing gives way {gave:4.1f} deg, quickest wing {dq[:, wg].max():.0f} deg a picture ({B[wg[z[1]]][0]} at {z[0] / FPS:.2f} s)')
    for k in range(len(B)):
        for path, A, ty in (('translation', T[:, k], 'VEC3'), ('rotation', R[:, k], 'VEC4')): sm.append({'input': ti, 'output': put(A.astype(F4), ty, 5126), 'interpolation': 'LINEAR'}); ch.append({'sampler': len(sm) - 1, 'target': {'node': k, 'path': path}})
    an.append({'name': name, 'samplers': sm, 'channels': ch})
ibm = np.repeat(np.eye(4)[None], len(B), 0); ibm[:, 3, :3] = -AT
g = {'asset': {'version': '2.0', 'generator': 'emberfall moth.py'}, 'scene': 0, 'scenes': [{'nodes': [0, len(B)]}], 'nodes': nodes, 'meshes': [{'name': 'moth', 'primitives': mp}], 'skins': [{'joints': list(range(len(B))), 'skeleton': 0, 'inverseBindMatrices': put(ibm.reshape(-1, 16).astype(F4), 'MAT4', 5126)}], 'animations': an, 'materials': [{'name': k, 'doubleSided': True, 'pbrMetallicRoughness': {'metallicFactor': 0}} for k in ('wing', 'fur')], 'bufferViews': views, 'accessors': accs}
blob.extend(b'\0' * (-len(blob) % 4)); g['buffers'] = [{'byteLength': len(blob)}]; js = json.dumps(g, separators=(',', ':')).encode(); js += b' ' * (-len(js) % 4); f = H + '/Export/chars_ue/moth.glb'
open(f, 'wb').write(struct.pack('<III', 0x46546C67, 2, 28 + len(js) + len(blob)) + struct.pack('<II', len(js), 0x4E4F534A) + js + struct.pack('<II', len(blob), 0x004E4942) + blob)
A = np.concatenate([q[0] for v in parts.values() for q in v]); print('triangles', tris, 'size', np.round(A.max(0) - A.min(0), 2), 'body at', round(Y0 - low, 2), 'clips', {k: v[1] for k, v in CL.items()}, f'{os.path.getsize(f) / 1e6:.2f} MB')

# ---- one of the small ones that fly with her: four fans, folded along the middle; the game makes it beat by squeezing the fold
P, U, I = [], [], []
for w in ('fore', 'hind'):
    E = np.array(W['wings'][w]['edge'])[np.linspace(0, 159, 12).round().astype(int)]; a = W['wings'][w]['at']
    for s in (1, -1):
        k = len(P); Q = np.concatenate([[[0, 0]], E]); P += [(s * x * .04, (y + (.1 if w == 'fore' else 0)) * .04, abs(x) * .03) for x, y in Q]; U += [((a[0] + x * PX) / S, (a[1] - y * PX) / S) for x, y in Q]; I += [(k, k + i + 1, k + i) if s > 0 else (k, k + i, k + i + 1) for i in range(1, 12)]
blob = bytearray(); views, accs = [], []; P = np.array(P, F4); g = {'asset': {'version': '2.0'}, 'scene': 0, 'scenes': [{'nodes': [0]}], 'nodes': [{'name': 'mothling', 'mesh': 0}], 'meshes': [{'name': 'mothling', 'primitives': [{'attributes': {'POSITION': put(P, 'VEC3', 5126, 34962, True), 'NORMAL': put(np.tile(np.array([0, 0, 1], F4), (len(P), 1)), 'VEC3', 5126, 34962), 'TEXCOORD_0': put(np.array(U, F4), 'VEC2', 5126, 34962)}, 'indices': put(np.array(I, np.uint32).ravel(), 'SCALAR', 5125, 34963), 'material': 0}]}], 'materials': [{'name': 'wing', 'doubleSided': True}], 'bufferViews': views, 'accessors': accs}
blob.extend(b'\0' * (-len(blob) % 4)); g['buffers'] = [{'byteLength': len(blob)}]; js = json.dumps(g, separators=(',', ':')).encode(); js += b' ' * (-len(js) % 4); open(H + '/Export/moth/mothling.glb', 'wb').write(struct.pack('<III', 0x46546C67, 2, 28 + len(js) + len(blob)) + struct.pack('<II', len(js), 0x4E4F534A) + js + struct.pack('<II', len(blob), 0x004E4942) + blob)
# ---- the fight, read by EmberData.cpp. cue: moments of the clip in which a blow lands (the flash comes .42 s before), r: distance, a: angle, m: share of dmg, ph: from this phase on
MOVES = [dict(k='sweep', cue=[1.12], win=[[.99, 1.3]], r=[0, 6], w=3, m=1.0, tr=.98), dict(k='rake', cue=[1.05, 1.56], win=[[.95, 1.22], [1.45, 1.74]], r=[0, 6.5], w=2.3, m=.78, tr=1.42), dict(k='dive', cue=[1.36], win=[[1.24, 1.62]], r=[4, 18], w=2.6, m=1.12, tr=1.0, cd=6, rest=1.0, knock=1),
         dict(k='dust', cue=[1.0, 1.6, 2.2], win=[], r=[2, 9], w=1.6, m=.36, tr=2.1, cd=13, rest=1.0), dict(k='dark', cue=[1.84], win=[], r=[0, 30], w=2.2, m=.95, tr=0, cd=28, ph=2, rest=1.3, knock=1)]
moth = dict(name='빛을 먹는 나방', char='moth', boss='moth', hp=7400, dmg=150, poise=240, souls=0, sight=90, radius=.72, scale=1.15, spd=dict(walk=3.2, run=7.5), loco=dict(idle='idle', walk='walk', run='walk'), weapon=[], hitSnd='hit_flesh', voice='', deathSnd='', step='', cd=[1.1, 2.2], reel=.26, bone=1, phases=[.55], moves=MOVES)
json.dump({'chars': {'moth': {'height': 3.14, 'clips': {k: {'d': v[1], **({'loop': 1} if v[2] else {})} for k, v in CL.items()}}}, 'enemies': {'moth': moth}}, open(H + '/Emberfall/Content/Emberfall/Data/moth.json', 'w', encoding='utf8'), ensure_ascii=False, indent=1)
