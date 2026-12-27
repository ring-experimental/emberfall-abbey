# blender -b --factory-startup --python blender/terrain_only.py : height field and splat only (no scans, no level.blend)
import numpy as np,os,sys,json; R=os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sys.path.insert(0,R+'/blender'); import terrain as T; O=T.O
H,W,M=T.build(); np.savez(O+'terrain.npz',H=H,W=W); H[::-1].astype('<f4').tofile(O+'raw/height.f32'); (np.clip(W[::-1,:,1:],0,1)*255+.5).astype(np.uint8).tofile(O+'raw/splat.rgb'); print('TERRAIN',H.min(),H.max())
