# the maps of the game, drawn in ink on old paper from what one can walk on (script word "plan" -> Saved/plan_<place>.bin):  python unreal/tools/maps.py   -> Content/Emberfall/Data/maps/*.jpg, maps.json   (Blender's Python does the sums)
import os, sys, json, subprocess
R = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')) + '/'; O = R + 'Emberfall/Content/Emberfall/Data/'; W = R + 'Export/raw/map_'
FL = {'belfry': ['종루의 문턱', '매달린 회랑', '납골당', '잠긴 성가대', '종의 바닥'], 'cradle': ['재의 턱', '단야장', '흑요석 갱도', '산의 목', '요람'], 'cruise': ['해무리 갑판', '함교', '객실 갑판 위층', '객실 갑판', '중앙 공원과 산책 갑판', '아케이드', '연회층', '승무원 통로', '기관실'], 'abbey': ['수도원과 해안'], 'walk': ['종의 방', '지붕길', '종탑 계단', '조타실', '본당과 공방', '공방 아래', '갈비뼈 성당']}
if '--sums' not in sys.argv:
    from PIL import Image
    r = subprocess.run(['C:/Program Files/Blender Foundation/Blender 5.2/5.2/python/bin/python.exe', os.path.abspath(__file__), '--sums'])
    if r.returncode: sys.exit(r.returncode)
    os.makedirs(O + 'maps', exist_ok=True); L = json.load(open(W + 'list.json', encoding='utf8'))
    for k, w, h in L['raw']: Image.frombytes('RGB', (w, h), open(W + k, 'rb').read()).save(f'{O}maps/{k}.jpg', quality=88)
    json.dump(L['maps'], open(O + 'maps.json', 'w', encoding='utf8'), ensure_ascii=False, separators=(',', ':')); print(len(L['raw']), 'maps', sum(os.path.getsize(f'{O}maps/{k}.jpg') for k, _, _ in L['raw']) >> 10, 'KB'); sys.exit()
import numpy as np
def blur(x, s): p = int(s * 4) + 2; x = np.pad(x, p, mode='edge'); f = np.fft.rfft2(x); a, b = np.fft.fftfreq(x.shape[0])[:, None], np.fft.rfftfreq(x.shape[1])[None]; return np.fft.irfft2(f * np.exp(-2 * (np.pi * s) ** 2 * (a * a + b * b)), x.shape)[p:-p, p:-p]
def up(x, n): # bilinear
    h, w = x.shape; j, i = [np.clip((np.arange(q * n) + .5) / n - .5, 0, q - 1) for q in (h, w)]; a, b = j.astype(int), i.astype(int); c, d = np.minimum(a + 1, h - 1), np.minimum(b + 1, w - 1); u, v = (j - a)[:, None], (i - b)[None]; return (x[a][:, b] * (1 - v) + x[a][:, d] * v) * (1 - u) + (x[c][:, b] * (1 - v) + x[c][:, d] * v) * u
def big(m, H, least, dh, roof=9): # only what is large enough and hangs together, so that the tops of tables and walls are left out
    h, w = m.shape; seen = np.zeros(m.shape, bool); out = np.zeros(m.shape, bool)
    for s in np.flatnonzero(m):
        if seen.flat[s]: continue
        seen.flat[s] = True; q = [int(s)]
        for c in q:
            y, x = divmod(c, w); t = H[y, x]
            for ny, nx in ((y - 1, x), (y + 1, x), (y, x - 1), (y, x + 1)):
                if 0 <= ny < h and 0 <= nx < w and m[ny, nx] and not seen[ny, nx] and abs(H[ny, nx] - t) < dh: seen[ny, nx] = True; q.append(ny * w + nx)
        ys, xs = np.divmod(np.array(q), w); full = len(q) / ((np.ptp(ys) + 1) * (np.ptp(xs) + 1)) # the top of a roof is a bare box: nobody gets there
        if len(q) >= least and not (full > roof and len(q) > least): out.flat[q] = True
    return out
rng = np.random.default_rng(5); ss = lambda a, b, x: (lambda t: t * t * (3 - 2 * t))(np.clip((x - a) / (b - a), 0, 1))
def paper(h, w):
    n = sum(blur(rng.standard_normal((h, w)), s) * s * k for s, k in ((1, .5), (5, 1), (30, 1.4), (90, 1.6))); e = np.minimum.outer(np.minimum(np.arange(h), np.arange(h)[::-1]), np.full(w, 1e9)); e = np.minimum(e, np.minimum(np.arange(w), np.arange(w)[::-1])[None]); n = np.clip(n - np.median(n), -2.2, 2.2); v = 1 + n * .045 - .42 * np.exp(-e / 26) ; return np.array([.68, .56, .40])[None, None] * v[..., None], n
INK = np.array([.16, .095, .05]); raw, maps = [], {}
mix = lambda c, t, k: c * (1 - k[..., None]) + np.asarray(t) * k[..., None]
for key in ('abbey', 'belfry', 'cradle', 'cruise', 'walk'):
    a = np.fromfile(f'{R}Emberfall/Saved/plan_{key}.bin', np.float32); x0, z0, st, nx, nz, nf = a[:6]; nx, nz, nf = int(nx), int(nz), int(nf); p = 6; F = []
    for f in range(nf): F.append((float(a[p]), a[p + 1:p + 1 + nx * nz].reshape(nz, nx).astype(float))); p += 1 + nx * nz
    J = json.load(open(f'{O}{key}.json', encoding='utf8')) if key != 'abbey' else {}
    M = [big(h > -900, h, int((14 if key != 'abbey' else 12) / st / st), .9, 9 if key != 'walk' or k == 6 else .77 if k == 2 else .86) for k, (_, h) in enumerate(F)]
    if key == 'abbey': G, T = [a[p + k * nx * nz:p + (k + 1) * nx * nz].reshape(nz, nx).astype(float) for k in (0, 1)]; bb = (0, nz, 0, nx)
    else: al = np.any(M, 0); j, i = np.flatnonzero(al.any(1)), np.flatnonzero(al.any(0)); pad = int(3 / st); bb = (max(j[0] - pad, 0), min(j[-1] + pad, nz), max(i[0] - pad, 0), min(i[-1] + pad, nx))
    cut = lambda q: q[bb[0]:bb[1], bb[2]:bb[3]]; n = 4 if key == 'abbey' else 2; D = {'n': {'abbey': '잿불 수도원', 'belfry': '가라앉은 종루', 'cradle': '불의 요람', 'cruise': '해무리호', 'walk': '걷는 수도원'}[key], 'r': [round(float(v), 2) for v in (x0 + bb[2] * st, z0 + bb[0] * st, x0 + bb[3] * st, z0 + bb[1] * st)], 'f': []}
    for f, (y, h) in enumerate(F):
        m = blur(up(cut(M[f]).astype(float), n), 1.6 if n == 2 else 1.3); c, ns = paper(*m.shape); jj, ii = np.mgrid[:m.shape[0], :m.shape[1]]; edge = np.exp(-((m - .5) / .2) ** 2); near = blur(m, 11)
        if key == 'abbey':
            g, t = up(cut(G), n), up(cut(np.maximum(T, G)), n); gs = blur(g, 5); gy, gx = np.gradient(gs); sh = np.clip((gx * .7 + gy * .7) * 5, -.8, .8); sea = ss(.35, -.35, gs); c = c * (1 + sh * .42 * (1 - sea))[..., None]; c = mix(c, [.33, .36, .33], sea * .62); wv = (np.sin(jj * .42 + np.sin(ii * .045) * 2.2 + ns) > .93) * ss(.0, 1, -gs); c = mix(c, INK, wv * .22); c = mix(c, INK, np.exp(-(gs / .16) ** 2) * .75)
            lv = np.abs((gs / 4 + .5) % 1 - .5) * 4 / np.maximum(np.hypot(gx, gy), .02); c = mix(c, INK, np.exp(-(lv / .9) ** 2) * .22 * (1 - sea) * (gs > 1)); st_ = blur(((t - g) > 2.2).astype(float), 1.2); wall = ss(.35, .6, st_) * (1 - ss(.35, .65, m)); roof = ss(.35, .6, st_) * ss(.35, .65, m); c = mix(c, [.80, .69, .50], roof * .55); c = mix(c, INK, wall * .74); e = np.exp(-((st_ - .5) / .2) ** 2); c = mix(c, INK, e * .55)
        else:
            hat = (np.abs(((ii + jj) / 7) % 1 - .5) < .13) * ss(.02, .3, near) * (1 - ss(.4, .5, m)); c = mix(c, c * .62, ss(0, .45, near) * (1 - ss(.4, .6, m))); c = mix(c, INK, hat * .32); H = np.where(cut(M[f]), cut(h), y); hh = blur(up(H, n), 2); c = mix(c, np.array([.86, .76, .57]) * (1 + ns[..., None] * .03), ss(.4, .6, m) * .85); c = c * (1 + np.clip((hh - y) * .05, -.22, .12) * ss(.4, .6, m))[..., None]
            gy, gx = np.gradient(hh); sl = np.hypot(gx, gy) * n / st; stair = ss(.3, .5, sl) * ss(.6, .8, m); c = mix(c, INK, stair * (np.abs((hh / .36) % 1 - .5) < .16) * .5); c = mix(c, INK, edge * .85)
        k = f'{key}_{f}'; c = np.clip(c, 0, 1); open(W + k, 'wb').write((c * 255).astype(np.uint8).tobytes()); raw.append((k, m.shape[1], m.shape[0]))
        hi = (y + F[f - 1][0]) / 2 if f else 999; lo = (y + F[f + 1][0]) / 2 if f + 1 < nf else -999; L = []
        for r in J.get('ROOMS', []):
            if (r['f'] == f) if 'f' in r else lo <= r.get('y', 0) + .1 < hi:
                q = [r['n'], (r['r'][0] + r['r'][1]) / 2, (r['r'][2] + r['r'][3]) / 2]
                if not any(q[0] == v[0] and abs(q[1] - v[1]) + abs(q[2] - v[2]) < 90 for v in L): L.append(q)
        if key == 'abbey': L = [['재의 성채', 84, -80], ['무너진 내진', -28, -36], ['침묵의 회랑', 17, 14], ['거인의 묘지', 72, 4], ['난파선 해안', -28, 108], ['절벽 순례길', 28, 88], ['수도원 앞 황야', 30, 62], ['순례자의 성소', -38, 21]]
        if key == 'walk': L = [[['종의 방', 0, 0]], [['지붕길', 12, 90]], [['종탑', 0, 27]], [['조타실', 24, 46]], [['걷는 문턱', -20, 69], ['촛불의 본당', 0, 60], ['밀랍 공방', -27, 42]], [['공방 아래', -33, 30]], [['갈비뼈 성당', 0, 30]]][f]
        D['f'].append({'n': FL[key][f], 'lo': lo, 'hi': hi, 't': [[v[0], round(v[1], 1), round(v[2], 1)] for v in L]})
    maps[key] = D; print(key, D['r'], [int(m.sum() * st * st) for m in M])
json.dump({'raw': raw, 'maps': maps}, open(W + 'list.json', 'w', encoding='utf8'), ensure_ascii=False)
