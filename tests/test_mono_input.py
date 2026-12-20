"""Step 75: a mono input is heard in both ears while the timeline runs. The
stock track player node, constructed by its own constructor, processes whole
blocks as firmware, playing and monitoring, without a next node."""
from firmware_harness import *
import firmware_harness as H
P=0xc0200000;TR=0x24000400;N=32
IN_L,IN_R,SV_L,SV_R=0x24020000,0x24020100,0x24020200,0x24020300
lit=lambda a:struct.unpack('<I',stock[a-0x8040000:a-0x8040000+4])[0]
def bl_target(image,a):
 h1,h2=struct.unpack('<HH',image[a-0x8040000:a-0x8040000+4])
 s=(h1>>10)&1;j1=(h2>>13)&1;j2=(h2>>11)&1
 off=(s<<24)|((1-(j1^s))<<23)|((1-(j2^s))<<22)|((h1&0x3ff)<<12)|((h2&0x7ff)<<1)
 return a+4+(off-(1<<25) if s else off)
check(bl_target(stock,0x805752c)==0x804ce64 and bl_target(patched,0x805752c)==0x804ce18,'the input set aside gets the filling stereo view')
def bus(u,a,l,r,silent,stereo):u.mem_write(a,struct.pack('<IIIIBBxx',N,N,l,r,silent,stereo))
def block(image,l,r,playing=1,monitor=1,silent=0):
 u=machine(image,double=True);call(u,0x8056d54,P)
 w32(u,P+0x18,0);u.mem_write(P+0x1e,b'\0\0');w32(u,P+8,0)
 u.mem_write(P+0x94,bytes([playing]));u.mem_write(P+0x96,bytes([monitor]))
 w32(u,CTX,TR);w32(u,CTX+4+0x600,0)
 track=CTX+lit(0x805332c);aside=CTX+lit(0x8053354)+20
 bus(u,track,IN_L,IN_R,silent,int(r is not None));bus(u,aside,SV_L,SV_R,1,0)
 u.mem_write(IN_L,struct.pack('<32f',*l));u.mem_write(IN_R,struct.pack('<32f',*(r or [9.]*N)))   # 9: what an earlier block left
 ret=call(u,0x8057208,P,CTX)
 out=bytes(u.mem_read(IN_L,128)),bytes(u.mem_read(IN_R,128)),tuple(u.mem_read(track+16,2)),ret
 del u;return out
f=lambda x:struct.pack('<32f',*x)
L,R=signal(.3,0),signal(.2,0,719)
s=block(stock,L,None);n=block(patched,L,None)
check(s[0]==f(L) and s[1]!=f(L) and s[2]==(0,1),'stock: a mono input on one side only, the other what the buffer held')
check(n[0]==f(L) and n[1]==f(L) and n[2]==(0,1),'patched: the mono input in both channels')
check(block(stock,L,R)==block(patched,L,R)==(f(L),f(R),(0,1),1),'a stereo input: as stock, left and right kept apart')
z=block(patched,L,None,silent=1)
check(z[0]==z[1]==bytes(128),'no input signal: silence in both channels')
for a,b,name in ((0,1,'stopped'),(1,0,'playing without monitoring')):
 check(block(stock,L,None,a,b)==block(patched,L,None,a,b) and block(stock,L,R,a,b)==block(patched,L,R,a,b),name+': as stock')
print(H.checks,'mono input monitoring checks passed; hearing it on the device remains a hardware check.')
