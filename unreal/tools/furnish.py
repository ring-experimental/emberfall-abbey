# What stands about on the liner: every seat, table, lamp and machine of the 3D Builds model gets a real model in its place, and the rooms get things along their walls.
#   "<Blender>/5.2/python/bin/python.exe" unreal/tools/furnish.py      -> Export/furnish/place.json (then ue.sh unreal/tools/furnish_ue.py)      needs numpy, Export/furnish/glb of tools/prop_bake.py and public/assets/cruise of tools/cruise/build.mjs
# Axes of the game: x bow, y up, z starboard, metres from the ship's middle. An angle a looks along (cos a, sin a) of (x, z). Solid: what a body runs into; the old furniture keeps its old collision.
import json, math, os, random, struct, sys
import numpy as np
R = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')) + '/'; SRC = os.environ.get('SHIP', 'D:/fable-effect/cruise-liner/export/'); W = R + '../public/assets/cruise/'; G = R + 'Export/furnish/glb/'
S = json.load(open(R + 'Emberfall/Content/Emberfall/Data/cruise.json', encoding='utf8')); J = json.load(open(SRC + 'parts.json', encoding='utf8')); PI = math.pi
exec(open(R + 'tools/furnish_props.py', encoding='utf8').read()) # PROPS: key -> (model, where it looks in Blender's axes in degrees, size)
def glb(n): b = open(f'{G}{n}.glb', 'rb').read(); j = json.loads(b[20:20 + struct.unpack('<I', b[12:16])[0]]); a = j['accessors'][j['meshes'][0]['primitives'][0]['attributes']['POSITION']]; return [a['max'][0] - a['min'][0], a['max'][2] - a['min'][2], a['max'][1] - a['min'][1]]
DIM = {}; REF = []; out = {}; solid = []; rnd = random.Random(7)
for k, (n, f, fit) in PROPS.items():
    if not os.path.exists(G + n + '.glb'): print('missing model', k, n); continue
    d = glb(n); s = [fit[1] / d['xyz'.index(fit[0])] if fit[1] else 1.] * 3 if isinstance(fit[0], str) else [a / b if a else 0 for a, b in zip(fit, d)]; m = next(x for x in s if x) if s[2] == 0 else 1.; s = [x or m for x in s]; DIM[k] = [a * b for a, b in zip(d, s)] + [s, f, n]
def put(k, x, y, z, a=0., tilt=0., roll=0., s=1., hit=False): # a: where it looks
    if k not in DIM: return
    d = DIM[k]; out.setdefault(d[4 + 1], []).append([round(x, 3), round(y, 3), round(z, 3), round(math.degrees(a) + d[4], 2), round(tilt, 2), round(roll, 2), *[round(q * s, 4) for q in d[3]]])
    if hit and d[2] * s > .3: w = math.radians(d[4]); solid.append([x, y, z, math.degrees(a) + d[4], d[0] * s, d[1] * s, d[2] * s]); REF.append((d[5], out[d[5]][-1]))
def top(k): return DIM[k][2] if k in DIM else 0
def size(k): return DIM[k][:3] if k in DIM else [1, 1, 1]
def deep(k): d = DIM[k]; c, q = abs(math.cos(math.radians(d[4]))), abs(math.sin(math.radians(d[4]))); return d[0] * c + d[1] * q # along its look
def wide(k): d = DIM[k]; c, q = abs(math.cos(math.radians(d[4]))), abs(math.sin(math.radians(d[4]))); return d[0] * q + d[1] * c
# ---- what the ship's model had
P = {}
for q in J['placements']: x, y, z = q['position']; r = q['rotation']; P.setdefault(q['part'], []).append((x, z, -y, math.atan2(-r[1][0], r[0][0])))
def at(q, f, s): x, y, z, a = q; return x + math.cos(a) * f - math.sin(a) * s, y, z + math.sin(a) * f + math.cos(a) * s # f along the part's own x, s to its starboard
pick = lambda *k: rnd.choice([q for q in k if q in DIM]); u = rnd.uniform
for i, q in enumerate(P['table_set']):
    x, y, z, a = q; din = y < 8; t = 'table' if din else 'bistro'; h = top(t); put(t, x, y, z, u(0, 6.28)); turn = u(-.12, .12)
    for c in range(4):
        b = a + c * PI / 2 + turn + u(-.16, .16); e = rnd.random(); d = u(.78, .98); w = 'chair' if din else 'chair2'
        if e < .07: continue
        if e < .17: put(w, x + math.cos(b) * 1.02, y + .2, z + math.sin(b) * 1.02, b + PI + u(-.9, .9), tilt=rnd.choice((88, -88))) # fallen on its face or its back
        else: put(w, x + math.cos(b) * d, y, z + math.sin(b) * d, b + PI + u(-.25, .25))
    if din and rnd.random() < .8 or not din and rnd.random() < .5: put(pick('candle1', 'candle2', 'candle3'), x + u(-.06, .06), y + h, z + u(-.06, .06), u(0, 6))
    for c in range(4 if din else 2):
        b = a + c * PI / 2 + turn; r = DIM[t][0] * .33 if t in DIM else .4; e = rnd.random()
        if e < .62: put('plate', x + math.cos(b) * r, y + h, z + math.sin(b) * r, u(0, 6))
        if e < .4: put('glass', x + math.cos(b + .5) * r, y + h, z + math.sin(b + .5) * r, u(0, 6))
        if .6 < e < .75: put('glass', x + math.cos(b + .5) * r, y + h + size('glass')[0] / 2, z + math.sin(b + .5) * r, u(0, 6), tilt=90) # lies there
    if rnd.random() < .4: put(pick('bottle1', 'bottle2'), x + .13, y + h, z - .12, u(0, 6))
    if din and rnd.random() < .16: put('mask', x - .17, y + h + .03, z + .12, u(0, 6), tilt=-80)
for q in P['sofa']: put('sofa', *q[:3], q[3] + PI / 2) # its back was to port
for q in P['bench']: put('bench', *q[:3], q[3] + (PI / 2 if q[2] < 0 or q[1] > 15 and q[2] < 0 else -PI / 2))
for q in P['lounger']:
    put('deckchair', *q[:3], q[3] + PI + u(-.08, .08))
    if (e := rnd.random()) < .3: put('bottle1' if e < .1 or q[1] < 40 else 'icebox' if e < .16 else 'ball' if e < .22 else 'swimring', *at(q, -.3, .52), u(0, 6))
for q in P['parasol']: put('parasol', *q[:3], u(0, 6))
for q in P['lamp']: put('lamp', *q[:3], q[3])
for q in P['kiosk']:
    x, y, z, _ = q
    for c in range(4): # four counters round a square, their fronts outward
        b = c * PI / 2; d = 1.95 - deep('counter') / 2 if 'counter' in DIM else 1.6; put('counter', x + math.cos(b) * d, y, z + math.sin(b) * d, b)
    put('coffee', x - .45, y, z + .1, PI); put('cooler', x + .5, y, z - .1, 0)
    for c in range(4): b = c * PI / 2 + .45; put(pick('bottle1', 'bottle2', 'vase', 'pan'), x + math.cos(b) * 1.75, y + KIOSK, z + math.sin(b) * 1.75, u(0, 6))
for q in P['helm_chair']: put('helmchair', *q[:3], q[3] + u(-.5, .5))
for i, q in enumerate(P['bridge_console']):
    for c, v in enumerate((-1.05, 0, 1.05)): put(('con5', 'con7', 'con6')[(i + c) % 3], *at(q, .6, v), q[3] + PI); put(('rudder', 'dial1', 'dial2')[(i + c) % 3], *[a + b for a, b in zip(at(q, .85, v), (0, top('con5'), 0))], q[3] + PI)
for q in P['chart_table']: put('desk', *q[:3], q[3] + PI); put('candle2', q[0] + .5, q[1] + top('desk'), q[2] + .9, 0); [put('book', q[0] + u(-.5, .2), q[1] + top('desk'), q[2] + u(-.8, .4), u(0, 6)) for _ in range(3)]
for q in P['cabin_bed']: put('bed', *at(q, .59, -3.7), q[3] + PI)
for i, q in enumerate(P['engine_block']):
    put('engine', *at(q, 3.3, 0), q[3]); put('engine', *at(q, -1.2, 0), q[3]); put('generator', *at(q, -4.7, 0), q[3])
for q in P['service_tank']: put('tank', *q[:3], q[3])
for q in P['switchboard']:
    e = -3.
    for c in ('cab1', 'cab2', 'cab1', 'cab3', 'cab1', 'cab2', 'cab1', 'cab3', 'cab1', 'cab2', 'cab1'):
        if c in DIM and e + wide(c) <= 3.02: put(c, *at(q, e + wide(c) / 2, 0), q[3] + PI / 2); e += wide(c)
for i, q in enumerate(P['planter']):
    x, y, z, _ = q; put(pick('tree1', 'tree2'), x, y + .42, z, u(0, 6), s=u(.9, 1.1))
    for d in (-1.55, -.85, .85, 1.55): put(pick('fern', 'shrub1', 'shrub2'), x + d + u(-.1, .1), y + .42, z + u(-.25, .25), u(0, 6), s=u(.8, 1.15))
for i, q in enumerate(P['table_set']):
    if q[1] < 8 and i % 3 == 0: put('chandelier', q[0], q[1] + 3.38 - top('chandelier'), q[2], i)
# ---- where a body can walk, and how far away the walls are
b = open(W + 'nav.bin', 'rb').read(); NX = -struct.unpack('<i', b[:4])[0]; M2 = struct.unpack('<i', b[4:8])[0]; X0, C = struct.unpack('<2f', b[8:16]); NZ = struct.unpack('<i', b[16:20])[0]; Z0 = struct.unpack('<f', b[20:24])[0]
cnt = np.frombuffer(b[24:24 + NX * NZ], np.uint8); H = np.frombuffer(b[len(b) - M2 * 4:] if (24 + NX * NZ + 3) // 4 * 4 + M2 * 4 == len(b) else b[(24 + NX * NZ + 3) // 4 * 4:][:M2 * 4], '<f4'); ST = np.concatenate(([0], np.cumsum(cnt.astype(int))))
V = np.frombuffer(open(W + 'col.pos', 'rb').read(), '<f4').reshape(-1, 3).astype(float); V = V - [S['OX'], 0, 0] if V[:, 0].mean() > 1000 else V; T = V[np.frombuffer(open(W + 'col.idx', 'rb').read(), '<u4').reshape(-1, 3)]; TC = T.mean(1); TR = np.linalg.norm(T - TC[:, None], axis=2).max(1)
TL, TH = T.min(1), T.max(1); NEAR = {}
def near(o): # the triangles round a place, kept by 4 m boxes
    k = tuple(int(v // 4) for v in o)
    if k not in NEAR: lo = np.array(k) * 4. - 2.5; NEAR[k] = np.where((TH > lo).all(1) & (TL < lo + 9.).all(1))[0]
    return T[NEAR[k]]
def ray(o, d, far=6.): # nearest hit and how upright the face is
    o, d = np.array(o, float), np.array(d, float); t = near(o); m = ((t.max(1) > np.minimum(o, o + d * far) - .01) & (t.min(1) < np.maximum(o, o + d * far) + .01)).all(1); t = t[m]
    if not len(t): return far, 0
    e1, e2 = t[:, 1] - t[:, 0], t[:, 2] - t[:, 0]; p = np.cross(d, e2); det = np.einsum('ij,ij->i', e1, p); ok = np.abs(det) > 1e-9; i = np.where(ok, 1 / np.where(ok, det, 1), 0); s = o - t[:, 0]; a = np.einsum('ij,ij->i', s, p) * i; q = np.cross(s, e1); c = (q @ d) * i; k = np.einsum('ij,ij->i', e2, q) * i; ok &= (a >= -1e-6) & (c >= -1e-6) & (a + c <= 1 + 1e-6) & (k > 1e-4)
    if not ok.any(): return far, 0
    w = np.where(ok, k, 1e9).argmin(); n = np.cross(e1[w], e2[w]); return min(far, k[w]), abs(n[1]) / (np.linalg.norm(n) or 1)
def floor(x, z, y): # the walkable height near y in this cell
    i, k = int((x - X0) / C), int((z - Z0) / C)
    if not (0 <= i < NX and 0 <= k < NZ): return None
    c = k * NX + i; L = [h for h in H[ST[c]:ST[c + 1]] if abs(h - y) < .25]; return float(min(L, key=lambda h: abs(h - y))) if L else None
KEEP = [(*S['ARRIVE'][:3], 4.), (S['BACK']['x'], S['BACK']['y'], S['BACK']['z'], 3.)] + [(*v['p'], 3.) for v in S['SHRINES5'].values()] + [(c[1], c[2], c[3], 2.) for c in S['CHESTS5']] + [(c[1], c[2], c[3], 1.6) for c in S['LOOT']] + [(c['x'], c['y'], c['z'], 2.) for c in S['WORDS'] + S['BREAKERS']] + [(c[1], c[2], c[3], 1.7) for c in S['FOES']] + [(c['x'], c['y'], c['z'], 4.) for c in S['GATES'] + S['SHUTTERS']] + [(f[1], f[2], f[3], 2.6) for f in S['FLIGHTS']] + [(f[4], f[5], f[6], 2.6) for f in S['FLIGHTS']] + [(c[0], c[1], c[2], 1.5) for c in S['DEAD']]
USED = []
for k, r in (('table_set', 1.9), ('sofa', 1.5), ('bench', 1.4), ('lounger', 1.3), ('parasol', .6), ('lamp', .7), ('planter', 2.4), ('kiosk', 3), ('helm_chair', 1), ('bridge_console', 2), ('chart_table', 1.7), ('cabin_bed', 2.2), ('engine_block', 6.5), ('service_tank', 1.4), ('switchboard', 3.6)): USED += [(q[0], q[1], q[2], r) for q in P[k]]
far = lambda x, y, z, L, r: all(abs(y - b) > 2.4 or math.hypot(x - a, z - c) > d + r for a, b, c, d in L)
def spots(r, y, clear): # straight walls of a room with room before them: (x, y, z, look)
    L = []
    for i in range(int((r[0] - X0) / C), int((r[1] - X0) / C) + 1):
        for k in range(int((r[2] - Z0) / C), int((r[3] - Z0) / C) + 1):
            x, z = X0 + (i + .5) * C, Z0 + (k + .5) * C; h = floor(x, z, y)
            if h is None: continue
            for dx, dz in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                if floor(x - dx * C, z - dz * C, y) is not None: continue
                if any(floor(x + dx * C * n, z + dz * C * n, y) is None for n in range(1, int(clear / C) + 1)): continue
                L.append((x, h, z, dx, dz))
    return L
def line(room, keys, clear=3., tall=1.0, y=None, gap=.5, rect=None): # lays the things of `keys` along the walls of a room, each where there is place for it
    q = next(q for q in S['ROOMS'] if q['id'] == room); y = q['y'] if y is None else y; r = rect or q['r']; L = spots(r, y, clear); rnd.shuffle(L); n = 0
    for k in keys:
        k, *more = k.split('+') # more: what stands on it
        if k not in DIM: continue
        w, d = wide(k), deep(k)
        for x, h, z, dx, dz in L[:1500]:
            e = max(w, d) / 2 + gap
            if not far(x, h, z, KEEP, w / 2) or not far(x, h, z, USED, w / 2 + gap): continue
            D = []
            for s in (-w / 2 - .1, 0, w / 2 + .1):
                for v in (.25, tall): t, up = ray((x + dz * s, h + v, z + dx * s), (-dx, 0, -dz), 1.5); D.append(t if up < .2 else 9)
            if max(D) > 1.4 or max(D) - min(D) > .12: continue # no wall, or one with a door, a post or a step
            if ray((x - dz * (w / 2), h + .3, z - dx * (w / 2)), (dz, 0, dx), w)[0] < w - .01: continue
            m = d / 2 + .04 - min(D); px, pz = x + dx * m, z + dz * m; a = math.atan2(dz, dx); put(k, px, h, pz, a + u(-.03, .03), hit=True); USED.append((px, h, pz, w / 2)); n += 1
            for o in more:
                for s in np.arange(-w / 2 + .22, w / 2 - .1, .42):
                    if rnd.random() < .7: put(rnd.choice(o.split('|')), px + dz * s + u(-.04, .04), h + top(k), pz + dx * s + u(-.04, .04), u(0, 6))
            break
    print('room', room, len(L), 'places at walls,', n, 'of', len(keys), 'things')
def wall(room, keys, up, n, apart=9., y=None, rect=None): # hung on a wall
    q = next(q for q in S['ROOMS'] if q['id'] == room); y = q['y'] if y is None else y; L = spots(rect or q['r'], y, 1.5); rnd.shuffle(L); H_ = []; keys = keys.split('|'); key = keys[0]
    for x, h, z, dx, dz in L:
        if len(H_) >= n or key not in DIM: break
        if not all(math.hypot(x - a, z - c) > apart for a, c in H_) or not far(x, h, z, USED, .5): continue
        D = [ray((x + dz * s, h + up + v, z + dx * s), (-dx, 0, -dz), 1.5) for s in (-wide(key) / 2, wide(key) / 2) for v in (.02, top(key))]
        if any(p[1] > .1 for p in D) or max(p[0] for p in D) - min(p[0] for p in D) > .03 or D[0][0] > 1.4: continue
        m = D[0][0] - deep(key) / 2 - .005; put(rnd.choice(keys), x - dx * m, h + up, z - dz * m, math.atan2(dz, dx)); H_.append((x, z))
    print('wall', room, key, len(H_), 'of', n)
exec(open(R + 'tools/furnish_rooms.py', encoding='utf8').read())
# ---- is every place still to be reached? a flood over the cells where a body can stand, before and after
def flood(shut):
    i, k = int((S['ARRIVE'][0] - X0) / C), int((S['ARRIVE'][2] - Z0) / C); c = k * NX + i; a = ST[c] + int(np.abs(H[ST[c]:ST[c + 1]] - S['ARRIVE'][1]).argmin()); seen = np.zeros(len(H), bool); seen[a] = True; L = [a]; cell = np.repeat(np.arange(NX * NZ), cnt)
    while L:
        n = []
        for a in L:
            c = cell[a]
            for e in (c - 1, c + 1, c - NX, c + NX):
                if 0 <= e < NX * NZ:
                    for b in range(ST[e], ST[e + 1]):
                        if not seen[b] and not shut[b] and abs(H[b] - H[a]) < .5: seen[b] = True; n.append(b)
        L = n
    return seen, cell
def cover(q): # the cells a thing takes
    x, y, z, a, dx, dy, dz = q; c, s, r, L = math.cos(math.radians(a)), math.sin(math.radians(a)), math.hypot(dx, dy) / 2 + .4, []
    for i in range(max(0, int((x - r - X0) / C)), min(NX - 1, int((x + r - X0) / C)) + 1):
        for k in range(max(0, int((z - r - Z0) / C)), min(NZ - 1, int((z + r - Z0) / C)) + 1):
            u_, v_ = X0 + (i + .5) * C - x, Z0 + (k + .5) * C - z
            if abs(u_ * c + v_ * s) < dx / 2 + .3 and abs(v_ * c - u_ * s) < dy / 2 + .3: L += [b for b in range(ST[k * NX + i], ST[k * NX + i + 1]) if y - .3 < H[b] < y + dz]
    return L
one, cell = flood(np.zeros(len(H), bool)); PX = np.stack([X0 + (cell % NX + .5) * C, H, Z0 + (cell // NX + .5) * C], 1); COV = [cover(q) for q in solid]
for turn in range(8): # what closes a way is taken out again
    shut = np.zeros(len(H), bool)
    for L in COV: shut[L] = True
    two, _ = flood(shut); lost = one & ~two & ~shut; print('reached', one.sum(), 'now', two.sum(), 'under things', (one & shut).sum(), 'cut off', lost.sum())
    def by(m, q): d = np.abs(PX[m] - [q[0], q[1], q[2]]); return ((d[:, 1] < 1) & (np.hypot(d[:, 0], d[:, 2]) < math.hypot(q[4], q[5]) / 2 + .6)).any()
    bad = [i for i, q in enumerate(solid) if lost.any() and by(lost, q) and by(two, q)]
    if not bad: break
    for i in bad[::-1]: n, rec = REF[i]; print('   out again', n, rec[:3]); out[n].remove(rec); [l.pop(i) for l in (REF, solid, COV)]
for b in np.where(lost)[0][:: max(1, lost.sum() // 8)]: print('   still cut off', PX[b].round(1))
json.dump({'leaf': LEAF, 'skin': SKIN, 'fallback': FALL, 'props': out, 'solid': [[round(v, 3) for v in s] for s in solid]}, open(R + 'Export/furnish/place.json', 'w'), separators=(',', ':')); print({k: len(v) for k, v in sorted(out.items())}, 'together', sum(map(len, out.values())), 'solid', len(solid))
