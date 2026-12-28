# where can the player see into open shells?  python unreal/tools/holes.py write [from to]  -> tour file;  python unreal/tools/holes.py read  -> magenta share of every picture
import sys, math, os, subprocess, glob
R = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '../Emberfall/Saved')) + '/'
WAY = [(-43, 127.5), (-33.5, 122.4), (-20, 125), (-8, 126.5), (9, 128), (21, 120.5), (26.6, 117), (29.6, 104.6), (22, 97), (14, 90), (5.5, 82.5), (2.5, 75.5), (-4, 61.4), (-10.5, 45.5), (-14, 33), (-10, 22), (-9.5, 12)]
if sys.argv[1] == 'write':
    P = []
    for (a, b), (c, d) in zip(WAY, WAY[1:]):
        n = max(1, round(math.dist((a, b), (c, d)) / 9)); P += [(a + (c - a) * i / n, b + (d - b) * i / n) for i in range(n)]
    open(R + 'tour.txt', 'w').write(''.join(f'v{i:02d}_{k} {x:.1f} +2.2 {z:.1f} {k * math.pi / 2:.2f} 0 92\n' for i, (x, z) in enumerate(P) for k in range(4))); print(len(P) * 4, 'views')
else:
    F = sorted(glob.glob(R + 'Shots/v*.png')); W, H = 160, 90
    from concurrent.futures import ThreadPoolExecutor
    def share(f):
        b = subprocess.run(['ffmpeg', '-v', 'error', '-i', f, '-vf', f'scale={W}:{H}', '-f', 'rawvideo', '-pix_fmt', 'rgb24', '-'], capture_output=True).stdout; return sum(min(b[i], b[i + 2]) > 120 and b[i + 1] < .6 * min(b[i], b[i + 2]) for i in range(0, len(b), 3)) * 100 / (W * H)
    with ThreadPoolExecutor(6) as X: S = list(X.map(share, F))
    print(len(F), 'pictures, sum', round(sum(S), 1), ' '.join(f'{os.path.basename(f)[:-4]}:{q:.1f}' for f, q in zip(F, S) if q > .15))
