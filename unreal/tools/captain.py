# The liner's captain: an officer's coat, boots and hat (Objaverse 434122d1..., CC BY) worn by the bones of the abbey's skeleton, on the rig and with the clips of the guard.
#   python unreal/tools/captain.py      -> Export/chars_ue/captain.glb    (Blender's Python does the sums)
import json, struct, sys, os, subprocess, io
R = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')) + '/'; W = R + 'unreal/Export/raw/cap_'; PH = R + 'assets-src/polyhaven/textures/'
if '--sums' not in sys.argv:
    from PIL import Image, ImageOps, ImageChops
    os.makedirs(R + 'unreal/Export/raw', exist_ok=True); S = (1024, 1024); g = lambda f: Image.open(PH + f).convert('RGB').resize(S, Image.LANCZOS); lum = lambda f, lo=.5: ImageOps.autocontrast(g(f).convert('L'), 1).point(lambda v: int(255 * (lo + (1 - lo) * v / 255))); mul = lambda l, c: Image.merge('RGB', [l.point(lambda v, k=k: min(255, int(v * k / 255))) for k in c])
    st = ImageOps.autocontrast(g('rusty_metal_sheet/diff.jpg').convert('L'), 2); mix = lambda a, b, m, k: Image.composite(b, a, m.point(lambda v: int(max(0, v - 128) * 2 * k)))
    out = {'coat_c': mix(mul(lum('caban/diff.jpg'), (40, 54, 84)), mul(lum('caban/diff.jpg'), (104, 112, 116)), st, .55), 'coat_n': g('caban/nor.jpg'), 'coat_o': g('caban/arm.jpg'), 'linen_c': mix(mul(lum('rough_linen/diff.jpg', .6), (186, 176, 150)), mul(lum('rough_linen/diff.jpg'), (92, 80, 60)), st, .8), 'linen_n': g('rough_linen/nor.jpg'), 'linen_o': g('rough_linen/arm.jpg')}
    l = lum('rusty_metal_sheet/diff.jpg', .55); out['gold_c'] = mix(mul(l, (226, 172, 86)), mul(l, (92, 84, 58)), ImageOps.invert(st), .7); out['gold_n'] = g('rusty_metal_sheet/nor.jpg'); out['gold_o'] = Image.merge('RGB', [Image.new('L', S, 255), ImageOps.invert(st).point(lambda v: 80 + v * 90 // 255), Image.new('L', S, 235)])
    for k, i in out.items(): i.save(W + k + '.jpg', quality=93)
    sys.exit(subprocess.run(['C:/Program Files/Blender Foundation/Blender 5.2/5.2/python/bin/python.exe', os.path.abspath(__file__), '--sums']).returncode)
import numpy as np
CT = {5121: np.uint8, 5123: np.uint16, 5125: np.uint32, 5126: np.float32}; NC = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4, 'MAT4': 16}
class Glb:
    def __init__(s, f):
        b = open(f, 'rb').read(); n = struct.unpack('<I', b[12:16])[0]; s.g = json.loads(b[20:20 + n]); s.b = b[28 + n:]
    def acc(s, i): a = s.g['accessors'][i]; v = s.g['bufferViews'][a['bufferView']]; t = np.dtype(CT[a['componentType']]); n = NC[a['type']]; return np.ndarray((a['count'], n), t, s.b, v.get('byteOffset', 0) + a.get('byteOffset', 0), (v.get('byteStride', t.itemsize * n), t.itemsize)).copy()
    def mats(s):
        N = s.g['nodes']; par = {c: i for i, x in enumerate(N) for c in x.get('children', [])}; L = []
        for x in N:
            if 'matrix' in x: L.append(np.array(x['matrix'], float).reshape(4, 4).T); continue
            q = np.array(x.get('rotation', [0, 0, 0, 1]), float); a, b, c, w = q; M = np.eye(4); M[:3, :3] = np.array([[1-2*(b*b+c*c), 2*(a*b-c*w), 2*(a*c+b*w)], [2*(a*b+c*w), 1-2*(a*a+c*c), 2*(b*c-a*w)], [2*(a*c-b*w), 2*(b*c+a*w), 1-2*(a*a+b*b)]]) * np.array(x.get('scale', [1, 1, 1])); M[:3, 3] = x.get('translation', [0, 0, 0]); L.append(M)
        def w(i): return (w(par[i]) if i in par else np.eye(4)) @ L[i]
        return [w(i) for i in range(len(N))]
    def bind(s): k = s.g['skins'][0]; B = s.acc(k['inverseBindMatrices']).reshape(-1, 4, 4).transpose(0, 2, 1).astype(float); return {s.g['nodes'][j]['name']: np.linalg.inv(B[i]) for i, j in enumerate(k['joints'])}, [s.g['nodes'][j]['name'] for j in k['joints']]
ss = lambda a, b, x: (lambda t: t * t * (3 - 2 * t))(np.clip((x - a) / (b - a), 0, 1))
G = Glb(R + 'unreal/Export/chars_ue/guard.glb'); GB, GN = G.bind(); gp = {k: m[:3, 3] for k, m in GB.items()}; ix = {n: i for i, n in enumerate(GN)}
out = {} # material -> lists of (P, N, UV, J, W, I)
def add(mat, P, Nn, UV, WD, I): # WD: weights as {bone: array}
    K = list(WD); A = np.stack([WD[k] for k in K], 1); o = np.argsort(-A, 1)[:, :4]; w = np.take_along_axis(A, o, 1); w = np.pad(w, ((0, 0), (0, 4 - w.shape[1]))); o = np.pad(o, ((0, 0), (0, 4 - o.shape[1]))); w /= np.maximum(w.sum(1, keepdims=True), 1e-9); J = np.array([ix[k] for k in K])[o]; J[w == 0] = 0; out.setdefault(mat, []).append((P, Nn, UV, J, w, I))
# ---- the clothes
C = Glb(R + 'assets-src/objaverse/434122d1a2ea47eaae83bd1efb01391f.glb'); CW = C.mats(); S_ = .1415; items = []
for i, x in enumerate(C.g['nodes']):
    if 'mesh' not in x: continue
    for p in C.g['meshes'][x['mesh']]['primitives']:
        m = C.g['materials'][p['material']]['name']; X = CW[i]; P = C.acc(p['attributes']['POSITION']) @ X[:3, :3].T + X[:3, 3]; Nn = C.acc(p['attributes']['NORMAL']) @ np.linalg.inv(X[:3, :3]); Nn /= np.maximum(np.linalg.norm(Nn, axis=1, keepdims=True), 1e-9); TURN = np.array([-1, 1, -1]); items.append((m, P * S_ * TURN, Nn * TURN, C.acc(p['indices']).ravel()))
allP = np.concatenate([q[1] for q in items]); low = allP[:, 1].min(); coat = np.concatenate([q[1] for q in items if q[0] == 'Black']); ch = coat[(coat[:, 1] > 1.2 + low) & (coat[:, 1] < 1.45 + low) & (abs(coat[:, 0]) < .2)]; zc = (ch[:, 2].min() + ch[:, 2].max()) / 2; print('front of the guard', gp['FrontDrape1'], 'coat z', ch[:, 2].min(), ch[:, 2].max())
sl = np.concatenate([q[1] for q in items if q[0] in ('Black', 'Gold_Trim')]); arm = [sl[(abs(abs(sl[:, 0]) - x) < .03) & (sl[:, 1] > 1.0 + low)] for x in (.32, .7)]; ac = [((a[:, 1].min() + a[:, 1].max()) / 2 - low, (a[:, 2].min() + a[:, 2].max()) / 2 - zc) for a in arm]; print('sleeve', ac)
bt = coat[(coat[:, 1] < .4 + low) & (coat[:, 0] > 0)]; bx = (bt[:, 0].min() + bt[:, 0].max()) / 2; bz = bt[bt[:, 1] > .25 + low][:, 2]; bz = (bz.min() + bz.max()) / 2 - zc; print('boot', bx, bz)
hat = np.concatenate([q[1] for q in items if q[1][:, 1].min() - low > 1.7]); hc = (hat.min(0) + hat.max(0)) / 2; print('hat', hat.min(0), hat.max(0))
for m, P, Nn, I in items:
    if m == 'Skin': continue
    P = P.copy(); P[:, 1] -= low; P[:, 2] -= zc; x, y = P[:, 0], P[:, 1]; ax = abs(x); sd = np.sign(x); mat = 'gold' if 'Gold' in m or 'Badge' in m else 'linen' if m == 'White' else 'coat'; is_hat = y.min() > 1.7
    if is_hat:
        P = (P - [hc[0], hat[:, 1].min() - low, hc[2] - zc]) * HK + np.array([gp['Head'][0], HY, gp['Head'][2] + HZ]) if (HK := .8, HY := gp['Head'][1] + .13, HZ := -.012) else P; WD = {'Head': np.ones(len(P))}
    else:
        k = ss(.17, .33, ax); f = np.clip((ax - .32) / (.7 - .32), -.5, 1.4); P[:, 1] += (gp['Forearm_L'][1] - (ac[0][0] + (ac[1][0] - ac[0][0]) * f)) * k; P[:, 2] += (gp['Forearm_L'][2] - (ac[0][1] + (ac[1][1] - ac[0][1]) * f)) * k
        an = np.arctan2(ac[0][0] - ac[1][0], .38) * k * sd; nx = Nn[:, 0] * np.cos(an) - Nn[:, 1] * np.sin(an); Nn = np.stack([nx, Nn[:, 0] * np.sin(an) + Nn[:, 1] * np.cos(an), Nn[:, 2]], 1)
        if m == 'White': th = ss(1.02, .9, y); c_ = sd * bx; P[:, 0] = c_ + (P[:, 0] - c_) * (1 - .2 * th * ss(0, .06, ax)); P[:, 2] *= 1 - .22 * th
        leg = ss(1.0, .55, y) * (y < 1.1); P[:, 0] -= sd * (bx - .115) * leg * ss(0, .05, ax); P[:, 2] += (-.01 - bz) * leg; x = P[:, 0]; up = y > 1.03; z0 = np.zeros(len(P)); WD = {b: z0.copy() for b in GN}
        def put(b, w): WD[b] += w
        sh = m in ('Gold_Trim1', 'Black_Shoulder', 'Badge_Sphere') and y.min() > 1.4
        for s, q in ((-1, 'L'), (1, 'R')):
            on = sd == s
            if sh: put('Shoulder_' + q, on * .75); put('Upperarm_' + q, on * .25); continue
            a1 = ss(.13, .21, ax) * np.maximum(ss(1.2, 1.4, y), ss(.24, .3, ax)) * on * up; a2 = ss(.44, .53, ax) * on * up; a0 = ss(.03, .13, ax) * ss(1.3, 1.45, y) * on * up; put('Forearm_' + q, a2); put('Upperarm_' + q, a1 - a1 * a2); put('Shoulder_' + q, a0 * (1 - a1) * .8); WD['_t'] = WD.get('_t', z0) + a1 + a0 * (1 - a1) * .8 * 1
            side = ss(-.07, .07, x * s) * ~up
            if m == 'White': t = ss(1.02, .9, y); kn = ss(.64, .52, y); put('Thigh_' + q, side * t * (1 - kn)); put('LowerLeg_' + q, side * t * kn); WD['_t'] = WD['_t'] + side * t
            else: bo = y < .535; t = ss(1.02, .7, y) * .86; ft = ss(.17, .09, y); put('LowerLeg_' + q, on * bo * (1 - ft)); put('Foot_' + q, on * bo * ft); put('Thigh_' + q, side * ~bo * t); WD['_t'] = WD['_t'] + on * bo + side * ~bo * t
        if not sh: rest = np.clip(1 - WD.pop('_t'), 0, 1); a, b = ss(1.05, 1.2, y), ss(1.2, 1.36, y); put('Pelvis', rest * (1 - a)); put('Spine', rest * a * (1 - b)); put('Torso', rest * a * b)
        WD.pop('_t', None)
    # cloth laid from the side it faces, a corner of its own for each side
    T = I.reshape(-1, 3); fn = np.cross(P[T[:, 1]] - P[T[:, 0]], P[T[:, 2]] - P[T[:, 0]]); ax_ = abs(fn).argmax(1); key = T * 3 + ax_[:, None]; u, inv = np.unique(key, return_inverse=True); v, a = u // 3, u % 3; Q = P[v]; UV = np.where((a == 0)[:, None], Q[:, [2, 1]], np.where((a == 1)[:, None], Q[:, [0, 2]], Q[:, [0, 1]])) * (2.6 if mat != 'gold' else 1.6); UV[:, 1] *= -1
    add(mat, Q, Nn[v], UV, {b: w[v] for b, w in WD.items() if w.any()}, inv.reshape(-1).astype(np.uint32))
# ---- his bones: skull, neck, forearms and hands of the skeleton, laid into the pose of the rig
K = Glb(R + 'unreal/Export/chars_ue/skeleton.glb'); KB, KN = K.bind(); kp = {k: m[:3, 3] for k, m in KB.items()}; un = lambda v: v / np.linalg.norm(v)
def frame(d, n): d = un(d); n = un(n - d * (n @ d)); return np.stack([d, n, np.cross(d, n)], 1)
def lay(a, b, na, A, B_, nb, s=None): # what lies from a to b goes to A..B_
    k = s or np.linalg.norm(B_ - A) / np.linalg.norm(b - a); X = np.eye(4); X[:3, :3] = frame(B_ - A, nb) @ np.diag([k, max(k, .9), max(k, .9)]) @ frame(b - a, na).T; X[:3, 3] = A - X[:3, :3] @ a; return X
TM, to = {}, {}; RY = np.diag([-1., 1, -1]); H = np.eye(4); H[:3, :3] = RY; H[:3, 3] = gp['Head'] - RY @ kp['head'] + [0, .012, -.01]; Nk = np.eye(4); Nk[:3, :3] = RY; Nk[:3, 3] = gp['Neck'] - RY @ kp['neck'] + [0, .02, -.005]; 
F5 = (('point', 'IndexFinger'), ('middle', 'MiddleFinger'), ('ring', 'SubPinky'), ('pink', 'Pinky'), ('thumb', 'Thumb'))
for s, q in (('L', 'L'), ('R', 'R')):
    g5 = lambda n, i: gp[(n + ('_Base_' if n not in ('Pinky', 'Thumb') else 'base_') + q) if i == 0 else f'{n}{i}_{q}']; kn_ = np.cross(kp[s + '_middle1'] - kp[s + '_wrist'], kp[s + '_pink1'] - kp[s + '_point1']); gn = np.cross(g5('MiddleFinger', 0) - gp['Hand_' + q], g5('Pinky', 0) - g5('IndexFinger', 0))
    hs = np.linalg.norm(g5('MiddleFinger', 0) - gp['Hand_' + q]) / np.linalg.norm(kp[s + '_middle1'] - kp[s + '_wrist']); print('hand', s, round(hs, 3)); TM[s + '_wrist'] = lay(kp[s + '_wrist'], kp[s + '_middle1'], kn_, gp['Hand_' + q], g5('MiddleFinger', 0), gn); to[s + '_wrist'] = 'Hand_' + q
    for a, b in F5:
        for i in range(4):
            j = min(i, 2); X = lay(kp[f'{s}_{a}{j+1}'], kp[f'{s}_{a}{j+2}'], kn_, g5(b, j), g5(b, j + 1), gn); TM[f'{s}_{a}{i+1}'] = X; to[f'{s}_{a}{i+1}'] = (b + ('_Base_' if b not in ('Pinky', 'Thumb') else 'base_') + q) if i == 0 else f'{b}{i}_{q}'
p = K.g['meshes'][0]['primitives'][0]; A = p['attributes']; P = K.acc(A['POSITION']).astype(float); Nn = K.acc(A['NORMAL']).astype(float); J = K.acc(A['JOINTS_0']).astype(int); Wt = K.acc(A['WEIGHTS_0']).astype(float); UV = K.acc(A['TEXCOORD_0']); T = K.acc(p['indices']).ravel().reshape(-1, 3); ok = np.array([n in TM for n in KN]); wk = np.where(ok[J], Wt, 0); good = wk.sum(1) > .5; T = T[good[T].all(1)]; wk /= np.maximum(wk.sum(1, keepdims=True), 1e-9)
MM = np.array([TM.get(n, np.eye(4)) for n in KN]); X = (MM[J] * wk[..., None, None]).sum(1); P2 = np.einsum('nij,nj->ni', X[:, :3, :3], P) + X[:, :3, 3]; N2 = np.einsum('nij,nj->ni', X[:, :3, :3], Nn); N2 /= np.maximum(np.linalg.norm(N2, axis=1, keepdims=True), 1e-9); u, inv = np.unique(T, return_inverse=True); WD = {}
for c in range(4):
    for b in np.unique(J[u, c]):
        if KN[b] in to: k = to[KN[b]]; WD[k] = WD.get(k, np.zeros(len(u))) + np.where(J[u, c] == b, wk[u, c], 0)
add('bone', P2[u], N2[u], UV[u], WD, inv.reshape(-1).astype(np.uint32)); print('bones', len(u), P2[u].min(0), P2[u].max(0))
# ---- the skull (Objaverse b0251e48..., CC BY), what holds it up, and a light in its eyes
D = Glb(R + 'assets-src/objaverse/b0251e48e906418ebae34b7f811ca065.glb'); DW = D.mats(); HC = gp['Head'] + [0, .07, -.02]
for i, x in enumerate(D.g['nodes']):
    if 'mesh' not in x: continue
    q = D.g['meshes'][x['mesh']]['primitives'][0]; X = DW[i]; P = D.acc(q['attributes']['POSITION']) @ X[:3, :3].T + X[:3, 3]; Nn = D.acc(q['attributes']['NORMAL']) @ np.linalg.inv(X[:3, :3]); Nn /= np.linalg.norm(Nn, axis=1, keepdims=True); add('skull', P * .136 + HC, Nn, D.acc(q['attributes']['TEXCOORD_0']), {'Head': np.ones(len(P))}, D.acc(q['indices']).ravel().astype(np.uint32)); print('skull', P.min(0), P.max(0))
def round_(mat, f, nu, nv, W_, uv=(3, 3)): # a closed skin from a function of two angles
    a, b = np.meshgrid(np.linspace(0, 1, nu + 1), np.linspace(0, 1, nv + 1), indexing='ij'); P = f(a.ravel(), b.ravel()); k = (np.arange(nu)[:, None] * (nv + 1) + np.arange(nv)).ravel(); I = np.stack([k, k + nv + 1, k + 1, k + 1, k + nv + 1, k + nv + 2], 1).ravel().astype(np.uint32); T = I.reshape(-1, 3); fn = np.cross(P[T[:, 1]] - P[T[:, 0]], P[T[:, 2]] - P[T[:, 0]]); Nn = np.zeros(P.shape); [np.add.at(Nn, T[:, c], fn) for c in range(3)]; Nn /= np.maximum(np.linalg.norm(Nn, axis=1, keepdims=True), 1e-9); c = P.mean(0); 
    if ((P - c) * Nn).sum() < 0: Nn *= -1; I = T[:, ::-1].ravel()
    add(mat, P, Nn, np.stack([a.ravel() * uv[0], b.ravel() * uv[1]], 1), W_(P), I)
TP = 2 * np.pi; y0, y1 = 1.5, HC[1] - .03; round_('skullneck', lambda a, b: np.stack([np.cos(a * TP) * (.026 + .007 * abs(np.sin(b * np.pi * 6))), y0 + (y1 - y0) * b, np.sin(a * TP) * (.026 + .007 * abs(np.sin(b * np.pi * 6))) - .002 - .018 * b], 1), 20, 48, lambda P: {'Neck': np.clip(1 - ss(1.68, 1.75, P[:, 1]), 0, 1), 'Head': ss(1.68, 1.75, P[:, 1])}, (.05, .05))
for e in (-1, 1): round_('eye', lambda a, b, e=e: HC + np.array([e * .037, .007, -.069]) + .0085 * np.stack([np.cos(a * TP) * np.sin(b * np.pi), np.cos(b * np.pi), np.sin(a * TP) * np.sin(b * np.pi)], 1), 12, 8, lambda P: {'Head': np.ones(len(P))})
# ---- written: the guard's file with another body
g = G.g; blob = bytearray(G.b[:g['buffers'][0]['byteLength']]); g['materials'] = []; g['images'] = []; g['textures'] = []; g['samplers'] = [{}]
def view(b): blob.extend(b'\0' * (-len(blob) % 4)); g['bufferViews'].append({'buffer': 0, 'byteOffset': len(blob), 'byteLength': len(b)}); blob.extend(b); return len(g['bufferViews']) - 1
def acc(A, ty, ct, mm=False):
    A = np.ascontiguousarray(A); a = {'bufferView': view(A.tobytes()), 'componentType': ct, 'count': len(A), 'type': ty}
    if mm: a['min'] = A.min(0).tolist(); a['max'] = A.max(0).tolist()
    g['accessors'].append(a); return len(g['accessors']) - 1
def tex(b, mt, name): g['images'].append({'bufferView': view(b), 'mimeType': mt, 'name': name}); g['textures'].append({'source': len(g['images']) - 1, 'sampler': 0, 'name': name}); return {'index': len(g['textures']) - 1}
KM = K.g['materials'][p.get('material', 0)]
def ktex(t, n, K=K): i = K.g['images'][K.g['textures'][t['index']]['source']]; v = K.g['bufferViews'][i['bufferView']]; return tex(K.b[v.get('byteOffset', 0):v.get('byteOffset', 0) + v['byteLength']], i['mimeType'], n)
pr = []
for mat, L in out.items():
    P, Nn, UV, J, w = (np.concatenate([q[k] for q in L]) for k in range(5)); o = np.cumsum([0] + [len(q[0]) for q in L]); I = np.concatenate([q[5] + k for q, k in zip(L, o)]).astype(np.uint32); print(mat, len(P), len(I) // 3, P.min(0).round(2), P.max(0).round(2), 'weights', w.sum(1).min().round(2))
    if mat == 'bone': b = KM['pbrMetallicRoughness']; M_ = {'name': 'cap_bone', 'pbrMetallicRoughness': {'baseColorTexture': ktex(b['baseColorTexture'], 'cap_bone_c'), 'baseColorFactor': [.62, .72, .74, 1], 'roughnessFactor': 1, 'metallicFactor': 0}}; M_.update({'normalTexture': ktex(KM['normalTexture'], 'cap_bone_n')} if 'normalTexture' in KM else {}); M_['pbrMetallicRoughness'].update({'metallicRoughnessTexture': ktex(b['metallicRoughnessTexture'], 'cap_bone_o')} if 'metallicRoughnessTexture' in b else {})
    elif mat in ('skull', 'skullneck'):
        if 'SK' not in globals(): b = D.g['materials'][0]; SK = {'pbrMetallicRoughness': {'baseColorTexture': ktex(b['pbrMetallicRoughness']['baseColorTexture'], 'cap_skull_c', D), 'metallicRoughnessTexture': ktex(b['pbrMetallicRoughness']['metallicRoughnessTexture'], 'cap_skull_o', D), 'baseColorFactor': [.55, .66, .64, 1], 'roughnessFactor': 1, 'metallicFactor': 0}, 'normalTexture': ktex(b['normalTexture'], 'cap_skull_n', D)}
        M_ = {'name': 'cap_' + mat, **json.loads(json.dumps(SK))}
    elif mat == 'eye': M_ = {'name': 'cap_eye', 'pbrMetallicRoughness': {'baseColorFactor': [.1, .8, .9, 1], 'roughnessFactor': 1, 'metallicFactor': 0}}
    else: r = lambda k: tex(open(f'{W}{mat}_{k}.jpg', 'rb').read(), 'image/jpeg', f'cap_{mat}_{k}'); M_ = {'name': 'cap_' + mat, 'pbrMetallicRoughness': {'baseColorTexture': r('c'), 'metallicRoughnessTexture': r('o'), 'roughnessFactor': 1, 'metallicFactor': 1}, 'normalTexture': r('n')}
    M_['doubleSided'] = True; g['materials'].append(M_); pr.append({'attributes': {'POSITION': acc(P.astype(np.float32), 'VEC3', 5126, True), 'NORMAL': acc(Nn.astype(np.float32), 'VEC3', 5126), 'TEXCOORD_0': acc(UV.astype(np.float32), 'VEC2', 5126), 'JOINTS_0': acc(J.astype(np.uint16), 'VEC4', 5123), 'WEIGHTS_0': acc(w.astype(np.float32), 'VEC4', 5126)}, 'indices': acc(I, 'SCALAR', 5125), 'material': len(g['materials']) - 1})
g['meshes'] = [{'name': 'captain', 'primitives': pr}]
for x in g['nodes']:
    if 'mesh' in x: x['name'] = 'captain'
blob.extend(b'\0' * (-len(blob) % 4)); g['buffers'][0]['byteLength'] = len(blob); j = json.dumps(g).encode(); j += b' ' * (-len(j) % 4)
open(R + 'unreal/Export/chars_ue/captain.glb', 'wb').write(struct.pack('<4sII', b'glTF', 2, 28 + len(j) + len(blob)) + struct.pack('<I4s', len(j), b'JSON') + j + struct.pack('<I4s', len(blob), b'BIN\0') + blob); print('captain.glb', len(blob) >> 20, 'MB')
