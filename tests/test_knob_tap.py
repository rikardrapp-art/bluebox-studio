"""Step 82: a double tap on a stock knob gives it its factory value. The stock widget itself (constructor 0x08127198, its event
handler 0x08127e98 from the vtable), only its posts to the page are caught."""
from firmware_harness import *
W=0xc0300000;EV=0xc0301000;NOW=0x3001eb3c
def setup(image):
 u=machine(image);heap=[0xc0010000];u.posts=[]
 def alloc(q):
  a=heap[0];heap[0]=(a+q.reg_read(UC_ARM_REG_R0)+15)&~15;q.reg_write(UC_ARM_REG_R0,a)
 def post(q):
  a=q.reg_read(UC_ARM_REG_R1);q.posts.append((u32(q,a)&0xffff,u32(q,a+8)&0xffff)+struct.unpack('<Ii',q.mem_read(a+12,8)));q.reg_write(UC_ARM_REG_R0,0)
 stub(u,0x8103128,alloc);stub(u,0x813a414,post)
 u.mem_write(0x30000000,bytes(u.mem_read(0x0814d230,0xec)))
 call(u,0x8134cb8,0);w32(u,NOW,100000)
 return u
def knob(u,ident,value):
 u.mem_write(W,bytes(0x3d0));call(u,0x8127198,W);u.mem_write(W+0x32,struct.pack('<H',7));call(u,0x8127b84,W,ident,value&0xffffffff,1);u.posts=[]
def ev(u,typ,a=0,ms=0):
 w32(u,NOW,u32(u,NOW)+ms);u.mem_write(EV,struct.pack('<HHIIIII',typ,0,0x8148664,0,a&0xffffffff,0,0));call(u,u32(u,u32(u,W)+48),W,EV)
val=lambda u:struct.unpack('<i',u.mem_read(W+0x98,4))[0]
pos=lambda u:struct.unpack('<i',u.mem_read(W+0x84,4))[0]
u=setup(patched);s=setup(stock)
for ident,name,v in ((4,'Level',-12000),(3,'Gain',6500),(0x63,'Pan',-400),(0x119,'EQ Gain',9000),(0x1be,'insert Output',-6000)):
 knob(u,ident,0);zero=pos(u);knob(u,ident,v)
 ev(u,0x169);one=(val(u),list(u.posts));ev(u,0x169,ms=250)
 check(one==(v,[(0x16a,7,ident,0)]) and val(u)==0 and pos(u)==zero and u.posts[1:]==[(0x6e,7,ident,0),(0x16a,7,ident,0)],name+': one tap as stock, the second sets 0 in the page and the knob: '+str(u.posts))
 ev(u,0x169,ms=100);check(len(u.posts)==4,name+': a third tap starts over')
 knob(u,ident,v);ev(u,0x169,ms=2000);ev(u,0x169,ms=600);check(val(u)==v and len(u.posts)==2,name+': two slow taps change nothing')
 knob(s,ident,v);ev(s,0x169);ev(s,0x169,ms=250);check(val(s)==v and [p[0] for p in s.posts]==[0x16a,0x16a],name+': stock has no double tap')
# the factory values: as stock's table constructor (with the mod's rows) gives a new project
import re
h=open(ROOT/'src'/'knob_defaults.h').read()
have={int(a,16):int(b) for a,b in re.findall(r'\{(0x[0-9a-f]+),(-?\d+)\}',h)}
have.update({int(x,16):0 for x in re.findall(r'0x[0-9a-f]+',h[h.index('knob_zero[]'):])})
real={}
for kind in range(1,9):
 A=0x24012000;u.mem_write(0x24010000,bytes([kind]));u.mem_write(A,bytes(64));call(u,0x81202b8,A,0x24010000)
 for k in range(struct.unpack('<H',u.mem_read(A+10,2))[0]):
  i,v=struct.unpack('<Hxxi',u.mem_read(u32(u,A+4)+k*8,8));real.setdefault(i,set()).add(v)
QS=(0x11b,0x120,0x125,0x12a)
check(all(real.get(i)=={v} for i,v in have.items() if i not in QS) and all(real[i]=={have[i],500} for i in QS),'%d factory values are those of a new project'%len(have))
check(0x85 not in have and not any(i in have for i in (0x160,0x161,0x162,0x166,0x167,0x182,0x183,0x184,0x185)),'tempo, mute, solo, arm, takes and markers are left out')
SEL=0x300173d0+0x7398;bad=[]
for i,want in have.items():
 lo=call(u,0x81360c4,i);lo-=(lo>>31)<<32;hi=call(u,0x81360f4,i);hi-=(hi>>31)<<32
 knob(u,i,hi if hi!=want else lo);ev(u,0x169,ms=2000);ev(u,0x169,ms=200)
 if val(u)!=want or (0x6e,7,i,want) not in u.posts:bad.append((hex(i),want,val(u)))
check(not bad,'a double tap gives each of them in the page and the knob: '+str(bad))
u.mem_write(SEL,struct.pack('<H',12));knob(u,0x11b,100);ev(u,0x169,ms=2000);ev(u,0x169,ms=200);check(val(u)==500,'EQ Q on Main: 500');u.mem_write(SEL,bytes(2))
knob(u,0x85,150);ev(u,0x169,ms=2000);ev(u,0x169,ms=200);check(val(u)==150 and len(u.posts)==2,'tempo: left alone')
knob(u,4,-12000);ev(u,0x169,ms=2000);ev(u,0x168,1,ms=50);ev(u,0x167,30);ev(u,0x168,0,ms=50);v=val(u)
check(v!=-12000 and v!=0 and all(p[0]!=0x16a for p in u.posts[1:]),'a tap and a drag: the drag counts, nothing is reset (%d)'%v)
print('All knob double tap tests passed.')
