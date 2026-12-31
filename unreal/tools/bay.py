# the arcades of the cloister built anew, stone by stone: four sides, twelve bays, the piers and corners between them, after the measures of the scan (2026-12-31). The scan is only cut away there; the vaults stay.
#   P="<blender's python> unreal/tools/bay.py"; $P N & $P E & $P S & $P W & wait; $P join      -> Export/world/bay.glb (a mesh to a bay), Export/world/smooth/clois.glb without the old arcades (clois_uncut.bin: the whole one)
#   then ue.sh import_assets.py meshes bay clois, materials.py bay, place_bay.py put
import json, os, struct, shutil, sys, numpy as np
R = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'Export', 'world') + os.sep; OUT = []; Y0 = 28.9; ZC = 3.8 # springing; the middle of the wall in the drawing
# a side is drawn as if it ran along x with the garth towards +z, then laid on its line a -> b (browser metres x, z). Bay: middle, half width, lights, top of the arch, how far off the line, pattern. Buttress: from, to, how deep
SIDES = {
    'N': dict(a=(8.1, 4.051), b=(28.5, 3.096), door=(18.06, None), bays=[(3.9, 2.88, 8, 32.84, -.03, 'first'), (10.69, 2.12, 6, 32.84, .02, 'rose'), (16.98, 1.85, 6, 32.84, -.02, 'net')], but=[(7.27, 8.18, .98), (13.37, 14.67, 1.25)]),
    'E': dict(a=(28.34, 4.), b=(29.003, 22.3), door=(None, 13.), bays=[(2.35, 1.9, 6, 32.84, .02, 'pair'), (8.42, 1.9, 5, 32.84, .1, 'net'), (14.83, 1.92, 6, 32.84, .13, 'rose')], but=[(4.75, 6.02, 1.5), (10.95, 12.25, 1.6)]),
    'S': dict(a=(28.8, 22.122), b=(7.6, 22.828), door=(18.06, None), bays=[(3.65, 2.26, 8, 32.84, -.03, 'rose'), (10.54, 2.43, 8, 32.84, .06, 'pair'), (17.4, 2.26, 8, 32.84, .095, 'net')], but=[(6.38, 7.67, 1.45), (13.38, 14.78, 1.55)]),
    'W': dict(a=(7.497, 22.5), b=(8.265, 4.2), door=(None, 13.), bays=[(3.27, 2.08, 6, 32.84, .1, 'net'), (10.3, 2.62, 8, 32.84, .06, 'rose'), (16.2, 1.5, 4, 31.8, -.02, 'pair')], but=[(5.75, 7.05, 1.62), (13.12, 14.52, 2.0)])}
NEXT = {'N': ('W', 'E'), 'E': ('N', 'S'), 'S': ('E', 'W'), 'W': ('S', 'N')}; BLOCK = {('N', 1), ('S', 0), ('S', 1)} # inner corners with a small square buttress (the one beside the north walk has none)
RIBS = {('E', 1), ('E', 2), ('S', 1)}
def line(n): a, b = (np.array(SIDES[n][k], float) for k in 'ab'); u = (b - a) / np.linalg.norm(b - a); return a, u, np.array([-u[1], u[0]])
def meet(n, m): a, u, _ = line(n); c, v, _ = line(m); return float(np.linalg.solve(np.stack([u, -v], 1), c - a)[0]) # where the next side crosses, in metres along this one
def off(n, s): B = SIDES[n]['bays']; return np.interp(s, [b[0] for b in B], [b[4] for b in B])
def door(n): a, u, _ = line(n); x, z = SIDES[n]['door']; return float((x - a[0]) / u[0] if x else (z - a[1]) / u[1])
def lay(n, V): a, u, w = line(n); s = V[:, 0]; t = V[:, 2] - ZC + off(n, s); return np.stack([a[0] + s * u[0] + t * w[0], V[:, 1], a[1] + s * u[1] + t * w[1]], 1)
def bend(b): A, h = b[1], b[3] - Y0; return (h * h - A * A) / (2 * A) # how far the centres of the pointed arch lie beyond the middle
def arch_at(b, x, y): c = bend(b); r = b[1] + c; return np.where(y > Y0, np.minimum(r - np.hypot(x - (b[0] - c), y - Y0), r - np.hypot(x - (b[0] + c), y - Y0)), b[1] - np.abs(x - b[0])) # metres inside the arch
q = np.random.default_rng(5); COURSES = [24.75, 25.12, 25.5] # the same beds all round
while COURSES[-1] < 32.9: COURSES.append(COURSES[-1] + float(q.uniform(.34, .43)))
COURSES = [c for c in COURSES if c < 32.75] + [33.0]
me = sys.argv[1] if len(sys.argv) > 1 else ''; rng = np.random.default_rng({'N': 11, 'E': 12, 'S': 13, 'W': 14}.get(me, 1))
def h1(i, s):
    n = (i[..., 0] * 374761393 + i[..., 1] * 668265263 + i[..., 2] * 2147483647 + s * 1274126177) & 0xffffffff; n = ((n ^ (n >> 13)) * 1274126177) & 0xffffffff; return ((n ^ (n >> 16)) & 0xffff) / 65535. * 2 - 1
def ns(p, f, s=0): # smooth noise -1..1
    p = np.asarray(p, float) * f; i = np.floor(p).astype(np.int64); q = p - i; q = q * q * (3 - 2 * q); r = 0
    for a in (0, 1):
        for b in (0, 1):
            for c in (0, 1): r = r + h1(i + [a, b, c], s) * (q[..., 0] if a else 1 - q[..., 0]) * (q[..., 1] if b else 1 - q[..., 1]) * (q[..., 2] if c else 1 - q[..., 2])
    return r
def normals(V, F):
    n = np.zeros_like(V); c = np.cross(V[F[:, 1]] - V[F[:, 0]], V[F[:, 2]] - V[F[:, 0]])
    for k in range(3): np.add.at(n, F[:, k], c)
    return n / np.maximum(1e-12, np.linalg.norm(n, axis=1))[:, None]
def add(V, F, tint, open_, seed=0): OUT.append((V, F, np.stack([np.broadcast_to(tint, len(V)), np.broadcast_to(open_, len(V)), np.zeros(len(V))], 1)))
def ticks(a, b, r, cell):
    n = max(2, int(np.ceil((b - a - 2 * r) / cell))); return np.concatenate([a + r * np.array([0, .4]), np.linspace(a + r, b - r, n + 1), b - r * np.array([.4, 0])])
def stone(x0, x1, y0, y1, z0, z1, r=.02, cell=.075, warp=None, rough=1, tint=None, shape=None): # a dressed block with worn arrises
    lo, hi = np.array([x0, y0, z0], float), np.array([x1, y1, z1], float); r = min(r, (hi - lo).min() * .4); T = [ticks(lo[k], hi[k], r, cell) for k in range(3)]; n = [len(t) for t in T]; idx = {}; V = []; F = []; seed = int(rng.integers(1 << 20))
    for k in range(3):
        a, b = (k + 1) % 3, (k + 2) % 3
        for side in (0, 1):
            i, j = np.meshgrid(np.arange(n[a]), np.arange(n[b]), indexing='ij'); q = np.zeros(i.shape + (3,), int); q[..., a] = i; q[..., b] = j; q[..., k] = side * (n[k] - 1); I = q[..., 0] * n[1] * n[2] + q[..., 1] * n[2] + q[..., 2]; V.append(I.ravel()); f = np.stack([I[:-1, :-1], I[1:, :-1], I[1:, 1:], I[:-1, 1:]], -1).reshape(-1, 4); f = f if side else f[:, ::-1]; F.append(np.concatenate([f[:, [0, 1, 2]], f[:, [0, 2, 3]]]))
    U, inv = np.unique(np.concatenate(V), return_inverse=True); F = np.searchsorted(U, np.concatenate(F)); q = np.stack([U // (n[1] * n[2]), U // n[2] % n[1], U % n[2]], 1); p = np.stack([T[k][q[:, k]] for k in range(3)], 1)
    c = np.clip(p, lo + r, hi - r); d = p - c; L = np.linalg.norm(d, axis=1); N = d / np.maximum(L, 1e-9)[:, None]; edge = (np.abs(d) > r * .5).sum(1) >= 2; mid = np.minimum(p - lo, hi - p); w = np.sort(mid, 1)[:, 1] # way to the nearest arris
    P = c + N * r; P0 = P + [seed % 97, seed % 89, seed % 83]; P = P + N * ((.0045 * ns(P0, 5) + .003 * ns(P0, 14, 1) + .0014 * ns(P0, 38, 2)) * rough - .02 * rough * np.clip(ns(P0, 7, 3) - .42, 0, 1) * np.clip(1 - w / .05, 0, 1) - (.022 * rough * np.clip(ns(P0, 4, 5) - .5, 0, 1)))[:, None]
    if shape: P = shape(P, (p - lo) / (hi - lo))
    if warp: P = warp(P)
    if warp and getattr(warp, 'flip', False): F = F[:, ::-1]
    add(P, F, rng.random() if tint is None else tint, np.clip(.45 + w / .035 * .55, 0, 1))
def row(x0, x1, y0, y1, z0, z1, wide, g=.009, r=.016, **k): # a course of blocks
    x = x0; first = rng.uniform(.5, 1)
    while x < x1 - .02:
        w = rng.uniform(*wide) * first; first = 1; e = x + w
        if x1 - e < wide[0] * .55: e = x1
        o = rng.normal(0, .003, 2); stone(x + g / 2, e - g / 2, y0 + g / 2, y1 - g / 2, z0 + o[0], z1 + o[1], r, **k); x = e
def core(x0, x1, y0, y1, z0, z1): stone(x0, x1, y0, y1, z0, z1, .005, .25, rough=.6, tint=1.) # mortar behind the joints
def plate(f, x0, x1, y0, y1, cell, prof, zc, joints=None, tint=.5):
    X, Y = np.meshgrid(np.arange(x0, x1 + cell, cell), np.arange(y0, y1 + cell, cell), indexing='ij'); D = f(X, Y); ok = D > 0; far = np.unravel_index(np.argmax(np.where(D < 5, D, 0)), D.shape); todo = [far]; own = np.zeros_like(ok); own[far] = True
    while todo: # no crumbs hanging in the air
        i, j = todo.pop()
        for a, b in ((i + 1, j), (i - 1, j), (i, j + 1), (i, j - 1)):
            if 0 <= a < ok.shape[0] and 0 <= b < ok.shape[1] and ok[a, b] and not own[a, b]: own[a, b] = True; todo.append((a, b))
    ok = own; nx, ny = X.shape; q = ok[:-1, :-1] | ok[1:, :-1] | ok[1:, 1:] | ok[:-1, 1:]; I = np.arange(nx * ny).reshape(nx, ny); Q = np.stack([I[:-1, :-1], I[1:, :-1], I[1:, 1:], I[:-1, 1:]], -1)[q]
    u, inv = np.unique(Q, return_inverse=True); Q = inv.reshape(Q.shape); x, y = X.ravel()[u].copy(), Y.ravel()[u].copy(); out = D.ravel()[u] <= 0; e = 1e-3
    for _ in range(5): # the outermost points go to the very edge
        a, b = x[out], y[out]; d = f(a, b); gx, gy = (f(a + e, b) - f(a - e, b)) / (2 * e), (f(a, b + e) - f(a, b - e)) / (2 * e); l = np.maximum(gx * gx + gy * gy, .25); x[out] = a - np.clip(d * gx / l, -cell, cell); y[out] = b - np.clip(d * gy / l, -cell, cell)
    d = np.maximum(f(x, y), 0); d[out] = 0; E = np.concatenate([Q[:, [0, 1]], Q[:, [1, 2]], Q[:, [2, 3]], Q[:, [3, 0]]]); key = E[:, 0] * len(u) + E[:, 1]; rev = E[:, 1] * len(u) + E[:, 0]; E = E[~np.isin(key, rev)]; m = len(u); V = []; Fs = []; col = []
    for s in (1, -1):
        h, tn, opn = prof(x, y, d, s); p = np.stack([x, y, 0 * x], 1); h = h + (.003 * ns(p + 31 * s, 6) + .0022 * ns(p + 31 * s, 17, 1) + .001 * ns(p, 45, 2)) - .012 * np.clip(ns(p + 7 * s, 8, 4) - .45, 0, 1); V.append(np.stack([x, y, zc + s * h], 1)); t = np.concatenate([Q[:, [0, 1, 2]], Q[:, [0, 2, 3]]]); Fs.append((t if s > 0 else t[:, ::-1]) + (0 if s > 0 else m)); col.append((tn, opn))
    for k in range(3): # the narrow side
        a, b = k / 3, (k + 1) / 3; P = lambda i, t: V[0][i] * (1 - t) + V[1][i] * t; n = len(E); v = np.concatenate([P(E[:, 0], a), P(E[:, 1], a), P(E[:, 1], b), P(E[:, 0], b)]); i = np.arange(n); fc = np.concatenate([np.stack([i + n, i, i + 3 * n], 1), np.stack([i + n, i + 3 * n, i + 2 * n], 1)]); add(v, fc, np.tile(col[0][0][E[:, 0]], 4), .8)
    add(np.concatenate(V), np.concatenate(Fs), np.concatenate([col[0][0], col[1][0]]), np.concatenate([col[0][1], col[1][1]]))
sm = lambda a, b, v: (lambda t: t * t * (3 - 2 * t))(np.clip((v - a) / (b - a), 0, 1))
def arch_in(x, y): return arch_at(BAY, x, y)
def holes(kind):
    H = []; ring = []; k_ = P / .72
    for k in range(LI): x = XC - A0 + P * (k + .5); H.extend([(x - .115 * k_, 28.47, .152 * k_), (x + .115 * k_, 28.47, .152 * k_), (x, 28.47 + .17 * k_, .135 * k_), ('box', x, 28.2, .262 * k_, 28.44)])
    def foil(x, y, R, n=4, t=0.):
        s = {4: (.5, .47), 6: (.6, .35), 8: (.68, .29), 3: (.5, .47)}[n]; ring.append((x, y, R)); a = np.arange(n) / n * 2 * np.pi + t; H.extend((x + s[0] * R * np.cos(b), y + s[0] * R * np.sin(b), s[1] * R) for b in a); H.append((x, y, {8: .62, 6: .5}.get(n, .42) * R))
    def wheel(x, y, R): # a rose: a flower in the middle, eight round it
        ring.append((x, y, R)); foil(x, y, R * .36, 6); [H.append((x + .7 * R * np.cos(b), y + .7 * R * np.sin(b), .205 * R)) for b in np.arange(8) / 8 * 2 * np.pi + np.pi / 8]
    for k in range(1, LI): foil(XC - A0 + P * k, 28.47 + .53 * k_, .155 * k_)
    if kind == 'first': # the bay of the trial, drawn by hand
        for x in (-2., -.667, .667, 2.): foil(XC + x, 29.68, .43)
        for x in (-1.333, 0, 1.333): foil(XC + x, 29.7, .135, 3, np.pi / 2)
        for x in (-.98, .98): foil(XC + x, 30.72, .76)
        foil(XC, 30.27, .17, 3, -np.pi / 2); foil(XC, 31.85, .6, 8, np.pi / 8)
        for x in (-.93, .93): foil(XC + x, 31.78, .165, 3, np.pi / 2)
        return H, ring
    X, Y = np.meshgrid(np.arange(XC, XC + A0, .02), np.arange(28.6, TOP, .02), indexing='ij'); base = np.minimum(arch_in(X, Y) - .17, Y - (28.47 + .72 * k_)); C = []; top = {'rose': .42 * A0, 'net': .24 * A0 + .02, 'pair': .33 * A0}[kind]
    for n in range(40): # ever the largest circle that still finds room, left and right alike
        D = base.copy()
        for x, y, r in C: D = np.minimum(D, np.hypot(X - x, Y - y) - r - .075)
        axis = np.zeros_like(D) + 9.; axis[1:] = X[1:] - XC - .038; cap = {'rose': top if n == 0 else .2 * A0, 'net': top, 'pair': top if n < 2 else .19 * A0}[kind]; D = np.minimum(np.minimum(D, axis), cap)
        if n == 0 and kind != 'net': D[1 if kind == 'rose' else 0:] = np.where(True, -9, 0) if kind == 'rose' else D[0:]
        if kind == 'pair' and n == 0: D[0] = -9
        score = D + (.004 * (Y - 29) if kind != 'net' else -.05 * (Y - 29)) - .002 * (X - XC); score = np.where(D < .1, -9, score); i = np.unravel_index(np.argmax(score), D.shape)
        if D[i] < .1: break
        x, y, r = float(X[i]), float(Y[i]), float(D[i]); both = [x] if i[0] == 0 else [x, 2 * XC - x]
        for v in both:
            C.append((v, y, r))
            if r > .62: wheel(v, y, r)
            else: foil(v, y, r, 8 if r > .5 else 6 if r > .4 and kind != 'net' else 4 if r > .19 else 3, {8: np.pi / 8, 3: np.pi / 2}.get(8 if r > .5 else 4 if r > .19 else 3, 0) if r <= .19 or r > .5 else 0)
    return H, ring
def f_tr(x, y): # > 0: stone
    g = np.full(np.shape(x), 9.)
    for h in H: g = np.minimum(g, np.hypot(x - h[0], y - h[1]) - h[2]) if h[0] != 'box' else np.minimum(g, np.maximum(np.maximum(np.abs(x - h[1]) - h[3], y - h[4]), h[2] - .5 - y))
    p = np.stack([x, y, 0 * x], -1); hurt = np.full(np.shape(x), 9.)
    for a, b, r in HURT: hurt = np.minimum(hurt, np.hypot(x - a, y - b) - r) # what the centuries broke out
    return np.minimum(np.minimum(np.minimum(g, hurt + .06 * ns(p, 9, 7)), arch_in(x, y) + .09), y - 28.3)
def f_wall(x, y): return np.minimum(np.minimum(-arch_in(x, y) - .1, y - 28.3), np.minimum(np.minimum(x - W0, W1 - x), 33.05 - y))
def pr_tracery(x, y, d, s): # fillet, hollow chamfer, flat; a raised ring round every foil
    h = .045 + .018 * sm(.0, .012, d) + .062 * sm(.012, .062, d) ** 1.6
    for a, b, r in RING: h = h + (.02 if r > .3 else .01) * np.clip(1 - np.abs(np.hypot(x - a, y - b) - r - (.035 if r > .3 else .02)) / (.032 if r > .3 else .02), 0, 1) ** .6
    e = x - XC; j = np.minimum(np.minimum(np.abs(y - 29.33), np.abs(y - 30.1)), np.abs(y - 31.28)); q = A0 * .463; j = np.minimum(j, np.where(y > 30.1, np.abs(e), np.where(y > 29.33, np.minimum(np.abs(np.abs(e) - q), np.abs(e)), np.abs((e + A0) / P - np.round((e + A0) / P)) * P))) # where one stone meets the next
    t = np.where(y > 31.28, .3, np.where(y > 30.1, .55, np.where(y > 29.33, .42, .7))) + .23 * np.sign(e) * np.where(y > 30.1, 1, -.4); return h - .007 * np.clip(1 - j / .009, 0, 1), t, np.clip(.55 + d / .03 * .45, 0, 1) * np.where(j < .009, .6, 1)
def pr_wall(x, y, d, s):
    i = np.clip(np.searchsorted(CY, y) - 1, 0, len(CY) - 1); lo = np.array(CY + [99])[i]; hi = np.array(CY + [99])[i + 1]; J = np.array(CJ)[i]; k = np.clip((J <= x[:, None]).sum(1) - 1, 0, 13); a = J[np.arange(len(x)), k]; b = J[np.arange(len(x)), k + 1]; j = np.minimum(np.minimum(y - lo, hi - y), np.minimum(x - a, b - x)); w = np.clip(j / .017, 0, 1); return (.29 if s > 0 else .3) + CO[i, k] * w - .016 * (1 - w) ** 2, np.where(w < .25, 1., CT[i, k]), np.clip(.45 + j / .03 * .55, 0, 1)
def turned(x, z, prof, tint, seed, n=44):
    a = np.arange(n) / n * 2 * np.pi; V = []; y, r, lob = np.array(prof).T; lb = np.abs(np.cos(2 * a)) # round four rolls
    q = r[:, None] * (1 - lob[:, None] * .3 * (1 - lb[None]) ** 1.3); P = np.stack([x + q * np.cos(a), np.repeat(y[:, None], n, 1), z + q * np.sin(a)], -1); s = P + seed * 3.7; o = (.0025 * ns(s, 7) + .0016 * ns(s, 22, 1) - .016 * np.clip(ns(s, 6, 4) - .45, 0, 1))[..., None]; P = P + o * np.stack([np.cos(a), 0 * a, np.sin(a)], -1)[None]; I = np.arange(len(y) * n).reshape(len(y), n); J = np.roll(I, -1, 1); f = np.stack([I[:-1], I[1:], J[1:], J[:-1]], -1).reshape(-1, 4)
    top = np.stack([I[-1, 1:-1], np.full(n - 2, I[-1, 0]), I[-1, 2:]], 1)[:, [1, 2, 0]]; bot = np.stack([np.full(n - 2, I[0, 0]), I[0, 1:-1], I[0, 2:]], 1); add(P.reshape(-1, 3), np.concatenate([f[:, [0, 1, 2]], f[:, [0, 2, 3]], top, bot]), tint, .95)
def seg(y0, y1, r, lob=1.): e = np.concatenate([[0, .004, .012], np.linspace(.03, y1 - y0 - .03, max(2, int((y1 - y0) / .08))), [y1 - y0 - .012, y1 - y0 - .004, y1 - y0]]); return [(y0 + v, r - .012 * (1 - min(1, v / .012, (y1 - y0 - v) / .012)) ** 2, lob) for v in e]
def roll(y0, y1, r0, r1, bulge, k=7, lob=0.): t = np.linspace(0, 1, k); return [(y0 + (y1 - y0) * v, r0 + (r1 - r0) * v + bulge * np.sin(np.pi * v), lob) for v in t]
def way(side, v0): # u: metres along the edge of the opening from the foot of the jamb
    J = Y0 - 26.02; full = np.arccos(C0 / RR)
    def w(p):
        u, v, z = p[:, 0], p[:, 1], p[:, 2]; t = np.clip((u - J) / RR, 0, None) * np.arccos(np.clip(C0 / (RR + v), 0, 1)) / full; x = np.where(u < J, A0 + v, -C0 + (RR + v) * np.cos(t)); y = np.where(u < J, 26.02 + u, Y0 + (RR + v) * np.sin(t)); return np.stack([XC + side * x, y, z], 1)
    w.flip = side > 0; return w, J, J + RR * full
def load(p): # the triangles of a glb
    d=open(p,'rb').read();L=struct.unpack('<I',d[12:16])[0];j=json.loads(d[20:20+L]);of=28+L;A,B=j['accessors'],j['bufferViews'];T=[]
    def rd(i,k):
        a=A[i];v=B[a['bufferView']];dt={5126:'<f4',5123:'<u2',5122:'<i2',5125:'<u4'}[a['componentType']];w=k*np.dtype(dt).itemsize;o=of+v.get('byteOffset',0)+a.get('byteOffset',0);st=v.get('byteStride') or w
        b=np.frombuffer(d,np.uint8);x=b[o+np.arange(a['count'])[:,None]*st+np.arange(w)].copy().view(dt).astype(float).reshape(-1,k);return x/{'<f4':1,'<u2':65535,'<i2':32767}[dt] if a.get('normalized') else x
    for q in j['nodes']:
        if 'mesh' not in q: continue
        for p in j['meshes'][q['mesh']]['primitives']:
            v=rd(p['attributes']['POSITION'],3)*np.array(q.get('scale',[1,1,1]))+np.array(q.get('translation',[0,0,0]));T.append(v[rd(p['indices'],1).astype(int).reshape(-1,3)])
    return np.concatenate(T)
def reach(p, b): # how far from the wall the vault of the scan is met at this height, square to the wall
    global VAULT
    if 'VAULT' not in globals():
        a, u, w = line(me); T = load(R + 'smooth/clois_uncut.bin'); s = (T[..., 0] - a[0]) * u[0] + (T[..., 2] - a[1]) * u[1]; t = (T[..., 0] - a[0]) * w[0] + (T[..., 2] - a[1]) * w[1] - off(me, s); k = (t.mean(1) < -.4) & (t.mean(1) > -2.6) & (T[..., 1].max(1) > 29); s, t, y = s[k], t[k], T[k][..., 1]; m = [q.mean(1) for q in (s, t, y)]; gone = np.zeros(len(s), bool)
        for q in SIDES[me]['bays']: gone |= (arch_at(q, m[0], m[2]) > -.05) & (m[2] < 33) & (m[1] > -.95)
        VAULT = s[~gone], y[~gone], t[~gone]
    s, y, t = VAULT; e = [(s[:, (i + 1) % 3] - s[:, i]) * (p[1] - y[:, i]) - (y[:, (i + 1) % 3] - y[:, i]) * (p[0] - s[:, i]) for i in range(3)]; A = sum(e); k = ((e[0] >= 0) & (e[1] >= 0) & (e[2] >= 0) | (e[0] <= 0) & (e[1] <= 0) & (e[2] <= 0)) & (np.abs(A) > 1e-9)
    return float(((-(e[1] * t[:, 0] + e[2] * t[:, 1] + e[0] * t[:, 2]) / np.where(A == 0, 1, A))[k] - .3).min()) if k.any() else 9.
PARTS = []
def done(name): # what was made since the last call becomes a mesh of its own
    V = np.concatenate([o[0] for o in OUT]); n = np.cumsum([0] + [len(o[0]) for o in OUT]); F = np.concatenate([o[1] + b for o, b in zip(OUT, n)]); C = np.concatenate([o[2] for o in OUT]); V = lay(me, V); N = normals(V, F); bad = np.linalg.norm(np.cross(V[F[:, 1]] - V[F[:, 0]], V[F[:, 2]] - V[F[:, 0]]), axis=1) < 1e-10; F = F[~bad]; PARTS.append((name, V, N, C, F)); print('BAY', name, len(F), 'triangles', V.min(0).round(2), V.max(0).round(2), 'pieces', len(OUT), flush=True); OUT.clear()
def shafts(xs, z): # clustered on the walk side, from the floor to the vault
    for x in xs:
        t = float(rng.random()); stone(x - .19, x + .19, 24.95, 25.5, z - .19, z + .3, .03); turned(x, z, roll(25.5, 25.57, .17, .17, .02) + roll(25.58, 25.64, .15, .14, .014, 7), t, x)
        for a, b in ((25.64, 26.5), (26.5, 27.4), (27.4, 28.2)): turned(x, z, seg(a, b, .13, 0.), float(rng.random()), x + a)
        turned(x, z, roll(28.2, 28.24, .135, .135, .016, 7) + [(28.24 + .26 * v, .13 + .08 * v ** 2.2, 0) for v in np.linspace(0, 1, 10)], t, x + 9)
def beds(): return list(enumerate(zip(COURSES, COURSES[1:])))
if me in SIDES:
    S = SIDES[me]; B = S['bays']; L, RI = meet(me, NEXT[me][0]), meet(me, NEXT[me][1]); DO = door(me); odd = me in 'EW'; print(me, 'corners', round(L, 2), round(RI, 2), 'door', round(DO, 2))
    for i, BAY in enumerate(B):
        XC, A0, LI, TOP, _, kind = BAY; C0 = bend(BAY); RR = A0 + C0; P = 2 * A0 / LI; HURT = [(XC - .58, 31.2, .13), (XC + 2.05, 29.32, .1), (XC + .35, 31.5, .11)] if kind == 'first' else [(XC + rng.uniform(-.7, .7) * A0, rng.uniform(29.2, TOP - .9), rng.uniform(.07, .15)) for _ in range(3)]; H, RING = holes(kind)
        W0 = max(XC - A0 - .62, L + .2) if i == 0 else XC - A0 - .62; W1 = min(XC + A0 + .62, RI - .2) if i == 2 else XC + A0 + .62
        CY = [28.3]
        while CY[-1] < 33.: CY.append(CY[-1] + float(rng.uniform(.3, .42)))
        CJ = [np.cumsum(np.concatenate([[W0 - .3 + rng.uniform(-.3, .2)], rng.uniform(.5, .95, 14)])) for _ in CY]; CT = rng.random((len(CY), 15)) * .97; CO = rng.normal(0, .004, (len(CY), 15))
        plate(f_tr, XC - A0 - .12, XC + A0 + .12, 28.28, TOP + .15, .017, pr_tracery, ZC); plate(f_wall, W0 - .02, W1 + .02, 28.28, 33.07, .019, pr_wall, ZC)
        for side in (-1, 1): # two orders and a hood, voussoir by voussoir, down the jambs as well
            for v0, v1, z0, z1, r, n, m in ((.03, .24, 3.44, 4.2, .02, 9, 7), (-.085, .045, 3.56, 4.05, .045, 11, 8), (.23, .33, 4.0, 4.29, .035, 0, 6), (.16, .42, 3.2, 3.52, .045, 8, 6)):
                w, J, E_ = way(side, v0); Q = list(np.linspace(0, J, 8)) if n else [J]; Q += list(np.linspace(J, E_, n + 3 if n else 9))[1:]
                for a, b in zip(Q, Q[1:]): g = .003; stone(a + (g if a else 0), b - (g if b < E_ else -.004), v0, v1, z0 + rng.normal(0, .002), z1 + rng.normal(0, .002), r, .055, warp=w)
            w, J, E_ = way(side, 0.); stone(-.01, E_ + .004, -.062, .22, 3.6, 4.0, .004, .09, warp=w, rough=.4, tint=1.) # mortar behind the joints
        if (me, i) in RIBS: # a rib under the vault: from the garth one looked past the edge of the vault onto the roof
            for side in (-1, 1): # every stone reaches as far as the vault and no further
                w, J, E_ = way(side, 0.); Q = np.linspace(J + (E_ - J) * .3, E_, 15); deep = []
                for a, b in zip(Q, Q[1:]): h = [reach(w(np.array([[u, v, 3.5]]))[0], BAY) for u in (a, (a + b) / 2, b) for v in (.02, .12)]; h = [v for v in h if v < 1.9]; deep.append(max(h) + .06 if h else 0.)
                deep = [d or max(deep[max(0, k - 1):k] or [0.]) if k > 10 else d for k, d in enumerate(deep)]; print('RIB', me, i, side, np.round(deep, 2))
                for a, b, d in zip(Q, Q[1:], deep):
                    if d > .25: stone(a + .003, b - (.003 if b < E_ else -.004), .0, .26, 3.5 - d, 3.3, .02, .08, warp=w)
        for k in range(LI + 1): # colonnettes: four lobes in section, moulded foot and head
            x = XC - A0 + P * k; x = min(max(x, XC - A0 + .05), XC + A0 - .05); z = ZC; s = k + 9 + 20 * i; t = float(rng.random()) * .97; d = abs(x - DO); foot = 28.01 - .35 * d * d if d < 1.5 else 26. # over the passages they stand on its arch
            c = [26.275, 26.95 + rng.uniform(-.1, .1), 27.55 + rng.uniform(-.1, .1), 27.98]
            if foot > 26.: c = [foot] + [v for v in c if v > foot + .12]
            else: stone(x - .165, x + .165, 26.0, 26.12, z - .165, z + .165, .014, .05); turned(x, z, roll(26.12, 26.185, .15, .15, .022) + roll(26.19, 26.225, .138, .128, -.012, 7) + roll(26.23, 26.275, .125, .118, .016, 7), t, s)
            for a, b in zip(c, c[1:]): turned(x + rng.normal(0, .0015), z + rng.normal(0, .0015), seg(a, b, .118), float(rng.random()) * .97, s + a)
            f = min(1, P / .68); turned(x, z, roll(27.98, 28.015, .122, .122, .016, 7), t, s + 50); turned(x, z, [(28.012 + .15 * v, .112 + .075 * f * v ** 2.4, 1 - v) for v in np.linspace(0, 1, 12)], t, s + 60); turned(x, z, roll(28.16, 28.2, .185 * f, .19 * f, .012, 7), t, s + 70); stone(x - .2 * f, x + .2 * f, 28.2, 28.31, z - .2, z + .2, .018, .05, tint=t)
        a, b = XC - A0 - .215, XC + A0 + .215; runs = [(a, b)] if not a - 1 < DO < b + 1 else [(a, DO - 1.16), (DO + 1.16, b)] # the low wall, open where the passages go through
        for a, b in runs:
            if b - a < .12: continue
            core(a + .05, b - .05, 24.75, 25.98, 3.12, 4.08); row(a, b, 24.75, 25.3, 3.0, 4.3, (.6, 1.05), r=.03); row(a, b, 25.3, 25.58, 3.18, 4.14, (.45, .9)); row(a, b, 25.58, 25.85, 3.18, 4.14, (.45, .9)); row(a, b, 25.85, 26.02, 3.08, 4.25, (.7, 1.2), r=.045)
        done(f'{me}{i}')
    for i, (b0, b1, deep) in enumerate(S['but']): # the piers between the bays with their buttresses
        l, r = B[i], B[i + 1]; a, b = l[0] + l[1] + .22, r[0] - r[1] - .22; far = ZC + deep; m = (a + b) / 2
        core(a - .05, b + .05, 24.75, 32.95, 3.5, 4.05); core(b0 + .1, b1 - .1, 24.75, 33.2, 3.9, far - .08); core(a - .25, b + .25, 24.75, 28.5, 3.02, 3.6)
        for n, (y, e) in beds():
            low = y < 25.5; g = .1 if low else 0.; w = b1 - b0 + 2 * g; o = .13 if n % 2 else -.13
            if b0 + .12 > a + .05: row(a, b0 + .12, y, e, 3.46, 4.12 + g, (.5, .8))
            if b > b1 - .12 + .05: row(b1 - .12, b, y, e, 3.46, 4.12 + g, (.5, .8))
            z = [3.98, far + g] if deep < 1.2 else [3.98, 3.98 + (deep - .18) * (.62 if n % 2 else .4), far + g]
            for q0, q1 in zip(z, z[1:]):
                cut = [b0 - g, b0 - g + w * (.5 + o), b1 + g] if (n + (q0 > 3.98)) % 2 or w > 1.2 else [b0 - g, b1 + g]
                for u, v in zip(cut, cut[1:]): stone(u + .0045, v - .0045, y + .0045, e - .0045, q0 + .0045, q1 - .0045 + (rng.normal(0, .003) if q1 == z[-1] else 0), .02)
            if e < 28.7: row(a - .34, b + .34, y, min(e, 28.55), 2.94 - g * .5, 3.55, (.6, .9))
        for y, e, p in ((25.5, 25.6, .12), (28.86, 29.02, .09)):
            row(a - .02, b0, y, e, 3.46, 4.12 + p, (.6, .8), r=.04); row(b1, b + .02, y, e, 3.46, 4.12 + p, (.6, .8), r=.04); row(b0 - p, b1 + p, y, e, 3.98, far + p, (.6, .8), r=.045)
        row(a - .4, b + .4, 28.5, 28.72, 2.78, 3.56, (.75, .9), r=.05); h = (b - a) * .4; shafts((m - h, m, m + h), 2.9)
        row(b0 - .06, b1 + .06, 33.0, 33.28, 4.4, far + .08, (.5, .8), r=.05); row(b0 - .14, b1 + .14, 33.28, 33.66, 4.5, far + .17, (.55, .95), r=.06); done(f'{me}p{i}')
    for right in (0, 1): # half of either corner: the beds of the two sides run through in turn
        c = RI if right else L; b = B[2] if right else B[0]; sg = -1 if right else 1; jamb = b[0] - sg * (b[1] + .22)
        def span(p, q, *k, **kw): x0, x1 = sorted((p, q)); return row(x0, x1, *k, **kw) if x1 - x0 > .04 else None
        core(*sorted((c - sg * .2, jamb + sg * .05)), 24.75, 32.95, 3.52, 4.05); core(*sorted((c - sg * .75, jamb + sg * .25)), 24.75, 28.5, 3.02, 3.6)
        for n, (y, e) in beds():
            thru = (n % 2 == 1) == odd; g = .1 if y < 25.5 else 0.
            span(c - sg * .34 if thru else c + sg * (.32 + g), jamb, y, e, 3.46, 4.12 + g, (.5, .85))
            if e < 28.7: span(c - sg * .86 if thru else c - sg * .25, jamb + sg * .34, y, min(e, 28.55), 2.94 - g * .5, 3.55, (.6, .9))
            if (me, right) in BLOCK: x0, x1 = sorted((c + sg * .3, c + sg * (1.0 + g))); m = x0 + (x1 - x0) * (.62 if n % 2 else .4); [stone(u + .004, v - .004, y + .0045, e - .0045, 4.02, 4.8 + g, .02) for u, v in ((x0, m), (m, x1))]
        for y, e, p in ((25.5, 25.6, .12), (28.86, 29.02, .09)):
            span(c + sg * .3, jamb, y, e, 3.46, 4.12 + p, (.6, .8), r=.04)
            if (me, right) in BLOCK: x0, x1 = sorted((c + sg * .3, c + sg * (1.0 + p))); stone(x0, x1, y, e, 4.0, 4.8 + p, .045)
        span(c - sg * (1.02 if not odd else .24), jamb + sg * .4, 28.5, 28.72, 2.78, 3.56, (.75, .9), r=.05); shafts((c + sg * .05,) if odd else (c + sg * .05, c - sg * .88), 2.9)
        if (me, right) in BLOCK: x0, x1 = sorted((c + sg * .3, c + sg * 1.1)); stone(x0, x1, 33.0, 33.28, 4.4, 4.9, .05); x0, x1 = sorted((c + sg * .3, c + sg * 1.18)); stone(x0, x1, 33.28, 33.66, 4.5, 4.98, .06)
    e = (.7, .87) if odd else (-.3, -.35) # the cornice, all along
    row(L + e[0], RI - e[0], 33.0, 33.28, 3.5, 4.5, (.5, .8), r=.05); row(L + e[1], RI - e[1], 33.28, 33.66, 3.45, 4.67, (.55, .95), r=.06); done(f'{me}c')
    np.savez(R + f'bay_{me}.npz', **{f'{n}_{k}': v for n, *q in PARTS for k, v in zip('VNCF', q)}); sys.exit()
# ---- what stops feet and blades there: plain boxes round the piers, corners and low walls (they stand out further than the scan did) -> Export/bay_col.glb
def solids(): # side, from, to, off the line from, to, bottom, top
    for m in SIDES:
        S = SIDES[m]; B = S['bays']; L, RI, DO = meet(m, NEXT[m][0]), meet(m, NEXT[m][1]), door(m)
        for b in B:
            a, e = b[0] - b[1] - .3, b[0] + b[1] + .3
            for u, v in ([(a, e)] if not a - 1 < DO < e + 1 else [(a, DO - 1.16), (DO + 1.16, e)]):
                if v - u > .05: yield m, u, v, -.8, .5, 24.6, 26.02
        for i, (b0, b1, deep) in enumerate(S['but']): a, e = B[i][0] + B[i][1] - .12, B[i + 1][0] - B[i + 1][1] + .12; yield m, a, e, -1.0, .36, 24.6, 33.; yield m, b0, b1, .3, deep + .03, 24.6, 33.
        yield m, L - .9, B[0][0] - B[0][1] + .12, -1.0, .36, 24.6, 33.; yield m, B[2][0] + B[2][1] - .12, RI + .9, -1.0, .36, 24.6, 33.
        for r, c, sg in ((0, L, 1), (1, RI, -1)):
            if (m, r) in BLOCK: u, v = sorted((c + sg * .3, c + sg * 1.05)); yield m, u, v, .2, 1.05, 24.6, 33.
def write_solids():
    V, F = [], []; Q = [(0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3)]
    for m, s0, s1, t0, t1, y0, y1 in solids():
        c = lay(m, np.array([[x, y, z + ZC] for x in (s0, s1) for y in (y0, y1) for z in (t0, t1)]))
        for q in Q: k = len(V) * 4; V.append(c[list(q)]); F += [(k, k + 1, k + 2), (k, k + 2, k + 3)]
    V = np.concatenate(V).astype('<f4'); F = np.array(F, '<u4'); N = np.zeros_like(V); n = np.cross(V[F[:, 1]] - V[F[:, 0]], V[F[:, 2]] - V[F[:, 0]]); n /= np.linalg.norm(n, axis=1)[:, None]
    for k in range(3): N[F[:, k]] = n
    bl = [V.tobytes(), N.astype('<f4').tobytes(), F.tobytes()]; o = np.cumsum([0] + [len(b) for b in bl]); g = {'asset': {'version': '2.0'}, 'scene': 0, 'scenes': [{'nodes': [0]}], 'nodes': [{'mesh': 0, 'name': 'bay_col'}], 'meshes': [{'name': 'bay_col', 'primitives': [{'attributes': {'POSITION': 0, 'NORMAL': 1}, 'indices': 2}]}], 'buffers': [{'byteLength': int(o[-1])}], 'bufferViews': [{'buffer': 0, 'byteOffset': int(o[i]), 'byteLength': len(b)} for i, b in enumerate(bl)],
        'accessors': [{'bufferView': 0, 'componentType': 5126, 'count': len(V), 'type': 'VEC3', 'min': V.min(0).tolist(), 'max': V.max(0).tolist()}, {'bufferView': 1, 'componentType': 5126, 'count': len(V), 'type': 'VEC3'}, {'bufferView': 2, 'componentType': 5125, 'count': int(F.size), 'type': 'SCALAR'}]}
    s = json.dumps(g).encode(); s += b' ' * (-len(s) % 4); b = b''.join(bl); open(os.path.join(R, '..', 'bay_col.glb'), 'wb').write(struct.pack('<4sII', b'glTF', 2, 28 + len(s) + len(b)) + struct.pack('<I4s', len(s), b'JSON') + s + struct.pack('<I4s', len(b), b'BIN\0') + b); print('SOLID', len(F), 'triangles')
write_solids()
if me == 'solid': sys.exit()
# ---- the file
parts = []
for m in SIDES: z = np.load(R + f'bay_{m}.npz'); parts += [(n, *(z[f'{n}_{k}'] for k in 'VNCF')) for n in sorted({k.split('_')[0] for k in z.files})]
G = {'asset': {'version': '2.0'}, 'scene': 0, 'scenes': [{'nodes': list(range(len(parts)))}], 'nodes': [], 'meshes': [], 'materials': [{'name': 'bay'}], 'bufferViews': [], 'accessors': []}; blobs = []; at_ = 0; total = 0
for i, (n, V, N, C, F) in enumerate(parts):
    o0 = V.mean(0).round(2); v = (V - o0).astype('<f4'); c4 = np.concatenate([np.clip(C, 0, 1), np.ones((len(C), 1))], 1); G['nodes'].append({'mesh': i, 'name': f'bay_{n}', 'translation': o0.tolist()}); G['meshes'].append({'name': f'bay_{n}', 'primitives': [{'attributes': {'POSITION': 4 * i, 'NORMAL': 4 * i + 1, 'COLOR_0': 4 * i + 2}, 'indices': 4 * i + 3, 'material': 0}]}); total += len(F)
    for b, ct, cnt, ty in ((v.tobytes(), 5126, len(V), 'VEC3'), (N.astype('<f4').tobytes(), 5126, len(V), 'VEC3'), ((c4 * 65535).round().astype('<u2').tobytes(), 5123, len(V), 'VEC4'), (F.astype('<u4').tobytes(), 5125, int(F.size), 'SCALAR')): G['accessors'].append({'bufferView': len(blobs), 'componentType': ct, 'count': cnt, 'type': ty, **({'normalized': True} if ct == 5123 else {})}); G['bufferViews'].append({'buffer': 0, 'byteOffset': at_, 'byteLength': len(b)}); blobs.append(b); at_ += len(b)
    G['accessors'][4 * i].update(min=v.min(0).tolist(), max=v.max(0).tolist())
G['buffers'] = [{'byteLength': at_}]; s = json.dumps(G).encode(); s += b' ' * (-len(s) % 4); b = b''.join(blobs); open(R + 'bay.glb', 'wb').write(struct.pack('<4sII', b'glTF', 2, 28 + len(s) + len(b)) + struct.pack('<I4s', len(s), b'JSON') + s + struct.pack('<I4s', len(b), b'BIN\0') + b); print('ALL', len(parts), 'meshes', total, 'triangles', at_ >> 20, 'MB')
# ---- the hole in the scan
def gone_(X, Y, Z):
    every = np.zeros(len(X), bool)
    for m in SIDES:
        out = np.zeros(len(X), bool); a, u, w = line(m); s = (X - a[0]) * u[0] + (Z - a[1]) * u[1]; t = (X - a[0]) * w[0] + (Z - a[1]) * w[1] - off(m, s); L, RI = meet(m, NEXT[m][0]), meet(m, NEXT[m][1]); DO = door(m)
        out |= (s > L - .34) & (s < RI + .34) & (t > -.38) & (t < .8) & (Y > 25.12) & (Y < 33.25)
        out |= (s > L - 1.05) & (s < RI + 1.05) & (t > -1.0) & (t < .8) & (Y > 25.12) & (Y < 28.35)
        out |= (s > L) & (s < RI) & (np.abs(s - DO) > 1.2) & (t > -.75) & (t < .5) & (Y > 24.6) & (Y < 25.2)
        floor = (Y < 25.4) & (t > .47); out &= ~floor # the ground of the garth stays
        for b in SIDES[m]['bays']: out |= (arch_at(b, s, Y) > -.05) & (Y > 28.3) & (Y < 33) & (np.abs(t) < .95)
        for b0, b1, d in SIDES[m]['but']: out |= (s > b0 - .22) & (s < b1 + .22) & (t > .2) & (t < d + .25) & (Y < 34.2) & (Y > np.where((s > b0) & (s < b1) & (t < d), 25.12, 25.4))
        out |= (s > L - .3) & (s < RI + .3) & (t > .3) & (t < 3) & (Y > 32.4) # the gargoyles
        for c, sg in ((L, 1), (RI, -1)): e = (s - c) * sg; out |= (e > -.3) & (e < 1.25) & (t > -.3) & (t < 1.25) & (Y > 25.4) & (Y < 33.7)
        every |= out
    return every
if '--keep' not in sys.argv:
    os.makedirs(R + 'smooth', exist_ok=True)
    if not os.path.exists(R + 'smooth/clois_uncut.bin'): shutil.copy(R + 'smooth/clois.glb', R + 'smooth/clois_uncut.bin')
    for name, src in (('clois', 'smooth/clois_uncut.bin'), ('mend', 'mend.glb')):
        d = bytearray(open(R + src, 'rb').read()); L = struct.unpack('<I', d[12:16])[0]; j = json.loads(d[20:20 + L]); of = 28 + L; A, B = j['accessors'], j['bufferViews']; buf = np.frombuffer(d, np.uint8); gone = 0
        def at(i, dt, k): a = A[i]; v = B[a['bufferView']]; w = k * np.dtype(dt).itemsize; o = of + v.get('byteOffset', 0) + a.get('byteOffset', 0); return o + np.arange(a['count'])[:, None] * (v.get('byteStride') or w) + np.arange(w)
        for q in j['nodes']:
            if 'mesh' not in q: continue
            s, t = np.array(q.get('scale', [1, 1, 1])), np.array(q.get('translation', [0, 0, 0]))
            for p in j['meshes'][q['mesh']]['primitives']:
                a = A[p['attributes']['POSITION']]; dt = {5126: '<f4', 5123: '<u2', 5122: '<i2'}[a['componentType']]; v = buf[at(p['attributes']['POSITION'], dt, 3)].copy().view(dt).astype(float); v = v / {'<f4': 1, '<u2': 65535, '<i2': 32767}[dt] if a.get('normalized') else v; v = v * s + t; di = {5125: '<u4', 5123: '<u2'}[A[p['indices']]['componentType']]; ii = at(p['indices'], di, 1); f = buf[ii].copy().view(di).reshape(-1, 3); c = v[f.astype('i8')].mean(1); X, Y, Z = c.T
                out = gone_(X, Y, Z)
                if out.any() and name == 'mend': print('MEND would lose', int(out.sum()), 'y', Y[out].min().round(2), Y[out].max().round(2)); continue
                if out.any(): k = f[~out]; gone += int(out.sum()); A[p['indices']]['count'] = k.size; buf[ii[:k.size]] = k.reshape(-1, 1).view(np.uint8).reshape(k.size, -1); print('CUT', j['meshes'][q['mesh']].get('name'), int(out.sum()), 'of', len(f)); [A[p['indices']].pop(x, None) for x in ('min', 'max')]
        if not gone: continue
        s = json.dumps(j, separators=(',', ':')).encode(); s += b' ' * (-len(s) % 4); rest = bytes(d[20 + L:]); open(R + f'smooth/{name}.glb', 'wb').write(struct.pack('<4sII', b'glTF', 2, 20 + len(s) + len(rest)) + struct.pack('<I4s', len(s), b'JSON') + s + rest)
