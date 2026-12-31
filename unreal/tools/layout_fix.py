# what the browser game's layout got wrong and this one sets right; data.py and build_level.py both read the layout through here, so that the game and the level agree
import json
MOVED = {'abbey': (-14.5, 26.568, -9.6)} # the shrine at the church stood inside two metres of masonry (-13, -13.5): it could be lit from outside, but never seen
STANDS = [("candlestand", 7, 41, .66, -.25)]
def layout(path):
    L = json.load(open(path, encoding='utf8')); S = L['source']['shrines']
    for k, p in MOVED.items():
        o = S[k]; near = lambda a: abs(a[0] - o[0]) < .6 and abs(a[2] - o[2]) < .6; d = [p[i] - o[i] for i in range(3)]; n = 0
        for q in L['props']['firepit']:
            if near([q['loc'][0] / 100, 0, q['loc'][1] / 100]): q['loc'] = [q['loc'][0] + d[0] * 100, q['loc'][1] + d[2] * 100, q['loc'][2] + d[1] * 100]; n += 1
        assert n == 1, (k, n)
        for q in L['source']['lights']:
            if near(q): q[:3] = [q[i] + d[i] for i in range(3)]
        S[k] = list(p)
    for k, i, l, dx, dz in STANDS: # beside the new wall, not in it
        q = L['props'][k][i]['loc']; x, z = q[0] / 100, q[1] / 100; q[0] += dx * 100; q[1] += dz * 100; q = L['source']['lights'][l]; q[0] += dx; q[2] += dz
        for q in L['source']['flames']:
            if abs(q[0] - x) < .5 and abs(q[2] - z) < .5: q[0] += dx; q[2] += dz
    return L
