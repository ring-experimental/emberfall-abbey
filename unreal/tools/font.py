# woff -> ttf for the screen texts (the open licence SIL OFL allows it); also tells which letters are inside
import struct, zlib, os
R = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'); S = R + '/../node_modules/@fontsource/gowun-batang/files/'; O = R + '/Emberfall/Content/Emberfall/Fonts/'
def conv(src, dst):
    b = open(S + src, 'rb').read(); n = struct.unpack('>H', b[12:14])[0]; flavor = b[4:8]; T = []
    for i in range(n): tag, off, cl, ol, cs = struct.unpack('>4sIIII', b[44 + 20 * i:64 + 20 * i]); d = b[off:off + cl]; T.append((tag, cs, zlib.decompress(d) if cl < ol else d))
    e = 1; k = 0
    while e * 2 <= n: e *= 2; k += 1
    out = flavor + struct.pack('>HHHH', n, e * 16, k, n * 16 - e * 16); off = 12 + 16 * n; body = b''
    for tag, cs, d in T: out += struct.pack('>4sIII', tag, cs, off + len(body), len(d)); body += d + b'\0' * (-len(d) % 4)
    open(O + dst, 'wb').write(out + body)
    c = dict((t, d) for t, _, d in T)[b'cmap']; have = set()
    for i in range(struct.unpack('>H', c[2:4])[0]):
        p, q, o = struct.unpack('>HHI', c[4 + 8 * i:12 + 8 * i]); f = struct.unpack('>H', c[o:o + 2])[0]
        if f == 4:
            sc = struct.unpack('>H', c[o + 6:o + 8])[0] // 2; en = struct.unpack(f'>{sc}H', c[o + 14:o + 14 + 2 * sc]); st = struct.unpack(f'>{sc}H', c[o + 16 + 2 * sc:o + 16 + 4 * sc]); [have.update(range(a, z + 1)) for a, z in zip(st, en) if z < 65535]
    print(dst, len(have), {x: ord(x) in have for x in 'A0[?!.· 재성▼'})
conv('gowun-batang-korean-400-normal.woff', 'GowunBatang-Regular.ttf')
