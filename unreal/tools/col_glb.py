# the browser game's collision triangles, cut into 40 m squares -> Export/col.glb
import numpy as np, json, struct, os
R = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'); W = R + '/../public/assets/world/'
p = np.fromfile(W + 'col.pos', 'f4').reshape(-1, 3); I = np.fromfile(W + 'col.idx', 'u4').reshape(-1, 3); c = p[I].mean(1); key = (np.floor(c[:, 0] / 40).astype(int) + 50) * 1000 + np.floor(c[:, 2] / 40).astype(int) + 50
blob = b''; views = []; acc = []; meshes = []; nodes = []
def add(a, ct, ty, **k):
    global blob; views.append({'buffer': 0, 'byteOffset': len(blob), 'byteLength': a.nbytes}); acc.append({'bufferView': len(views) - 1, 'componentType': ct, 'type': ty, 'count': len(a) if ty == 'VEC3' else a.size, **k}); blob += a.tobytes() + b'\0' * (-a.nbytes % 4); return len(acc) - 1
for i, k in enumerate(np.unique(key)):
    t = I[key == k]; u, inv = np.unique(t, return_inverse=True); q = p[u]; a = add(q, 5126, 'VEC3', min=q.min(0).tolist(), max=q.max(0).tolist()); b = add(inv.reshape(-1).astype('u4'), 5125, 'SCALAR'); meshes.append({'name': f'col_{i:02d}', 'primitives': [{'attributes': {'POSITION': a}, 'indices': b}]}); nodes.append({'mesh': i, 'name': f'col_{i:02d}'})
j = json.dumps({'asset': {'version': '2.0'}, 'scene': 0, 'scenes': [{'nodes': list(range(len(nodes)))}], 'nodes': nodes, 'meshes': meshes, 'accessors': acc, 'bufferViews': views, 'buffers': [{'byteLength': len(blob)}]}).encode(); j += b' ' * (-len(j) % 4)
open(R + '/Export/col.glb', 'wb').write(struct.pack('<4sII', b'glTF', 2, 28 + len(j) + len(blob)) + struct.pack('<I4s', len(j), b'JSON') + j + struct.pack('<I4s', len(blob), b'BIN\0') + blob); print(len(nodes), 'squares', len(I), 'triangles')
