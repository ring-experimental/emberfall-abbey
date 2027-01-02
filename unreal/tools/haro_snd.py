# thunder for the captain's lightning (FSD50K, CGEffex, CC BY) and the horn of the liner (reckoned here) -> Export/audio/thunder_N.ogg, shiphorn_1.ogg;  then import_assets.py audio:thunder audio:shiphorn      python unreal/tools/haro_snd.py   (needs ffmpeg)
import numpy as np, subprocess, os, wave
R = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '../..')).replace('\\', '/') + '/'; O = R + 'unreal/Export/audio/'; SR = 44100; rg = np.random.default_rng(3)
def read(i): b = subprocess.run(['ffmpeg', '-v', 'error', '-i', f'{R}assets-src/audio/fsd/{i}.wav', '-ac', '1', '-ar', str(SR), '-f', 'f32le', '-'], capture_output=True, check=True).stdout; return np.frombuffer(b, np.float32).copy()
def write(n, x): x = x / np.abs(x).max() * .92; subprocess.run(['ffmpeg', '-v', 'error', '-y', '-f', 'f32le', '-ar', str(SR), '-ac', '1', '-i', '-', '-c:a', 'libvorbis', '-q:a', '6', O + n + '.ogg'], input=x.astype(np.float32).tobytes(), check=True); print(n, round(len(x) / SR, 2), 's')
def band(x, lo, hi): F = np.fft.rfft(x); f = np.fft.rfftfreq(len(x), 1 / SR); F *= (1 / (1 + (lo / np.maximum(f, 1)) ** 4)) * (1 / (1 + (f / hi) ** 4)); return np.fft.irfft(F, len(x))
for k, (i, ln) in enumerate(((158981, 3.6), (158982, 3.2), (121569, 3.8)), 1):
    x = read(i); n = 1024; e = np.sqrt(np.convolve(x ** 2, np.ones(n) / n, 'same')); r = e / (np.convolve(e, np.ones(n * 20) / (n * 20), 'same') + 1e-4) * e; a = max(0, int(r[:max(1, len(r) - int(ln * SR * .6))].argmax()) - 1400); y = x[a:a + int(ln * SR)].copy(); y = y / np.abs(y).max(); t = np.arange(len(y)) / SR
    crack = band(rg.normal(size=len(y)), 1100, 9000); crack = crack / np.abs(crack).max() * (np.exp(-t * 26) + .45 * np.exp(-((t - .07) / .012) ** 2) + .3 * np.exp(-((t - .16) / .016) ** 2)); y = y * np.minimum(1, t / .004) + crack * .7; y *= np.clip((t[-1] - t) / 1.4, 0, 1) ** 1.3; write(f'thunder_{k}', np.tanh(y * 1.5))
t = np.arange(int(4.6 * SR)) / SR; env = np.clip(t / .28, 0, 1) ** 1.5 * np.clip((3.1 - t) / .5, 0, 1); x = 0
for f0, g in ((73.4, 1.), (110.2, .7), (146.6, .25)):
    ph = 2 * np.pi * np.cumsum(f0 * (1 - .035 * np.exp(-t * 7)) * (1 + .0016 * np.sin(2 * np.pi * 5.1 * t))) / SR
    for h in range(1, 15): x = x + g / h ** .85 * np.exp(-((h * f0 - 260) / 520) ** 2) * np.sin(ph * h + h)
x = x * env + band(rg.normal(size=len(t)), 90, 700) * env * .18; ir = rg.normal(size=int(2.2 * SR)) * np.exp(-np.arange(int(2.2 * SR)) / SR * 2.6); ir = band(ir, 60, 1500); n = len(x) + len(ir); w = np.fft.irfft(np.fft.rfft(x, n) * np.fft.rfft(ir, n), n)[:len(x)]; write('shiphorn_1', x / np.abs(x).max() + w / np.abs(w).max() * .55)
