import gzip, json, glob, os, sys, pickle
from multiprocessing import Pool
B = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'assets-src', 'meta')
def f(p):
    d = json.load(gzip.open(p, 'rt', encoding='utf8')); out = []
    for u, a in d.items():
        tags = ' '.join(t.get('name', '') if isinstance(t, dict) else str(t) for t in a.get('tags') or [])
        cats = ' '.join(c.get('name', '') if isinstance(c, dict) else str(c) for c in a.get('categories') or [])
        arch = (a.get('archives') or {}).get('glb') or {}
        out.append((u, a.get('name') or '', tags, cats, a.get('license') or '', a.get('likeCount') or 0, a.get('viewCount') or 0, a.get('animationCount') or 0, a.get('faceCount') or 0, (a.get('user') or {}).get('username', ''), a.get('viewerUrl') or '', arch.get('textureMaxResolution') or 0, arch.get('size') or 0, os.path.basename(p)[:7], (a.get('description') or '')[:600]))
    return out
if __name__ == '__main__':
    with Pool(14) as p: r = [x for l in p.map(f, sorted(glob.glob(B + '/objaverse/*.gz'))) for x in l]
    pickle.dump(r, open(B + '/obja.pkl', 'wb')); print(len(r))
    from collections import Counter; print(Counter(x[4] for x in r).most_common())
    print(r[0])
