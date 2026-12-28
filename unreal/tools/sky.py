# Radiance .hdr -> half-float OpenEXR (uncompressed), with the sun turned to where the light comes from
import numpy as np, struct, json, os, sys
R = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'); b = open(R + '/Export/sky/belfast_sunset_puresky.hdr', 'rb').read(); i = b.index(b'\n\n') + 2; j = b.index(b'\n', i); t = b[i:j].split(); H, W = int(t[1]), int(t[3]); p = j + 1; out = np.zeros((H, 4, W), 'u1')
for y in range(H):
    p += 4
    for c in range(4):
        x = 0; row = bytearray()
        while x < W:
            n = b[p]; p += 1
            if n > 128: row += bytes([b[p]]) * (n - 128); p += 1; x += n - 128
            else: row += b[p:p + n]; p += n; x += n
        out[y, c] = np.frombuffer(bytes(row), 'u1')
f = np.where(out[:, 3] > 0, np.ldexp(1.0, out[:, 3].astype(int) - 136), 0)[:, None] * out[:, :3]; L = f.mean(1); k = np.unravel_index(L.argmax(), L.shape); az = ((k[1] + .5) / W - .5) * 360; want = np.degrees(np.arctan2(.30, -.93)); sh = int(round((want - az) / 360 * W)); print('size', W, H, 'sun azimuth', az, 'elevation', 90 - 180 * (k[0] + .5) / H, 'max', L.max(), 'mean of the upper half', f[:H // 2].mean((0, 2)), 'turned by', sh)
f = np.roll(f, sh, 2); ch = np.minimum(f, 60000).astype('<f2')
def at(n, t, d): return n.encode() + b'\0' + t.encode() + b'\0' + struct.pack('<I', len(d)) + d
cl = b''.join(c + b'\0' + struct.pack('<IIII', 1, 0, 1, 1) for c in (b'B', b'G', b'R')) + b'\0'; box = struct.pack('<iiii', 0, 0, W - 1, H - 1)
h = struct.pack('<II', 20000630, 2) + at('channels', 'chlist', cl) + at('compression', 'compression', b'\0') + at('dataWindow', 'box2i', box) + at('displayWindow', 'box2i', box) + at('lineOrder', 'lineOrder', b'\0') + at('pixelAspectRatio', 'float', struct.pack('<f', 1)) + at('screenWindowCenter', 'v2f', struct.pack('<ff', 0, 0)) + at('screenWindowWidth', 'float', struct.pack('<f', 1)) + b'\0'
o = len(h) + 8 * H; ln = 8 + W * 6
open(R + '/Export/sky.exr', 'wb').write(h + b''.join(struct.pack('<Q', o + y * ln) for y in range(H)) + b''.join(struct.pack('<iI', y, W * 6) + ch[y, ::-1].tobytes() for y in range(H)))
