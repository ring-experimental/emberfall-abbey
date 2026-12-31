# dressed stone that repeats, sewn from the clean faces of a scan (Quixel "Historic Medieval Church Ruin Window Stone Modular 01", Fab standard licence: the result stays out of the public repository like its source)
#   blender -b --factory-startup -P unreal/tools/qstone.py      Export/quixel/Textures/T_xjsmej0_4k_*.png -> Export/tex/T_qstone_{diff,arm,nor}.png  (1.24 m to a side)
import bpy, numpy as np, os
R = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'Export')) + os.sep; Q = R + 'quixel/Textures/T_xjsmej0_4k_'; rng = np.random.default_rng(4); N, B, O = 2048, 380, 100
def load(n): i = bpy.data.images.load(Q + n + '.png'); i.colorspace_settings.name = 'Non-Color'; a = np.empty(i.size[0] * i.size[1] * 4, 'f4'); i.pixels.foreach_get(a); return a.reshape(i.size[1], i.size[0], 4)[::-1, :, :3]
S = np.concatenate([load('B'), load('N'), load('ORM')], 2); k = S.shape[0] / 1000
CLEAN = [(146, 252, 280, 448), (294, 252, 450, 360), (446, 602, 612, 710), (8, 604, 120, 698), (470, 722, 518, 812)]; P = [S[int(b * k):int(d * k), int(a * k):int(c * k)] for a, b, c, d in CLEAN]; P = [p for p in P if min(p.shape[:2]) >= B]
m = np.mean([p[..., :3].mean((0, 1)) for p in P], 0); P = [np.concatenate([p[..., :3] * (.25 + .75 * m / p[..., :3].mean((0, 1))), p[..., 3:]], 2) for p in P]; print('pieces', [p.shape for p in P])
out = np.zeros((N, N, 9), 'f4'); got = np.zeros((N, N), 'f4'); st = B - O; ar = np.array([p.shape[0] * p.shape[1] for p in P], float); ar /= ar.sum(); r = np.clip((np.minimum(np.arange(B), np.arange(B)[::-1]) - 14) / 34, 0, 1); r = r * r * (3 - 2 * r); W = np.minimum(r[:, None], r[None]); n = int(np.ceil(N / st))
for j in range(n):
    for i in range(n):
        y, x = np.arange(j * N // n, j * N // n + B) % N, np.arange(i * N // n, i * N // n + B) % N; have = out[np.ix_(y, x)]; g = got[np.ix_(y, x)]; best = None
        for _ in range(90):
            p = P[rng.choice(len(P), p=ar)]; a, b = rng.integers(p.shape[0] - B + 1), rng.integers(p.shape[1] - B + 1); q = p[a:a + B, b:b + B]; e = (((q[::4, ::4, :3] - have[::4, ::4, :3]) ** 2).sum(2) * (g[::4, ::4] > .5)).sum()
            if best is None or e < best[0]: best = (e, q)
        e = ((best[1][..., :3] - have[..., :3]) ** 2).sum(2) + 1e-4; w = np.ones((B, B)) # the seam goes where both agree
        for t in range(4): # left, top, right, bottom
            E, G = np.rot90(e, -t), np.rot90(g, -t); m = np.ones((B, B))
            if (G[:, :O // 2] > .5).mean() < .9: continue
            c = E[:, 4:O].copy()
            for k in range(1, B): q = c[k - 1]; c[k] += np.minimum(q, np.minimum(np.append(q[1:], 9e9), np.append(9e9, q[:-1])))
            k = int(np.argmin(c[-1]))
            for l in range(B - 1, -1, -1):
                if l < B - 1: u = max(0, k - 1); k = u + int(np.argmin(c[l, u:k + 2]))
                m[l] = np.clip((np.arange(B) - 4 - k) / 5 + .5, 0, 1)
            w = np.minimum(w, np.rot90(m, t))
        w = np.where(g > .01, w, 1)[..., None]; out[np.ix_(y, x)] = have * (1 - w) + best[1] * w; got[np.ix_(y, x)] = 1
def low(a, s): # soft copy, round the corner
    f = np.fft.rfft2(a, axes=(0, 1)); u = np.exp(-2 * (np.pi * s) ** 2 * (np.fft.fftfreq(N)[:, None] ** 2 + np.fft.rfftfreq(N)[None] ** 2)); return np.fft.irfft2(f * u[..., None], s=(N, N), axes=(0, 1))
c = out[..., :3]; L = low(c, 40); c = np.clip(c * (.1 + .9 * L.mean((0, 1)) / L), 0, 1); nn = out[..., 3:6] * 2 - 1; nn -= low(nn, 120) * [1, 1, 0]; nn /= np.linalg.norm(nn, axis=2, keepdims=True); nn = nn * .5 + .5; nn[..., 1] = 1 - nn[..., 1] # to the green of the other sets
for name, a in (('diff', c), ('arm', out[..., 6:]), ('nor', nn)):
    i = bpy.data.images.new(name, N, N, alpha=False); i.colorspace_settings.name = 'Non-Color'; i.pixels.foreach_set(np.concatenate([a, np.ones((N, N, 1))], 2)[::-1].astype('f4').ravel()); i.filepath_raw = R + f'tex/T_qstone_{name}.png'; i.file_format = 'PNG'; i.save()
print('mean colour', c.mean((0, 1)).round(3), 'linear', (c ** 2.2).mean((0, 1)).round(4), 'rough', out[..., 7].mean())
