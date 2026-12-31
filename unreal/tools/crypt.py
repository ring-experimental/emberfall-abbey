# the buildings of stage one out of the pieces of "[SCANS] Ruined Crypt" (Fab): where every piece stands -> Export/crypt.json, and the old collision without the old buildings -> Export/col.glb
#   python crypt.py [col]     then: ue.sh unreal/tools/place_crypt.py [col]
# Plans are in the browser game's metres (x east, z south, y up). A wall runs A -> B; its plastered side is to the right hand of that way (+z for a wall along +x), the side with the deep brick arches to the left.
import numpy as np, json, math, os, sys, random
R = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')) + '/'; O = []; B = []; rnd = random.Random(7)
J = json.load(open(R + 'Export/terrain/landscape.json')); N = J['size']; H = np.fromfile(R + 'Export/terrain/height_1009.r16', '<u2').reshape(N, N)
def ground(x, z):
    u = min(N - 1.001, max(0, (x * 100 - J['location'][0]) / J['scale'][0])); v = min(N - 1.001, max(0, (z * 100 - J['location'][1]) / J['scale'][1])); i, j = int(u), int(v); a, b = u - i, v - j; h = (H[j, i] * (1 - a) + H[j, i + 1] * a) * (1 - b) + (H[j + 1, i] * (1 - a) + H[j + 1, i + 1] * a) * b; return (J['location'][2] + (h - 32768) / 128 * J['scale'][2]) / 100
W = 'ChapelWall_01/sm_ChapelWall_01_0%d'; W1 = W + '_OneSide'; LOW = 'ChapelWall_02/sm_ChapelWall_02_0%d_OneSide'; COL = 'ChapelColumn_01/sm_ChapelColumn_01_0%d'; COL2 = 'ChapelColumn_02/sm_ChapelColumn_02_0%d'; BASE = 'ChapelColumn_01/sm_ChapelColumnBase_01_0%d'; ARCH = 'ChapelArch_01/sm_ChapelArch_01_01'; CORN = 'ChapelCornice_01/sm_ChapelCornice_01_01'; CARCH = 'CryptArch_01/sm_CryptArch_01_0%d'
HALF = {'v': 'CryptCeiling_02/sm_CryptCeiling_02_0%d'}
def put(b, m, x, y, z, yaw=0, s=1., pitch=0, roll=0): # yaw in the engine's degrees: 0 looks along +x, 90 along +z
    s = (s, s, s) if not isinstance(s, tuple) else s; O.append([b, m, [round(x * 100, 1), round(z * 100, 1), round(y * 100, 1)], [pitch, round(yaw, 2), roll], [round(q, 4) for q in s]])
def box(b, x0, x1, y0, y1, z0, z1, kind='wall', yaw=0): B.append([b, kind, [(x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2], [x1 - x0, y1 - y0, z1 - z0], yaw]) # kind: wall = stops feet only, slab = a roof one can see
class Run: # a straight line in the plan
    def __init__(s, A, Z): s.a = A; s.b = Z; s.L = math.dist(A, Z); s.u = ((Z[0] - A[0]) / s.L, (Z[1] - A[1]) / s.L); s.n = (-s.u[1], s.u[0]); s.yaw = math.degrees(math.atan2(s.u[1], s.u[0]))
    def at(s, t, o=0): return s.a[0] + s.u[0] * t + s.n[0] * o, s.a[1] + s.u[1] * t + s.n[1] * o
    def low(s, t0, t1): return min(ground(*s.at(t0 + (t1 - t0) * k / 4, o)) for k in range(5) for o in (-.5, .2))
def column(b, x, y, z, s=1., h=5.63, tall=True, kind=None): # a shaft with foot and head, h = height without the scale
    k = kind or rnd.choice((1, 2, 3)); q = rnd.uniform(0, 360); put(b, COL % k, x, y, z, q, (s, s, s * h / 5.63)); put(b, BASE % rnd.choice((1, 2)), x, y - .06, z, 0, s)
    if tall: put(b, BASE % rnd.choice((1, 2)), x, y + h * s + .06, z, 0, s, 0, 180)
def wall(b, A, Z, plan, s=1., tiers=1, y=None, posts=2, corn=True, flat=False, sink=.12, step=0, hz=1.):
    """plan: one letter for each piece, tier for tier (list) or the same for all. p plaster niche, w window, a brick arch, b broken falling along the run, B the same with a hole, c / C broken rising along the run, l low wall, . nothing
    posts: a column before every n-th joint; flat: all on one level (else each piece stands on its own ground)"""
    r = Run(A, Z); P = plan if isinstance(plan, list) else [plan] * tiers; n = len(P[0]); w = r.L / n; k = w / 2.5; base = y if y is not None else r.low(0, r.L) - sink if flat else None; top = {}; ty = 5.42 * s * hz
    for t, row in enumerate(P):
        for i, c in enumerate(row):
            y0 = base if base is not None else r.low(i * w, (i + 1) * w) - sink; Y = y0 + t * ty; x, z = r.at(i * w)
            if c == '.': continue
            if c in 'pwab B'.replace(' ', ''): put(b, W % {'p': 1, 'w': 2, 'a': 5, 'b': 4, 'B': 3}[c], x, Y, z, r.yaw, (k * 1.015, s, s * hz))
            elif c in 'cC': x, z = r.at((i + 1) * w, -.5 * s); put(b, W % {'c': 4, 'C': 3}[c], x, Y, z, r.yaw + 180, (k, s, s * hz))
            elif c == 'l': low(b, r.at(i * w), r.at((i + 1) * w), 1, s, Y); continue
            top[i] = (Y + ty, t, c)
        if posts:
            for i in range(0, n + 1, posts):
                L = row[i - 1] if i else '.'; Q = row[i] if i < n else '.'
                if (L in '.lbB' and Q in '.lcC') or (L == '.' and Q == '.'): continue
                y0 = base if base is not None else r.low(max(0, i * w - .4), min(r.L, i * w + .4)) - sink
                for o in (.06, -.56): x, z = r.at(i * w, o * s); put(b, COL % rnd.choice((1, 2, 3)), x, y0 + t * ty, z, rnd.uniform(0, 360), (s * .92, s * .92, s * hz * .985))
    if corn:
        for i, (Y, t, c) in top.items():
            if c in 'pwa': x, z = r.at(i * w, -.24 * s); put(b, CORN, x, Y - .02, z, r.yaw, (k * .95, s, s)); x, z = r.at((i + 1) * w, -.26 * s); put(b, CORN, x, Y - .015, z, r.yaw + 180, (k * .95, s, s))
    return r
def stump(b, A, Z, n): # a low wall closed all round: ends, back and top can be seen from anywhere
    r = Run(A, Z); w = r.L / n; k = w / 3.95
    for i in range(n):
        Y = r.low(i * w, (i + 1) * w) - .12
        for g in (1, -1): x, z = r.at((i + .5) * w - .25 * g * k, .05 * g); put(b, 'ChapelWall_03/sm_ChapelWall_03_0%d' % (1 + i % 2), x, Y + .012 * g, z, r.yaw + (0 if g > 0 else 180), (k, k, k)) # the scan lacks its back: a second one, turned round, stands there (a mirrored one is lit wrongly)
def low(b, A, Z, n=None, s=1., y=None, h=1.): # a low wall, seen from both sides
    r = Run(A, Z); n = n or max(1, round(r.L / 2.5 / s)); w = r.L / n; k = w / 2.5
    for i in range(n):
        Y = y if y is not None else r.low(i * w, (i + 1) * w) - .15
        x, z = r.at(i * w, .13); put(b, LOW % rnd.choice((1, 2, 3, 4)), x, Y, z, r.yaw, (k, s, s * h)); x, z = r.at((i + 1) * w, -.13); put(b, LOW % rnd.choice((1, 2, 3, 4)), x, Y, z, r.yaw + 180, (k, s, s * h))
        if i % 2 == 0 and h == 1: x, z = r.at(i * w); put(b, 'CryptColumn_02/sm_CryptColumn_02_01', x, Y, z, r.yaw + rnd.choice((0, 90, 180)), (s * .8, s * .8, s * 1.55))
def arcade(b, A, Z, units, y=None, h=5.63, s=1., legs=True, coping=True, fill=False): # three arches a unit on four columns
    r = Run(A, Z); w = r.L / units; k = w / 6.88; F = []; y = y if y is not None else r.low(0, r.L) - .1
    for i in range(units):
        x, z = r.at(i * w, .36 * s); put(b, ARCH, x, y + h * s - .02, z, r.yaw, (k * 1.02, s, s))
        for f in ((0, 2.2, 4.75) if i < units - 1 else (0, 2.2, 4.75, 6.85)): F.append(i * w + f * k)
        for f0, f1 in () if not fill else ((.05, 1.75), (5.1, 6.83)): low(b, r.at(i * w + f0 * k), r.at(i * w + f1 * k), 1, s * .8, y + (h + 1.55) * s, .5 * (s / 1.62)) # the shoulders of the gable, filled up for the wall above
        if coping:
            for d in (1, -1): x, z = r.at(i * w + (.02 if d > 0 else 6.86) * k, .25 * s * d * -1); put(b, CORN, x, y + (h + 2.12) * s, z, r.yaw + (0 if d > 0 else 180), (k * 1.36, s, s), 9.5)
    if legs:
        for f in F: x, z = r.at(f); column(b, x, y, z, s, h, tall=True)
    return r, F
def door(b, A, Z, y, top=3.6, s=1., rise=1.25, legs=True): # two shafts and a pointed arch over the way from A to Z; the arch comes in halves, each from its shaft (+y of the piece) to the crown
    r = Run(A, Z); k = r.L / 2 / 3.0
    for t, d in ((0, -90), (r.L, 90)): x, z = r.at(t); put(b, CARCH % 1, x, y + top, z, r.yaw + d, (1.3 * s, k, rise))
    if legs:
        for t in (-.12, r.L + .12): x, z = r.at(t); put(b, COL2 % rnd.choice((1, 2, 3)), x, y - .1, z, rnd.uniform(0, 360), (s, s, (top + .1) / 3.87))
    return r
def rubble(b, x, z, s=1., k=1, dz=-.12): put(b, 'Rubble_01/sm_Rubble_01_0%d' % k, x, ground(x, z) + dz, z, rnd.uniform(0, 360), s)
exec(open(R + 'tools/crypt_plan.py', encoding='utf8').read())
json.dump({'pieces': O, 'boxes': B}, open(R + 'Export/crypt.json', 'w'))
from collections import Counter
print('pieces', len(O), dict(Counter(o[0] for o in O)), 'boxes', len(B))
if 'col' in sys.argv: exec(open(R + 'tools/crypt_col.py', encoding='utf8').read())
