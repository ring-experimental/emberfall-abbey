# the kind of stone belongs to a triangle, not to a corner: Unreal would blend it between corners, and corners are shared where two kinds meet. So corners that serve several kinds are doubled here.
# Export/stages/<n>.glb -> Export/stages/flat/<n>.glb:  python unreal/tools/stage_flat.py [names]
import array, json, os, struct, sys
R = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'Export', 'stages') + '/'; os.makedirs(R + 'flat', exist_ok=True)
def shards(d, j, off): # chips the size of a finger that hang in the air where rooms were cut out of the rock (belfry and cradle are one body of stone each; the liner is built of many small ones)
    A = j['accessors']; B = j['bufferViews']; T = {q['mesh']: q.get('translation', [0, 0, 0]) for q in j['nodes']}; K = {}; up = []; tri = []
    def find(x):
        while up[x] != x: up[x] = up[up[x]]; x = up[x]
        return x
    for mi, m in enumerate(j['meshes']):
        p = m['primitives'][0]; a = A[p['attributes']['POSITION']]; v = B[a['bufferView']]; o = off + v.get('byteOffset', 0) + a.get('byteOffset', 0); ia = A[p['indices']]; iv = B[ia['bufferView']]; I = array.array('I', d[off + iv.get('byteOffset', 0) + ia.get('byteOffset', 0):][:ia['count'] * 4]); ids = []
        for c in range(a['count']):
            k = tuple(round((x + t) * 200) for x, t in zip(struct.unpack_from('<3f', d, o + c * v['byteStride']), T[mi])); i = K.get(k)
            if i is None: i = K[k] = len(up); up.append(i)
            ids.append(i)
        for t in range(0, len(I), 3): x, y, z = (ids[c] for c in I[t:t + 3]); up[find(x)] = find(y); up[find(y)] = find(z); tri.append((x, mi, t))
    G = {}; [G.setdefault(find(x), []).append((mi, t)) for x, mi, t in tri]; P = {}; [P.setdefault(find(i), []).append(k) for k, i in K.items()]
    out = {q for r, l in G.items() if len(l) <= 6 and all(max(x) - min(x) < 80 for x in zip(*P[r])) for q in l}; print(len(G), 'bodies,', sum(len(l) <= 6 for l in G.values()), 'chips,', len(out), 'triangles of chips left out'); return out
for n in sys.argv[1:] or ('belfry', 'cradle', 'cruise'):
    d = open(f'{R}{n}.glb', 'rb').read(); L = struct.unpack('<I', d[12:16])[0]; j = json.loads(d[20:20 + L]); off = 28 + L; A = j['accessors']; B = j['bufferViews']; blob = bytearray(); views = []; acc = []; more = tot = thorns = 0
    loose = shards(d, j, off) if n != 'cruise' else set()
    for mi, m in enumerate(j['meshes']):
        p = m['primitives'][0]; at = p['attributes']; a = A[at['POSITION']]; v = B[a['bufferView']]; st = v['byteStride']; o = off + v.get('byteOffset', 0) + a.get('byteOffset', 0); co = A[at['COLOR_0']].get('byteOffset', 0); ia = A[p['indices']]; iv = B[ia['bufferView']]
        assert st == 28 and co == 24 and ia['componentType'] == 5125; I = array.array('I', d[off + iv.get('byteOffset', 0) + ia.get('byteOffset', 0):][:ia['count'] * 4]); V = d[o:o + a['count'] * st]; K = {}; out = bytearray(); J = array.array('I')
        for t in range(0, len(I), 3):
            if (mi, t) in loose: continue
            c3 = [V[c * 28 + 24] for c in I[t:t + 3]]; k = c3[0]
            if len(set(c3)) > 1: r3 = [c for c in c3 if round(c / 50) != 2] or c3; k = max(r3, key=r3.count) # where a wall meets dressed stone the shared corner carries the dressed stone's kind: the wall is what the others say
            if n == 'cradle' and len(set(c3)) > 1 and round(k / 50) == 5: # a floor that ends at a column of black glass stays floor: long triangles of it lay round the columns like black thorns
                q0, q1, q2 = (struct.unpack_from('<3f', V, c * 28) for c in I[t:t + 3]); e, f = [b - a for a, b in zip(q0, q1)], [b - a for a, b in zip(q0, q2)]; x, y, z = e[1] * f[2] - e[2] * f[1], e[2] * f[0] - e[0] * f[2], e[0] * f[1] - e[1] * f[0]
                if abs(y) > .8 * (x * x + y * y + z * z) ** .5: r3 = [c for c in c3 if round(c / 50) != 5]; k = max(r3, key=r3.count); thorns += 1
            for c in I[t:t + 3]:
                q = K.get((c, k))
                if q is None: q = K[(c, k)] = len(K); r = bytearray(V[c * 28:c * 28 + 28]); r[24] = k; out += r
                J.append(q)
        more += len(K) - a['count']; tot += a['count']; b = len(blob); blob += out; b2 = len(blob); blob += J.tobytes()
        views += [{'buffer': 0, 'byteOffset': b, 'byteLength': len(out), 'byteStride': 28, 'target': 34962}, {'buffer': 0, 'byteOffset': b2, 'byteLength': len(J) * 4, 'target': 34963}]; w = len(views) - 2; z = len(acc)
        acc += [{**a, 'bufferView': w, 'byteOffset': 0, 'count': len(K)}, {**A[at['NORMAL']], 'bufferView': w, 'byteOffset': 12, 'count': len(K)}, {**A[at['COLOR_0']], 'bufferView': w, 'byteOffset': 24, 'count': len(K)}, {'type': 'SCALAR', 'componentType': 5125, 'count': len(J), 'bufferView': w + 1, 'byteOffset': 0}]
        p['attributes'] = {'POSITION': z, 'NORMAL': z + 1, 'COLOR_0': z + 2}; p['indices'] = z + 3
    j['accessors'] = acc; j['bufferViews'] = views; j['buffers'] = [{'byteLength': len(blob)}]; s = json.dumps(j).encode(); s += b' ' * (-len(s) % 4); open(f'{R}flat/{n}.glb', 'wb').write(struct.pack('<4sII', b'glTF', 2, 28 + len(s) + len(blob)) + struct.pack('<I4s', len(s), b'JSON') + s + struct.pack('<I4s', len(blob), b'BIN\0') + blob); print(n, tot, 'corners', '+', more, 'floor triangles taken from the columns:', thorns)
