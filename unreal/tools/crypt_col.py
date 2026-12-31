# takes the old buildings out of the browser game's collision: every triangle that lies on one of the old scans goes; read by crypt.py, col_glb.py's cutting is repeated here
import struct
W_ = R + '../public/assets/world/'; p = np.fromfile(W_ + 'col.pos', 'f4').reshape(-1, 3); I = np.fromfile(W_ + 'col.idx', 'u4').reshape(-1, 3); V = .3
src = open(R + 'Export/clip/meas.py').read() if os.path.exists(R + 'Export/clip/meas.py') else ''
def tris(f):
    d = open(f, 'rb').read(); L = struct.unpack('<I', d[12:16])[0]; j = json.loads(d[20:20 + L]); of = 28 + L; A_, B_ = j['accessors'], j['bufferViews']; T_ = []
    def rd(i, k):
        a = A_[i]; v = B_[a['bufferView']]; dt = {5126: '<f4', 5123: '<u2', 5122: '<i2', 5125: '<u4'}[a['componentType']]; w = k * np.dtype(dt).itemsize; o = of + v.get('byteOffset', 0) + a.get('byteOffset', 0); st = v.get('byteStride') or w; x = np.frombuffer(d, np.uint8)[o + np.arange(a['count'])[:, None] * st + np.arange(w)].copy().view(dt).astype(float).reshape(-1, k); return x / {'<f4': 1, '<u2': 65535, '<i2': 32767}.get(dt, 1) if a.get('normalized') else x
    for q in j['nodes']:
        if 'mesh' not in q or (q.get('extras') or {}).get('lod'): continue
        for g in j['meshes'][q['mesh']]['primitives']: v = rd(g['attributes']['POSITION'], 3) * np.array(q.get('scale', [1, 1, 1])) + np.array(q.get('translation', [0, 0, 0])); T_.append(v[rd(g['indices'], 1).astype(int).reshape(-1, 3)])
    return np.concatenate(T_)
def dots(T_, s): # points no further than s apart
    e = np.max(np.linalg.norm(T_ - np.roll(T_, 1, 1), axis=2), 1); k = np.ceil(e / s).astype(int).clip(1, 300); out = []
    for n in np.unique(k): q = T_[k == n]; a, c = np.meshgrid(range(n + 1), range(n + 1)); m = a + c <= n; a = a[m] / n; c = c[m] / n; out.append((q[:, 0, None] * (1 - a - c)[None, :, None] + q[:, 1, None] * a[None, :, None] + q[:, 2, None] * c[None, :, None]).reshape(-1, 3))
    return np.concatenate(out)
code = lambda q: ((q[:, 0] + 200) / V).astype(np.int64) * 4000000 + ((q[:, 1] + 50) / V).astype(np.int64) * 2000 + ((q[:, 2] + 150) / V).astype(np.int64)
K = [];
for n in ('riev', 'clois', 'alphage', 'olav', 'bally', 'shell', 'roof', 'mend'): K.append(np.unique(code(dots(tris(R + f'Export/world/{n}.glb'), V * .7))))
K = np.unique(np.concatenate(K)); near = np.unique(np.concatenate([K + a * 4000000 + c * 2000 + e for a in (-1, 0, 1) for c in (-1, 0, 1) for e in (-1, 0, 1)]))
T_ = p[I].astype(float); c = T_.mean(1); m = c[:, 0] < 200; hit = np.zeros(len(I), bool); ok = m.copy()
for w in (T_[:, 0], T_[:, 1], T_[:, 2], c): ok[m] &= np.isin(code(w[m]), near)
print('collision', len(I), 'old buildings', ok.sum()); I = I[~ok]; c = c[~ok]; key = (np.floor(c[:, 0] / 40).astype(int) + 50) * 1000 + np.floor(c[:, 2] / 40).astype(int) + 50; np.save(R + 'Export/clip/col_left.npy', p[I[(c[:, 0] < 200)]])
c0 = p[np.fromfile(W_ + 'col.idx', 'u4').reshape(-1, 3)].mean(1); k0 = np.unique((np.floor(c0[:, 0] / 40).astype(int) + 50) * 1000 + np.floor(c0[:, 2] / 40).astype(int) + 50) # the same squares under the same names as in col_glb.py
# ---- and the old cliffs (their rock is gone since tools/cliffs.py lays new scans): every triangle nearer to them than to a rock that stays
CL = ('cliff1', 'cliff2', 'crag', 'crag3'); LY = json.load(open(R + 'Export/data/layout.json'))['props']; V2 = .4
def stood(k):
    v = tris(R + f'Export/props/{k}.glb').reshape(-1, 3); v = v[np.unique(np.floor(v / .12).astype(int), axis=0, return_index=True)[1]][:, [0, 2, 1]]; out = []
    for q in LY[k]:
        x, y, z, w = q['rot']; M_ = np.array([[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)], [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)], [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]]); out.append((v * q['scale'] @ M_.T + np.array(q['loc']) / 100)[:, [0, 2, 1]])
    return np.concatenate(out)
code2 = lambda q: ((q[:, 0] + 200) / V2).astype(np.int64) * 4000000 + ((q[:, 1] + 50) / V2).astype(np.int64) * 2000 + ((q[:, 2] + 150) / V2).astype(np.int64)
grow = lambda K_: np.unique(np.concatenate([K_ + a_ * 4000000 + b_ * 2000 + e_ for a_ in (-1, 0, 1) for b_ in (-1, 0, 1) for e_ in (-1, 0, 1)]))
old = grow(np.unique(np.concatenate([code2(stood(k)) for k in CL] + [code2(dots(tris(R + 'Export/world/mendrock.glb'), .25))]))); stay = np.unique(np.concatenate([code2(stood(k)) for k in ('rocksB', 'rocksC', 'mossrock', 'mossrock2', 'boulderA', 'boulderB') if k in LY]))
T_ = p[I].astype(float); P4 = (T_[:, 0], T_[:, 1], T_[:, 2], T_.mean(1)); hit = sum(np.isin(code2(w), old).astype(int) for w in P4) >= 3; keep_ = sum(np.isin(code2(w), stay).astype(int) for w in P4) >= 3
cut = hit & ~keep_ & (T_[:, :, 0].max(1) < 200); print('old cliffs in the collision', cut.sum(), 'spared for rocks that stay', (hit & keep_).sum()); np.save(R + 'Export/clip/col_cliff.npy', p[I[cut]]); I = I[~cut]; c = c[~cut]; key = key[~cut]
blob = []; size = 0; views = []; acc = []; me = []; no = []
def add(a, ct, ty, **k):
    global size
    d = a.tobytes(); d += b'\0' * (-len(d) % 4); views.append({'buffer': 0, 'byteOffset': size, 'byteLength': a.nbytes}); acc.append({'bufferView': len(views) - 1, 'componentType': ct, 'type': ty, 'count': len(a) if ty == 'VEC3' else a.size, **k}); blob.append(d); size += len(d); return len(acc) - 1
for i, k in enumerate(k0):
    t = I[key == k]
    if len(t): u, inv = np.unique(t, return_inverse=True); q = p[u]
    else: q = np.array([[0, -90, 0], [.1, -90, 0], [0, -90, .1]], 'f4'); inv = np.arange(3); print('empty square', i)
    a = add(q, 5126, 'VEC3', min=q.min(0).tolist(), max=q.max(0).tolist()); e = add(inv.reshape(-1).astype('u4'), 5125, 'SCALAR'); me.append({'name': f'col_{i:02d}', 'primitives': [{'attributes': {'POSITION': a}, 'indices': e}]}); no.append({'mesh': i, 'name': f'col_{i:02d}'})
blob = b''.join(blob); j = json.dumps({'asset': {'version': '2.0'}, 'scene': 0, 'scenes': [{'nodes': list(range(len(no)))}], 'nodes': no, 'meshes': me, 'accessors': acc, 'bufferViews': views, 'buffers': [{'byteLength': len(blob)}]}).encode(); j += b' ' * (-len(j) % 4)
open(R + 'Export/col.glb', 'wb').write(struct.pack('<4sII', b'glTF', 2, 28 + len(j) + len(blob)) + struct.pack('<I4s', len(j), b'JSON') + j + struct.pack('<I4s', len(blob), b'BIN\0') + blob); print(len(no), 'squares', len(I), 'triangles')
