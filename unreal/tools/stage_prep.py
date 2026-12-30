# the places below and beyond the abbey: collision triangles -> Export/stages/<n>_col.glb (10 m squares), plan and furniture -> Content/Emberfall/Data/<n>.json.  python unreal/tools/stage_prep.py [names]
import array, json, struct, os, math, sys
R = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..') + '/'; OX = {}
for n in sys.argv[1:] or ('belfry', 'cradle', 'cruise'):
    p = array.array('f', open(f'{R}Export/stages/{n}_col.pos', 'rb').read()); I = array.array('I', open(f'{R}Export/stages/{n}_col.idx', 'rb').read()); G = {}
    lo = [min(p[k::3]) for k in range(3)]; hi = [max(p[k::3]) for k in range(3)]
    for t in range(0, len(I), 3):
        a, b, c = I[t:t + 3]; G.setdefault((math.floor((p[a * 3] + p[b * 3] + p[c * 3]) / 30), math.floor((p[a * 3 + 1] + p[b * 3 + 1] + p[c * 3 + 1]) / 30), math.floor((p[a * 3 + 2] + p[b * 3 + 2] + p[c * 3 + 2]) / 30)), []).extend((a, b, c))
    blob = bytearray(); views = []; acc = []; meshes = []; nodes = []
    def add(a, ct, ty, cnt, **k):
        b = a.tobytes(); views.append({'buffer': 0, 'byteOffset': len(blob), 'byteLength': len(b)}); acc.append({'bufferView': len(views) - 1, 'componentType': ct, 'type': ty, 'count': cnt, **k}); blob.extend(b); blob.extend(b'\0' * (-len(b) % 4)); return len(acc) - 1
    for i, k in enumerate(sorted(G)):
        M = {}; P = array.array('f'); Q = array.array('I')
        for v in G[k]:
            if v not in M: M[v] = len(M); P.extend(p[v * 3:v * 3 + 3])
            Q.append(M[v])
        a = add(P, 5126, 'VEC3', len(M), min=[min(P[q::3]) for q in range(3)], max=[max(P[q::3]) for q in range(3)]); b = add(Q, 5125, 'SCALAR', len(Q)); meshes.append({'name': f'{n}_col_{i:03d}', 'primitives': [{'attributes': {'POSITION': a}, 'indices': b}]}); nodes.append({'mesh': i, 'name': f'{n}_col_{i:03d}'})
    j = json.dumps({'asset': {'version': '2.0'}, 'scene': 0, 'scenes': [{'nodes': list(range(len(nodes)))}], 'nodes': nodes, 'meshes': meshes, 'accessors': acc, 'bufferViews': views, 'buffers': [{'byteLength': len(blob)}]}).encode(); j += b' ' * (-len(j) % 4)
    open(f'{R}Export/stages/{n}_col.glb', 'wb').write(struct.pack('<4sII', b'glTF', 2, 28 + len(j) + len(blob)) + struct.pack('<I4s', len(j), b'JSON') + j + struct.pack('<I4s', len(blob), b'BIN\0') + blob)
    b = open(f'{R}Export/stages/{n}.glb', 'rb').read(); L = struct.unpack('<I', b[12:16])[0]; j = json.loads(b[20:20 + L]); A = [j['accessors'][m['primitives'][0]['attributes']['POSITION']] for m in j['meshes']]; T = [q.get('translation', [0, 0, 0]) for q in j['nodes']]
    off = 28 + L; K = {}
    for m in j['meshes'][:12]:
        a = j['accessors'][m['primitives'][0]['attributes']['COLOR_0']]; v = j['bufferViews'][a['bufferView']]; st = v.get('byteStride', 4); o = off + v.get('byteOffset', 0) + a.get('byteOffset', 0)
        for q in range(0, a['count'], 7): x = b[o + q * st]; K[x] = K.get(x, 0) + 1
    print(n, 'col', [round(x, 1) for x in lo], [round(x, 1) for x in hi], len(nodes), 'squares', len(I) // 3, '| mesh', [round(min(a['min'][q] + t[q] for a, t in zip(A, T)), 1) for q in range(3)], [round(max(a['max'][q] + t[q] for a, t in zip(A, T)), 1) for q in range(3)], 'kinds', K)
    D = {**json.load(open(f'{R}Export/data/{n}_plan.json', encoding='utf8')), **json.load(open(f'{R}Export/data/{n}_stuff.json', encoding='utf8'))}; 
    if n == 'cruise': D['SHIPLAMPS'] = json.load(open(f'{R}../public/assets/cruise/lamps.json')) # where the lamps of her ceilings hang
    json.dump(D, open(f'{R}Emberfall/Content/Emberfall/Data/{n}.json', 'w', encoding='utf8'), ensure_ascii=False, separators=(',', ':'))
