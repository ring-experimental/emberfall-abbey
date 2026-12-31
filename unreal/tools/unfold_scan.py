# the scan of the cloister is folded over itself at one corner: the back of the fold stands up to half a metre before the wall and shows as a black hole. Takes away the faces that turn their back to the walk, but only where the wall itself goes on behind them.
#   blender -b -P unreal/tools/unfold_scan.py       Export/world/clois.glb -> Export/world/smooth/clois.glb   (then ue.sh import_assets.py meshes clois)
import json, os, struct, numpy as np
from mathutils import Vector; from mathutils.bvhtree import BVHTree
R = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'Export', 'world') + os.sep; os.makedirs(R + 'smooth', exist_ok=True)
FOLDS = {'clois': [((33.9, 24.9, 19.2), (35.7, 29.2, 24.6), (1, 0, 0))]} # box, and the way from the walk into the wall (metres, as in the browser)
for n, folds in FOLDS.items():
    d = bytearray(open(R + n + '.glb', 'rb').read()); L = struct.unpack('<I', d[12:16])[0]; j = json.loads(d[20:20 + L]); off = 28 + L; A, B = j['accessors'], j['bufferViews']; buf = np.frombuffer(d, np.uint8)
    def at(i, dt, k): # where the numbers of an accessor lie
        a = A[i]; v = B[a['bufferView']]; w = k * np.dtype(dt).itemsize; o = off + v.get('byteOffset', 0) + a.get('byteOffset', 0); return o + np.arange(a['count'])[:, None] * (v.get('byteStride') or w) + np.arange(w)
    P, T, parts, base, nt = [], [], [], 0, 0
    for k in j['scenes'][0]['nodes']:
        q = j['nodes'][k]; assert not q.get('children') and not any(x in q for x in ('matrix', 'rotation')); s, t = np.array(q.get('scale', [1, 1, 1])), np.array(q.get('translation', [0, 0, 0]))
        for p in j['meshes'][q['mesh']]['primitives']:
            assert A[p['attributes']['POSITION']]['componentType'] == 5126; v = buf[at(p['attributes']['POSITION'], '<f4', 3)].copy().view('<f4') * s + t; dt = {5125: '<u4', 5123: '<u2'}[A[p['indices']]['componentType']]; ii = at(p['indices'], dt, 1); f = buf[ii].copy().view(dt).reshape(-1, 3)
            P.append(v); T.append(f.astype('i8') + base); parts.append((p['indices'], ii, dt, f, nt)); base += len(v); nt += len(f)
    P, T = np.concatenate(P), np.concatenate(T); N = np.cross(P[T[:, 1]] - P[T[:, 0]], P[T[:, 2]] - P[T[:, 0]]); N /= np.maximum(1e-12, np.linalg.norm(N, axis=1))[:, None]; C = P[T].mean(1); out = np.zeros(len(T), bool)
    for lo, hi, way in folds:
        way = np.array(way, float); box = ((C > lo) & (C < hi)).all(1); away = box & (N @ way > .02); near = ((C > np.array(lo) - 2) & (C < np.array(hi) + 2)).all(1); wall = BVHTree.FromPolygons(P.tolist(), T[near & (N @ way < -.02)].tolist())
        for i in np.where(away)[0]:
            if all(wall.ray_cast(Vector(c + way * .002), Vector(way), 1.2)[0] for c in (C[i], *(P[T[i]] * .9 + C[i] * .1))): out[i] = True
        print('UNFOLD', n, 'faces turned away', int(away.sum()), 'taken away', int((out & away).sum()), 'left', C[away & ~out].round(1)[:12].tolist())
    for ai, ii, dt, f, o in parts:
        k = f[~out[o:o + len(f)]]; A[ai]['count'] = k.size; buf[ii[:k.size]] = k.reshape(-1, 1).view(np.uint8).reshape(k.size, -1)
        for x in ('min', 'max'): A[ai].pop(x, None)
    s = json.dumps(j, separators=(',', ':')).encode(); s += b' ' * (-len(s) % 4); rest = bytes(d[20 + L:]); open(f'{R}smooth/{n}.glb', 'wb').write(struct.pack('<4sII', b'glTF', 2, 20 + len(s) + len(rest)) + struct.pack('<I4s', len(s), b'JSON') + s + rest)
