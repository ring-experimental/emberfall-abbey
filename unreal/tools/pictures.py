# the generated pictures made ready: Gemini's star wiped off, the scales made to tile and given a relief.  python unreal/tools/pictures.py   (Blender's Python does the sums)
import os, sys, subprocess
R = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')) + '/'; O = R + 'unreal/Export/tex/'; W = R + 'unreal/Export/raw/'; L = ('fire_sheet', 'smoke_thick', 'ship_rooms', 'ship_shops', 'dragon_scales')
if '--sums' not in sys.argv:
    from PIL import Image
    os.makedirs(W, exist_ok=True)
    for n in L: open(W + n, 'wb').write(Image.open(f'{R}assets-src/gemini/{n}.png').convert('RGB').resize((2048, 2048)).tobytes())
    subprocess.run(['C:/Program Files/Blender Foundation/Blender 5.2/blender.exe', '-b', '--factory-startup', '--python', os.path.abspath(__file__), '--', '--sums'], check=True, stdout=subprocess.DEVNULL)
    for n in L[:4] + ('scales_diff', 'scales_nor'): Image.frombytes('RGB', (2048, 2048), open(W + n, 'rb').read()).save(f'{O}T_{n}.png')
else:
    import numpy as np
    rd = lambda n: np.frombuffer(open(W + n, 'rb').read(), np.uint8).reshape(2048, 2048, 3).astype(float); wr = lambda n, a: open(W + n, 'wb').write(np.clip(a, 0, 255).astype(np.uint8).tobytes())
    r = np.minimum(np.arange(120), np.arange(120)[::-1]); w = np.clip(np.minimum.outer(r, r) / 14, 0, 1)[..., None]
    for n in L:
        a = rd(n).copy(); y = slice(1866, 1986); a[y, y] = (a[y, slice(1866 - (512 if 'ship' not in n else 125), 1986 - (512 if 'ship' not in n else 125))] if n != 'dragon_scales' else a[slice(1866 - 254, 1986 - 254), y]) * w + a[y, y] * (1 - w)
        if n != 'dragon_scales': wr(n, a); continue
        def tile(a, ax, B=160): a = np.moveaxis(a, ax, 0); k = np.linspace(0, 1, B)[:, None, None]; b = a[:2048 - B].copy(); b[:B] = a[:B] * k + a[2048 - B:] * (1 - k); i = np.linspace(0, 2048 - B, 2048, endpoint=False); f = (i % 1)[:, None, None]; j = i.astype(int); return np.moveaxis(b[j] * (1 - f) + b[(j + 1) % (2048 - B)] * f, 0, ax)
        a = tile(tile(a, 0), 1); wr('scales_diff', a); g = a.mean(2) / 255
        def blur(x, s): f = np.fft.rfft2(x); return np.fft.irfft2(f * np.exp(-2 * (np.pi * s) ** 2 * (np.fft.rfftfreq(2048)[None] ** 2 + np.fft.fftfreq(2048)[:, None] ** 2)), x.shape)
        h = blur(g, 1.5) + blur(g, 8) * 1.5 - blur(g, 40) * 2.5; dx = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) * 9; dy = (np.roll(h, -1, 0) - np.roll(h, 1, 0)) * 9; n = np.dstack([-dx, dy, np.ones_like(dx)]); wr('scales_nor', (n / np.linalg.norm(n, axis=2, keepdims=True) * .5 + .5) * 255)
