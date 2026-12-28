# Rebuilds the exported characters so that Unreal reads each as ONE skeletal mesh:
#   one skeleton (bones without scale, root on the ground), one skin, rigid parts skinned to their bone, metres.
#   <Blender>/python/bin/python.exe unreal/tools/chars.py [name ...]     Export/chars/*.glb -> Export/chars_ue/*.glb
import json, struct, sys, os, re
import numpy as np
HERE = os.path.dirname(os.path.abspath(__file__)); SRC = os.path.join(HERE, '../Export/chars'); OUT = os.path.join(HERE, '../Export/chars_ue'); FPS = 30
CT = {5120: np.int8, 5121: np.uint8, 5122: np.int16, 5123: np.uint16, 5125: np.uint32, 5126: np.float32}; NC = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4, 'MAT4': 16}

def quat_mat(q):
    q = q / np.linalg.norm(q, axis=-1, keepdims=True); x, y, z, w = np.moveaxis(q, -1, 0)
    return np.stack([np.stack([1-2*(y*y+z*z), 2*(x*y-z*w), 2*(x*z+y*w)], -1), np.stack([2*(x*y+z*w), 1-2*(x*x+z*z), 2*(y*z-x*w)], -1), np.stack([2*(x*z-y*w), 2*(y*z+x*w), 1-2*(x*x+y*y)], -1)], -2)
def mat_quat(M):  # stable for any rotation
    m = M; t = np.stack([1+m[...,0,0]+m[...,1,1]+m[...,2,2], 1+m[...,0,0]-m[...,1,1]-m[...,2,2], 1-m[...,0,0]+m[...,1,1]-m[...,2,2], 1-m[...,0,0]-m[...,1,1]+m[...,2,2]], -1)
    k = t.argmax(-1); s = np.sqrt(np.maximum(np.take_along_axis(t, k[...,None], -1)[...,0], 1e-12)) * 2
    a, b, c = m[...,2,1]-m[...,1,2], m[...,0,2]-m[...,2,0], m[...,1,0]-m[...,0,1]; p, q, r = m[...,0,1]+m[...,1,0], m[...,0,2]+m[...,2,0], m[...,1,2]+m[...,2,1]
    C = [np.stack([a/s, b/s, c/s, s/4], -1), np.stack([s/4, p/s, q/s, a/s], -1), np.stack([p/s, s/4, r/s, b/s], -1), np.stack([q/s, r/s, s/4, c/s], -1)]
    o = np.select([(k == i)[...,None] for i in range(4)], C); return o / np.linalg.norm(o, axis=-1, keepdims=True)
def rigid(M):  # nearest rotation (keeps the place), and the uniform scale that was in it
    A = M[...,:3,:3]; s = np.cbrt(np.abs(np.linalg.det(A))); U, _, V = np.linalg.svd(A); R = U @ V; f = np.linalg.det(R) < 0
    if f.any(): U = U.copy(); U[f] *= np.array([1, 1, -1]); R = U @ V
    O = np.zeros(M.shape); O[...,:3,:3] = R; O[...,:3,3] = M[...,:3,3]; O[...,3,3] = 1; return O, s

class Glb:
    def __init__(s, f):
        b = open(f, 'rb').read(); n = struct.unpack('<I', b[12:16])[0]; s.g = json.loads(b[20:20+n]); s.b = b[28+n:]
    def acc(s, i):
        a = s.g['accessors'][i]; v = s.g['bufferViews'][a['bufferView']]; t = np.dtype(CT[a['componentType']]); n = NC[a['type']]; o = v.get('byteOffset', 0) + a.get('byteOffset', 0); st = v.get('byteStride', t.itemsize*n)
        A = np.ndarray((a['count'], n), t, s.b, o, (st, t.itemsize)).copy()
        return A.astype(np.float64) / np.iinfo(t).max if a.get('normalized') else A

def convert(name):
    G = Glb(f'{SRC}/{name}.glb'); g = G.g; N = g['nodes']; par = {c: i for i, x in enumerate(N) for c in x.get('children', [])}
    order = []; st = [i for i in range(len(N)) if i not in par]
    while st: i = st.pop(0); order.append(i); st += N[i].get('children', [])
    T0 = np.array([x.get('translation', [0, 0, 0]) for x in N], float); R0 = np.array([x.get('rotation', [0, 0, 0, 1]) for x in N], float); S0 = np.array([x.get('scale', [1, 1, 1]) for x in N], float)
    assert not any('matrix' in x for x in N)
    def world(T, R, S):  # arrays [frames, nodes, .]
        L = np.zeros(T.shape[:2] + (4, 4)); L[..., :3, :3] = quat_mat(R) * S[..., None, :]; L[..., :3, 3] = T; L[..., 3, 3] = 1; W = L.copy()
        for i in order:
            if i in par: W[:, i] = W[:, par[i]] @ L[:, i]
        return W
    W0 = world(T0[None], R0[None], S0[None])[0]
    skins = g['skins']; J = list(dict.fromkeys(j for s in skins for j in s['joints'])); IB = [{j: G.acc(s['inverseBindMatrices'])[k].reshape(4, 4).T.astype(float) for k, j in enumerate(s['joints'])} for s in skins]
    socks = [i for i, x in enumerate(N) if x.get('name') in ('sock_R', 'sock_L')]
    isj = set(J) | set(socks)
    def up(i):
        i = par.get(i)
        while i is not None and i not in isj: i = par.get(i)
        return i
    bones = [i for i in order if i in isj]  # parents first
    # bind pose in the space of skin 0, stood up like the node tree: M maps the mesh space to the scene
    B = {j: np.linalg.inv(IB[0][j]) for j in IB[0]}; root = skins[0]['joints'][0]
    def static(i):  # is there no joint above
        return up(i) is None
    cand = [j for j in skins[0]['joints'] if static(j)]; M = W0[cand[0]] @ IB[0][cand[0]]
    TS = []  # places every other skin into the space of skin 0
    for k, ib in enumerate(IB):
        if not any(j in B for j in ib): j = skins[k]['joints'][0]; TS.append(np.linalg.inv(M) @ W0[j] @ ib[j]); print(f'  {name} skin {k}: own bones'); continue
        D = np.array([B[j] @ ib[j] for j in ib if j in B]); med = np.median(D, 0); TS.append(med); print(f'  {name} skin {k}: spread {np.abs(D - med).max() / max(1e-9, np.abs(med).max()):.2e}')
    for s, ib in zip(TS, IB):
        for j in ib:
            if j not in B: B[j] = s @ np.linalg.inv(ib[j])
    # the bind pose must have the size the bones have while they move
    sc = lambda X: np.cbrt(abs(np.linalg.det(X[:3, :3]))); used = set()
    for x in N:
        if 'mesh' in x and 'skin' in x:
            for p in g['meshes'][x['mesh']]['primitives']: used |= {skins[x['skin']]['joints'][k] for k in np.unique(G.acc(p['attributes']['JOINTS_0'])[G.acc(p['attributes']['WEIGHTS_0']) > 0])}
    ra = np.array([sc(W0[j]) / sc(M @ B[j]) for j in used]); k = np.median(ra); print(f'  {name}: size of moving bones / bind pose {ra.min():.4f}..{ra.max():.4f}')
    M = np.diag([k, k, k, 1]) @ M; low = min((M @ TS[x['skin']] @ np.append(q, 1))[1] for x in N if 'mesh' in x and 'skin' in x for p in g['meshes'][x['mesh']]['primitives'] for q in G.acc(p['attributes']['POSITION'])); M = np.array([[1, 0, 0, 0], [0, 1, 0, -low], [0, 0, 1, 0], [0, 0, 0, 1.]]) @ M
    rest = {j: M @ B[j] for j in J}
    for i in bones:
        if i not in rest: p = up(i); rest[i] = rest[p] @ np.linalg.inv(W0[p]) @ W0[i]
    C, Sc = rigid(np.array([rest[i] for i in bones])); idx = {i: k for k, i in enumerate(bones)}; pa = [idx[up(i)] if up(i) is not None else -1 for i in bones]
    # names without the counters the converter appended
    nm = []
    for i in bones:
        n = re.sub(r'_0?\d+(_0)?$', '', N[i].get('name', 'bone')) or 'bone'; n = re.sub(r'[^A-Za-z0-9_]+', '_', n).strip('_') or 'bone'
        if n.lower() == 'root': n = 'root_src'
        k, b = 2, n
        while n.lower() in [q.lower() for q in nm]: n = f'{b}_n{k}'; k += 1
        nm.append(n)
    # ---- geometry
    prims = {}
    for i, x in enumerate(N):
        if 'mesh' not in x: continue
        for p in g['meshes'][x['mesh']]['primitives']:
            A = p['attributes']; P = G.acc(A['POSITION']).astype(float); n = len(P); Nn = G.acc(A['NORMAL']).astype(float) if 'NORMAL' in A else None; UV = G.acc(A['TEXCOORD_0']).astype(np.float32) if 'TEXCOORD_0' in A else np.zeros((n, 2), np.float32)
            if 'skin' in x:
                X = M @ TS[x['skin']]; jo = np.array([idx[j] for j in skins[x['skin']]['joints']]); JJ = jo[G.acc(A['JOINTS_0']).astype(int)]; WW = G.acc(A['WEIGHTS_0']).astype(float); WW /= np.maximum(WW.sum(1, keepdims=True), 1e-9)
            else:
                b = i if i in isj else up(i); assert b is not None, x; X = rest[b] @ np.linalg.inv(W0[b]) @ W0[i]; JJ = np.zeros((n, 4), int); JJ[:, 0] = idx[b]; WW = np.zeros((n, 4)); WW[:, 0] = 1
            P = P @ X[:3, :3].T + X[:3, 3]; I = G.acc(p['indices']).ravel().astype(np.uint32) if 'indices' in p else np.arange(n, dtype=np.uint32)
            if np.linalg.det(X[:3, :3]) < 0: I = I.reshape(-1, 3)[:, ::-1].ravel()
            if Nn is not None: Nn = Nn @ np.linalg.inv(X[:3, :3]); Nn /= np.maximum(np.linalg.norm(Nn, axis=1, keepdims=True), 1e-9)
            else: Nn = np.tile([0, 1., 0], (n, 1))
            JJ[WW == 0] = 0; prims.setdefault(p.get('material', 0), []).append((P, Nn, UV, JJ, WW, I))
    allP = np.concatenate([q[0] for v in prims.values() for q in v]); lo, hi = allP.min(0), allP.max(0)
    # ---- clips
    acts = []; full = []
    for a in g.get('animations', []):
        ch = [(c['target']['node'], c['target']['path'], a['samplers'][c['sampler']]) for c in a['channels']]; ts = [(n, p, G.acc(s['input']).ravel().astype(float), G.acc(s['output']).astype(float), s.get('interpolation', 'LINEAR')) for n, p, s in ch]
        d = max(t[-1] for _, _, t, _, _ in ts); F = max(2, int(round(d * FPS)) + 1); tm = np.arange(F) / FPS; T, R, S = (np.repeat(q[None], F, 0) for q in (T0, R0, S0))
        for n, p, t, v, ip in ts:
            assert ip != 'CUBICSPLINE'
            if len(t) == 1: o = np.repeat(v[:1], F, 0)
            else:
                k = np.clip(np.searchsorted(t, tm, 'right') - 1, 0, len(t) - 2); f = np.clip((tm - t[k]) / (t[k+1] - t[k]), 0, 1)[:, None]
                if ip == 'STEP': f = np.floor(f)
                q0, q1 = v[k], v[k+1]
                if p == 'rotation': q1 = np.where((q0 * q1).sum(1, keepdims=True) < 0, -q1, q1)
                o = q0 + (q1 - q0) * f
            {'translation': T, 'rotation': R, 'scale': S}[p][:, n] = o
        Wa = world(T, R, S); Cw, _ = rigid(Wa[:, bones]); acts.append((a['name'], tm, Cw)); full.append(Wa[F // 2])
    # ---- write: root bone at the origin, then the tree
    blob = bytearray(); views, accs = [], []
    def put(A, ty, ct, target=None, mm=False):
        A = np.ascontiguousarray(A); blob.extend(b'\0' * (-len(blob) % 4)); v = {'buffer': 0, 'byteOffset': len(blob), 'byteLength': A.nbytes}
        if target: v['target'] = target
        views.append(v); blob.extend(A.tobytes()); a = {'bufferView': len(views)-1, 'componentType': ct, 'count': len(A), 'type': ty}
        if mm: a['min'] = np.atleast_2d(A.T).min(1).tolist() if A.ndim > 1 else [float(A.min())]; a['max'] = np.atleast_2d(A.T).max(1).tolist() if A.ndim > 1 else [float(A.max())]
        accs.append(a); return len(accs)-1
    def loc(Cw):  # [F, bones, 4, 4] world -> local
        inv = np.linalg.inv(Cw); return np.stack([Cw[:, k] if pa[k] < 0 else inv[:, pa[k]] @ Cw[:, k] for k in range(len(bones))], 1)
    L = loc(C[None])[0]; Q = mat_quat(L[:, :3, :3]); nodes = [{'name': 'root', 'children': [k+1 for k in range(len(bones)) if pa[k] < 0]}]
    for k in range(len(bones)):
        n = {'name': nm[k], 'translation': L[k, :3, 3].tolist(), 'rotation': Q[k].tolist()}; c = [m+1 for m in range(len(bones)) if pa[m] == k]
        if c: n['children'] = c
        nodes.append(n)
    ibm = np.concatenate([np.eye(4)[None], np.linalg.inv(C)]).transpose(0, 2, 1).astype(np.float32); ibm[:, :, 3] = np.array([0, 0, 0, 1])
    mp = []
    for m, v in prims.items():
        off = np.cumsum([0] + [len(q[0]) for q in v]); P, Nn, UV, JJ, WW = (np.concatenate([q[k] for q in v]) for k in range(5)); I = np.concatenate([q[5] + o for q, o in zip(v, off)]).astype(np.uint32)
        JJ = np.where(WW > 0, JJ + 1, 0)
        mp.append({'attributes': {'POSITION': put(P.astype(np.float32), 'VEC3', 5126, 34962, True), 'NORMAL': put(Nn.astype(np.float32), 'VEC3', 5126, 34962), 'TEXCOORD_0': put(UV.astype(np.float32), 'VEC2', 5126, 34962), 'JOINTS_0': put(JJ.astype(np.uint16), 'VEC4', 5123, 34962), 'WEIGHTS_0': put(WW.astype(np.float32), 'VEC4', 5126, 34962)}, 'indices': put(I, 'SCALAR', 5125, 34963), 'material': m})
    nodes.append({'name': name, 'mesh': 0, 'skin': 0}); an = []
    for nme, tm, Cw in acts:
        l = loc(Cw); q = mat_quat(l[:, :, :3, :3]); sg = np.cumprod(np.where((q[1:] * q[:-1]).sum(-1) < 0, -1, 1), 0); q[1:] *= sg[..., None]; ti = put(tm.astype(np.float32), 'SCALAR', 5126, mm=True); sm, ch = [], []
        for k in range(len(bones)):
            for path, A, ty in (('translation', l[:, k, :3, 3], 'VEC3'), ('rotation', q[:, k], 'VEC4')):
                sm.append({'input': ti, 'output': put(A.astype(np.float32), ty, 5126), 'interpolation': 'LINEAR'}); ch.append({'sampler': len(sm)-1, 'target': {'node': k+1, 'path': path}})
        an.append({'name': nme, 'samplers': sm, 'channels': ch})
    out = {'asset': {'version': '2.0', 'generator': 'emberfall chars.py'}, 'scene': 0, 'scenes': [{'nodes': [0, len(nodes)-1]}], 'nodes': nodes, 'meshes': [{'name': name, 'primitives': mp}], 'skins': [{'joints': list(range(len(bones)+1)), 'skeleton': 0, 'inverseBindMatrices': put(ibm.reshape(-1, 16), 'MAT4', 5126)}], 'animations': an}
    for k in ('materials', 'textures', 'samplers', 'extensionsUsed'):
        if k in g: out[k] = g[k]
    if 'images' in g:
        out['images'] = []
        for im in g['images']:
            im = dict(im)
            if 'bufferView' in im: v = g['bufferViews'][im['bufferView']]; o = v.get('byteOffset', 0); blob.extend(b'\0' * (-len(blob) % 4)); views.append({'buffer': 0, 'byteOffset': len(blob), 'byteLength': v['byteLength']}); blob.extend(G.b[o:o+v['byteLength']]); im['bufferView'] = len(views)-1
            out['images'].append(im)
    out['bufferViews'], out['accessors'] = views, accs; blob.extend(b'\0' * (-len(blob) % 4)); out['buffers'] = [{'byteLength': len(blob)}]; js = json.dumps(out, separators=(',', ':')).encode(); js += b' ' * (-len(js) % 4)
    os.makedirs(OUT, exist_ok=True)
    with open(f'{OUT}/{name}.glb', 'wb') as f: f.write(struct.pack('<III', 0x46546C67, 2, 28 + len(js) + len(blob)) + struct.pack('<II', len(js), 0x4E4F534A) + js + struct.pack('<II', len(blob), 0x004E4942) + blob)
    # check: skin the first picture of the first clip both ways and compare
    h = hi - lo; worst = (0, ''); iC = np.linalg.inv(C)
    for (nme, tm, Cw), Wf in zip(acts, full):
        A = Cw[len(tm) // 2] @ iC; new = []; old = []
        for i, x in enumerate(N):
            if 'mesh' not in x: continue
            for p in g['meshes'][x['mesh']]['primitives']:
                P = G.acc(p['attributes']['POSITION']).astype(float); P = np.c_[P, np.ones(len(P))][::7]
                if 'skin' not in x: old.append(P @ Wf[i].T); continue
                ib = IB[x['skin']]; jo = skins[x['skin']]['joints']; X = np.array([Wf[j] @ ib[j] for j in jo]); w = G.acc(p['attributes']['WEIGHTS_0']).astype(float)[::7]; w /= np.maximum(w.sum(1, keepdims=True), 1e-9); old.append(np.einsum('vk,vkij,vj->vi', w, X[G.acc(p['attributes']['JOINTS_0'])[::7].astype(int)], P))
        for v in prims.values():
            for q in v: P = np.c_[q[0], np.ones(len(q[0]))][::7]; new.append(np.einsum('vk,vkij,vj->vi', q[4][::7], A[q[3][::7]], P))
        # same order of parts in both lists when every material has one part; otherwise compare by size of the whole
        o, n_ = np.concatenate(old)[:, :3], np.concatenate(new)[:, :3]; key = lambda Z: Z[np.lexsort(np.round(Z, 4).T)]; e = np.abs(o - n_).max() if len(prims) == len(old) else max(np.abs(o.min(0) - n_.min(0)).max(), np.abs(o.max(0) - n_.max(0)).max())
        if e > worst[0]: worst = (e, nme)
    print(f'  {name}: largest difference to the original in the middle of every clip {worst[0] * 1000:.2f} mm ({worst[1]})')
    print(f'  {name}: bones {len(bones)+1}, size {np.round(h, 2)}, y {lo[1]:.2f}..{hi[1]:.2f}, bone scale {Sc.min():.4f}..{Sc.max():.4f}, clips {len(acts)}, {os.path.getsize(f"{OUT}/{name}.glb")/1e6:.1f} MB')
if __name__ == '__main__':
    for n in sys.argv[1:] or sorted(f[:-4] for f in os.listdir(SRC) if f.endswith('.glb')): convert(n)
