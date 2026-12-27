import os,time
n=0
for r in ('assets-src','public','src','lab','tools','docs'):
    for d,_,fs in os.walk(r):
        for f in fs:
            p=os.path.join(d,f); s=os.stat(p)
            if s.st_size==0: print('EMPTY',p); continue
            n+=1
            with open(p,'rb') as h:
                a=h.read(512); h.seek(max(0,s.st_size-512)); b=h.read(512); h.seek(s.st_size//2); c=h.read(512)
            if not a.strip(b'\0') or not b.strip(b'\0') or (not c.strip(b'\0') and s.st_size>4096 and s.st_mtime>time.time()-2400): print('ZERO',p,s.st_size)
print(n,'files checked')
