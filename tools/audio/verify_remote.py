"""Compare local FSD50K clips with the sha256 published by Hugging Face. Sequential metadata requests only."""
import os,json,pickle,hashlib,urllib.request,time
B='D:/fable-effect/maximum-quality/assets-src/audio'
idx=pickle.load(open(B+'/meta/idx.pkl','rb')); ids=sorted(f[:-4] for f in os.listdir(B+'/fsd') if f.endswith('.wav'))
g=lambda i: idx.get(i) or idx.get(int(i))
def split(i):
    e=g(i); return e['split'] if isinstance(e,dict) else e[0]
paths={f"clips/{split(i)}/{i}.wav":i for i in ids}; P=list(paths); rem={}
for k in range(0,len(P),300):
    r=urllib.request.Request('https://huggingface.co/api/datasets/Fhrozen/FSD50k/paths-info/main',data=json.dumps({'paths':P[k:k+300]}).encode(),headers={'User-Agent':'browser-rpg-asset-fetch/1.0','Content-Type':'application/json'})
    for o in json.load(urllib.request.urlopen(r,timeout=60)): rem[paths[o['path']]]=(o['size'],(o.get('lfs') or {}).get('oid'),o.get('oid'))
    time.sleep(1)
ok=bad=miss=0
for i in ids:
    b=open(f'{B}/fsd/{i}.wav','rb').read()
    if i not in rem: miss+=1; print('no remote info',i); continue
    s,h,git=rem[i]; good=(hashlib.sha256(b).hexdigest()==h) if h else (hashlib.sha1(b'blob %d\0'%len(b)+b).hexdigest()==git)
    ok+=good; bad+=not good
    if not good: print('MISMATCH',i,len(b),s)
print('files',len(ids),'match',ok,'mismatch',bad,'no info',miss)
