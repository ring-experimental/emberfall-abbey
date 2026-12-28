# every flight of steps in the liner's collision -> Export/data/cruise_flights.json and the plan of the game (FLIGHTS): [along x (1) or z (0), low x, low y, low z, high x, high y, high z, half width], along the noses of its steps.  python unreal/tools/flights.py (after stage_prep.py)
import array, json, os
R = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..') + '/'; OX = 2400
p = array.array('f', open(R + 'Export/stages/cruise_col.pos', 'rb').read()); I = array.array('I', open(R + 'Export/stages/cruise_col.idx', 'rb').read())
key = {}; par = []; box = []
def find(a):
    while par[a] != a: par[a] = par[par[a]]; a = par[a]
    return a
for t in range(0, len(I), 3):
    v = [(p[i * 3] - OX, p[i * 3 + 1], p[i * 3 + 2]) for i in I[t:t + 3]]
    if max(q[1] for q in v) - min(q[1] for q in v) > .004: continue
    a, b, c = v; ar = (b[2] - a[2]) * (c[0] - a[0]) - (b[0] - a[0]) * (c[2] - a[2])
    if ar <= 1e-6: continue # looks down
    n = len(par); par.append(n); box.append([min(q[0] for q in v), max(q[0] for q in v), min(q[2] for q in v), max(q[2] for q in v), a[1]])
    for q in v:
        k = (round(q[0], 2), round(q[1], 2), round(q[2], 2))
        if k in key:
            x, y = find(n), find(key[k])
            if x != y: par[x] = y; B, C = box[y], box[x]; B[0] = min(B[0], C[0]); B[1] = max(B[1], C[1]); B[2] = min(B[2], C[2]); B[3] = max(B[3], C[3])
        else: key[k] = n
S = [box[i] for i in range(len(par)) if par[i] == i]; out = []
for ax in (1, 0):
    d, w = (0, 2) if ax else (2, 0); T = [b for b in S if .14 < b[d + 1] - b[d] < .62 and b[w + 1] - b[w] > .7]; G = {}
    for b in T: G.setdefault((round(b[w], 1), round(b[w + 1], 1)), []).append(b)
    for g in G.values():
        g.sort(key=lambda b: b[4]); used = set()
        for i in range(len(g)):
            if i in used: continue
            L = [i]
            while True:
                a = g[L[-1]]; nx = None
                for k in range(L[-1] + 1, len(g)):
                    b = g[k]; h = b[4] - a[4]
                    if h > .32: break
                    s = (b[d] + b[d + 1] - a[d] - a[d + 1]) / 2
                    if h > .08 and .1 < abs(s) < .55 and k not in used and (len(L) < 2 or s * (a[d] - g[L[-2]][d]) > 0): nx = k; break
                if nx is None: break
                L.append(nx)
            if len(L) < 4: continue
            used.update(L); a, b = g[L[0]], g[L[-1]]; up = 1 if b[d] > a[d] else -1; rise = (b[4] - a[4]) / (len(L) - 1); na = a[d] if up > 0 else a[d + 1]; nb = b[d] if up > 0 else b[d + 1]; run = (nb - na) / (len(L) - 1)
            na -= run; ya = a[4] - rise # the foot of the slope: one step before the first nose
            if any(abs(q[4] - b[4] - rise) < .03 and q[d] - .05 < nb + run < q[d + 1] + .05 and q[w] < g[L[0]][w] + 1 < q[w + 1] for q in S): nb += run; b = [*b[:4], b[4] + rise] # and up to the edge of the landing
            lo, hi = max(q[w] for q in (g[k] for k in L)), min(q[w + 1] for q in (g[k] for k in L)); m = (lo + hi) / 2; o = [na, ya, m, nb, b[4], m] if ax else [m, ya, na, m, b[4], nb]; out.append([ax] + [round(q, 3) for q in o] + [round((hi - lo) / 2, 3)])
# what stands on the steps (handrails): the sides of the free width, and rails between them: ..., low side, high side, [[from, to] of a rail]]
B = {}
for t in range(0, len(I), 3):
    v = [(p[i * 3] - OX, p[i * 3 + 1], p[i * 3 + 2]) for i in I[t:t + 3]]; b = [(min(q[k] for q in v), max(q[k] for q in v)) for k in range(3)]
    for x in range(int(b[0][0] // 4), int(b[0][1] // 4) + 1):
        for z in range(int(b[2][0] // 4), int(b[2][1] // 4) + 1): B.setdefault((x, z), []).append(b)
for q in out:
    ax, A, C, hw = q[0], q[1:4], q[4:7], q[7]; d, w = (0, 2) if ax else (2, 0); lo, hi = sorted((A[d], C[d])); m = A[w]; R_ = []
    cells = {(int(((lo + (hi - lo) * i / 6) if ax else m + hw * j) // 4), int(((m + hw * j) if ax else lo + (hi - lo) * i / 6) // 4)) for i in range(7) for j in (-1, 0, 1)}
    for c in cells:
        for b in B.get(c, ()):
            o0, o1 = max(b[d][0], lo + .3), min(b[d][1], hi - .3)
            if o1 < o0 or b[w][1] < m - hw + .005 or b[w][0] > m + hw - .005 or b[w][1] - b[w][0] > .3: continue
            u = ((o0 + o1) / 2 - A[d]) / (C[d] - A[d]); y = A[1] + (C[1] - A[1]) * u
            if b[1][1] > y + .3 and b[1][0] < y + 1.3: R_.append((b[w][0] - m, b[w][1] - m))
    R_.sort(); K_ = []
    for a, b in R_:
        if K_ and a < K_[-1][1] + .1: K_[-1][1] = max(K_[-1][1], b)
        else: K_.append([a, b])
    l, h = -hw, hw; mid = []
    for a, b in K_:
        if a < -hw + .35: l = max(l, b)
        elif b > hw - .35: h = min(h, a)
        else: mid.append([round(a, 3), round(b, 3)])
    q += [round(l, 3), round(h, 3), mid]
out.sort(key=lambda q: (q[1], q[2])); json.dump(out, open(R + 'Export/data/cruise_flights.json', 'w')); q = R + 'Emberfall/Content/Emberfall/Data/cruise.json'; D = json.load(open(q, encoding='utf8')); D['FLIGHTS'] = out; json.dump(D, open(q, 'w', encoding='utf8'), ensure_ascii=False, separators=(',', ':')); print(len(S), 'floors,', len(out), 'flights')
K = {}
for q in out: s = (abs(q[5] - q[2])) / max(abs(q[4] - q[1]), abs(q[6] - q[3])); K.setdefault((round(s, 2), q[7]), []).append(q)
for k, v in K.items(): print(k, len(v), v[0], v[-1])
for q in out:
    if q[8] > -q[7] or q[9] < q[7] or q[10]: print('rail on the steps', q)
