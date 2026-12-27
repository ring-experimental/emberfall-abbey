import sys,os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import alib as A,numpy as np
f,s,e,w=sys.argv[1],float(sys.argv[2]),float(sys.argv[3]),float(sys.argv[4])
x=A.load(f,1,s,e-s); n=int(w*A.SR); print(f,' '.join('%.1f:%d'%(s+i*w,-A.db(np.sqrt(np.mean(x[i*n:(i+1)*n]**2)))) for i in range(len(x)//n)))
