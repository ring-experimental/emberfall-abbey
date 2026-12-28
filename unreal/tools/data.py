# numbers the Unreal game reads: python unreal/tools/data.py  (after export.mjs and probe_golem.py)
import json, os, shutil
R = os.path.join(os.path.dirname(__file__), '..'); D = R + '/Export/data/'; O = R + '/Emberfall/Content/Emberfall/Data/'
for f in ('game.json', 'chars.json'): shutil.copy(D + f, O + f)
import sys; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); from layout_fix import layout; L = layout(D + 'layout.json'); json.dump({'shrines': L['source']['shrines'], 'chests': L['source']['chests']}, open(O + 'places.json', 'w'))
P = json.load(open(D + 'golem_probe.json')); name = {'idle': 'idle1', 'walk': 'walkF', 'run': 'jogF', 'left': 'walkL', 'right': 'walkR', 'back': 'walkB', 'hit': 'gethit1', 'hit2': 'gethit3', 'guardbreak': 'gethit2', 'death': 'death2', 'death2': 'death3', **{f'attack{i}': f'attack{i}' for i in range(1, 6)}}
clips = {}
for k, s in name.items():
    c = P[s]; q = {'d': round(c['d'], 3), 'src': s}
    if k in ('idle', 'walk', 'run', 'left', 'right', 'back'): q['loop'] = 1
    if max(abs(r[1]) for r in c['root']) > 1: q['x'] = [r[0] / 100 for r in c['root']]; q['z'] = [r[1] / 100 for r in c['root']]
    clips[k] = q
W = lambda clip, win, **k: {'clip': clip, 'win': win, **k}
golem = {'char': 'golem', 'name': '문지기 석상', 'hp': 900, 'dmg': 62, 'poise': 130, 'souls': 620, 'sight': 9, 'spd': {'walk': 1.5, 'run': 3.5}, 'radius': .75, 'scale': 1.6, 'edge': .28, 'elite': 1, 'metal': 1, 'strafe': 1, 'stepHeavy': 1, 'step': 'troll_step', 'hitSnd': 'hit_stone', 'voice': 'troll_voice', 'deathSnd': 'stone_crumble', 'weapon': ['golemhammer'], 'cd': [1.4, 2.6],
  'loco': {k: k for k in ('idle', 'walk', 'run', 'left', 'right', 'back')}, 'nom': {'walk': 1.5, 'run': 3.5, 'left': 1.3, 'right': 1.3, 'back': 1.3},
  'moves': [W('attack1', [[.84, 1.08]], tr=.8, m=1, w=3, r=[0, 3.4], ln=[.7, .95, .9]), W('attack2', [[1.0, 1.24], [1.34, 1.5]], tr=.95, m=.9, w=2, r=[0, 3.4], ln=[.85, 1.1, 1]), W('attack3', [[.82, 1.1]], tr=.78, m=1.05, w=2, r=[0, 3.6], ln=[.65, .9, 1]), W('attack4', [[1.06, 1.24]], ev=[[1.2, 'slam', 3]], tr=1, m=1.5, knock=1, w=2, cd=7, r=[1.5, 5], snd='whoosh_heavy', ln=[.8, 1.15, .6]), W('attack5', [[.62, .8], [1.3, 1.46], [2.08, 2.2]], tr=.5, m=.8, w=1, cd=12, r=[3, 7])]}
json.dump({'chars': {'golem': {'height': 1.9, 'clips': clips}}, 'enemies': {'golem': golem}, 'spawns': [['golem', 15, 62, -1.5, {'still': 1}]], 'hold': {'golem:attack1': .66, 'golem:attack2': .85, 'golem:attack3': .7, 'golem:attack4': .86, 'golem:attack5': .3}}, open(O + 'extra.json', 'w', encoding='utf8'), ensure_ascii=False)
# who made what: the browser game's list, with this edition's engine and Fab packs in front
C = json.load(open(R + '/../public/assets/credits.json', encoding='utf8')); C['sections'] = [
  {'title': '엔진과 도구', 'items': ['Unreal Engine 5.9 · Epic Games', 'glTF Transform · MIT', 'Blender · GPL (제작 도구)']},
  {'title': 'Fab에서 받은 것', 'items': ['Paladin — Polyphoria', 'Stone Golem', 'Ruined Crypt', 'Slash Trail FX — SoftTofu']}] + [s for s in C['sections'] if s['title'] not in ('엔진', '그림')]
for s in C['sections']:
    if s['title'] == '글꼴': s['items'] = ['Gowun Batang · SIL Open Font License 1.1']
json.dump(C, open(O + 'credits.json', 'w', encoding='utf8'), ensure_ascii=False, indent=1)
