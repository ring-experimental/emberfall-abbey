"""Contact sheet of spectrograms (log frequency 40 Hz at the bottom to 16 kHz at the top, 75 dB range). usage: specsheet.py out.png cols name..."""
import sys,os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import numpy as np, subprocess, alib as A
from seam import dec
out,cols,N=sys.argv[1],int(sys.argv[2]),sys.argv[3:]; W,H=(1760//cols),190
def im(n):
    x=dec(f'{A.OUT}/{n}.ogg',1)[0][:,0]; w=4096; x=np.pad(x,w//2); t=np.linspace(0,len(x)-w-1,W-6).astype(int); f=np.geomspace(40,16000,H-6); P=np.abs(np.fft.rfft(np.stack([x[i:i+w] for i in t])*np.hanning(w),axis=1)); b=f*w/48000; i=b.astype(int); q=P[:,i]*(1-(b-i))+P[:,i+1]*(b-i); q=20*np.log10(q/q.max()+1e-9); q=np.clip(1+q/75,0,1).T[::-1]; g=np.zeros((H,W)); g[3:H-3,3:W-3]=q; g[:3]=g[:,:3]=.35; return g
G=[im(n) for n in N]; 
while len(G)%cols: G.append(np.zeros((H,W)))
M=np.vstack([np.hstack(G[k:k+cols]) for k in range(0,len(G),cols)]); C=np.stack([np.clip(M*1.8,0,1),np.clip(M*2-.7,0,1),np.clip(.45*np.sin(M*3.1)+np.clip(M*5-4,0,1),0,1)],2); r=(C*255).astype(np.uint8)
subprocess.run(['ffmpeg','-y','-v','error','-f','rawvideo','-pix_fmt','rgb24','-s',f'{r.shape[1]}x{r.shape[0]}','-i','-',out],input=r.tobytes(),check=True); print([N[k:k+cols] for k in range(0,len(N),cols)])
