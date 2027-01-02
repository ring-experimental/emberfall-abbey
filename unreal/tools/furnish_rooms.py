# What goes along the walls of every room of the liner (read by furnish.py).  line(room, things, clear metres before it, height its wall must have, deck, gap, rect); 'a+b|c': b or c stand on a.  wall(room, thing, height, how many, metres apart)
def many(*k): return [q for s in k for q in [s.split('*')[0]] * int((s.split('*') + [1])[1])]
# the engine room and the crew's ways
line('e1', many('compr*2', 'panel3*3', 'bigcon5*2', 'bigcon7*2', 'bigcon6*2', 'tankh*2', 'boiler', 'valve1*3', 'valve2*3', 'elcab*2', 'railel*2', 'sawpanel*2', 'shelf1*3', 'shelf2*3', 'ibc1*2', 'ibc2*2', 'tankv*2', 'barrel3*5', 'drum1*6', 'drum2*5', 'air1*2', 'air2*2', 'steeltable*3', 'elbox*3', 'boxc*4', 'bin*2'), 2.2, 1.1)
line('ea', many('tankv*2', 'boxc*2', 'drum1*3', 'drum2*2', 'barrel3*2', 'bigcon5', 'shelf2', 'elbox'), 2., 1.1); line('ef', many('tankv', 'panel3', 'elbox*2', 'drum1*3', 'barrel3*2', 'shelf1', 'ibc1', 'air2'), 2., 1.1)
for r in ('e1', 'ea', 'ef'): wall(r, 'exting', .9, 6 if r == 'e1' else 2, 12); wall(r, 'hose', 1.3, 3 if r == 'e1' else 1, 14); wall(r, 'buoy', 1.5, 2, 20)
for n, x0, x1 in (('a', -105, -45), ('b', -45, 30), ('c', 30, 114)):
    line('cw', many('trolley2*2', 'cart*3', 'locker*3', 'shelf1*3', 'trolley1*2', 'suit1*2', 'suit2*2', 'suit3*2', 'bin*2', 'boxc*3', 'drum2*3', 'barrel3', 'elbox', 'trolley3*2', 'trunk*2', 'cleat'), 2., 1., rect=[x0, x1, -3.4, 3.4]); wall('cw', 'exting', .9, 5, 13, rect=[x0, x1, -3.4, 3.4]); wall('cw', 'firstaid', 1.35, 2, 25, rect=[x0, x1, -3.4, 3.4]); wall('cw', 'hose', 1.3, 2, 25, rect=[x0, x1, -3.4, 3.4])
for r in ('cwa', 'cwm', 'cwf'): line(r, many('locker*2', 'steeltable', 'suit3', 'trunk', 'cart', 'bin', 'shelf1', 'boxc*2', 'trolley2'), 1.8, 1.)
# where the guests were
line('din', many('bar*2', 'gcab*2', 'sideboard*3', 'console_t+vase|lampa|candle1|candle2*4', 'clock*2', 'upright+candle2|bottle1', 'serving+plate|bottle2|glass*4', 'trolley1+plate|glass*3', 'fanpalm*5', 'pothos*3', 'commode+vase|lampa|candle3*3', 'dchair2*4', 'phono'), 2., 1.3)
line('dl', many('console_t+vase|lampa|candle1', 'vsofa', 'clock', 'fanpalm*2', 'varm*2', 'trunk'), 1.8, 1.2); wall('din', 'frame1|frame2|frame3', 1.3, 6, 7); wall('din', 'frame1|frame2|frame3', 1.3, 6, 7); wall('din', 'mirror', 1.25, 5, 8); wall('dl', 'mirror', 1.25, 2, 5)
line('atr', many('vsofa*3', 'varm*4', 'fanpalm*5', 'console_t+vase|lampa|candle1*3', 'clock', 'globe', 'cart+suit2*2', 'trunk*2', 'suit1*2', 'suit3', 'commode'), 2.4, 1.3); wall('atr', 'frame1|frame2|frame3', 1.4, 3, 7); wall('atr', 'mirror', 1.3, 3, 7)
line('foy', many('vsofa*2', 'varm*3', 'fanpalm*3', 'console_t+vase|lampa|candle3*2', 'gcab', 'clock', 'phono', 'dchair2*2'), 2.4, 1.3); wall('foy', 'frame1|frame2|frame3', 1.4, 3, 6); wall('foy', 'mirror', 1.3, 2, 8)
line('fl', many('trunk*3', 'dchair2*4', 'upright', 'boxc*2', 'commode+candle1|vase*2', 'fanpalm*2', 'trolley1'), 2.2, 1.3)
line('al', many('vsofa*3', 'varm*4', 'fanpalm*4', 'cart+suit2*2', 'suit1*2', 'suit3*2', 'trunk*2', 'console_t+vase|lampa|candle1*3', 'globe', 'clock', 'vending', 'bin'), 2., 1.2); wall('al', 'frame1|frame2|frame3', 1.3, 4, 7); wall('al', 'mirror', 1.25, 3, 8)
for r in ('sap', 'sas'): line(r, many('varm*2', 'fanpalm*2', 'suit1', 'cart', 'bin', 'commode+vase|lampa|candle2'), 1.8, 1.2); wall(r, 'buoy', 1.4, 2, 7)
line('arc', many('vending*3', 'water*2', 'bin*6', 'fanpalm*8', 'pothos*6', 'suit1*3', 'suit2*3', 'suit3*2', 'trunk*3', 'varm*4', 'phono', 'cart*2', 'trolley3*2', 'globe', 'dchair2*3', 'bartable+bottle1|glass*4', 'clock'), 1.8, 1.)
line('lou', many('bookcase*3', 'upright+candle2', 'varm*4', 'globe', 'console_t+vase|lampa|candle1*2', 'fanpalm*3', 'phono', 'bar', 'commode+vase'), 1.6, .8)
for r in ('c9p', 'c9s', 'c11p', 'c11s'): line(r, many('trolley2*3', 'cart*3', 'suit1*6', 'suit2*6', 'suit3*4', 'trunk*6', 'night+vase|lampa|candle2*8', 'pothos*6', 'console_t+vase|lampa|candle1*4', 'trolley1+plate|glass*4', 'dchair2*2'), 1.1, .9); wall(r, 'exting', .9, 8, 24); wall(r, 'frame1|frame2|frame3', 1.25, 9, 15); wall(r, 'frame1|frame2|frame3', 1.25, 9, 15)
# open decks
for r in ('pp', 'ps'): line(r, many('deckchair*16', 'bin*5', 'rope1*4', 'rope2*4', 'boxc*3', 'suit3*3', 'suit1*3', 'vending*2', 'fanpalm*6', 'bench*6', 'trunk*3', 'cart*2', 'cleat'), 2., .9); wall(r, 'buoy', 1.35, 12, 18); wall(r, 'exting', .9, 5, 30)
line('park', many('bin*5', 'vending*2', 'bistro*4', 'chair2*4', 'pothos*6', 'fanpalm*6', 'bench*3', 'water', 'scope'), 2., .9)
line('stern', many('rope1*3', 'rope2*3', 'rope3*2', 'boxc*3', 'drum1*2', 'bin*2', 'bollard*4', 'deckchair*4', 'anchor', 'suit3*2', 'light*2'), 2., .7); wall('stern', 'buoy', 1.35, 4, 8)
line('fore', many('cleat*4', 'bollard*6', 'rope1*4', 'rope2*4', 'rope3*3', 'anchor*2', 'light*2', 'drum1*3', 'boxc*3', 'post*4'), 2., .7); wall('fore', 'buoy', 1.2, 3, 8)
line('bri', many('elcab*2', 'panel3*2', 'panel6*2', 'scope*2', 'globe', 'locker', 'water', 'adesk+book|candle2', 'cleat', 'varm*2'), 1.6, 1.); wall('bri', 'exting', .9, 2, 12); wall('bri', 'buoy', 1.4, 2, 12)
line('lido', many('bin*6', 'vending*2', 'rope1*3', 'rope2*3', 'fanpalm*8', 'bistro*4', 'chair2*4', 'boxc*3', 'scope*2', 'deckchair*8', 'bollard*2'), 2., .9); wall('lido', 'buoy', 1.35, 8, 20)
