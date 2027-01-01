# Do the moth's wings run through one another?   <Blender>/python/bin/python.exe unreal/tools/moth_check.py [clip ...]   reads Export/chars_ue/moth.glb as the game does and counts, picture by picture, the edges of one wing that pierce another
import json, os, struct, sys
import numpy as np
H = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')); b = open(H + '/Export/chars_ue/moth.glb', 'rb').read(); n = struct.unpack('<I', b[12:16])[0]; g = json.loads(b[20:20 + n]); D = b[28 + n:]
def acc(i): a = g['accessors'][i]; v = g['bufferViews'][a['bufferView']]; k = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4, 'MAT4': 16}[a['type']]; t = {5126: '<f4', 5125: '<u4', 5123: '<u2'}[a['componentType']]; return np.frombuffer(D, t, a['count'] * k, v['byteOffset']).reshape(-1, k)
N = [q['name'] for q in g['nodes']]; PAR = {c: i for i, q in enumerate(g['nodes']) for c in q.get('children', [])}; pr = g['meshes'][0]['primitives'][0]; at = pr['attributes']; P, J, W = acc(at['POSITION']).astype(float), acc(at['JOINTS_0']), acc(at['WEIGHTS_0']).astype(float); I = acc(pr['indices']).reshape(-1, 3).astype(int); BM = len(g['skins'][0]['joints']); IB = acc(g['skins'][0]['inverseBindMatrices']).reshape(-1, 4, 4).transpose(0, 2, 1).astype(float)
w4 = np.array([N[k][:5] if N[k][:4] in ('fore', 'hind') else '' for k in range(BM)]); main = w4[J[:, 0]]; SETS = {}
for k in ('foreL', 'foreR', 'hindL', 'hindR'):
    T = I[(main[I] == k).all(1)]; far = np.linalg.norm(P[T].mean(1) - P[main == k][0], axis=1) > .45; T = T[far]; E = np.unique(np.sort(np.concatenate([T[:, :2], T[:, 1:], T[:, ::2]]), 1), axis=0); SETS[k] = (T, E)
def mat(t, q): x, y, z, w = q; M = np.eye(4); M[:3, :3] = [[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)], [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)], [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]]; M[:3, 3] = t; return M
def pierce(V, a, b): # edges of a through triangles of b
    E, T = V[SETS[a][1]], V[SETS[b][0]]; el, eh, tl, th = E.min(1), E.max(1), T.min(1), T.max(1); i, j = np.nonzero(((el[:, None] <= th[None]) & (eh[:, None] >= tl[None])).all(-1))
    if not len(i): return 0
    o = E[i, 0]; d = E[i, 1] - o; u = T[j, 1] - T[j, 0]; v = T[j, 2] - T[j, 0]; h = np.cross(d, v); k = (u * h).sum(1); ok = np.abs(k) > 1e-12; k = np.where(ok, k, 1); s = o - T[j, 0]; p = (s * h).sum(1) / k; q = np.cross(s, u); r = (d * q).sum(1) / k; t = (v * q).sum(1) / k; return int((ok & (p > 0) & (r > 0) & (p + r < 1) & (t > 0) & (t < 1)).sum())
STEP = int(os.environ.get("STEP", 2)); PAIRS = [('foreL', 'foreR'), ('hindL', 'hindR'), ('foreL', 'hindR'), ('foreR', 'hindL'), ('foreL', 'hindL'), ('foreR', 'hindR')]; bad = 0
for A in g['animations']:
    if len(sys.argv) > 1 and A['name'] not in sys.argv[1:]: continue
    ch = {(c['target']['node'], c['target']['path']): acc(A['samplers'][c['sampler']]['output']) for c in A['channels']}; F = len(ch[0, 'rotation']); R = []
    for f in range(0, F, STEP):
        G = []
        for k in range(BM): M = mat(ch[k, 'translation'][f], ch[k, 'rotation'][f]); G.append(G[PAR[k]] @ M if k in PAR else M)
        M = np.array(G) @ IB; V = np.einsum('vk,vkij,vj->vi', W, M[J], np.c_[P, np.ones(len(P))])[:, :3]; R.append([pierce(V, a, c) + pierce(V, c, a) for a, c in PAIRS])
    R = np.array(R); lr, fh = R[:, :4].sum(1), R[:, 4:].sum(1); bad += (lr > 0).sum() + (fh > 0).sum(); say = lambda X: f'{(X > 0).sum():3d}/{len(X)} worst {X.max():4d} at {X.argmax() * STEP / 30:.2f} s'; print(f"{A['name']:11s} left-right {say(lr)}   fore-hind {say(fh)}" + (f'   by pair {dict(zip([a + c for a, c in PAIRS], (R > 0).sum(0).tolist()))}' if R.any() else ''))
print('pierced', bad)
