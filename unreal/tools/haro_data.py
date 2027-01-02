# Ian Haro, the captain who stopped the morning: his own body, sabre and blows in this edition (EmberHaro.cpp). Called by data.py; g: game.json, c: chars.json
import json, os
R = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '../..')).replace('\\', '/') + '/'
CREDITS = '새벽을 멈춘 선장 — 1830s Frock Coat: digitaldressmaker · Old Man Bust: Omty · captains hat: Rouker · Leather boots: kifir · A Fashionable Waistcoat: w0rldbuilder · CC BY 4.0 · Dragoon Officer\'s Sabre: ArmsMuseum · CC0 · Objaverse/Sketchfab · 천둥: CGEffex · CC BY 3.0 · Freesound (FSD50K)'
def patch(g, c):
    c['haro'] = json.load(open(R + 'public/assets/chars/haro.json', encoding='utf8')); e = g['ENEMIES']['captain']
    M = lambda clip, win, r, w, m, tr, **k: {'k': (k['ev'][0][1] if k.get('ev') else clip) + ('run' if 'run' in k else ''), 'clip': clip, 'win': win, 'r': r, 'w': w, 'm': m, 'tr': tr, **k}
    e.update(char='haro', weapon=['harosaber'], spd={'walk': 1.75, 'run': 5.6}, loco=dict(idle='guardidle', walk='walk', run='jog', left='left', right='right', back='back'), nom=dict(walk=1.75, jog=4.5, left=2.1, right=2.1, back=1.9), animRate=1, cd=[.35, 1.05], moves=[
        M('l1', [[.17, .30]], [0, 3.7], 3, .72, .15, rec='l1r', wu=.34, ln=[0, .28, 1.3], chain=[.37, 1]),                                   # 0 three cuts
        M('l2', [[.20, .33]], [9, 9], 0, .72, .17, rec='l2r', wu=.1, ln=[0, .28, 1.1], chain=[.44, 2]),                                       # 1
        M('l3', [[.60, .70]], [9, 9], 0, .95, .5, wu=.15),                                                                                       # 2
        M('dash', [[.27, .40]], [4.2, 9.5], 3, 1.05, .2, wu=.45, go=3),                                                                        # 3 a lunge over half the deck
        M('h1', [[.43, .63]], [0, 3.7], 1.7, 1.25, .37, wu=.25, ln=[.15, .5, 1.1], ev=[[.6, 'arc', 13]], cd=5),                                  # 4 from above: the current runs on over the floor
        M('l3', [[.60, .70]], [5.6, 13], 2.6, 1.1, .5, run=[8.4, 1.2, 3.4, 'sprint'], near=1.3),                                              # 5 running
        M('dback', [], [0, 2.3], 1.2, 0, 0, chain=[.82, 7], sure=1),                                                                            # 6 a step back ...
        M('dash', [[.27, .40]], [9, 9], 0, 1, .2, wu=.3, go=3),                                                                                # 7 ... and the answer
        M('point', [], [4.5, 22], 1.9, 0, .4, sp=.42, cd=9, rest=.7, ev=[[.12, 'bolt'], [.32, 'bolt'], [.52, 'bolt']]),                         # 8 three bolts after whoever keeps away
        M('swing', [[.40, .70]], [0, 3.9], 1.7, 1, .35, ln=[.15, .5, 1.3]),                                                                      # 9
        M('combo', [[.17, .33], [.67, .80], [1.50, 1.63]], [0, 4.6], 3, .62, .5, ph=2, wu=.3, ln=[.1, 1.4, 1.6], cd=7, rest=.8, end=2.3, ev=[[0, 'hang']]),   # 10 cuts that stay in the air and follow later
        M('l3s', [[.57, .73]], [3, 9], 2.4, .9, .45, ph=2, wu=.2, cd=4.5, ev=[[0, 'hang']]),                                                   # 11 one of them, from afar
        M('call', [], [1, 26], 2.4, 0, .6, ph=2, sp=1.1, cd=22, rest=2, ev=[[.95, 'surge']]),                                                  # 12
        M('call', [], [3, 26], 1.8, 0, .6, ph=2, sp=1.25, cd=14, rest=.9, ev=[[.95, 'storm', 6]]),                                             # 13
        M('castin', [], [2.5, 26], 2.6, 0, .3, ph=2, cd=10, ev=[[.42, 'blink']]),                                                              # 14 through the sky
        M('levin', [], [1, 26], 2.6, 0, .6, ph=3, cd=25, rest=2.2, ev=[[1, 'wheel']]),                                                         # 15
        M('call', [], [1, 26], 2.8, 0, .6, ph=3, sp=1.1, cd=24, rest=.6, ev=[[.95, 'halt']])])                                                # 16 the bolts stand still
    for k, v in dict(l1=.13, l2=0, l3=.47, l3s=.44, h1=.37, dash=.18, swing=.36, combo=.08).items(): g['HOLD']['haro:' + k] = v
    g['LAG']['haro:dash'] = .05
