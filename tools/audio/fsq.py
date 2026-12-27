"""Query FSD50K metadata. usage: fsq.py "title/tag regex" [label regex] [exclude regex] -- CC0 / CC-BY only."""
import json,re,sys,csv,os,pickle
M=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','..','assets-src','audio','meta')
P=os.path.join(M,'idx.pkl')
def load():
    if os.path.exists(P): return pickle.load(open(P,'rb'))
    o={}
    for s in('dev','eval'):
        lab={r['fname']:r['labels'] for r in csv.DictReader(open(f'{M}/{s}.csv',encoding='utf8'))}
        for k,v in json.load(open(f'{M}/{s}_clips_info_FSD50K.json',encoding='utf8')).items():
            l=v['license']
            lic='CC0' if 'zero' in l else 'CC-BY 3.0' if '/by/3.0' in l else None
            if lic: o[k]=dict(split=s,title=v['title'],tags=v['tags'],desc=re.sub(r'\s+',' ',v['description'])[:300],user=v['uploader'],lic=lic,lab=lab.get(k,''))
    pickle.dump(o,open(P,'wb')); return o
if __name__=='__main__':
    d=load(); a=sys.argv[1:]; q=re.compile(a[0],re.I); L=re.compile(a[1],re.I) if len(a)>1 and a[1] else None; X=re.compile(a[2],re.I) if len(a)>2 and a[2] else None
    n=0
    for k,v in sorted(d.items(),key=lambda x:(x[1]['user'],x[1]['title'])):
        s=v['title']+' '+' '.join(v['tags'])
        if q.search(s) and (not L or L.search(v['lab'])) and not (X and X.search(s+' '+v['desc'])):
            n+=1; print(k,'0' if v['lic']=='CC0' else 'B',v['user'][:10],'|',v['title'][:46],'|',v['lab'][:20],'|',v['desc'][:70])
    print('n=',n)
