# steps of an armoured man in knee-deep water -> Export/audio/wade_1..6.ogg.  <Blender>/python/bin/python.exe unreal/tools/wade.py [folder of the Sonniss GDC 2026 bundles]
# water: single washes of small waves on rock slabs (Just Sound Effects, "Highlands of Norway"), a little lower than recorded; the sole on the ground and the mail are heard through the water only, so without their bright half
# then: sh unreal/tools/ue.sh unreal/tools/import_assets.py audio:wade
import io, os, subprocess, sys, zipfile
import numpy as np
D = sys.argv[1] if len(sys.argv) > 1 else 'D:/tools/sound'; O = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'Export', 'audio')) + '/'; SR = 44100
def dec(src, data=None): return np.frombuffer(subprocess.run(['ffmpeg', '-v', 'error', '-i', src, '-f', 'f32le', '-ac', '1', '-ar', str(SR), '-'], input=data, capture_output=True, check=True).stdout, np.float32).astype(float)
def band(x, lo=0, hi=1e9, k=4): F = np.fft.rfft(x, len(x) * 2); f = np.fft.rfftfreq(len(x) * 2, 1 / SR); return np.fft.irfft(F * (1 / np.sqrt(1 + (f / hi) ** (2 * k))) * (1 - 1 / np.sqrt(1 + (f / max(lo, 1e-6)) ** (2 * k)) if lo else 1))[:len(x)]
def air(x): F = np.fft.rfft(x); f = np.fft.rfftfreq(len(x), 1 / SR); return np.fft.irfft(F * (1 + 1.6 * f ** 2 / (f ** 2 + 700 ** 2) + 2.6 * f ** 2 / (f ** 2 + 2200 ** 2)), len(x)) # the lake was recorded from some way off
def slow(x, k): return np.interp(np.arange(0, len(x) - 1, k), np.arange(len(x)), x)
def shape(n, a, h, r): t = np.arange(n) / SR; return np.clip(t / a, 0, 1) ** 1.5 * np.where(t < h, 1, np.exp(-(t - h) / r))
def norm(x, v=1): return x * v / np.abs(x).max()
z = next(q for q in (zipfile.ZipFile(f'{D}/{f}') for f in sorted(os.listdir(D)) if f.endswith('.zip')) if any('sloshing onto Rock Slabs' in n for n in q.namelist())); W = dec('-', z.read(next(n for n in z.namelist() if 'sloshing onto Rock Slabs' in n)))
e = np.sqrt(np.convolve(W ** 2, np.ones(2205) / 2205, 'same')); pk = []; q = e.copy()
while len(pk) < 6: # the six washes that stand out most, the leg first and what it drags along after it
    i = int(q.argmax()); q[max(0, i - SR):i + SR] = 0
    if SR < i < len(W) - 2 * SR: pk.append(i)
N = int(.85 * SR)
for n, i in enumerate(pk):
    k = [.84, .92, .88, .8, .95, .86][n]; w = slow(W[i - int(.13 * SR):i + SR], k)[:N]; w = norm(air(band(w, 90, 7500)) * shape(N, .05, .3, .16))
    j = pk[(n + 2) % 6]; w2 = slow(W[j - int(.05 * SR):j + SR], .7)[:N]; w2 = norm(band(w2, 90, 2600) * shape(N, .22, .42, .13), .4) # the other leg drawn through
    s = dec(O + f'step_gravel_{n + 1}.ogg'); s = np.pad(norm(band(s, 40, 260), .32), (int(.05 * SR), N))[:N]; a = dec(O + f'armor_{n + 1}.ogg'); a = np.pad(norm(band(a, 150, 850), .13), (int(.09 * SR), N))[:N]
    x = w + w2 + s + a; x *= np.minimum(1, np.arange(N)[::-1] / (.12 * SR)); x = np.tanh(norm(x, 1.25)); x = norm(x, .8)
    subprocess.run(['ffmpeg', '-y', '-v', 'error', '-f', 'f32le', '-ar', str(SR), '-ac', '1', '-i', '-', '-c:a', 'libvorbis', '-q:a', '6', O + f'wade_{n + 1}.ogg'], input=x.astype(np.float32).tobytes(), check=True); print(n + 1, 'from', round(i / SR, 1), 's')
