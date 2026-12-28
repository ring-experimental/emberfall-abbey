# a DualShock 4 made of nothing (needs the ViGEm bus driver, which this computer has): plugs in, presses, pulls out.  python unreal/tools/vpad.py <seconds before>
import ctypes as c, time, sys, struct
from ctypes import wintypes as w
S=c.WinDLL('setupapi'); K=c.WinDLL('kernel32',use_last_error=True); K.CreateFileW.restype=c.c_void_p; S.SetupDiGetClassDevsW.restype=c.c_void_p
class G(c.Structure): _fields_=[('a',w.DWORD),('b',w.WORD),('c',w.WORD),('d',c.c_ubyte*8)]
class I(c.Structure): _fields_=[('s',w.DWORD),('g',G),('f',w.DWORD),('r',c.c_void_p)]
g=G(0x96E42B22,0xF5E9,0x42F8,(c.c_ubyte*8)(0xB0,0x43,0xED,0x0F,0x93,0x2F,0x01,0x4F)); d=c.c_void_p(S.SetupDiGetClassDevsW(c.byref(g),None,None,0x12)); i=I(); i.s=c.sizeof(I)
if not S.SetupDiEnumDeviceInterfaces(d,None,c.byref(g),0,c.byref(i)): sys.exit('no ViGEm bus')
b=c.create_string_buffer(2048); c.cast(b,c.POINTER(w.DWORD))[0]=8; S.SetupDiGetDeviceInterfaceDetailW(d,c.byref(i),b,2048,None,None); h=c.c_void_p(K.CreateFileW(c.wstring_at(c.addressof(b)+4),0xC0000000,3,None,3,0x80,None))
def io(fn,acc,buf):
    n=w.DWORD(); r=K.DeviceIoControl(h,(0x2A<<16)|(acc<<14)|(fn<<2),buf,len(buf),buf if acc==3 else None,len(buf) if acc==3 else 0,c.byref(n),None); return r,c.get_last_error()
N=77; time.sleep(float(sys.argv[1]) if len(sys.argv)>1 else 0); print('plug',io(0x801,2,struct.pack('<IIIHH',16,N,2,0x54C,0x5C4))); time.sleep(3)
def rep(lx=128,ly=128,rx=128,ry=128,btn=8,l2=0,r2=0): return io(0xA03,2,struct.pack('<II4BHBBBx',18+2,N,lx,ly,rx,ry,btn,0,l2,r2)[:20].ljust(20,b'\0'))
def tap(name,t=.12,**k): print(name,rep(**k)); time.sleep(t); rep(); time.sleep(.5)
X,O,T,Sq=0x20|8,0x40|8,0x80|8,0x10|8
for a in sys.argv[2:]:
    q=a.split(':'); t=float(q[1]) if len(q)>1 else .12
    if q[0]=='wait': time.sleep(t); continue
    tap(q[0],t,**{'cross':dict(btn=X),'circle':dict(btn=O),'square':dict(btn=Sq),'triangle':dict(btn=T),'r1':dict(btn=0x200|8),'l1':dict(btn=0x100|8),'r2':dict(r2=255),'l2':dict(l2=255),'options':dict(btn=0x2000|8),'share':dict(btn=0x1000|8),'l3':dict(btn=0x4000|8),'r3':dict(btn=0x8000|8),'up':dict(btn=0),'right':dict(btn=2),'down':dict(btn=4),'left':dict(btn=6),'walk':dict(ly=0),'look':dict(rx=255)}[q[0]])
print('unplug',io(0x802,2,struct.pack('<II',8,N))); K.CloseHandle(h)
