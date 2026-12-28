import numpy as np,os
W='public/assets/world/'
for n in ('col','collision'):
    p=np.fromfile(W+n+'.pos','f4').reshape(-1,3); i=np.fromfile(W+n+'.idx','u4').reshape(-1,3); print(n,p.shape,i.shape,i.max(),p.min(0),p.max(0))
    t=p[i]; c=t.mean(1); m=(c[:,0]<200); s=(c[:,2]>25)&m; print(' abbey tris',m.sum(),'first section',s.sum()); a=np.linalg.norm(np.cross(t[:,1]-t[:,0],t[:,2]-t[:,0]),axis=1)/2; print(' area sorted',np.percentile(a[m],[5,50,95,100]))
