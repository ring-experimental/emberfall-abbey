"""List FSD50K clips by uploader regex. fsu.py user [title/tag regex] [exclude]"""
import fsq,re,sys
d=fsq.load(); u=re.compile(sys.argv[1],re.I); q=re.compile(sys.argv[2] if len(sys.argv)>2 else '.',re.I); x=re.compile(sys.argv[3],re.I) if len(sys.argv)>3 else None
r=[(v['user'][:9],v['title'][:44],k,'0' if v['lic']=='CC0' else 'B') for k,v in d.items() if u.search(v['user']) and q.search(v['title']+' '+' '.join(v['tags'])) and not(x and x.search(v['title']+' '.join(v['tags'])))]
last=None
for a,b,k,l in sorted(r):
    if a!=last: print('\n@'+a,end=': '); last=a
    print(f'{k}{l} {b}',end=' ; ')
print()
