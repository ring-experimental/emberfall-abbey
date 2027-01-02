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
# the nun of this edition does not declare the end after every stage: only the walking abbey may say "이제 정말로". The night of the liner is the liner's own, the sun of the world stays late
N_ = g['DIALOG']['nun']
def line(k, i, was, now): assert N_[k][i] == was, (k, i, N_[k][i]); N_[k][i] = now
line('deep', 0, '…고요하네요. 이번에는 정말로.', '…고요하네요. 아래에서 부르던 소리가 멎었습니다.')
line('deep', 2, '오드란의 이름도 성가에 적겠습니다. 순례자여, 고맙습니다. 이제 저도 종을 울리지 않고 잠들 수 있겠어요.', '오드란의 이름을 성가에 적겠습니다. 도망쳤다고 적혀 있던 그 자리에요. 순례자여, 고맙습니다.')
line('home', 3, '당신의 이름은 그 옆에 적을게요. 이제 정말로 쉬셔도 됩니다, 순례자여.', '당신의 이름은 그 옆에 적을게요. 오늘 밤은 불 곁에서 쉬어 가세요, 순례자여.')
line('dawn', 0, '창밖으로 보았습니다. 층층이 불을 켠 배가, 해 뜨는 쪽으로 천천히 지나가더군요.', '창밖으로 보았습니다. 층층이 불을 켠 배가, 안개를 벗어나 먼바다로 천천히 나아가더군요.')
line('dawn', 2, '당신도 그 배를 타고 온 사람이지요. 이제는 정말, 도착하신 거예요.', '당신도 그 배를 타고 온 사람이지요. 먼 길을 돌아, 이제야 닿으셨네요.')
# the walking abbey (docs/WALKING_ABBEY.md). after6 and seventh, in one talk after the one about the liner: she sends him | wait7: while he is away | walk: he is back | after7: from then on
N_['seventh'] = ['…오늘은 해가 늦게 떴습니다. 산의 불을 돌려준 뒤로, 바다가 조금씩 얼고 있어요.',
  '옛 성가에 이런 구절이 있습니다. ‘우리는 멈춘 자들이라.’ 저는 늘 겸손의 말인 줄 알았어요.',
  '다른 수도원은 모두 짐승의 등에서 해를 따라 걸었답니다. 성 아우렐만이 훔친 불을 믿고, 땅에 머물렀던 거예요.',
  '그런데 언 바다에 발자국이 났습니다. 집 한 채만 한 발자국이요. 걷던 수도원 하나가, 가까이에서 멈추려 하고 있어요.',
  '창가의 등불을 나눠 담았습니다. 훔친 불이 아니라, 우리가 지킨 불이에요. 꺼뜨리지 마세요. …아니, 꺼뜨려도 좋으니 돌아오세요.']
N_['wait7'] = ['발자국은 해안에서 언 바다로 이어집니다. 등불은 아끼지 마세요. 나누어도 줄지 않는 불이라고, 저는 그렇게 배웠어요.']
N_['walk'] = ['…등불이 비었네요. 그런데도 창밖이 이렇게 밝습니다.',
  '얼음 갈라지는 소리가 여기까지 들렸어요. 하나가 일어서니, 모두 일어서더군요.',
  '성가의 마지막 줄을 적겠습니다. ‘우리는 멈춘 자들이었네.’ 순례자여… 이제 정말로, 아침이에요.']
N_['after7'] = ['가끔 바닥이 조금 흔들립니다. 누군가 먼 데서 걷고 있는 거겠지요. 저는 그 소리가 좋아요.']
g['TIPS'] += ['등불은 다섯 칸입니다. 나누어 주면 줄지만, <b>촛대와 불이 켜진 사람</b>에게서 다시 받을 수 있습니다.', '불이 꺼진 신도는 적이 아닙니다. <b>불을 나누어 주면</b> 싸움이 끝나고, 그 사람이 길을 밝힙니다.', '수도원은 걸음마다 기웁니다. <b>내리막으로 뛰면</b> 더 멀리 닿습니다.', '등불이 밝을수록 길이 보이지만, 나방도 그 빛을 봅니다.'] # 14-17: shown on the way to the walking abbey
g['QUESTS']['main7'] = dict(name='멈춘 자들', steps=['언 바다의 발자국을 따라간다', '큰 초 셋에 불을 붙인다', '종의 방에서 빛을 먹는 것을 만난다', '갈라진 바닥 아래, 식은 심장에 불씨를 준다', '수녀 아델에게 돌아가 알린다'])
# how hard it is. 'normal' is the beginner's step: its numbers are those of the browser game and must stay. Each step above keeps what the one below has and adds a habit:
# drink: goes for whoever drinks | guard: heavy blows against a shield that stays up | combo: a second blow out of the first | delay: holds the blow back, never the same rhythm | early, boss: bosses rage sooner and rest less | catch: waits for a roll that comes before the flash
E_ = g['DIFF']; E_['easy']['desc'] = '맞아도 덜 아프고, 적이 더 오래 뜸을 들인다'; E_['normal'].update(name='초보', desc='처음 걷는 순례자의 길. 적은 한 번에 하나씩 덤빈다')
E_['skilled'] = dict(name='숙련', dmg=.95, tel=.92, parry=.25, att=2, gap=.4, cd=1.1, drink=.5, guard=1.5, combo=0, delay=0, catch=0, boss=.94, early=1, desc='둘이 함께 덤비고, 성배를 마시는 틈과 오래 든 방패를 노린다')
E_['hard'] = dict(name='고난', dmg=1.05, tel=.86, parry=.22, att=2, gap=.25, cd=1, drink=.75, guard=2.5, combo=.35, delay=.3, catch=0, boss=.86, early=1.12, desc='숙련에 더해, 공격을 이어 붙이고 엇박자로 친다. 우두머리가 일찍 격노한다')
E_['master'] = dict(name='재앙', dmg=1.15, tel=.8, parry=.19, att=3, gap=.1, cd=.88, drink=1, guard=4, combo=.6, delay=.45, catch=.6, boss=.75, early=1.25, desc='고난에 더해, 셋이 함께 덤비고 성급한 구르기를 기다렸다가 친다')
# the dragons of this edition are the Mountain Dragon of wyrm.sh. Health, blows and the times of the flashes stay those of the old ones; the clips are bent to them (Rows in EmberDrake.cpp). From the second phase on she has one blow more, left after right
c['wyrm'] = {'scale': 1, 'height': 5.5, 'clips': {n: {'d': d, **({'loop': 1} if l else {})} for n, d, l in (('idleBreathe', 2, 1), ('idleLookAround', 6, 1), ('walk', 1, 1), ('run', .8, 1), ('turn90Left', 1, 1), ('turn90Right', 1, 1), ('flyNormal', 1, 1), ('FlyStationary', 1, 1), ('FlyStationarySpreadFire', 4, 0), ('takeOffToFlyStationary', 2.167, 0), ('FlyStationaryToLanding', 2.5, 0), ('bite', 1.333, 0), ('LeftClawsAttackForward', 1.5, 0), ('rightClawsAttackForward', 1.667, 0), ('ClawsAttack2HitComboForward', 2.5, 0), ('spreadFire', 4.333, 0), ('spitFireBall', 1, 0), ('getHitFront', 1, 0), ('getHitLeft', 1, 0), ('getHitRight', 1, 0), ('death', 3.5, 0))}}
for k, sc, no in (('askara', 1.25, {'walk': 5.4}), ('whelp', .23, {'walk': 1, 'run': 2.25})): g['ENEMIES'][k].update(char='wyrm', scale=sc, nom=no, loco={'idle': 'idleBreathe', 'walk': 'walk', 'run': 'walk' if k == 'askara' else 'run'})
[m.update(r=[2, 9.2]) for m in g['ENEMIES']['askara']['moves'] if m['k'] == 'bite']; [m.update(wing=1.1) for m in g['ENEMIES']['askara']['moves'] if m['k'] == 'roar']; g['ENEMIES']['askara']['moves'].append({'k': 'rend', 'at': 'paw', 'win': [[1.02, 1.2], [2.04, 2.22]], 'cue': [1.04, 2.06], 'ev': [[1.17, 'paw', 2.5], [2.19, 'paw', 2.7]], 'r': [0, 6.5], 'a': [0, 1], 'w': 2.2, 'm': .85, 'tr': 1.9, 'hr': .8, 'ph': 2, 'cd': 8, 'rest': 1})
# her breath strikes the floor and runs out on all sides (Flood in EmberDrake.cpp): a longer breath in, she turns little meanwhile, and she uses it on whoever stands beside her neck
[m.update(cue=[2.9], fire=[2.9, 4.8], tr=1.5, turn=.55, r=[0, 19] if m['r'][0] < 99 else m['r'], a=[0, 1.5] if 'a' in m else [0, 1.1]) for m in g['ENEMIES']['askara']['moves'] if m['k'] == 'breath']
import sys, haro_data; haro_data.patch(g, c) # the captain of the liner: his own body, sabre and blows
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
C['sections'].insert(2, {'title': '이 판에 더한 모델과 재질', 'items': [haro_data.CREDITS, '여객선의 가구 — Victorian Chairs, Antique Desk: mtcollings · Bistrot table and chair: Romain Ferre · Fan Palm, Pothos: AllQuad · Potted Tree: DylanHayes · Bar Table: commonspence · Old Beach props: ThunderPWN · SimReady: NVIDIA (codepawl/simready-glb) · CC BY 4.0 (고쳐 씀)', '여객선의 가구와 설비, Fab — Lucapy studio · Abhinav Mukherjee · Quixel Megascans · Edit Poly · UB · andi475 · Nichgon · dotkext · AJ STUDIO · heavycross · Model Studio · Eleanie', '여객선의 적 — Deep One: coremort · The Diver: amt16 · Humanoid robot steampunky: amzarraif99 · Diver guy: VincentDecc · Mannequin@Idle: LazyBreakdown · Early diving suit (1878): edemaistre · Steampunk Robot: benedict416 · Victorian Vampire: QueenRose · CC BY 4.0 · Objaverse/Sketchfab', 'Poly Haven: Rusty Metal 04, Painted Plaster Wall, Wood Floor Deck, Quatrefoil Jacquard, Marble 01, Medieval Blocks 03, Stone Brick Wall 001, Caban, Rough Linen · CC0', '불꽃, 연기, 비늘, 선실과 상점 그림 · Google Gemini', 'ambientCG: Lava 001, Lava 004 · CC0', '빛을 먹는 나방 (시험용 보스) — 이 게임을 위해 직접 만든 모델, 날개 그림, 동작 (tools/moth.py)', '걷는 수도원의 맺음 — Anatomical Heart (1): AFcBigfoot · Crocodile Head: jtuhtan · Dürer\'s Rhinoceros: tashtego · Low Poly Medieval Gothic Church: lexferreira89 · CC BY 4.0 · Objaverse/Sketchfab (고쳐 씀)']})
for s in C['sections']:
    if s['title'] == '글꼴': s['items'] = ['Gowun Batang · SIL Open Font License 1.1']
json.dump(C, open(O + 'credits.json', 'w', encoding='utf8'), ensure_ascii=False, indent=1)
