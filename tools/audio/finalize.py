"""Write manifest.json and credits.json from the finished files and the recorded source ids, then check them against the brief."""
import os,json,glob,pickle,re,subprocess,sys
R=os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','..')); O=R+'/public/assets/audio'; M=R+'/assets-src/audio/meta'
SPEC='''step_stone 6 step_grass 6 step_gravel 6 armor 6 whoosh_light 4 whoosh_heavy 4 hit_flesh 4 hit_armor 5 hit_stone 3 parry 2 block 3 roll 2 land 2 draw_sword 1 grunt_player 4 hurt_player 3 death_player 1 undead_voice 5 undead_death 2 knight_voice 4 troll_roar 2 troll_voice 3 troll_step 2 boss_roar 2 boss_step 2 boss_slam 2 stone_crumble 2 flask 1 heal 1 ember_absorb 2 levelup 1 shrine_light 1 magic_cast 2 fireball_loop 1 fireball_hit 2 holy 1 chest_open 1 door_heavy 1 gate 1 pickup 2 bell 1 ui_hover 1 ui_click 1 ui_open 1 ui_close 1 ui_equip 1 ui_error 1 quest_new 1 quest_done 1 coin 1 anvil 2 page 1'''.split()
MUS='mus_title mus_explore mus_cloister mus_combat mus_boss mus_victory mus_death mus_dawn'.split(); AMB='amb_wind amb_sea amb_cloister amb_night amb_fire amb_crows'.split(); STING={'mus_victory','mus_death'}
groups={m:[m] for m in MUS+AMB}; groups.update({k:[f'{k}_{i+1}' for i in range(int(n))] for k,n in zip(SPEC[::2],SPEC[1::2])}); names=[n for g in groups.values() for n in g]
have={f[:-4] for f in os.listdir(O) if f.endswith('.ogg')}; miss=set(names)-have; extra=have-set(names); assert not miss and not extra,(miss,extra)
def dur(n): return round(len(subprocess.run(['ffmpeg','-v','error','-i',f'{O}/{n}.ogg','-f','s16le','-ac','1','-ar','48000','-'],capture_output=True,check=True).stdout)/2/48000,3)  # decoded length, not the header estimate
files={n:{'file':n+'.ogg','loop':(n in MUS+AMB and n not in STING) or n=='fireball_loop_1','dur':dur(n)} for n in names}
json.dump({'files':files,'groups':groups},open(O+'/manifest.json','w',encoding='utf8',newline='\n'),indent=1)
BY4='CC-BY 4.0'; L4='https://creativecommons.org/licenses/by/4.0/'
def sb(n,t,s): return dict(names=[n],title=t,author='Scott Buckley',license=BY4,licenseUrl=L4,url=f'https://www.scottbuckley.com.au/library/{s}/',credit=f"'{t}' by Scott Buckley - released under CC-BY 4.0. www.scottbuckley.com.au",changes='excerpt, looped or faded, loudness matched')
C=[sb('mus_title','Memories Of Stone','memories-of-stone'),sb('mus_explore','Katabasis I','katabasis-i'),
 dict(names=['mus_cloister'],title='Virtutes Vocis',author='Kevin MacLeod (incompetech.com)',license=BY4,licenseUrl=L4,url='https://incompetech.com/music/royalty-free/mp3-royaltyfree/Virtutes%20Vocis.mp3',credit='"Virtutes Vocis" Kevin MacLeod (incompetech.com). Licensed under Creative Commons: By Attribution 4.0 https://creativecommons.org/licenses/by/4.0/',changes='excerpt, looped, loudness matched'),
 sb('mus_combat','Juggernaut','juggernaut'),sb('mus_boss','The Summoning','the-summoning'),sb('mus_victory','Victor Lux','victor-lux'),sb('mus_death','Monomyth - The Fall','the-fall'),sb('mus_dawn','Light in Dark Places (2019 Remaster)','light-in-dark-places-2019-remaster')]
idx=pickle.load(open(M+'/idx.pkl','rb')); U={}; seen=set()
for f in glob.glob(M+'/used_*.json'):
    for n,ids in json.load(open(f)).items():
        assert n in files,n; seen.add(n)
        for i in ids: U.setdefault(i,[]).append(n)
assert seen==set(names)-set(MUS),set(names)-set(MUS)-seen
order={n:i for i,n in enumerate(names)}
for i in sorted(U,key=int):
    e=idx[i]; by=e['lic'].startswith('CC-BY'); assert e['lic'] in('CC0','CC-BY 3.0'),(i,e['lic'])
    c=dict(names=sorted(U[i],key=order.get),title=e['title'],author=e['user'],license='CC-BY 3.0' if by else 'CC0 1.0',licenseUrl='https://creativecommons.org/licenses/by/3.0/' if by else 'https://creativecommons.org/publicdomain/zero/1.0/',url=f'https://freesound.org/s/{i}/')
    if by: c['credit']=f"\"{e['title']}\" by {e['user']} (freesound.org), CC-BY 3.0"; c['changes']='edited, pitched, filtered and layered'
    if i=='169747': c['credit']='Voice Copyright 2012 Iwan Gabovitch [http://qubodup.net], CC-BY 3.0'
    C.append(c)
C.append(dict(names=sorted({n for v in U.values() for n in v},key=order.get),title='FSD50K dataset (distribution source of the freesound.org clips above)',author='Eduardo Fonseca, Xavier Favory, Jordi Pons, Frederic Font, Xavier Serra (Music Technology Group, Universitat Pompeu Fabra)',license=BY4,licenseUrl=L4,url='https://zenodo.org/record/4060432'))
C.append(dict(names=['heal_1','ember_absorb_1','ember_absorb_2','levelup_1','shrine_light_1','holy_1','quest_new_1','quest_done_1','amb_wind','amb_cloister','amb_night','amb_crows'],title='Synthesised choir voices and wind gusts',author='made for this project',license='original work',licenseUrl='',url=''))
json.dump(C,open(O+'/credits.json','w',encoding='utf8',newline='\n'),indent=1,ensure_ascii=False)
print('files',len(files),'groups',len(groups),'loops',sum(f['loop'] for f in files.values()),'credits',len(C),'clips',len(U),'MB %.1f'%(sum(os.path.getsize(f'{O}/{n}.ogg') for n in names)/1e6))
bad={'420670','182429','372356','372357','372358','197436','429124','53759','69509'}; print('excluded clips still used:',bad&set(U))
print(' '.join(f'{k}:{len(v)}' for k,v in groups.items()))
