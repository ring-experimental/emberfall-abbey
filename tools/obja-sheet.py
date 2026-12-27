# usage: obja-sheet.py out.jpg "regex" minAnim n [name|all] [minFaces] [maxFaces] [offset]
import pickle, re, sys, os, gzip, json, io, urllib.request
from concurrent.futures import ThreadPoolExecutor
from PIL import Image, ImageDraw
B = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'assets-src', 'meta')
out, q, an, n = sys.argv[1], sys.argv[2], int(sys.argv[3]), int(sys.argv[4]); where = sys.argv[5] if len(sys.argv) > 5 else 'all'
mn = int(sys.argv[6]) if len(sys.argv) > 6 else 0; mx = int(sys.argv[7]) if len(sys.argv) > 7 else 10**9; off = int(sys.argv[8]) if len(sys.argv) > 8 else 0
bad = re.compile(r'fortnite|halo|master.?chief|dark ?souls|elden|bloodborne|skyrim|witcher|warhammer|overwatch|league ?of|genshin|fanart|fan art|marvel|star ?wars|zelda|warcraft|diablo|doom|berserk|dragon ball|naruto|disney|pokemon|minecraft|roblox|mortal kombat|god of war|lotr|lord of the rings|game of thrones|assassin|final fantasy|sekiro|monster hunter|destiny|gmod|ripped|valorant|dota|paragon|for honor', re.I)
r = pickle.load(open(B + '/obja.pkl', 'rb')); rx = re.compile(q, re.I); ids = q.split(',') if q.count(',') and re.fullmatch('[0-9a-f,]+', q) else None
h = [x for x in r if (x[0] in ids)] if ids else [x for x in r if x[4] in ('by', 'cc0') and x[7] >= an and mn <= x[8] <= mx and rx.search(x[1] if where == 'name' else x[1] + ' ' + x[2]) and not bad.search(x[1] + ' ' + x[2] + ' ' + x[14])]
h.sort(key=lambda x: -x[5]); print(len(h), 'hits'); h = h[off:off + n]
sh = {}
for x in h: sh.setdefault(x[13], []).append(x[0])
def th(it):
    s, us = it; d = json.load(gzip.open(f'{B}/objaverse/{s}.json.gz', 'rt', encoding='utf8')); o = {}
    for u in us:
        im = sorted(d[u]['thumbnails']['images'], key=lambda i: abs(i['width'] - 400)); o[u] = im[0]['url'] if im else None
    return o
def get(u):
    try: return u, Image.open(io.BytesIO(urllib.request.urlopen(urllib.request.Request(T[u], headers={'User-Agent': 'browser-rpg-asset-fetch/1.0'}), timeout=20).read())).convert('RGB')
    except Exception as e: return u, None
T = {}
with ThreadPoolExecutor(8) as p:
    for o in p.map(th, sh.items()): T.update(o)
with ThreadPoolExecutor(24) as p: I = dict(p.map(get, T))
C = 8; W, H = 240, 170; R = (len(h) + C - 1) // C; S = Image.new('RGB', (C * W, R * H)); D = ImageDraw.Draw(S)
for i, x in enumerate(h):
    a, b = i % C * W, i // C * H; im = I.get(x[0])
    if im: im = im.resize((W, int(im.height * W / im.width))); S.paste(im.crop((0, 0, W, H)), (a, b))
    D.rectangle((a, b, a + W, b + 13), fill=(0, 0, 0)); D.text((a + 2, b + 1), f'{i+off} {x[1][:26]} A{x[7]} {x[8]//1000}k', fill=(255, 255, 0))
    sys.stdout.reconfigure(encoding='utf8'); print(i + off, x[0], x[1][:34], x[4], 'A', x[7], f'{x[8]//1000}k', 'T', x[11], x[9], x[13], sep=' | ')
S.save(out, quality=85)
