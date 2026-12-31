# the plans of the five buildings; read by crypt.py
# ---- the cloister: walk 6 m wide round the garth, doors where they always were (north 12.7, south 18, garth in the middle of each side)
b = 'clois'; Y = min(ground(x, z) for x in range(0, 38, 3) for z in range(-6, 32, 3)) - .05; Y = max(Y, 25.0)
X0, X1, Z0, Z1 = 2.1, 34.6, -3.0, 28.7; G0, G1, K0, K1 = 8.1, 28.5, 3.6, 22.4 # inner faces of the outer wall; lines of the arcades
# arcades towards the garth: the middle arch of the middle unit is the way through
for A, Z, sd in (((G0, K0), (G1, K0), 1), ((G1, K1), (G0, K1), 1), ((G0, K1), (G0, K0), 1), ((G1, K0), (G1, K1), 1)):
    r, F = arcade(b, A, Z, 3, Y, 3.62, 1., coping=False)
    for i in range(len(F) - 1):
        if i == 4: continue
        low(b, r.at(F[i] + .2), r.at(F[i + 1] - .2), 1, 1, Y - .1, .47); m = r.at((F[i] + F[i + 1]) / 2); B.append([b, 'feet', [m[0], Y + 2, m[1]], [F[i + 1] - F[i], 4, .5], r.yaw])
    wide = {0: K0 - Z0, 180: Z1 - K1, -90: G0 - X0, 90: X1 - G1}[round(r.yaw)]
    for i in (1, 3, 4, 5, 6, 8): x, z = r.at(F[i], -wide / 2); put(b, CARCH % 3, x, Y + 5.72, z, r.yaw, (1, (wide + .2) / 7.2, 1.25)) # the ribs of the vault spring from the shafts
    n = 8; w = r.L / n # head of the wall over the arches, a course of cornice on it
    for i in range(n): x, z = r.at(i * w, -.1); put(b, LOW % (1 + i % 4), x, Y + 5.55, z, r.yaw, (w / 2.5, 1, .62)); x, z = r.at((i + 1) * w, -.34); put(b, LOW % (1 + (i + 2) % 4), x, Y + 5.55, z, r.yaw + 180, (w / 2.5, 1, .62)); x, z = r.at(i * w, -.02); put(b, CORN, x, Y + 6.9, z, r.yaw, (w / 2.68, 1, 1)); x, z = r.at((i + 1) * w, -.4); put(b, CORN, x, Y + 6.9, z, r.yaw + 180, (w / 2.68, 1, 1))
    m = r.at(r.L / 2, -.22); B.append([b, 'slab', [m[0], Y + 6.2, m[1]], [r.L, 1.3, .16], r.yaw])
for x, z in ((G0, K0), (G1, K0), (G0, K1), (G1, K1)): put(b, 'ChapelColumn_01/sm_ChapelColumnPedestal_01_01', x, Y - .1, z, 0, (1, 1, 1.9)); put(b, 'ChapelColumn_01/sm_ChapelColumnPedestal_01_02', x, Y + 3.7, z, 90, (1, 1, 1.75))
# the outer wall as seen from the walk (plaster inside, brick arches outside are hidden by the front wall), doors left open
def inner(A, Z, plan): return wall(b, A, Z, plan, 1., y=Y - .1, posts=2, corn=False)
inner((X0, Z0), (11.3, Z0), 'pwap'); inner((14.1, Z0), (X1, Z0), 'papwpapa'); inner((X1, Z0), (X1, Z1), 'pawpapawpapwp'); inner((X1, Z1), (19.4, Z1), 'pawpap'); inner((16.6, Z1), (X0, Z1), 'papwap'); inner((X0, Z1), (X0, Z0), 'pwapapwpapawp')
# the front of the block, 5 m further out, two courses with buttresses
E0, E1, S0, S1 = -2.3, 38.4, -7.5, 33.35
def front(A, Z, plan): r = wall(b, Z, A, plan[::-1], 1.22, y=Y - .35, posts=2, corn=True); return r
front((E1, S1), (19.6, S1), 'awapaw'); front((16.4, S1), (E0, S1), 'awapaw'); front((E0, S0), (11.2, S0), 'awap'); front((14.2, S0), (E1, S0), 'pawapawa'); front((E0, S1), (E0, S0), 'awapapawapapaw'); front((E1, S0), (E1, S1), 'awapapawapapaw')
for (x0, x1, z0, z1, d) in ((11.3, 14.1, S0, Z0, 0), (16.6, 19.4, Z1, S1, 0)): # the ways in
    wall(b, (x0 + .1, z1), (x0 + .1, z0), 'pp', 1., y=Y - .1, posts=0, corn=False); wall(b, (x1 - .1, z0), (x1 - .1, z1), 'pp', 1., y=Y - .1, posts=0, corn=False)
    keep = rnd.getstate(); [(rnd.choice((1, 2, 3)), rnd.uniform(0, 360)) for _ in range(10)]; [rnd.choice((1, 2, 3, 4)) for _ in range(4)]; after = rnd.getstate(); rnd.setstate(keep) # what the passage draws must not change the columns of the other buildings
    zo, zi = (z0, z1) if z0 == S0 else (z1, z0); g = 1 if zo == z0 else -1; m = (x0 + x1) / 2 # zo the outer end, zi the end at the walk
    for z in (zo + .9 * g, (z0 + z1) / 2, zi - .5 * g, zi + .2 * g): door(b, (x0 + .15, z), (x1 - .15, z), Y, 3.75)
    for d in (-1, 1): box('door', m + d * 1.5 - .5, m + d * 1.5 + .5, Y - .5, Y + 6, zo - .06 * g - .5, zo - .06 * g + .5) # the jambs: the piece's own collision closes the opening, so heaps called door have none
    wall('door', (m + 2 * g, zo - .06 * g), (m - 2 * g, zo - .06 * g), 'w', 1.22, y=Y - 3.65, posts=0, hz=1.8 / 1.22) # the outer doorway: a window with its sill under the ground
    low(b, (x0, zi + .1 * g), (x1, zi + .1 * g), 1, 1, Y + 3.6, 1.35); box(b, x0, x1, Y + 3.7, Y + 6, zi + .1 * g - .08, zi + .1 * g + .08, 'slab')
    rnd.setstate(after)
# vault: two half barrels meet over the middle of the walk; a rib at every second joint
def vault(A, Z, wide, n): # A -> Z runs along the outer wall, the walk to the right
    r = Run(A, Z); w = r.L / n
    for i in range(n):
        x, z = r.at(i * w, .0); put(b, HALF['v'] % (1 + i % 4), x, Y + 4.95, z, r.yaw, (w / 2.5, wide / 6., 1.35)); x, z = r.at((i + 1) * w, wide); put(b, HALF['v'] % (1 + (i + 2) % 4), x, Y + 4.95, z, r.yaw + 180, (w / 2.5, wide / 6., 1.35))
vault((X0, Z0), (X1, Z0), K0 - Z0 - .1, 13); vault((X1, Z1), (X0, Z1), Z1 - K1 - .1, 13); vault((X0, K1), (X0, K0), G0 - X0 - .1, 8); vault((X1, K0), (X1, K1), X1 - G1 - .1, 8)
T = Y + 5.95 # the roof that keeps sun and rain out
for q in ((E0 + .4, E1 - .4, S0 + .4, K0 - .35), (E0 + .4, E1 - .4, K1 + .35, S1 - .4), (E0 + .4, G0 - .35, K0 - .35, K1 + .35), (G1 + .35, E1 - .4, K0 - .35, K1 + .35)): box(b, q[0], q[1], T, T + .35, q[2], q[3], 'slab')
# ---- the gate
b = 'gate'; y0 = min(ground(x, z) for x in (-9, -6, 0, 3) for z in (50, 60, 70)) - .15
def tower(A, Z, plan, **k): return wall(b, A, Z, plan, k.pop('s', 1.15), **k)
# side walls: two skins, open where one always could walk through (z 53.5..57.2)
for x, d in ((-9.9, 1), (-7.6, -1)):
    P = [((x, 60.4), (x, 49.6)), ((x, 69.8), (x, 60.4))]
    for (A, Z), pl in zip(P, (['a.aa', 'wpaw', 'b.wa'] if d < 0 else ['a.aa', 'wpaw', 'b.wa'], ['bla'[::-1], '..c'[::-1]])):
        if d < 0: A, Z = Z, A; pl = [q[::-1].translate(str.maketrans('bcBC', 'cbCB')) for q in pl]
        wall(b, A, Z, pl, 1.1, y=y0, posts=1)
for x, d in ((1.3, -1), (3.6, 1)):
    P = [((x, 49.6), (x, 60.4)), ((4.0, 60.4), (4.0, 71.4))] # the chest stands before the further half
    for (A, Z), pl in zip(P, (['aa.a', 'waaw', 'aw.c'], ['apa.', 'a.b.'])):
        if d < 0: A, Z = Z, A; pl = [q[::-1].translate(str.maketrans('bcBC', 'cbCB')) for q in pl]
        wall(b, A, Z, pl, 1.1, y=y0, posts=1)
for z, d in ((60.3, 1), (62.9, -1)): # the front over the road: way through 4.6 m wide
    A, Z = ((-10.35, z), (3.15, z)) if d < 0 else ((3.15, z), (-10.35, z))
    pl = ['p..pp', 'wwwwp', 'pawwp']; pl = pl if d > 0 else [q[::-1] for q in pl]
    wall(b, A, Z, pl, 1.1, y=y0, posts=1)
for z in (60.15, 61.2, 62.1, 63.05): put(b, CARCH % 3, -2.25, y0 + 6.15, z, 90, (1.25, .86, 1.45))
for x in (-5.1, .6): [put(b, COL2 % (1 + int(z) % 3), x, y0, z, z * 50, (1.2, 1.2, 1.12)) for z in (60.0, 63.1)]
box(b, -9.8, 3.5, y0 + 15.25, y0 + 15.5, 60.2, 63., 'slab')
for z0, z1, x0, x1 in ((49.7, 60.4, -9.9, -7.6), (49.7, 60.4, 1.3, 3.6)): wall(b, (x1, z0) if x0 < 0 else (x1, z0), (x0, z0), ['p', 'p', 'c'], 1.1, y=y0, posts=1)
rubble(b, -8.8, 71.5, 1.3); rubble(b, 2.4, 72.2, 1.1, 2); rubble(b, -11, 50, 1.2)
# ---- the chapel by the hub: turned by 25 degrees
b = 'hub'
wall(b, (-32.3, 8.9), (-34.1, 9.75), 'c', posts=1); D0, D1 = (-34.1, 9.75), (-36.5, 10.9); door(b, D0, D1, max(ground(*D0), ground(*D1), ground(-35.3, 10.3)), 3.9); wall(b, (-43.9, 14.3), D1, 'awp', posts=3)
wall(b, (-43.9, 14.3), (-43.3, 15.6), 'a', posts=0); wall(b, (-43.2, 15.9), (-41.7, 18.9), 'p', posts=1); wall(b, (-40.3, 21.6), (-39.4, 23.4), 'b', posts=1); door(b, (-41.6, 19.), (-40.4, 21.5), max(ground(-41.6, 19), ground(-40.4, 21.5)), 3.9)
wall(b, (-43.3, 15.9), (-47.9, 18.3), 'wp', posts=1); wall(b, (-47.9, 18.3), (-44.7, 25.4), 'pwb', posts=1); wall(b, (-44.7, 25.4), (-39.4, 23.2), 'ca', posts=1)
keep = rnd.getstate(); low(b, (-32.3, 9.2), (-29.4, 16.9), 3, 1, None, .62); low(b, (-38.7, 21.7), (-32.9, 18.9), 2, 1, None, .5); O[:] = [o for o in O if not (o[0] == 'hub' and 'ChapelWall_02' in o[1])]; stump(b, (-32.2, 9.4), (-29.4, 16.9), 3); stump(b, (-38.7, 21.7), (-32.9, 18.9), 3); rubble(b, -30.4, 7.6, 1.1); rubble(b, -29.3, 17.6, .9, 2); rubble(b, -32.4, 18.5, .8, 2)
# ---- the church
b = 'church'; C0 = 26.0; S = 1.62
P0N, P1N, P0S, P1S = (-53.4, -40.75), (-6.6, -38.45), (-53.4, -29.05), (-6.6, -26.95)
for A, Z in ((P0N, P1N), (P1S, P0S)): # the choir: arches on tall shafts, a wall of windows over them
    r, F = arcade(b, A, Z, 4, C0, 5.63, S, coping=False, fill=True); hi = C0 + (5.63 + 2.06) * S; pl = 'wwpwwpwwpwwpwC' if A is P0N else 'cwpwwpwwpBCwpw'
    wall(b, r.at(0, .45), r.at(r.L, .45), [pl.replace('w', 'w')], 1.3, y=hi, posts=2)
# east window: three courses
wall(b, (-54.6, -25.2), (-54.6, -44.6), ['pwpwpwp', 'pwwwwwp', '.cwwwb.'], 1.12, y=C0 - .1, posts=1)
wall(b, (-54.6, -44.6), (-52.2, -45.3), ['p', 'c'], 1.12, y=C0 - .1, posts=1)
# crossing: the line of shafts across, a great arch in the middle
r, F = arcade(b, (-5.6, -53.4), (-5.6, -40.2), 1, C0, 5.63, S * 1.1, coping=False, fill=True); wall(b, r.at(.4, .4), r.at(r.L - .9, .4), ['wwbc'], 1.3, y=C0 + 13.55, posts=2)
r, F = arcade(b, (-6.2, -26.2), (-6.2, -12.6), 1, C0, 5.63, S * 1.1, coping=False, fill=True); wall(b, r.at(.9, .4), r.at(r.L, .4), ['cwwp'], 1.3, y=C0 + 13.55, posts=2)
for z in (-39.4, -26.6): [column(b, -5.9 + i, C0, z + j, 1.55, 11.2 / 1.55 / 1.0) for i, j in ((-.45, -.45), (.45, .45), (.45, -.45), (-.45, .45))]
# north and south arms
def arm(A, Z, pl, **k): return wall(b, A, Z, pl, 1.3, y=min(Run(A, Z).low(0, Run(A, Z).L) - .2, C0), posts=1, **k)
arm((5.4, -53.6), (-11.6, -54.2), ['pwpwp'[::-1], 'wwwww', 'pwwwb'], ); arm((4.9, -41.8), (5.4, -53.6), ['ppwp', 'wpwp', 'cwwp']); arm((-11.8, -54.2), (-11.9, -44.2), ['pap', 'Bc.', ])
arm((3.2, -22.6), (3.0, -11.6), ['pwp', 'wwp', 'bwc'][:3]); arm((1.2, -12.1), (3.2, -11.7), ['p', 'p']); arm((-8.4, -12.6), (-1.2, -12.2), ['pw', 'wp', 'cb']); arm((-14.4, -12.0), (-8.4, -12.0), ['ap', 'c.'], ); arm((-14.6, -18.6), (-14.4, -12.0), ['pa', 'b.'])
door(b, (-1.2, -12.2), (1.2, -12.2), ground(0, -12.2) - .05, 4.6, 1.3, 1.5); wall(b, (-1.2, -12.2), (1.2, -12.2), 'p', 1.3, y=ground(0, -12.2) + 4.4, posts=0)
# aisles and nave: low walls, stumps where the piers stood
def strip(A, Z, pl, **k): return wall(b, A, Z, pl, k.pop('s', 1.), posts=k.pop('posts', 2), **k)
strip((-14.2, -43.6), (-52.4, -46.2), 'cl.llblll.llcl.'[:15]); strip((6.2, -42.6), (38.6, -41.0), 'bllcabllcaaBl'); strip((47.6, -20.2), (4.0, -22.0), 'aaawabllcaallbclb')
low(b, (-42.4, -17.6), (-25.6, -16.8)); low(b, (-41.2, -17.2), (-41.4, -13.6)); low(b, (-27.8, -16.6), (-27.8, -13.2))
for i, x in enumerate((3.8, 10.6, 16.6, 22.4, 28.4, 34.4, 40.4)):
    for z, q in ((-37.9 + .1 * i, 1), (-26.0 + .25 * i, -1)):
        k = (i * 3 + (q > 0)) % 5; g = ground(x, z)
        if k < 2: put(b, COL % 4, x, g - .25, z, i * 77, 1.45); put(b, BASE % 1, x, g - .1, z, 0, 1.45)
        elif k < 4: put(b, 'ChapelColumn_01/sm_ChapelColumnPedestal_01_0%d' % (1 + i % 2), x, g - .3, z, i * 31, 1.15)
        else: put(b, 'CryptColumn_02/sm_CryptColumn_02_01', x, g - .2, z, i * 40, 1.6); rubble(b, x + .6, z + .4 * q, 1., 2)
for x, z, s in ((-40.6, -23.4, 1.62), (-27.4, -22.6, 1.62)): g = ground(x, z); column(b, x, g - .2, z, s, 5.63, tall=False); rubble(b, x + 1, z + 1.2, 1.2, 2) # what is left of the flying buttresses
# the monks' rooms to the north: ruins to walk about in
for A, Z, p in (((-11.0, -86.4), (6.0, -85.7), 'aBlcab'), ((-6.6, -81.2), (5.4, -80.9), 'bl.la'), ((-8.2, -86.6), (-8.4, -75.6), 'pwap'), ((5.8, -86.), (5.8, -75.), 'aB.c'), ((-12.6, -75.8), (5.8, -74.8), 'bllwacl'), ((-12, -72.6), (-1.5, -71.6), 'cl.l'), ((-18.6, -61.8), (-5.6, -62.2), 'llBl.'), ((-11.8, -59.4), (5.6, -58.2), 'awablla'), ((5.6, -72), (5.7, -60.), 'c..l'), ((-10.8, -55), (-11.6, -59.4), 'ab'),
    ((-53.6, -82.2), (-39.8, -82), 'aBllb'), ((-53.6, -76.6), (-46.8, -73.8), 'bl.'), ((-45.2, -74.6), (-35.4, -73.8), 'llBa'), ((-37.8, -81.4), (-11.4, -79.8), 'cll.lalblcl'), ((-35.0, -80), (-35.8, -67), 'awapb'), ((-35.8, -66.9), (-54.6, -67.0), 'aallcab'), ((-63.2, -65.2), (-54.6, -65.6), 'llb'), ((-63.2, -57.6), (-46.6, -57.4), 'llclBl'), ((-50.6, -66), (-50.8, -61.2), 'cb'), ((-54.4, -80), (-53.2, -69), 'bl.c'), ((-46.8, -64.6), (-47., -58), 'llb'), ((-26.0, -54.4), (-25.6, -47), 'Bll'), ((-24.6, -53.2), (-20, -53), 'lb'), ((-20, -53), (-19.6, -45.4), 'lll'), ((-54, -51.2), (-47.4, -51.2), 'll'), ((-26.8, -86), (-27, -80), 'cb')): strip(A, Z, p, posts=0 if 'll' in p else 2)
# ---- the keep
b = 'keep'; q0 = min(ground(x, z) for x, z in ((76, -67), (94, -60), (98, -68), (91, -73))) - .2
def kp(A, Z, pl, **k): return wall(b, A, Z, pl, 1.25, y=q0, posts=1, **k)
A, C, D_, E_ = (75.9, -67.6), (93.8, -59.3), (98.7, -68.8), (91.6, -73.0)
kp(C, A, ['aapaaa', 'waawap', 'b.Bpwa']); kp(D_, C, ['apa', 'wpa', 'cwa']); kp(A, (79.2, -72.8), ['ap', 'wa', 'pp']); kp((79.2, -72.8), (82.0, -71.4), ['p', 'a', 'b']); kp((86.0, -66.2), (91.0, -74.4), ['p.p', 'wcb']); kp((94.8, -70.9), D_, ['c'[:1]])
E1_, E2_, E3_ = (86.0, -54.9), (96.6, -48.6), (110.4, -72.6)
r = Run(E1_, E2_); wall(b, E2_, E1_, 'aabl', 1.1, posts=1); wall(b, E3_, E2_, 'aapaalbclapa', 1.1, posts=2)
for x, z, s, k in ((95, -78, 2.6, 1), (99, -76, 2.4, 1), (91.4, -78.6, 2.2, 1), (103, -74.4, 2.2, 1), (97, -72.6, 2, 2), (100, -80, 2.4, 2), (93, -75.6, 1.8, 2), (105.6, -76, 1.8, 2), (82.6, -43.6, 1.4, 1), (78, -41.6, 1.2, 2), (69.4, -58.4, 1.3, 2)): rubble(b, x, z, s, k, -.25)
