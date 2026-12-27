import fsq,os,subprocess,sys
from shortlist import S
d=fsq.load(); R=os.path.abspath('../../assets-src/audio/fsd'); os.makedirs(R,exist_ok=True)
ids=set(' '.join(S.values()).split()); miss=[i for i in ids if i not in d]; ids=[i for i in ids if i in d]
def g(i):
    o=f'{R}/{i}.wav'
    if os.path.exists(o) and os.path.getsize(o)>1000: return
    u=f"https://huggingface.co/datasets/Fhrozen/FSD50k/resolve/main/clips/{d[i]['split']}/{i}.wav"
    r=subprocess.run(['curl','-s','-L','-f','-m','60','-A','browser-rpg-asset-fetch/1.0',u,'-o',o])
    if r.returncode: print('FAIL',i,r.returncode)
for i in ids: g(i)  # strictly one connection at a time
print('have',len(os.listdir(R)),'of',len(ids),'not in clean set:',sorted(miss))
