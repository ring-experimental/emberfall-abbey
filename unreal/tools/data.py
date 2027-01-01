# numbers the Unreal game reads: python unreal/tools/data.py  (after export.mjs and probe_golem.py)
import json, os, shutil
R = os.path.join(os.path.dirname(__file__), '..'); D = R + '/Export/data/'; O = R + '/Emberfall/Content/Emberfall/Data/'
for f in ('game.json', 'chars.json'): shutil.copy(D + f, O + f)
# the captain of this edition wears his coat (captain.py) on the guard's bones; no giant any more: his spear passed over one's head and one's sword reached only his knees
g = json.load(open(O + 'game.json', encoding='utf8')); c = json.load(open(O + 'chars.json', encoding='utf8')); c['captain'] = {**c['guard'], 'height': 1.98}; e = g['ENEMIES']['captain']; [e.pop(k, None) for k in ('tint', 'metal')]; e.update(char='captain', scale=1.34, radius=.5, wscale=1.34, hitSnd='hit_flesh', edge=.3); e['moves'] = [{**m, 'r': [m['r'][0], round(m['r'][1] * .9, 1)] if m['r'][1] < 6 else m['r']} for m in e['moves']]
for t in ('HOLD', 'LAG'): g[t].update({'captain:' + k.split(':', 1)[1]: v for k, v in list(g[t].items()) if k.startswith('guard:')})
# the liner of this edition is manned by neither knights nor corpses (foes.py, arms.py): divers, dolls and machines on the clips of the old ones. Health, blows and places stay
FOLK = {'wdrown': ('deepone', 'undead', dict(name='비늘 돋은 승객')),
  'crewman': ('diver', 'skeleton', dict(name='가라앉은 잠수부', weapon=['wrench', 'hatch'], hitSnd='hit_armor', metal=1, bone=None, voice='undead_voice', deathSnd='undead_death', step='step_gravel')),
  'signal': ('automaton', 'skeleton', dict(name='태엽 신호수', weapon=['signallamp'], hitSnd='hit_armor', metal=1, deathSnd='anvil', step='step_gravel')),
  'officer': ('harpooner', 'guard', dict(name='작살잡이 당직', tint=[1, .8, .95], weapon=['harpoon'], voice='undead_voice', deathSnd='undead_death')),
  'dummy': ('mannequin', 'skeleton', dict(weapon=['dollarm'])),
  'mate': ('ironsuit', 'paladin', dict(name='철갑의 일등 항해사', weapon=['anchor'])),
  'chief': ('boiler', 'paladin', dict(name='증기 기관장', weapon=['piston'], bone=1, voice='armor', deathSnd='door_heavy', step='boss_step')),
  'rowen': ('maestro', 'overlord', dict(weapon=['baton'], hitSnd='hit_stone', metal=None, bone=1))}
for k, (who, was, new) in FOLK.items():
    e = g['ENEMIES'][k]; assert e['char'] == was, (k, e['char']); e.pop('tint', None); e.update(char=who, **new); [e.pop(q) for q in [q for q, v in e.items() if v is None]]
    for t in ('HOLD', 'LAG'): g[t].update({who + ':' + q.split(':', 1)[1]: v for q, v in list(g[t].items()) if q.startswith(was + ':')})
# the stab of the spearmen, longer and slower (lunge.py): drawn back till .38, driven home .40-.56, held till .80, over at 1.9
if os.path.exists(R + '/Export/anim/lunge.json'):
    q = json.load(open(R + '/Export/anim/lunge.json'))['clip']
    for n in ('guard', 'captain', 'harpooner'): c[n]['clips']['lunge'] = dict(q); g['HOLD'][n + ':lunge'] = .38; g['LAG'][n + ':lunge'] = .04
    for e in g['ENEMIES'].values():
        for m in e.get('moves', []):
            if m.get('clip') != 'thrust': continue
            m.update(clip='lunge', win=[[.44, .64]], tr=.38, ln=[.38, .6, m['ln'][2]] if m['ln'][2] < 1.5 else [.32, .64, m['ln'][2]])
            if 'chain' in m: m['chain'][0] = 1.2
# their swing (lunge.py, sweep) in place of the twirl 'spin': level cuts .46-.70 and 1.06-1.28. The blade itself strikes now, no longer a wedge in front of them, and may do so twice: each cut is lighter
if os.path.exists(R + '/Export/anim/sweep.json'):
    q = json.load(open(R + '/Export/anim/sweep.json'))['clip']
    for n in ('guard', 'captain', 'harpooner'): c[n]['clips']['sweep'] = dict(q); g['HOLD'][n + ':sweep'] = .38; g['LAG'][n + ':sweep'] = .04
    for e in g['ENEMIES'].values():
        for m in e.get('moves', []):
            if m.get('clip') == 'spin' and e['char'] in ('guard', 'captain', 'harpooner'): m.pop('arc', None); m.update(clip='sweep', win=[[.46, .7], [1.06, 1.28]], tr=.4, m=round(m['m'] * .8, 2), ln=[.42, .68, m['ln'][2]], end=1.9)
g['DIALOG']['nun']['fourth'].append('우물은 내진 한가운데, 석상이 서 있던 자리에 열려 있습니다. 채비가 되면 그리로 내려가 주세요. …부디, 돌아와 주시고요.') # says where the way goes on
# how hard it is. 'normal' is the beginner's step: its numbers are those of the browser game and must stay. Each step above keeps what the one below has and adds a habit:
# drink: goes for whoever drinks | guard: heavy blows against a shield that stays up | combo: a second blow out of the first | delay: holds the blow back, never the same rhythm | early, boss: bosses rage sooner and rest less | catch: waits for a roll that comes before the flash
E_ = g['DIFF']; E_['easy']['desc'] = '맞아도 덜 아프고, 적이 더 오래 뜸을 들인다'; E_['normal'].update(name='초보', desc='처음 걷는 순례자의 길. 적은 한 번에 하나씩 덤빈다')
E_['skilled'] = dict(name='숙련', dmg=.95, tel=.92, parry=.25, att=2, gap=.4, cd=1.1, drink=.5, guard=1.5, combo=0, delay=0, catch=0, boss=.94, early=1, desc='둘이 함께 덤비고, 성배를 마시는 틈과 오래 든 방패를 노린다')
E_['hard'] = dict(name='고난', dmg=1.05, tel=.86, parry=.22, att=2, gap=.25, cd=1, drink=.75, guard=2.5, combo=.35, delay=.3, catch=0, boss=.86, early=1.12, desc='숙련에 더해, 공격을 이어 붙이고 엇박자로 친다. 우두머리가 일찍 격노한다')
E_['master'] = dict(name='재앙', dmg=1.15, tel=.8, parry=.19, att=3, gap=.1, cd=.88, drink=1, guard=4, combo=.6, delay=.45, catch=.6, boss=.75, early=1.25, desc='고난에 더해, 셋이 함께 덤비고 성급한 구르기를 기다렸다가 친다')
json.dump(g, open(O + 'game.json', 'w', encoding='utf8'), ensure_ascii=False, separators=(',', ':')); json.dump(c, open(O + 'chars.json', 'w', encoding='utf8'), ensure_ascii=False, separators=(',', ':'))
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
  {'title': 'Fab에서 받은 것', 'items': ['Paladin — Polyphoria', 'Stone Golem', 'Ruined Crypt', 'Slash Trail FX — SoftTofu', 'Ice Cliff — Quixel Megascans', 'Absorption FX', 'Sparks & Embers', 'Realistic Starter VFX Pack Vol 2']}] + [s for s in C['sections'] if s['title'] not in ('엔진', '그림')]
C['sections'].insert(2, {'title': '이 판에 더한 모델과 재질', 'items': ['Seafarer Captain Costume (Pirate Style) · CC BY · Objaverse/Sketchfab', 'Human Skull — egelsky · CC BY · Objaverse/Sketchfab', '여객선의 적 — Deep One: coremort · The Diver: amt16 · Humanoid robot steampunky: amzarraif99 · Diver guy: VincentDecc · Mannequin@Idle: LazyBreakdown · Early diving suit (1878): edemaistre · Steampunk Robot: benedict416 · Victorian Vampire: QueenRose · CC BY 4.0 · Objaverse/Sketchfab', 'Poly Haven: Rusty Metal 04, Painted Plaster Wall, Wood Floor Deck, Quatrefoil Jacquard, Marble 01, Medieval Blocks 03, Stone Brick Wall 001, Caban, Rough Linen · CC0', '불꽃, 연기, 비늘, 선실과 상점 그림 · Google Gemini', 'ambientCG: Lava 001, Lava 004 · CC0', '빛을 먹는 나방 (시험용 보스) — 이 게임을 위해 직접 만든 모델, 날개 그림, 동작 (tools/moth.py)', '걷는 수도원의 맺음 — Anatomical Heart (1): AFcBigfoot · Crocodile Head: jtuhtan · Dürer\'s Rhinoceros: tashtego · Low Poly Medieval Gothic Church: lexferreira89 · CC BY 4.0 · Objaverse/Sketchfab (고쳐 씀)']})
for s in C['sections']:
    if s['title'] == '글꼴': s['items'] = ['Gowun Batang · SIL Open Font License 1.1']
json.dump(C, open(O + 'credits.json', 'w', encoding='utf8'), ensure_ascii=False, indent=1)
