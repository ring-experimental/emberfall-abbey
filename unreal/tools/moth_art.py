# The wings of the moth, drawn as a glazier would: veins are lead, what lies between them is glass.   python unreal/tools/moth_art.py      -> Export/moth/{id,lead,vein,alpha}.png + wing.json, finished by moth.py
# Plane of the wing in metres: x outwards from the body, y up. Forewing and hindwing lie in one picture (PX pixels a metre).
import json, math, os, random
from PIL import Image, ImageDraw
O = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'Export', 'moth')) + '/'; os.makedirs(O, exist_ok=True)
SZ, SS, PX = 2048, 2, 560; N = SZ * SS; random.seed(11)
def spline(P, n=24, closed=False):
    Q = []; m = len(P); g = lambda i: P[i % m] if closed else P[min(m - 1, max(0, i))]
    for i in range(m if closed else m - 1):
        a, b, c, d = g(i - 1), g(i), g(i + 1), g(i + 2)
        for k in range(n): t = k / n; Q.append(tuple(.5 * (2 * b[j] + (c[j] - a[j]) * t + (2 * a[j] - 5 * b[j] + 4 * c[j] - d[j]) * t * t + (3 * b[j] - a[j] - 3 * c[j] + d[j]) * t ** 3) for j in (0, 1)))
    return Q if closed else Q + [P[-1]]
def even(L, n): # n+1 places at even distances along a line
    D = [0]
    for a, b in zip(L, L[1:]): D.append(D[-1] + math.dist(a, b))
    R = []; j = 0
    for i in range(n + 1):
        s = D[-1] * i / n
        while j < len(D) - 2 and D[j + 1] < s: j += 1
        t = (s - D[j]) / max(1e-9, D[j + 1] - D[j]); R.append((L[j][0] + (L[j + 1][0] - L[j][0]) * t, L[j][1] + (L[j + 1][1] - L[j][1]) * t))
    return R
# edge: the outer line from the leading root over the tip to the trailing root. cols: panes along it; bands: how far out each row of panes ends
WING = {
  'fore': dict(at=(40, 1010), root=(0, .0), edge=[(.0, .13), (.55, .47), (1.2, .86), (1.95, 1.2), (2.62, 1.38), (2.95, 1.32), (3.02, 1.08), (2.86, .72), (2.62, .36), (2.36, .02), (2.05, -.26), (1.62, -.36), (1.1, -.33), (.55, -.24), (.0, -.13)], cols=24, bands=[.2, .36, .5, .63, .75, .85, .93, 1], eye=(2.42, .98, .2)),
  'hind': dict(at=(40, 1225), root=(0, .0), edge=[(.0, .1), (.5, .16), (1.05, .08), (1.5, -.16), (1.74, -.52), (1.76, -.92), (1.58, -1.26), (1.26, -1.42), (.93, -1.36), (.62, -1.1), (.36, -.72), (.14, -.34), (.0, -.12)], cols=18, bands=[.24, .42, .58, .72, .84, .93, 1], eye=(1.25, -.72, .17))}
RED, RUBY, GOLD, AMB, GRN, EMR, BLU, COB, VIO, AQU, WHT, PEA = (190, 22, 20), (130, 8, 26), (246, 178, 40), (232, 112, 22), (52, 142, 52), (12, 98, 66), (34, 74, 178), (18, 32, 130), (92, 34, 134), (70, 168, 178), (236, 226, 200), (252, 214, 120)
def colour(w, k, r): # k 0 leading edge .. 1 trailing edge, r how far out
    q = random.random()
    if w == 'fore':
        if r > .95: P = [WHT, WHT, PEA, RED]
        elif r > .86: P = [RUBY, RED, RED, VIO]
        elif k < .16: P = [GOLD, AMB, PEA, RED] if r > .35 else [GOLD, PEA, AMB]
        elif k < .42: P = [AMB, GOLD, RED, GRN] if r > .7 else [GRN, EMR, GOLD, PEA]
        elif k < .7: P = [GRN, EMR, AQU, BLU] if r > .55 else [BLU, AQU, COB, PEA]
        else: P = [VIO, BLU, COB, RUBY] if r > .5 else [GOLD, AMB, VIO, BLU]
    else:
        if r > .95: P = [WHT, WHT, PEA]
        elif r > .82: P = [RED, RUBY, RED, AMB]
        elif r > .62: P = [GRN, EMR, GOLD, AQU] if k < .55 else [VIO, RED, BLU, GOLD]
        elif r > .36: P = [EMR, AQU, BLU, COB] if k < .6 else [BLU, VIO, GOLD]
        else: P = [PEA, GOLD, AMB, AQU]
    c = P[min(len(P) - 1, int(q ** 1.25 * len(P)))]; f = .82 + .36 * random.random(); return tuple(max(1, min(255, int(v * f + random.uniform(-7, 7)))) for v in c)
im = lambda mode='L': Image.new(mode, (N, N)); glass, order, lead, vein, alpha = im('RGB'), im(), im(), im(), im(); dg, do, dl, dv, da = map(ImageDraw.Draw, (glass, order, lead, vein, alpha)); meta = {}
for w, W in WING.items():
    ax, ay = W['at']; T = lambda p: ((ax + p[0] * PX) * SS, (ay - p[1] * PX) * SS); E = spline(W['edge']); C = W['cols']; M = even(E, C * 8); R0 = W['root']
    sag = .10 if w == 'fore' else -.07
    def at(k, r): # k along the edge 0..1, r outwards 0..1: the veins leave the root together and bend apart
        i = min(len(M) - 1.001, max(0, k * (len(M) - 1))); j = int(i); f = i - j; m = [M[j][q] + (M[j + 1][q] - M[j][q]) * f for q in (0, 1)]; a = R0[1] + (.11 if w == 'fore' else .08) * (1 - 2 * k); d = (m[0] - R0[0], m[1] - a); n = (-d[1], d[0]); b = sag * math.sin(math.pi * min(1, r)) * r * (1 - abs(2 * k - 1) ** 3)
        s = r ** .92; return (R0[0] + d[0] * s + n[0] * b, a + d[1] * s + n[1] * b)
    def line(d, P, wd, v=255):
        P = [T(p) for p in P]; d.line(P, fill=v, width=max(1, round(wd * PX * SS)), joint='curve')
        for p in (P[0], P[-1]): h = wd * PX * SS / 2; d.ellipse((p[0] - h, p[1] - h, p[0] + h, p[1] + h), fill=v)
    out = [T(p) for p in even(E, 400)] + [T((0, -.1)), T((0, .1))]; da.polygon(out, fill=255)
    n = 0; r0 = 0
    for b, r1 in enumerate(W['bands']):
        step = 4 if r1 <= W['bands'][0] else 2 if r1 <= W['bands'][2] else 1; last = r1 == 1; c = 0
        while c < C:
            c1 = min(C, c + step)
            for h in ((0, 1) if last else (0,)): # small lozenges along the hem
                k0, k1 = (c + h * .5) / C, (c + (h + 1) * .5) / C if last else c1 / C; j0, j1 = [math.sin(q * 41 + b * 5.3) * .018 * (0 < b) for q in (k0, k1)]
                J = lambda k: r0 + (math.sin(k * C * 1.9 + b * 2.1) * .016 if r0 > 0 else 0); K = lambda k: r1 + (math.sin(k * C * 1.9 + (b + 1) * 2.1) * .016 if not last else 0)
                S = [i / 10 for i in range(11)]; low = [at(k0 + (k1 - k0) * s, J(k0 + (k1 - k0) * s)) for s in S]; top = [at(k0 + (k1 - k0) * s, K(k0 + (k1 - k0) * s)) for s in S]; ka, kb = [[at(k, J(k) + (K(k) - J(k)) * s) for s in S] for k in (k0, k1)]
                parts = [low + kb[1:] + top[::-1][1:] + ka[::-1][1:-1]]
                kind = random.random(); mid = lambda A, B: ((A[0] + B[0]) / 2, (A[1] + B[1]) / 2)
                if not last and b > 0 and kind < .5: # a pane cut across
                    cut = [low[0], top[-1]] if kind < .26 else [top[0], low[-1]]
                    if random.random() < .5: m = mid(*cut); d = (cut[1][1] - cut[0][1], cut[0][0] - cut[1][0]); m = (m[0] + d[0] * .12, m[1] + d[1] * .12); cut = spline([cut[0], m, cut[1]], 8)
                    parts = [low + kb[1:] + cut[::-1][1:-1], ka + top[1:] + cut[::-1][1:-1]] if kind < .26 else [ka[::-1][:-1] + low + cut[::-1][1:-1], cut + kb[1:] + top[::-1][1:-1]]; line(dl, cut, .013); line(dv, cut, .004, 40)
                for q, pa in enumerate(parts): dg.polygon([T(p) for p in pa], fill=colour(w, (k0 + k1) / 2, (r0 + r1) / 2)); do.polygon([T(p) for p in pa], fill=int(max(0, min(255, 235 * (.8 * (r0 + r1) / 2 + .2 * random.random())))))
                line(dl, kb, .016 if step == 1 else .021)
                line(dl, low if last else top, .015); last and line(dl, top, .03); n += 1
            c = c1
        r0 = r1
    line(dl, even(E, 300), .034); line(dv, even(E, 300), .02, 230)
    for c in range(0, C + 1): # the veins of the living wing are the same lines, only thinner; every other one forks off further out
        s0 = 0 if c % 4 == 0 else W['bands'][0] if c % 2 == 0 else W['bands'][2]; P = [at(c / C, s0 + (1 - s0) * i / 30) for i in range(31)]
        for a, b, i in zip(P, P[1:], range(30)): line(dv, [a, b], .017 * (1 - .72 * (s0 + (1 - s0) * i / 30)), 200)
        if c % 4 == 0:
            for a, b, i in zip(P, P[1:], range(30)): line(dl, [a, b], .05 * (1 - .62 * i / 30))
    # the eye of the wing: a rose window
    x, y, R = W['eye']; circ = lambda q, a0=0, a1=360, nn=40: [(x + math.cos(math.radians(a0 + (a1 - a0) * i / nn)) * q, y + math.sin(math.radians(a0 + (a1 - a0) * i / nn)) * q) for i in range(nn + 1)]
    F = lambda P, c, o: (dg.polygon([T(p) for p in P], fill=c), do.polygon([T(p) for p in P], fill=o)); clear = [T(p) for p in circ(R)]; dl.polygon(clear, fill=0); o0 = int(200 * math.hypot(x, y) / 3)
    for i in range(12): F(circ(R, i * 30, i * 30 + 30, 6) + [(x, y)], random.choice([COB, BLU, VIO]) if i % 2 else PEA, o0 + i)
    for i in range(6): F(circ(R * .68, i * 60, i * 60 + 60, 8) + [(x, y)], RED if i % 2 else AMB, o0 + 10 + i)
    F(circ(R * .34), (255, 60, 34), o0 + 24)
    for i in range(12): line(dl, [(x + math.cos(i * math.pi / 6) * R * .68, y + math.sin(i * math.pi / 6) * R * .68), (x + math.cos(i * math.pi / 6) * R, y + math.sin(i * math.pi / 6) * R)], .011)
    for i in range(6): line(dl, [(x + math.cos(i * math.pi / 3) * R * .34, y + math.sin(i * math.pi / 3) * R * .34), (x + math.cos(i * math.pi / 3) * R * .68, y + math.sin(i * math.pi / 3) * R * .68)], .011)
    for q, wd in ((1, .024), (.68, .014), (.34, .014)): line(dl, circ(R * q), wd)
    line(dv, circ(R * .5, 60, 300), .03, 150); line(dv, circ(R * .3), .018, 170)
    meta[w] = dict(at=W['at'], edge=[list(p) for p in even(E, 160)], panes=n)
box = lambda i: i.resize((SZ, SZ), Image.LANCZOS)
glass.resize((SZ, SZ), Image.BOX).save(O + 'glass.png'); box(order.convert('L')).save(O + 'order.png'); box(lead).save(O + 'lead.png'); box(vein).save(O + 'vein.png'); box(alpha).save(O + 'alpha.png'); json.dump(dict(size=SZ, px=PX, wings=meta), open(O + 'wing.json', 'w'))
v = Image.new('RGB', (SZ, SZ), (20, 20, 24)); v.paste(glass.resize((SZ, SZ)), (0, 0), box(alpha)); v.paste((12, 11, 10), (0, 0), Image.composite(box(lead), Image.new('L', (SZ, SZ)), box(alpha))); v.resize((1024, 1024)).save(O + 'look.jpg'); print(meta['fore']['panes'], meta['hind']['panes'])
# ---- what the game reads: glass (colour + shape), mask (lead, vein, order in which the panes wake), fur (0...5 lying, .5...875 four tufts with alpha, eye | horn below)
T = os.path.normpath(os.path.join(O, '..', 'tex')) + '/'; a = box(alpha); g = Image.open(O + 'glass.png').convert('RGB')
g.putalpha(a); g.save(T + 'T_moth_glass.png'); Image.merge('RGB', [Image.open(O + q + '.png').convert('L') for q in ('lead', 'vein', 'order')]).save(T + 'T_moth_mask.png')
n, k = 1024, 2; M = n * k; f = Image.new('RGB', (M, M), (150, 142, 130)); al = Image.new('L', (M, M), 255); d, da = ImageDraw.Draw(f), ImageDraw.Draw(al); tone = lambda v, w=0: tuple(int(max(0, min(255, v * q + w * p))) for q, p in ((1, 6), (.965, 0), (.9, -8)))
for i in range(15000): # lying fur, darker below, lighter on top; meets itself at the sides
    x, y, l = random.random() * M, random.random() * M * .52 - 60, random.uniform(40, 110); v = 120 + 118 * (i / 15000) ** 1.1 * random.uniform(.8, 1.08); s = random.uniform(-9, 9); c = tone(v, random.uniform(-1, 1)); w = random.choice([2, 3, 3, 4])
    for o in (0, M, -M): p = [(x + o + s * (t / 5) ** 2, min(M * .5 - 1, y + l * t / 5)) for t in range(6)]; d.line(p, fill=c, width=w)
y0, y1 = M // 2, int(M * .875); da.rectangle((0, y0, M, y1), fill=0); d.rectangle((0, y0, M, y1), fill=tone(170))
for t in range(4): # tufts
    cx = (t + .5) * M / 4
    for i in range(300):
        r = random.gauss(0, .17); r = max(-.36, min(.36, r)); x = cx + r * M / 4 * .8; l = (y1 - y0) * (.94 - abs(r) * 1.1) * random.uniform(.55, 1); e = r * M / 4 * random.uniform(.2, .7) + random.uniform(-14, 14); c = tone(132 + 112 * (i / 300) * random.uniform(.85, 1.05), random.uniform(-1, 1)); P = [(x + e * (j / 9) ** 1.7, y0 + 4 + l * j / 9) for j in range(10)]
        for j, (a_, b_) in enumerate(zip(P, P[1:])): w = max(2, round(8 * (1 - j / 9.5))); d.line([a_, b_], fill=c, width=w); da.line([a_, b_], fill=255, width=w)
h = M // 4; d.rectangle((0, y1, h, M), fill=(9, 7, 8))
for r in range(24): # the eye: small facets
    for q in range(40): x, y = (q + .5 * (r % 2)) * h / 38, y1 + r * (M - y1) / 23; R = 5; d.ellipse((x - R, y - R, x + R, y + R), fill=(22 + r // 2, 16, 18)); d.ellipse((x - 3, y - 4, x, y - 1), fill=(66, 52, 48))
for y in range(y1, M): v = 205 - 60 * ((y - y1) / (M - y1)) + random.uniform(-7, 7); d.line((h, y, M, y), fill=tone(v))
for i in range(900): x, y = random.uniform(h, M), random.uniform(y1, M); d.line((x, y, x + random.uniform(-6, 6), y + random.uniform(8, 40)), fill=tone(random.uniform(105, 225)), width=2)
f = f.resize((n, n), Image.LANCZOS); f.putalpha(al.resize((n, n), Image.LANCZOS)); f.save(T + 'T_moth_fur.png'); b = Image.new('RGB', (n, n), (40, 60, 40)); b.paste(f, (0, 0), f); b.resize((768, 768)).save(O + 'fur.jpg')
