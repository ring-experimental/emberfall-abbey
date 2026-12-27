"""Find crash damage: zero-filled files, long zero runs, wrong headers, wrong wav sizes. usage: integrity.py dir..."""
import sys,os,struct
bad=0;n=0
for root in sys.argv[1:]:
    for d,_,fs in os.walk(root):
        for f in fs:
            p=os.path.join(d,f).replace('\\','/'); b=open(p,'rb').read(); n+=1; r=[]
            if not b: r.append('EMPTY')
            z=[i for i in range(0,len(b)-4095,4096) if not any(b[i:i+4096])]
            ext=f.rsplit('.',1)[-1].lower()
            head={'wav':b[:4]==b'RIFF','ogg':b[:4]==b'OggS','mp3':b[:3]==b'ID3' or b[:1]==b'\xff','json':b[:1] in(b'{',b'['),'pkl':b[:1]==b'\x80'}.get(ext,True)
            if not head: r.append('HEADER')
            if len(b) and not any(b): r.append('ALL-ZERO')
            if ext=='wav' and head and struct.unpack('<I',b[4:8])[0]+8!=len(b): r.append('SIZE %d/%d'%(len(b),struct.unpack('<I',b[4:8])[0]+8))
            if z and ext!='wav': r.append('zero-blocks %d/%d first@%d'%(len(z),len(b)//4096,z[0]))
            if z and ext=='wav':
                tail=len(b)-len(b.rstrip(b'\0'))
                if tail>8192 : r.append('zero-tail %d/%d'%(tail,len(b)))
            if r: bad+=1; print(p,len(b),'; '.join(r))
print('checked',n,'suspicious',bad)
