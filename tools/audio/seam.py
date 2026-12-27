"""Decode finished files and test the loop seam for clicks: step size and high-band burst versus the loudest-changing places elsewhere in the same file."""
import sys,os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import numpy as np, subprocess
def dec(p,ch=2):
    b=subprocess.run(['ffmpeg','-v','error','-i',p,'-f','f32le','-ac',str(ch),'-ar','48000','-'],capture_output=True); return np.frombuffer(b.stdout,'<f4').reshape(-1,ch).astype(float),b.stderr.decode()[:200]
def click(x):
    """second-difference peak (click detector) around the wrap, relative to the local median, and the file's distribution of the same measure"""
    m=x.mean(1); c=np.concatenate([m,m[:4800]]); d=np.abs(np.diff(c,2)); n=len(m)
    k=96; q=len(d)//k; b=d[:q*k].reshape(q,k).max(1); loc=lambda j:np.median(b[max(0,j-12):j+13])+1e-7
    s=d[n-6:n+6].max(); r=s/loc(min(n//k,q-1)); sel=np.random.default_rng(1).integers(13,q-13,20000); R=b[sel]/np.array([loc(j) for j in sel]); return s,r,(R<r).mean()*100
def test(p):
    x,e=dec(p); s,r,q=click(x); m=x.mean(1); st=abs(m[0]-m[-1]); loc=np.abs(np.diff(np.concatenate([m[-480:],m[:480]]))); rms=lambda y:20*np.log10(np.sqrt((y**2).mean())+1e-9)
    print('%-16s %.2fs step %.4f (local max %.4f) click ratio %.1f pct %.1f  rms end/start 50ms %.1f/%.1f %s'%(os.path.basename(p)[:-4],len(m)/48000,st,np.delete(loc,479).max(),r,q,rms(m[-2400:]),rms(m[:2400]),e))
    return r,q
if __name__=='__main__':
    for p in sys.argv[1:]: test(p)
