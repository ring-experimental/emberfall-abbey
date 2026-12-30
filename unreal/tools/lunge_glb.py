# The spearman's new blows (lunge.py) as clips that tools/build-chars.mjs can lay on other bodies:
#   python unreal/tools/lunge_glb.py <lunge|sweep>      Export/chars_ue/guard.glb + Export/anim/<lunge|sweep>.json -> assets-src/anim/<lunge|sweep>.glb
import json, struct, os, re, sys
import numpy as np
w = sys.argv[1]
R = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '../..')) + '/'; b = open(R + 'unreal/Export/chars_ue/guard.glb', 'rb').read(); n = struct.unpack('<I', b[12:16])[0]; g = json.loads(b[20:20 + n]); B = bytearray(b[28 + n:]); J = json.load(open(R + f'unreal/Export/anim/{w}.json')); ix = {x['name']: i for i, x in enumerate(g['nodes'])}; F = J['frames']
def put(A, ty, mm=False):
    A = np.ascontiguousarray(A, np.float32); B.extend(b'\0' * (-len(B) % 4)); g['bufferViews'].append({'buffer': 0, 'byteOffset': len(B), 'byteLength': A.nbytes}); B.extend(A.tobytes()); a = {'bufferView': len(g['bufferViews']) - 1, 'componentType': 5126, 'count': len(A), 'type': ty}
    if mm: a.update(min=[float(A.min())], max=[float(A.max())])
    g['accessors'].append(a); return len(g['accessors']) - 1
t = put(np.arange(F) / 30, 'SCALAR', True); sm, ch = [], []
for k, (p, q) in J['bones'].items():
    p, q = np.array(p, float), np.array(q, float); P = np.stack([p[:, 0], p[:, 2], p[:, 1]], 1) / 100; Q = np.stack([-q[:, 0], -q[:, 2], -q[:, 1], q[:, 3]], 1)
    if k == 'Pelvis' and 'x' in J['clip']: P[:, 0] += J['clip']['x']; P[:, 2] += J['clip']['z'] # the way he goes, which the game keeps apart
    for path, A, ty in (('translation', P, 'VEC3'), ('rotation', Q, 'VEC4')): sm.append({'input': t, 'output': put(A, ty), 'interpolation': 'LINEAR'}); ch.append({'sampler': len(sm) - 1, 'target': {'node': ix[k], 'path': path}})
g['animations'] = [{'name': w, 'samplers': sm, 'channels': ch}]
for x in g['nodes']: x['name'] = re.sub(r'_([LR])$', r'.\1', x['name'])
B.extend(b'\0' * (-len(B) % 4)); g['buffers'][0]['byteLength'] = len(B); j = json.dumps(g).encode(); j += b' ' * (-len(j) % 4); open(R + f'assets-src/anim/{w}.glb', 'wb').write(struct.pack('<4sII', b'glTF', 2, 28 + len(j) + len(B)) + struct.pack('<I4s', len(j), b'JSON') + j + struct.pack('<I4s', len(B), b'BIN\0') + B); print(w + '.glb', F, 'frames', [x['name'] for x in g['nodes']][:90])
