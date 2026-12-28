# the dearest passes of every ProfileGPU table in Export/run.txt:  python unreal/tools/gpu.py [least ms]
import re, sys
lim = float(sys.argv[1]) if len(sys.argv) > 1 else 1.
sys.stdout.reconfigure(encoding='utf8')
for l in open('D:/fable-effect/maximum-quality/unreal/Export/run.txt', encoding='utf8', errors='replace'):
    if 'EMBER shot' in l: print(l.split('Display:')[-1].strip()); continue
    if 'LogRHI' not in l: continue
    m = [float(x) for x in re.findall(r'([0-9.]+) ms', l)]
    if m and max(m) >= lim: print(m, l.rstrip().split('┃')[-2 if l.rstrip().endswith('┃') else -1][:110])
