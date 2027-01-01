# the walking abbey (docs/WALKING_ABBEY.md): where every stone, lamp, person and foe stands.   python unreal/tools/walk.py   then   ue.sh unreal/tools/place_walk.py
# -> Data/walk.json (what the game reads) and Export/walk.json (the stones, out of "[SCANS] Ruined Crypt", laid by the helpers of crypt.py)
# Written in metres with the nave at 0, 0, 0 (x east, z south, y up); saved so that the middle of the bell chamber is 0, 0, 0, for there the moth counts from.
import json, os, math, random
T = os.path.dirname(os.path.abspath(__file__)); D = os.path.normpath(T + '/../Emberfall/Content/Emberfall/Data') + '/'; X = os.path.normpath(T + '/../Export') + '/'; PI = math.pi
src = open(T + '/crypt.py', encoding='utf8').read(); src = src[src.index("W = 'ChapelWall_01"):src.index("exec(open(R + 'tools/crypt_plan.py'")]; O = []; B = []; rnd = random.Random(7); exec(compile(src, 'crypt.py', 'exec'), globals()) # only the helpers; every height is given here, the ground of stage one is not asked
SY, SZ = -28, 55; OX = 3600; sh = lambda x, y, z: [round(x, 3), round(y + SY, 3), round(z + SZ, 3)]
V = []; EY = []; H = [] # seen slabs, unseen walls: x0 x1 y0 y1 z0 z1 (+ yaw)
def slab(x0, x1, y0, y1, z0, z1, m='floor'): V.append([x0, x1, y0, y1, z0, z1, m])
def hide(x0, x1, y0, y1, z0, z1, yaw=0): H.append([x0, x1, y0, y1, z0, z1, yaw])
def floor(x0, x1, z0, z1, y, t=.6, m='floor'): slab(x0, x1, y - t, y, z0, z1, m)
def over(b, r, t0, t1, y0, y1, s, corn=True): # the wall goes on over an opening: courses of stone, seen from both sides, up to the cornice
    n = max(1, round((y1 - y0) / 2.3)); e = (y1 - y0) / n
    for i in range(n): low(b, r.at(t0 - .12, -.33), r.at(t1 + .12, -.33), None, .9, y0 + i * e, e / 2.0)
    if corn: k = (t1 - t0) / 2.5; x, z = r.at(t0, -.24 * s); put(b, CORN, x, y1 - .02, z, r.yaw, (k, s, s)); x, z = r.at(t1, -.26 * s); put(b, CORN, x, y1 - .015, z, r.yaw + 180, (k, s, s))
def side(b, A, Z, y, s, tiers, doors=(), plan='ppwp', up='wwpw', solid=True, out=False): # a wall with the room to its right hand; doors: (metres from A, width, height)
    r = Run(A, Z); t = 0; Hh = 5.42 * s * tiers
    def part(a, c):
        if c - a < .3: return
        n = max(1, round((c - a) / 2.5 / s)); rows = [''.join((plan if k == 0 else up)[(i + k) % 4] for i in range(n)) for k in range(tiers)]; wall(b, r.at(a), r.at(c), rows, s, y=y, posts=2, corn=tiers > 1 or s > 1.2)
        if n % 2: # the last joint has a shaft too: what ends at a door carries its arch
            for k in range(tiers):
                for o in (.06, -.56): x, z = r.at(c, o * s); put(b, COL % (1 + (k + n) % 3), x, y + k * 5.42 * s, z, 40 * k + 90, (s * .92, s * .92, s * .985))
        if solid: o0, o1 = -(.94 if out else .62) * s, .42 * s; m = r.at((a + c) / 2, (o0 + o1) / 2); H.append([m[0] - (c - a) / 2, m[0] + (c - a) / 2, y - .5, y + Hh, m[1] - (o1 - o0) / 2, m[1] + (o1 - o0) / 2, r.yaw]) # as deep as its shafts stand out: neither body nor camera gets into them; out: one stands behind it as well
    for d, w, h in sorted(doors):
        part(t, d - w / 2); t = d + w / 2; door(b, r.at(d - w / 2, -.3), r.at(d + w / 2, -.3), y, h, 1., (1.45 / 1.27), legs=False) # the stone of the arch is flat above: its top is the top of the opening
        for e in (-1, 1): p = r.at(d + e * (w / 2 + .02), -.3); put(b, COL2 % rnd.choice((1, 2, 3)), p[0], y - .1, p[1], rnd.uniform(0, 360), (.8, .8, (h - 1.3) / 3.87)); EY.append([p[0] - .36, p[0] + .36, y - .1, y + h, p[1] - .36, p[1] + .36, r.yaw]) # the shaft stands into the opening: bodies pass by it, the camera must not go through
        over(b, r, d - w / 2, d + w / 2, y + h - .04, y + 5.42 * s, s, tiers == 1); p = r.at(d, -.33)
        if tiers > 1: wall(b, r.at(d - w / 2), r.at(d + w / 2), [''.join(up[(i + k) % 4] for i in range(max(1, round(w / 2.5 / s)))) for k in range(tiers - 1)], s, y=y + 5.42 * s, posts=0) # the storeys above know nothing of the door
        V.append([p[0] - w / 2 - .1, p[0] + w / 2 + .1, y + h - .06, y + Hh, p[1] - .2, p[1] + .2, 'wall', r.yaw]); H.append([p[0] - w / 2, p[0] + w / 2, y + h - .1, y + Hh, p[1] - .4, p[1] + .4, r.yaw])
    part(t, r.L); return r
def vault(b, x0, x1, z0, z1, y, half): # halves of a vault that meet over the middle of x; the slab over it keeps the sky out
    w = (x1 - x0) / 2; n = max(1, round((z1 - z0) / half)); L = (z1 - z0) / n; k = L / 2.5; q = w / 2.93
    for i in range(n): put(b, HALF['v'] % (1 + i % 4), x0, y, z0 + L * (i + 1), -90, (k, q, min(q, 2.2))); put(b, HALF['v'] % (1 + (i + 1) % 4), x1, y, z0 + L * i, 90, (k, q, min(q, 2.2)))
    slab(x0 - .7, x1 + .7, y + min(q, 2.2) * .62 + .05, y + min(q, 2.2) * .62 + .5, z0 - .7, z1 + .7, 'wall'); t = y + min(q, 2.2) * .62 + .1 # and its four sides are closed: no sky between wall and vault
    for q_ in ((x0 - .7, x1 + .7, z0 - .55, z0 - .2), (x0 - .7, x1 + .7, z1 + .2, z1 + .55), (x0 - .55, x0 - .2, z0 - .5, z1 + .5), (x1 + .2, x1 + .55, z0 - .5, z1 + .5)): slab(q_[0], q_[1], y - .1, t, q_[2], q_[3], 'wall')
def room(b, x0, x1, z0, z1, y, s, tiers, n=(), e=(), so=(), w=(), roof=True, flo=True, half=4): # doors by the coordinate they lie at
    side(b, (x0, z0), (x1, z0), y, s, tiers, [(d - x0, q, h) for d, q, h in n]); side(b, (x1, z0), (x1, z1), y, s, tiers, [(d - z0, q, h) for d, q, h in e]); side(b, (x1, z1), (x0, z1), y, s, tiers, [(x1 - d, q, h) for d, q, h in so]); side(b, (x0, z1), (x0, z0), y, s, tiers, [(z1 - d, q, h) for d, q, h in w])
    if flo: floor(x0 - .3, x1 + .3, z0 - .3, z1 + .3, y)
    if roof: vault(b, x0, x1, z0, z1, y + 5.42 * s * tiers, half)
def way(b, x0, x1, z0, z1, y, along, h=4.2): # a short passage: floor, two walls, a flat stone over it
    e = .6; floor(x0 - (e if along == 'x' else 0), x1 + (e if along == 'x' else 0), z0 - (e if along != 'x' else 0), z1 + (e if along != 'x' else 0), y); s = h / 5.42 + .01 # into both rooms: no slit at the sill
    if along == 'x': side(b, (x0, z0), (x1, z0), y, s, 1, plan='pppp'); side(b, (x1, z1), (x0, z1), y, s, 1, plan='pppp')
    else: side(b, (x1, z0), (x1, z1), y, s, 1, plan='pppp'); side(b, (x0, z1), (x0, z0), y, s, 1, plan='pppp')
    slab(x0, x1, y + h, y + h + .5, z0 - .5, z1 + .5, 'wall')
def steps(x0, x1, z0, z1, y0, y1, d, under=None): # d: the way one climbs, x+ x- z+ z-
    n = max(2, round(abs(y1 - y0) / .21)); L = (x1 - x0) if d[0] == 'x' else (z1 - z0)
    for i in range(n):
        a, c = i / n * L, (i + 1) / n * L; y = y0 + (y1 - y0) * (i + 1) / n; lo = (under if under is not None else y - .9)
        if d == 'x+': slab(x0 + a, x0 + c, lo, y, z0, z1)
        if d == 'x-': slab(x1 - c, x1 - a, lo, y, z0, z1)
        if d == 'z+': slab(x0, x1, lo, y, z0 + a, z0 + c)
        if d == 'z-': slab(x0, x1, lo, y, z1 - c, z1 - a)
def rail(b, A, Z, y): low(b, A, Z, None, .55, y); r = Run(A, Z); m = r.at(r.L / 2); hide(m[0] - r.L / 2, m[0] + r.L / 2, y - .2, y + 1.15, m[1] - .16, m[1] + .16, r.yaw)

def srail(b, A, Z, y0, y1): # a parapet that climbs with the steps: the low wall laid along the slope, upright posts between
    r = Run(A, Z); dy = y1 - y0; Ls = math.hypot(r.L, dy); p = math.degrees(math.atan2(dy, r.L)); n = max(1, round(Ls / 1.45)); w = r.L / n; k = Ls / n / 2.5; Y = lambda t: y0 + dy * t / r.L
    for i in range(n): x, z = r.at(i * w, .11); put(b, LOW % rnd.choice((1, 2, 3, 4)), x, Y(i * w) - .06, z, r.yaw, (k * 1.02, .5, .5), p); x, z = r.at((i + 1) * w, -.11); put(b, LOW % rnd.choice((1, 2, 3, 4)), x, Y((i + 1) * w) - .06, z, r.yaw + 180, (k * 1.02, .5, .5), -p)
    m = max(1, round(r.L / 2.9))
    for i in range(m + 1): t = r.L * i / m; x, z = r.at(t); put(b, 'CryptColumn_02/sm_CryptColumn_02_01', x, Y(t) - .15, z, r.yaw + rnd.choice((0, 90, 180)), (.46, .46, 1.05))
    q = max(1, round(r.L / .95))
    for i in range(q): t0, t1 = r.L * i / q, r.L * (i + 1) / q; c = r.at((t0 + t1) / 2); H.append([c[0] - r.L / q / 2, c[0] + r.L / q / 2, min(Y(t0), Y(t1)) - .4, max(Y(t0), Y(t1)) + 1.1, c[1] - .2, c[1] + .2, r.yaw])

LAMPS = []; FOES = []; DRESS = []; CHESTS = []; LOOT = []; WORDS = []; DOORS = []; GATES = []; FOLK = []; FILMS = []; BIG = []; STANDS = []; SWING = []; HANG = []; PITS = []; FLOCK = []
lamp = lambda k, x, y, z, w=0.: LAMPS.append([k, *sh(x, y, z), w, 'w']); foe = lambda k, x, y, z, w, **o: FOES.append([k, *sh(x, y, z), w, o]); hang = lambda x, y, z, l, lit=1: HANG.append([*sh(x, y, z), l, lit]); stand = lambda x, y, z: STANDS.append(sh(x, y, z)); bench = lambda x, y, z, w: put('bench', 'Bench_01/sm_Bench_01_01', x, y + .04, z, w, 1.)
def folk(x, z, lit, y=0, w=PI, s=1.): FOLK.append([*sh(x, y, z), w, lit, s])

# ---------------------------------------------------------------- the threshold
room('gate', -26, -14, 8, 20, 0, 1.3, 1, e=[(14, 3.2, 4.2)]); way('gate', -13.4, -10.6, 12.4, 15.6, 0, 'x', 4.45)
for z in (10.4, 17.6): lamp('bra', -24.8, 0, z)
lamp('cand', -15.2, 0, 19.3); lamp('cand', -15.6, 0, 8.8, 1); hang(-20, 6.6, 14, 2.6); hang(-16.6, 6.6, 11, 2.2)
DRESS.append(['door', *sh(-25.35, 0, 14), PI / 2, 1]) # the great door one came in by: EmberWalk.cpp, GATE
WORDS.append(dict(zip('xyz', sh(-23.4, 0, 8.6)), yaw=0, n='문턱의 글', t='여덟을 세면 한 걸음이다. 등이 먼저 흔들리고, 그다음에 바닥이 따라온다. 서두르지 않는 자는 밀리지 않는다.'))
# ---------------------------------------------------------------- the nave: two rows of shafts, benches, the people; each big candle wakes more of them
NAVE = dict(n=[(0, 4, 5.6)], so=[(0, 3.2, 4.4)], w=[(-9, 3.2, 4.4), (-2, 2.4, 3.6), (14, 3.2, 4.4)], e=[(-9, 3.2, 4.4)])
room('nave', -10, 10, -14, 26, 0, 1.4, 2, half=8, **NAVE)
for x, d in ((-5.6, 1), (5.6, -1)): arcade('nave', (x, -12) if d > 0 else (x, 24), (x, 24) if d > 0 else (x, -12), 4, 0, 5.63, 1.35, coping=True); [hide(x - .45, x + .45, 0, 7.6, z - .45, z + .45) for z in [(-12 + i * 9 + f * 9 / 6.88) if d > 0 else (24 - i * 9 - f * 9 / 6.88) for i in range(4) for f in (0, 2.2, 4.75)] + [24 if d > 0 else -12]]
seat = random.Random(5); n = 0
def seat_y(d): # the board of the scanned bench hangs through: its height at this distance from the middle (measured). The doll's thighs lie .49 above its soles, its seat .12 behind its own middle
    H_ = [(0, .485), (.4, .50), (.8, .53), (1.2, .56), (1.6, .57)]; d = abs(d); i = next(i for i in range(4) if d <= H_[i + 1][0]); (a, p), (b, q) = H_[i], H_[i + 1]; return p + (q - p) * (d - a) / (b - a)
for k, z in enumerate((-6.4, -3.6, -.8, 2., 4.8, 7.6, 10.4, 17.2, 20.)):
    for x in (-3.1, 3.1):
        bench(x, 0, z, 0); O[-1][4] = [1, 1, .9] if isinstance(O[-1][4], list) else (1, 1, .9) # a little lower, so that feet reach the floor
        for q in (-1., 0, 1.):
            if seat.random() < .72: dx = seat.uniform(-.1, .1); lit_ = 0 if seat.random() < .62 else 1; w_ = PI + seat.uniform(-.1, .1); seat.random(); top = .04 + .9 * seat_y(q + dx); s_ = min(1.04, max(.95, top / .49)); folk(x + q + dx, z + .076 - .12, lit_, y=max(0, top - .49 * s_ - .01), w=w_, s=s_); n += 1
for k, z in enumerate((-6.4, -3.6, -.8, 2., 4.8, 7.6, 10.4, 17.2, 20.)): [hide(x - 1.85, x + 1.85, 0, .6, z - .3, z + .3) for x in (-3.1, 3.1)]
for x, z in ((-9, -12.6), (9, -12.6), (-8.9, 24.6), (8.9, 24.6), (-8.8, 5), (8.8, 5)): lamp('bra', x, 0, z)
for x, z in ((-1.4, -11.8), (1.5, -11.9), (-2.2, -11.2), (6.4, 12.2), (-6.4, 21), (6.6, -4.4)): lamp('cand', x, 0, z, x)
for z in (-8, 1, 10, 19): hang(0, 15.6, z, 8.4)
BIG.append(['big1', *sh(-7.8, 0, .8)]); stand(8.6, 0, 14); DRESS += [['mourner', *sh(8.9, 0, -5.6), -PI / 2, 1, 0], ['statue', *sh(-9, 0, 9.4), PI / 2, 1, 0], ['statue', *sh(9, 0, 9.4), -PI / 2, 1, 0]]
foe('snuffed', 7.8, 0, 1.4, -PI / 2); foe('snuffed', 7.6, 0, 20.4, PI)
FILMS.append(['seal', *sh(0, 0, -14.3), 4, 5.2, 0]) # the seal of the bell tower
# ---------------------------------------------------------------- west: where the candles were drawn
way('shop', -13.4, -10.6, -10.6, -7.4, 0, 'x', 4.45); way('shop', -13.4, -10.6, -3.2, -.8, 0, 'x', 3.9)
room('shop', -40, -14, -28, 3, 0, 1.65, 1, e=[(-9, 3.2, 4.4), (-2, 2.4, 3.6)], flo=False, half=5)
floor(-34, -13.7, -28.3, 3.3, 0); floor(-40.3, -34, -28.3, 3.3, -3); slab(-34.1, -34, -3.6, -.02, -28.3, -.2, 'wall'); slab(-40.9, -40.1, -3.6, .1, -28.5, 3.5, 'wall'); slab(-40.5, -33.9, -3.6, .1, -28.9, -28.1, 'wall'); slab(-40.5, -33.9, -3.6, .1, 3.1, 3.9, 'wall')
steps(-37.4, -34, -6.2, .2, -3, 0, 'z+', -3.6); floor(-37.4, -34, .2, 3.3, 0, 3.6); srail('shop', (-37.18, -5.1), (-37.18, .2), -3 + 1.1 * 3 / 6.4, 0); rail('shop', (-37.2, .2), (-37.2, 2.9), 0); rail('shop', (-34.1, -27.8), (-34.1, .1), 0)
FILMS.append(['film1', *sh(-12, 0, -9), 3.2, 4.2, 1]); DOORS.append({'id': 'shop', 'ax': 'x', 'c': [-12, -2 + SZ], 'y': SY, 'w': 2.2}); GATES.append({'id': 'back', 'door': 'shop', 'side': -1, 'name': '공방의 빗장'})
for x, z in ((-30.6, -20.6), (-18, -18.6), (-30.4, -4.6)): PITS.append([*sh(x, 0, z), 1])
for x, z in ((-15.2, -27), (-33, -27), (-15, 2), (-15.2, -5), (-33.2, -12.6), (-15.2, -15), (-32.8, 1.6)): lamp('stand', x, 0, z)
for x, z in ((-39, -27), (-39, -8), (-39, -17)): lamp('cand', x, -3, z)
lamp('stand', -39, -3, 1.4); lamp('bra', -24.2, 0, 1.9); hang(-24, 9.2, -8, 3); hang(-24, 9.2, -18, 3)
for x, z, l in ((-19, -11, 3.6), (-30.6, -16, 4.2), (-18.6, -23.6, 4), (-20, -2.6, 3.9), (-37, -12, 4.4), (-29.4, -25, 4)): hang(x, 9.2, z, l, 0)
stand(-32.6, 0, -8.6); stand(-38.8, -3, -20); foe('snuffed', -22, 0, -6.4, 1.2); foe('snuffed', -28, 0, -4, .6, still=1); foe('snuffed', -37.4, -3, -22.4, .3); CHESTS.append(['a1', *sh(-37, -3, -26.8), 0, {'give': ['stone', 4], 'souls': 3200}])
foe('chandler', -24.4, 0, -23, 0); BIG.append(['big2', *sh(-24.4, 0, -26.2)]); FLOCK.append([*sh(-37, -1.2, -7), 0])
WORDS.append(dict(zip('xyz', sh(-15, 0, -13.4)), yaw=-PI / 2, n='양초장이의 셈', t='심지 하나에 한 사람. 스물까지는 이름을 적었다. 그 뒤로는 무게만 적었다.'))
# ---------------------------------------------------------------- east: where the beast was steered
way('helm', 10.6, 13.4, -10.6, -7.4, 0, 'x', 4.45); room('helm', 14, 32, -21, 4, 0, 1.4, 2, w=[(-9, 3.2, 4.4)], half=6)
def upper(): # the gallery at 5 m: along the east wall, a strip in the north; the door out lies on it
    floor(26.6, 32.3, -21.3, 4.3, 5); floor(14, 26.6, -21.3, -17, 5); steps(16.4, 26.6, .9, 4.2, 0, 5, 'x+'); srail('helm', (16.4, 1.1), (26.6, 1.1), 0, 5); rail('helm', (26.7, -17), (26.7, .8), 5); rail('helm', (14, -17.1), (26.6, -17.1), 5)
    for x, z in ((26.4, -17.2), (26.4, -8), (20.4, -17.2), (14.6, -17.2)): column('helm', x, 0, z, .8, 5.63); hide(x - .35, x + .35, 0, 4.4, z - .35, z + .35)
upper()
for z in (-3.6, -8.6, -13.6): SWING.append([*sh(28.2, 14.6, z), 8.6])
for x, y, z in ((15, 0, 3.2), (15.2, 0, -16), (31, 5, 3), (31, 5, -20), (15.2, 5, -20), (31, 0, -2.5), (31, 0, -16), (25.6, 0, 3.2)): lamp('stand', x, y, z)
lamp('bra', 24, 0, -14); hang(20, 15.6, -6, 7); hang(22, 15.6, 0, 6); stand(25.2, 0, -20); foe('keeper', 21, 0, -11, -PI / 2); foe('snuffed', 17, 5, -19, PI / 2, still=1); CHESTS.append(['a2', *sh(15.4, 5, -18.6), PI / 2, {'give': ['stone', 3], 'souls': 2800}]); LOOT.append(['l1', *sh(24.6, 0, 3.0), ['stone', 2]])
WORDS.append(dict(zip('xyz', sh(16, 0, -20)), yaw=0, n='키잡이의 글', t='고삐는 오래전에 닳아 버렸다. 남은 사슬로 몇 걸음 기울일 뿐, 짐승은 제 심장이 뛰는 쪽으로 걸었다.'))
# the way out: the wall opens on the gallery
O[:] = [o for o in O if not (o[0] == 'helm' and 'ChapelWall_01' in o[1] and abs(o[2][0] - 3200) < 20 and abs(o[2][1] + 2100) < 20 and o[3][1] == 90)]
i = next(k for k, h in enumerate(H) if h[6] and abs((h[0] + h[1]) / 2 - 32.2) < .2 and h[3] > 14); H.pop(i) # the east wall's solid, laid again with its hole
for a, c, y0, y1 in ((-21, -17.8, -.5, 4.95), (-21, -17.8, 9, 15.2), (-21, -20.6, 4, 9.5), (-17.8, 4, -.5, 15.2)): hide(31.4, 33.3, y0, y1, a, c)
slab(32.25, 32.7, 0, 4.98, -21, -17.43, 'wall'); slab(32.25, 32.7, 9.15, 15.2, -21, -17.43, 'wall'); slab(32, 32.8, 5, 9.2, -21, -20.6, 'wall'); slab(32, 32.8, 5, 9.2, -17.8, -17.43, 'wall'); door('helm', (32.4, -20.6), (32.4, -17.8), 5, 4.2, 1., 1.05)
for y, e in ((0, 2.5), (2.48, 2.5), (9.17, 2.05), (11.2, 2.05), (13.2, 2.05)): low('helm', (32.45, -21.1), (32.45, -17.3), 2, .9, y, e / 2.0)
# ---------------------------------------------------------------- outside: up the buttress, over the roofs. The gaps lie the way the floor falls
floor(32.3, 42, -20.5, -15.4, 5, 1.2); steps(34, 38, -15.4, .6, 5, 12, 'z+'); floor(33.4, 38.6, .6, 28, 12, 1.2)
floor(25, 38.6, 28, 38, 12, 1.2); floor(7, 19.3, 28, 38, 12, 1.2); floor(-16, 1.3, 28, 38, 12, 1.2) # A, B, C with 5.7 m between
floor(1, 25.3, 28, 38, 8.4, .8)
floor(19.6, 21, 38, 41.2, 8.4, .8); steps(21, 27.6, 38, 41.2, 8.4, 12, 'x+'); floor(27.6, 38.6, 38, 41.2, 12, 1.2); floor(1.6, 3, 38, 41.2, 8.4, .8); steps(3, 9.6, 38, 41.2, 8.4, 12, 'x+'); floor(9.6, 19.3, 38, 41.2, 12, 1.2)
for A, Z in (((38.5, .8), (38.5, 41)), ((33.5, 27.8), (33.5, .8)), ((38.4, 41.1), (27.6, 41.1)), ((19.2, 41.1), (9.6, 41.1)), ((42, -20.2), (42, -15.6)), ((33, -20.4), (42, -20.4)), ((42, -15.5), (38.2, -15.5)), ((25.2, 28.1), (33.4, 28.1)), ((7.2, 28.1), (19.1, 28.1)), ((-16, 28.1), (1.1, 28.1)), ((-16, 37.9), (-16, 28.2)) ): rail('roof', A, Z, 12 if min(A[1], Z[1]) > .3 or max(A[1], Z[1]) > 20 else 5)
for x in (34.2, 37.8): srail('roof', (x, -15.3), (x, .6), 5, 12)
for x in (21, 3):
    srail('roof', (x, 40.98), (x + 6.6, 40.98), 8.4, 12); srail('roof', (x + 1.2, 38.22), (x + 6.6, 38.22), 8.4 + 1.2 * 3.6 / 6.6, 12) # the lowest steps are left open: there one comes up from the low roof
rail('roof', (21, 41.1), (19.6, 41.1), 8.4); slab(19.28, 19.56, 7.6, 12, 37.9, 41.3, 'wall'); rail('roof', (3, 41.1), (1.6, 41.1), 8.4); rail('roof', (1.6, 38.1), (1.6, 41), 8.4); low('roof', (9.6, 38.1), (19.4, 38.1), None, .8, 8.4, 1.97)
rail('roof', (1.4, 28.2), (25, 28.2), 8.4); hide(1, 25.3, 8.4, 10.8, 28, 28.2); hide(3, 19.6, 8.4, 10.8, 37.9, 38.1); hide(21, 25.3, 8.4, 10.8, 37.9, 38.1); hide(1, 19.6, 9, 11.2, 37.9, 38.1) if 0 else None
for x, z in ((38, 27.4), (26.4, 29.4), (18, 36.8), (8.6, 29.4), (-1, 29.4)): lamp('stand', x, 12, z)
lamp('cand', 41, 5, -19.6); lamp('cand', 12.6, 8.4, 29.2); foe('snuffed', 36, 12, 18, PI, still=1); foe('snuffed', 13, 12, 34, PI / 2); foe('keeper', -7, 12, 33, PI / 2); CHESTS.append(['a3', *sh(12.6, 8.4, 36.6), PI, {'give': ['shard', 1], 'souls': 1800}]); stand(17.6, 12, 29.8); LOOT.append(['l2', *sh(36, 12, 40), ['stone', 3]]); BIG.append(['big3', *sh(-13.6, 12, 33)])
FLOCK.append([*sh(-1, 14, 35.4), 1])
# the wind-shelter: down again into the nave from the south
floor(-20, -16, 34, 41.5, 6, .8); steps(-16, -4, 38, 41.4, 6, 12, 'x+'); floor(-4, 0, 38, 41.4, 12, 1.2); steps(-16, -4, 34.4, 37.6, 0, 6, 'x-') ; floor(-4, 2.2, 26.4, 38, 0)
for A, Z in (((-20, 41.4), (-20, 34.1)), ((-20, 34.2), (-16.2, 34.2)), ((-16, 41.3), (-20, 41.3))): side('shelter', Z if A[0] > Z[0] and 0 else A, Z, 6 if A[0] < 0 else 0, .9, 1, plan='pppp') if 0 else rail('roof', A, Z, 6 if A[0] <= -16 else 12)
srail('roof', (-16, 41.15), (-4, 41.15), 6, 12); srail('roof', (-16, 38.22), (-4, 38.22), 6, 12); rail('roof', (0, 41.3), (-4, 41.3), 12); rail('roof', (0, 38.1), (0, 41.3), 12)
way('shelter', -1.7, 1.7, 26.9, 38, 0, 'z', 4.45); O[:] = [o for o in O if not (o[0] == 'shelter' and o[2][0] < -100 and 3420 < o[2][1] < 3780 and 'Wall' in o[1])]
i = next(k for k, h in enumerate(H) if h[6] and h[0] < 0 and abs((h[0] + h[1]) / 2 + 1.81) < .2 and abs((h[4] + h[5]) / 2 - 32.45) < .3); H.pop(i); hide(-2.3, -1.72, -.4, 4.4, 26.9, 34.4); hide(-2.3, -1.72, -.4, 4.4, 37.6, 38.4); hide(-1.7, 1.7, 0, 4.4, 38, 38.4); slab(-4, 1.9, 0, 4.4, 38, 38.3, 'wall'); slab(-16, -1.8, -.5, 11, 34, 34.4, 'wall'); slab(-16, -4, -.5, 6, 37.6, 38, 'wall')
DOORS.append({'id': 'shelter', 'ax': 'z', 'c': [0, 27.6 + SZ], 'y': SY, 'w': 2.4}); GATES.append({'id': 'stair', 'door': 'shelter', 'side': 1, 'name': '바람막이 계단'}); hide(-1.75, -1.2, 0, 4, 27.4, 27.8); hide(1.2, 1.75, 0, 4, 27.4, 27.8); lamp('cand', 1.2, 0, 36.6); lamp('stand', -19, 6, 40.4)
# ---------------------------------------------------------------- north: the bell tower, six flights about a pier
way('tower', -2, 2, -17.6, -14.7, 0, 'z', 5.65); Q = (-8, 8, -34, -18) # inner measure of the shaft
for k in range(4): side('tower', (Q[0], Q[2]), (Q[1], Q[2]), k * 8.13, 1.5, 1, [(1.75, 2.8, 4.)] if 0 else ()); side('tower', (Q[1], Q[2]), (Q[1], Q[3]), k * 8.13, 1.5, 1); side('tower', (Q[1], Q[3]), (Q[0], Q[3]), k * 8.13, 1.5, 1, [(8, 4, 5.2)] if k == 0 else ()); side('tower', (Q[0], Q[3]), (Q[0], Q[2]), k * 8.13, 1.5, 1)
floor(Q[0] - .4, Q[1] + .4, Q[2] - .4, Q[3] + .4, 0); vault('tower', Q[0], Q[1], Q[2], Q[3], 32.5, 8); TW = 3.4; x0, x1, z0, z1 = Q; ri = 28 / 6
slab(x0 + TW, x1 - TW, 0, 28, z0 + TW, z1 - TW, 'wall')
corner = {'SE': (x1 - TW, x1, z1 - TW, z1), 'NE': (x1 - TW, x1, z0, z0 + TW), 'NW': (x0, x0 + TW, z0, z0 + TW), 'SW': (x0, x0 + TW, z1 - TW, z1)}
for k, (d, c) in enumerate((('z-', 'NE'), ('x-', 'NW'), ('z+', 'SW'), ('x+', 'SE'), ('z-', 'NE'), ('x-', 'NW'))):
    a = {'z-': (x1 - TW, x1, z0 + TW, z1 - TW), 'x-': (x0 + TW, x1 - TW, z0, z0 + TW), 'z+': (x0, x0 + TW, z0 + TW, z1 - TW), 'x+': (x0 + TW, x1 - TW, z1 - TW, z1)}[d]; steps(*a, k * ri, (k + 1) * ri, d); q = corner[c]; floor(*q, (k + 1) * ri, .7); lamp('cand', q[0] + (.5 if q[0] < 0 else 2.9), (k + 1) * ri, q[2] + (.5 if c[0] == 'N' else 2.9))
O[:] = [o for o in O if not (o[0] == 'tower' and o[2][2] > 2300 and o[2][1] < -3340 and o[2][0] < -440 and 'Wall' in o[1])] # the top of the stairs opens to the north
i = max((k for k, h in enumerate(H) if abs((h[4] + h[5]) / 2 + 34.21) < .3 and h[2] > 20), key=lambda k: H[k][2]); H.pop(i); hide(-4.6, 8, 23.9, 33, -35.4, -33.4); hide(-8.4, -8, 23.9, 33, -35.4, -33.4); hide(-8, -4.6, 23.9, 27.9, -34.9, -34.1); hide(-8, -4.6, 32.2, 33, -34.9, -34.1); slab(-8, -4, 24, 27.2, -34.7, -34.2, 'wall'); slab(-4.6, 0, 27.9, 28, -34.1, -34.0) if 0 else None
# the landing before her door, with its fire
floor(-8.4, 8.4, -41.4, -34, 28, .8); b = 'landing'; side(b, (8, -34.9), (8, -41), 28, 1.1, 1); side(b, (-8, -41), (-8, -34.9), 28, 1.1, 1); vault(b, -8, 8, -41.4, -34.4, 33.9, 3.6); lamp('stand', 7, 28, -40); lamp('stand', -7.2, 28, -40.2); hang(0, 34.6, -38, 2.4)
# ---------------------------------------------------------------- the bell chamber, twelve sides, 13 m to the walls
b = 'bell'; cz = -SZ; RR = 13.2; N = 12; side_ = 2 * RR * math.tan(PI / N); HO = 4.2; DROP = -10.6
def ring(cx, cz, r0, r1, y0, y1, m): # twelve slabs about a hole of twelve sides
    for k in range(12): a = k * PI / 6; c = (cx + math.cos(a) * (r0 + r1) / 2, cz + math.sin(a) * (r0 + r1) / 2); w = r1 * math.tan(PI / 12) + .04; V.append([c[0] - w, c[0] + w, y0, y1, c[1] - (r1 - r0) / 2, c[1] + (r1 - r0) / 2, m, math.degrees(a) + 90])
ring(0, cz, HO, 15.2, 27, 28, 'floor'); ring(0, cz, 5., 5.7, 8, 27.02, 'wall'); slab(-6, 6, 7, 8, cz - 6, cz + 6, 'wall')
for k in range(N):
    a = PI / 2 + k * 2 * PI / N; u = (-math.sin(a), math.cos(a)); c = (RR * math.cos(a), cz + RR * math.sin(a)); A = (c[0] - u[0] * side_ / 2, c[1] - u[1] * side_ / 2); Z = (c[0] + u[0] * side_ / 2, c[1] + u[1] * side_ / 2)
    side(b, A, Z, 28, 1.42, 1, [(side_ / 2, 3.2, 4.6)] if k == 0 else (), plan='ppww' if k % 2 else 'wppw', out=k == 0); side(b, A, Z, 28 + 7.7, 1.42, 1, plan='wwww')
slab(-16, 16, 43.6, 44.2, cz - 16, cz + 16, 'wall')
for x, z in ((0, 8.4), (7.27, 4.2), (7.27, -4.2), (0, -8.4), (-7.27, -4.2), (-7.27, 4.2)): put(b, 'CryptColumn_02/sm_CryptColumn_02_01', x, 27.94, cz + z, 0, (1.15, 1.15, .78)); hide(x - .5, x + .5, 28, 29.1, cz + z - .5, cz + z + .5)
for k in (1, 3, 5, 7, 9, 11): a = PI / 2 + k * 2 * PI / N; lamp('bra', 12.2 * math.cos(a), 28, cz + 12.2 * math.sin(a))
# ---------------------------------------------------------------- under it all: the ribs, the cold heart
b = 'heart'; hy = -30; floor(-16, 16, -52, 0, hy, 1., 'ice')
for k in range(11): z = -48 + k * 4.4; s = 3.2 + .35 * math.sin(k * .5); put('rib', 'CryptArch_01/sm_CryptArch_01_03', 0, hy + 15.2, z, 90, (1.6, s, 3.1)); [put('rib', COL2 % (1 + k % 3), x * (3.6 * s - .3), hy - .3, z, k * 40, (1.7, 1.7, 2.9)) for x in (-1, 1)]
slab(-18, 18, hy + 16.5, hy + 17.2, -54, DROP - 6, 'ice'); slab(-18, 18, hy + 16.5, hy + 17.2, DROP + 6, 2, 'ice'); slab(-18, -6, hy + 16.5, hy + 17.2, DROP - 6, DROP + 6, 'ice'); slab(6, 18, hy + 16.5, hy + 17.2, DROP - 6, DROP + 6, 'ice'); ring(0, DROP, 4.3, 8.4, hy + 16.5, hy + 17.2, 'ice'); ring(0, DROP, 4.9, 5.5, hy + 17, hy + 24, 'wall'); slab(-6, 6, hy + 24, hy + 24.5, DROP - 6, DROP + 6, 'wall'); [hide(*q) for q in ((-12, -11, hy, hy + 14, -52, 0), (11, 12, hy, hy + 14, -52, 0), (-12, 12, hy, hy + 14, -53, -50.6), (-12, 12, hy, hy + 14, -1.4, 0))]; slab(-18, -12.6, hy - 1, hy + 17, -54, 2, 'ice'); slab(12.6, 18, hy - 1, hy + 17, -54, 2, 'ice'); slab(-18, 18, hy - 1, hy + 17, -54, -51, 'ice'); slab(-18, 18, hy - 1, hy + 17, -.6, 2, 'ice')
for z in (-10, -20, -30, -40): lamp('cand', -9.6, hy, z); lamp('cand', 9.4, hy, z - 4)
HEART = sh(0, hy, -44); FALL = sh(0, hy, DROP)

# ---------------------------------------------------------------- those who live here
base = json.load(open(D + 'game.json', encoding='utf8'))['ENEMIES']; doll = {k: v for k, v in base['dummy'].items() if k != 'guard'}
wax = {**doll, 'name': '꺼진 신도', 'hp': 520, 'dmg': 120, 'poise': 34, 'souls': 620, 'sight': 13, 'spd': {'walk': 1.15, 'run': 2.5}, 'loco': {**doll['loco'], 'run': 'walk'}, 'weapon': ['claw'], 'hitSnd': 'hit_flesh', 'bone': 1, 'voice': 'undead_voice', 'deathSnd': 'undead_death', 'cd': [1.3, 2.6]}
wax['moves'] = [{'id': 'swipe', 'clip': 'l1', 'rec': 'l1r', 'win': [[.15, .32]], 'arc': [1.9, .8], 'r': [0, 1.9], 'w': 3, 'm': .8, 'tr': .12, 'ln': [0, .25, .5], 'wu': .3}, {'id': 'slam', 'clip': 'h1', 'win': [[.42, .66]], 'arc': [2.1, .7], 'r': [0, 2.1], 'w': 2, 'm': 1.3, 'tr': .35, 'ln': [.15, .5, .6]}, {'id': 'grab', 'clip': 'cast', 'win': [[.2, .42]], 'arc': [2.1, .6], 'r': [.6, 2.4], 'w': 3, 'm': .45, 'tr': .18, 'ln': [.05, .3, .9], 'cd': 5, 'rest': 1.2}]
def grown(k, **o): # the same moves for somebody taller: the reach grows with him
    m = json.loads(json.dumps(wax)); m.update(o)
    for q in m['moves']: q['arc'][0] = round(q['arc'][0] * k, 2); q['r'] = [q['r'][0], round(q['r'][1] * k, 2)]
    m['scale'] = k; return m
keeper = grown(1.36, name='심지지기', hp=1500, dmg=165, poise=90, souls=2600, sight=15, weapon=['spear'], wScale=1.15, spd={'walk': 1.4, 'run': 3.1}, elite=1); chandler = grown(1.62, name='양초장이', hp=7800, dmg=178, poise=170, souls=16000, sight=30, weapon=['maul'], wScale=1.25, spd={'walk': 1.5, 'run': 3.3}, boss=1, cd=[.7, 1.6])
J = {'SHRINE': {'gate_w': {'p': sh(-20, 0, 17.4), 'at': [-18.4, 16.2 + SZ]}, 'under': {'p': sh(4, 28, -37.6), 'at': [2.4, -38 + SZ]}, 'woken': {'p': sh(0, hy, -34), 'at': [1.4, -32.6 + SZ]}}, 'NAMES': {'gate_w': '걷는 문턱', 'under': '종 아래', 'woken': '깨어난 심장'}, 'FY': [y + SY for y in (28, 12, 8.4, 5, 0, -3, hy)],
     'KIND': {'stand': [1.7, .75], 'bra': [2, 1], 'cand': [.6, .42]}, 'FIRE': {'w': {'rgb': [1, .56, .25], 'I': 8, 'r': 9}}, 'LAMPS': LAMPS, 'DRESS': DRESS, 'CHESTS6': CHESTS, 'LOOT': LOOT, 'WORDS': WORDS, 'DOORS': DOORS, 'GATES': GATES, 'FOES': FOES,
     'FOLK': FOLK, 'FILMS': FILMS, 'BIG': BIG, 'STANDS': STANDS, 'SWING': SWING, 'HANG': HANG, 'POTS': PITS, 'FLOCK': FLOCK, 'CHAIN': sh(15.4, 0, -14.2), 'KID': [sh(-6.9, 0, 11.6), sh(-6.2, 0, -.8), sh(-9.2, 0, -7.4), sh(9, 0, -7), sh(-2.6, 0, -11.6), sh(6.6, 28, -39.4)], 'HEART': HEART, 'FALL': FALL, 'ROOF': [-20, 43, 0 + SZ, 42 + SZ, 8 + SY],
     'areas': [{'id': k, 'name': v, 'mus': 'mus_explore', 'amb': {'amb_wind': a}} for k, v, a in (('w_gate', '걷는 문턱', .25), ('w_nave', '촛불의 본당', .12), ('w_shop', '밀랍 공방', .12), ('w_helm', '조타실', .3), ('w_roof', '지붕길', .7), ('w_tower', '종탑', .3), ('w_bell', '종의 방', .2), ('w_heart', '갈비뼈 성당', .15))], 'enemies': {'snuffed': wax, 'keeper': keeper, 'chandler': chandler}}
json.dump(J, open(D + 'walk.json', 'w', encoding='utf8'), ensure_ascii=False, separators=(',', ':'))
P = [[b, m, [round((x / 100 + OX) * 100, 1), round((z / 100 + SZ) * 100, 1), round((y / 100 + SY) * 100, 1)], r, s] for b, m, (x, z, y), r, s in O]
def boxes(L): # [centre], [size], yaw, kind
    R_ = []
    for q in L: x0, x1, y0, y1, z0, z1 = q[:6]; m = q[6] if isinstance(q[6], str) else ''; yaw = q[7] if len(q) > 7 else 0 if m else q[6]; R_.append([[(x0 + x1) / 2 + OX, (y0 + y1) / 2 + SY, (z0 + z1) / 2 + SZ], [x1 - x0, y1 - y0, z1 - z0], yaw, m])
    return R_
F_ = random.Random(11); FLANK = [] # the beast under the house: its back and sides of rock and ice, and others far off
for i in range(26):
    a = i / 26 * 2 * PI; x, z = 4 + math.cos(a) * (45 if math.cos(a) > 0 else 62), -14 + math.sin(a) * 66; FLANK.append([F_.choice(('cliff1', 'cliff2', 'cliff4')), x + OX, -30 + SY, z + SZ, math.degrees(-a) + 90 + F_.uniform(-25, 25), F_.uniform(36, 48)])
for x, z, k, m in ((-230, 120, 70, 'crag'), (190, 260, 90, 'crag2'), (310, 60, 80, 'crag'), (-90, 330, 95, 'crag2'), (60, 410, 110, 'crag'), (-320, -60, 90, 'crag2'), (260, -190, 80, 'crag')): FLANK.append([m, x + OX, -62 + SY, z + SZ, F_.uniform(0, 360), k])
json.dump({'flank': FLANK, 'ice': -64 + SY, 'pieces': P, 'seen': boxes(V), 'solid': boxes(H), 'eye': boxes(EY)}, open(X + 'walk.json', 'w'))
print('pieces', len(P), 'slabs', len(V), 'walls', len(H), 'lamps', len(LAMPS), 'people', len(FOLK), 'foes', len(FOES), 'json', os.path.getsize(D + 'walk.json'))
