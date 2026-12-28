# the kind of stone belongs to a triangle, not to a corner: Unreal would blend it between corners, and corners are shared where two kinds meet. So corners that serve several kinds are doubled here.
# Export/stages/<n>.glb -> Export/stages/flat/<n>.glb:  python unreal/tools/stage_flat.py [names]
import array, json, os, struct, sys
R = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'Export', 'stages') + '/'; os.makedirs(R + 'flat', exist_ok=True)
for n in sys.argv[1:] or ('belfry', 'cradle', 'cruise'):
    d = open(f'{R}{n}.glb', 'rb').read(); L = struct.unpack('<I', d[12:16])[0]; j = json.loads(d[20:20 + L]); off = 28 + L; A = j['accessors']; B = j['bufferViews']; blob = bytearray(); views = []; acc = []; more = tot = 0
    for m in j['meshes']:
        p = m['primitives'][0]; at = p['attributes']; a = A[at['POSITION']]; v = B[a['bufferView']]; st = v['byteStride']; o = off + v.get('byteOffset', 0) + a.get('byteOffset', 0); co = A[at['COLOR_0']].get('byteOffset', 0); ia = A[p['indices']]; iv = B[ia['bufferView']]
        assert st == 28 and co == 24 and ia['componentType'] == 5125; I = array.array('I', d[off + iv.get('byteOffset', 0) + ia.get('byteOffset', 0):][:ia['count'] * 4]); V = d[o:o + a['count'] * st]; K = {}; out = bytearray(); J = array.array('I')
        for t in range(0, len(I), 3):
            c3 = [V[c * 28 + 24] for c in I[t:t + 3]]; k = c3[0]
            if len(set(c3)) > 1: r3 = [c for c in c3 if round(c / 50) != 2] or c3; k = max(r3, key=r3.count) # where a wall meets dressed stone the shared corner carries the dressed stone's kind: the wall is what the others say
            for c in I[t:t + 3]:
                q = K.get((c, k))
                if q is None: q = K[(c, k)] = len(K); r = bytearray(V[c * 28:c * 28 + 28]); r[24] = k; out += r
                J.append(q)
        more += len(K) - a['count']; tot += a['count']; b = len(blob); blob += out; b2 = len(blob); blob += J.tobytes()
        views += [{'buffer': 0, 'byteOffset': b, 'byteLength': len(out), 'byteStride': 28, 'target': 34962}, {'buffer': 0, 'byteOffset': b2, 'byteLength': len(J) * 4, 'target': 34963}]; w = len(views) - 2; z = len(acc)
        acc += [{**a, 'bufferView': w, 'byteOffset': 0, 'count': len(K)}, {**A[at['NORMAL']], 'bufferView': w, 'byteOffset': 12, 'count': len(K)}, {**A[at['COLOR_0']], 'bufferView': w, 'byteOffset': 24, 'count': len(K)}, {'type': 'SCALAR', 'componentType': 5125, 'count': len(J), 'bufferView': w + 1, 'byteOffset': 0}]
        p['attributes'] = {'POSITION': z, 'NORMAL': z + 1, 'COLOR_0': z + 2}; p['indices'] = z + 3
    j['accessors'] = acc; j['bufferViews'] = views; j['buffers'] = [{'byteLength': len(blob)}]; s = json.dumps(j).encode(); s += b' ' * (-len(s) % 4); open(f'{R}flat/{n}.glb', 'wb').write(struct.pack('<4sII', b'glTF', 2, 28 + len(s) + len(blob)) + struct.pack('<I4s', len(s), b'JSON') + s + struct.pack('<I4s', len(blob), b'BIN\0') + blob); print(n, tot, 'corners', '+', more)
