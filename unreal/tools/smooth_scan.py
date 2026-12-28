# the scan of the church is pocked: single corners of its net sank into the wall (or stand out of it) and show as dark three- and four-cornered holes. Lays such corners back into the plane of their neighbours.
#   blender -b -P unreal/tools/smooth_scan.py -- riev       Export/world/<n>.glb -> Export/world/smooth/<n>.glb   (then ue.sh import_assets.py)
import json, os, struct, sys, numpy as np
R = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'Export', 'world') + os.sep; os.makedirs(R + 'smooth', exist_ok=True)
for n in sys.argv[sys.argv.index('--') + 1:]:
    d = bytearray(open(R + n + '.glb', 'rb').read()); L = struct.unpack('<I', d[12:16])[0]; j = json.loads(d[20:20 + L]); off = 28 + L; A, B = j['accessors'], j['bufferViews']; buf = np.frombuffer(d, np.uint8)
    def at(i, dt, k): # where the numbers of an accessor lie
        a = A[i]; v = B[a['bufferView']]; w = k * np.dtype(dt).itemsize; o = off + v.get('byteOffset', 0) + a.get('byteOffset', 0); return o + np.arange(a['count'])[:, None] * (v.get('byteStride') or w) + np.arange(w)
    def mats(ni, M, out):
        q = j['nodes'][ni]; m = np.eye(4)
        if 'matrix' in q: m = np.array(q['matrix']).reshape(4, 4).T
        else:
            x, y, z, w = q.get('rotation', [0, 0, 0, 1]); m[:3, :3] = np.array([[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)], [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)], [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]]) * np.array(q.get('scale', [1, 1, 1])); m[:3, 3] = q.get('translation', [0, 0, 0])
        M = M @ m
        if 'mesh' in q: out.append((q['mesh'], M))
        for k in q.get('children', []): mats(k, M, out)
    N = []; [mats(k, np.eye(4), N) for k in j['scenes'][0]['nodes']]; parts = []; P = []; T = []; Q = []; base = 0
    for mi, M in N:
        for p in j['meshes'][mi]['primitives']:
            ip, iq = at(p['attributes']['POSITION'], '<f4', 3), at(p['attributes']['NORMAL'], '<f4', 3); it = '<u4' if A[p['indices']]['componentType'] == 5125 else '<u2'; assert A[p['attributes']['NORMAL']]['componentType'] == 5126
            v = buf[ip].copy().view('<f4').astype('f8') @ M[:3, :3].T + M[:3, 3]; P.append(v); Q.append(buf[iq].copy().view('<f4')); T.append(buf[at(p['indices'], it, 1)].copy().view(it).astype('i8').reshape(-1, 3) + base); parts.append((ip, iq, M, base, len(v), p['attributes']['POSITION'])); base += len(v)
    P, T, Q = np.concatenate(P), np.concatenate(T), np.concatenate(Q); _, first, W = np.unique(np.round(P * 500).astype('i8'), axis=0, return_index=True, return_inverse=True); W = W.ravel(); V = P[first].copy(); V0 = V.copy(); F = W[T]; F = F[(F[:, 0] != F[:, 1]) & (F[:, 1] != F[:, 2]) & (F[:, 0] != F[:, 2])]; nv = len(V)
    E = np.concatenate([F[:, [0, 1]], F[:, [1, 2]], F[:, [2, 0]]]); E = np.unique(np.sort(E, 1), axis=0, return_counts=True); torn = np.zeros(nv, bool); torn[E[0][E[1] != 2].ravel()] = True; E0 = E; E = E[0]; a, b = np.concatenate([E, E[:, ::-1]]).T; deg = np.maximum(1, np.bincount(a, minlength=nv)); mean = lambda x: np.stack([np.bincount(a, x[b, k], nv) for k in range(3)], 1) / deg[:, None] if x.ndim > 1 else np.bincount(a, x[b], nv) / deg
    up = np.arange(nv); O = E0[0][E0[1] == 1] # tears no wider than a stone are drawn shut
    while True:
        m = np.minimum(up[O[:, 0]], up[O[:, 1]]); q = up.copy(); np.minimum.at(q, O[:, 0], m); np.minimum.at(q, O[:, 1], m); q = q[q]
        if (q == up).all(): break
        up = q
    rim = np.unique(O); k, g, c = np.unique(up[rim], return_inverse=True, return_counts=True); g = g.ravel(); lo = np.full((len(k), 3), 1e9); hi = -lo; np.minimum.at(lo, g, V[rim]); np.maximum.at(hi, g, V[rim]); small = (np.linalg.norm(hi - lo, axis=1) < .6) & (c > 2); mid = np.stack([np.bincount(g, V[rim][:, z]) for z in range(3)], 1) / c[:, None]; s = small[g]; V[rim[s]] = mid[g[s]]; torn[rim[s]] = False; shut = rim[s]; print('SMOOTH', n, 'tears', len(k), 'shut', int(small.sum()))
    def normals(V):
        f = np.cross(V[F[:, 1]] - V[F[:, 0]], V[F[:, 2]] - V[F[:, 0]]); o = np.stack([sum(np.bincount(F[:, c], f[:, k], nv) for c in range(3)) for k in range(3)], 1); return o / np.maximum(1e-12, np.linalg.norm(o, axis=1))[:, None]
    ever = np.zeros(nv, bool); ever[shut] = True
    for it in range(8):
        C = mean(V); G = normals(V); G = G + mean(G) * 2; G /= np.maximum(1e-9, np.linalg.norm(G, axis=1))[:, None]; h = ((V - C) * G).sum(1); ed = np.bincount(a, np.linalg.norm(V[a] - V[b], axis=1), nv) / deg
        ed = np.maximum(ed, 1e-6); r = np.abs(((V[b] - C[a]) * G[a]).sum(1)); flat = np.bincount(a, r, nv) / deg # how far the neighbours themselves are from one plane
        m = ~torn & (np.abs(h) > .16 * ed) & (np.abs(h) > .02) & (flat < .75 * np.abs(h)) & (np.abs(h) >= .9 * np.maximum.reduceat(np.abs(h)[b[np.argsort(a, kind='stable')]], np.concatenate([[0], np.cumsum(np.bincount(a, minlength=nv))[:-1]]).clip(0, len(a) - 1))); V[m] -= (h * 1.0)[m, None] * G[m]; ever |= m; print('SMOOTH', n, 'pass', it, int(m.sum()), 'corners of', nv, 'mean depth %.3f' % (np.abs(h[m]).mean() if m.any() else 0))
    G = normals(V); near = ever | (np.bincount(a, ever[b], nv) > 0); w = near[W]; Q2 = Q.astype('f8'); g = G[W]; g[(g * Q).sum(1) < 0] *= -1; Q2[w] = g[w]; P2 = P + (V - V0)[W]
    for ip, iq, M, o, c, ai in parts:
        v = ((P2[o:o + c] - M[:3, 3]) @ np.linalg.inv(M[:3, :3]).T).astype('<f4'); buf[ip] = v.view(np.uint8).reshape(-1, 12); buf[iq] = Q2[o:o + c].astype('<f4').view(np.uint8).reshape(-1, 12); A[ai]['min'] = v.min(0).tolist(); A[ai]['max'] = v.max(0).tolist()
    s = json.dumps(j, separators=(',', ':')).encode(); s += b' ' * (-len(s) % 4); rest = bytes(d[20 + L:]); open(f'{R}smooth/{n}.glb', 'wb').write(struct.pack('<4sII', b'glTF', 2, 20 + len(s) + len(rest)) + struct.pack('<I4s', len(s), b'JSON') + s + rest); print('SMOOTH', n, 'moved', int(ever.sum()), 'furthest %.2f m' % np.linalg.norm(V - V0, axis=1).max())
