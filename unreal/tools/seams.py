# the cloister's scan keeps its colours in one crowded picture: read from afar the pieces run into one another and bright threads appear where they meet. So every corner of the mesh gets the colour
# read well inside its own triangles (rgb), and a mark where two pieces of the picture meet (alpha: 1); M_clois takes that colour there.   <blender's python> unreal/tools/seams.py   (after bay.py join, before import_assets.py meshes clois)
import json, os, struct, zlib, numpy as np
R = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'Export') + os.sep
def png(p):
    d = open(p, 'rb').read(); i = 8; z = b''
    while i < len(d):
        n, t = struct.unpack('>I4s', d[i:i + 8]); c = d[i + 8:i + 8 + n]; i += 12 + n
        if t == b'IHDR': w, h, bits, kind = struct.unpack('>IIBB', c[:10])
        if t == b'IDAT': z += c
    k = {2: 3, 6: 4}[kind]; raw = zlib.decompress(z); s = w * k + 1; out = np.zeros((h, w * k), np.uint8); prev = np.zeros(w * k, np.uint8)
    for y in range(h):
        f, r = raw[y * s], np.frombuffer(raw, np.uint8, w * k, y * s + 1)
        if f == 0: q = r.copy()
        elif f == 1: q = np.cumsum(r.reshape(w, k).astype(np.uint32), 0).astype(np.uint8).ravel()
        elif f == 2: q = r + prev
        else:
            a = r.tolist(); b = prev.tolist(); q = [0] * (w * k)
            for x in range(w * k):
                l = q[x - k] if x >= k else 0; u = b[x]
                if f == 3: e = (l + u) >> 1
                else: c = b[x - k] if x >= k else 0; v = l + u - c; pa, pb, pc = abs(v - l), abs(v - u), abs(v - c); e = l if pa <= pb and pa <= pc else u if pb <= pc else c
                q[x] = (a[x] + e) & 255
            q = np.array(q, np.uint8)
        out[y] = prev = q
    return out.reshape(h, w, k)[..., :3]
T = [R + d + '/T_clois_albedo.png' for d in ('worldtex', 'tex') if os.path.exists(R + d + '/T_clois_albedo.png')][0]; I = png(T) / 255.; I = np.where(I <= .04045, I / 12.92, ((I + .055) / 1.055) ** 2.4); H, W = I.shape[:2]
f = R + 'world/smooth/clois.glb'; d = open(f, 'rb').read(); L = struct.unpack('<I', d[12:16])[0]; j = json.loads(d[20:20 + L]); of = 28 + L; blob = bytearray(d[of:]); A, B = j['accessors'], j['bufferViews']; buf = np.frombuffer(d, np.uint8); DT = {5126: '<f4', 5123: '<u2', 5122: '<i2', 5125: '<u4', 5120: 'i1', 5121: 'u1'}
def rd(i, k):
    a = A[i]; v = B[a['bufferView']]; dt = DT[a['componentType']]; w = k * np.dtype(dt).itemsize; o = of + v.get('byteOffset', 0) + a.get('byteOffset', 0); x = buf[o + np.arange(a['count'])[:, None] * (v.get('byteStride') or w) + np.arange(w)].copy().view(dt).astype(float).reshape(-1, k); return x / {'<f4': 1, '<u2': 65535, '<i2': 32767, 'i1': 127, 'u1': 255}.get(dt, 1) if a.get('normalized') else x
P, U, F, S = [], [], [], []; n = 0
for q in j['nodes']:
    if 'mesh' not in q: continue
    for p in j['meshes'][q['mesh']]['primitives']:
        if 'COLOR_0' in p['attributes']: raise SystemExit('has its colours already: run bay.py join first')
        a = p['attributes']; v = rd(a['POSITION'], 3) * np.array(q.get('scale', [1, 1, 1])) + np.array(q.get('translation', [0, 0, 0])); u = rd(a['TEXCOORD_0'], 2); e = p.get('extensions', {}); P.append(v); U.append(u); F.append(rd(p['indices'], 1).astype(int).reshape(-1, 3) + n); S.append((p, n, len(v))); n += len(v)
P, U, F = map(np.concatenate, (P, U, F)); print('uv', U.min(0).round(3), U.max(0).round(3), 'corners', n, 'triangles', len(F))
_, G = np.unique((P * 500).round().astype(np.int64), axis=0, return_inverse=True); G = G.ravel(); m = G.max() + 1; C = np.zeros((m, 3)); K = np.zeros(m); area = np.linalg.norm(np.cross(P[F[:, 1]] - P[F[:, 0]], P[F[:, 2]] - P[F[:, 0]]), axis=1) + 1e-7
def look(u): x = np.clip((u[:, 0] % 1 * W).astype(int), 0, W - 1); y = np.clip((u[:, 1] % 1 * H).astype(int), 0, H - 1); return I[y, x]
for k in range(3):
    for w in ((.6, .2, .2), (.45, .35, .2), (.45, .2, .35), (1 / 3, 1 / 3, 1 / 3)): c = look(sum(U[F[:, (k + i) % 3]] * w[i] for i in range(3))); g = G[F[:, k]]; np.add.at(C, g, c * area[:, None]); np.add.at(K, g, area)
C /= np.maximum(K, 1e-12)[:, None]; E = np.concatenate([F[:, [0, 1]], F[:, [1, 2]], F[:, [2, 0]]]); ga, gb = G[E[:, 0]], G[E[:, 1]]; N = C.copy(); c = np.ones(m) # and a breath of the neighbours
np.add.at(N, ga, C[gb] * .5); np.add.at(c, ga, .5); np.add.at(N, gb, C[ga] * .5); np.add.at(c, gb, .5); C = N / c[:, None]
lo = np.full((m, 2), 9.); hi = np.full((m, 2), -9.); np.minimum.at(lo, G, U); np.maximum.at(hi, G, U); M = ((hi - lo).max(1) > 1.5 / W).astype(float); M2 = M.copy(); np.maximum.at(M2, ga, M[gb] * .75); np.maximum.at(M2, gb, M[ga] * .75); print('on a seam', M.mean().round(3), 'mean colour', C.mean(0).round(3))
V = (np.clip(np.concatenate([C, M2[:, None]], 1), 0, 1)[G] * 65535).round().astype('<u2')
for p, o, k in S:
    while len(blob) % 4: blob += b'\0'
    b = V[o:o + k].tobytes(); B.append({'buffer': 0, 'byteOffset': len(blob), 'byteLength': len(b)}); A.append({'bufferView': len(B) - 1, 'componentType': 5123, 'normalized': True, 'count': k, 'type': 'VEC4'}); p['attributes']['COLOR_0'] = len(A) - 1; blob += b
j['buffers'][0]['byteLength'] = len(blob); s = json.dumps(j, separators=(',', ':')).encode(); s += b' ' * (-len(s) % 4); open(f, 'wb').write(struct.pack('<4sII', b'glTF', 2, 28 + len(s) + len(blob)) + struct.pack('<I4s', len(s), b'JSON') + s + struct.pack('<I4s', len(blob), b'BIN\0') + blob)
