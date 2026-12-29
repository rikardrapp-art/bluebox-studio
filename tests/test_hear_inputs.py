"""Hear Inputs (step 137): with Armed, a track's input is heard only while it
is armed. The stock track player node processes whole blocks as firmware; its
arm comes through its own queue, as from the M4. The M4's sync runs too."""
from firmware_harness import *
import firmware_harness as H
L7=M['symbols']['loop7'];PC=M['symbols']['pcm4']
P=0xc0200000;TR=0x24000400;N=32;LINE=0x38800ee0;MAGIC=0x4c4f4f51;ID=0x158
IN_L,IN_R,SV_L,SV_R=0x24020000,0x24020100,0x24020200,0x24020300
lit=lambda a:struct.unpack('<I',stock[a-0x8040000:a-0x8040000+4])[0]
track=CTX+lit(0x805332c);aside=CTX+lit(0x8053354)+20
f=lambda x:struct.pack('<32f',*x)
L,R=signal(.3,0),signal(.2,0,719);Z=bytes(128)
def node(image=patched,on=2,magic=MAGIC):
 u=machine(image,double=True);call(u,0x8056d54,P)
 w32(u,P+0x18,0);u.mem_write(P+0x1e,b'\0\0');w32(u,P+8,0)
 w32(u,LINE,magic);w32(u,LINE+4,on);return u
def block(u,arm=None,playing=0,stereo=True,silent=0):
 """One block. arm: None no message, else the value sent. Returns left, right, the bus's flags."""
 u.mem_write(P+0x94,bytes([playing]))
 w32(u,CTX,TR);w32(u,CTX+4+0x600,0)
 if arm is not None:
  u.mem_write(CTX+4,struct.pack('<B7xIHHiI',0x39,0,0x162,0,arm,0));w32(u,CTX+4+0x600,1)
 for a,l,r,s,st in ((track,IN_L,IN_R,silent,int(stereo)),(aside,SV_L,SV_R,1,0)):u.mem_write(a,struct.pack('<IIIIBBxx',N,N,l,r,s,st))
 u.mem_write(IN_L,f(L));u.mem_write(IN_R,f(R))
 call(u,0x8057208,P,CTX)
 l,r,s,st=bytes(u.mem_read(IN_L,128)),bytes(u.mem_read(IN_R,128)),*u.mem_read(track+16,2)
 return (Z,Z,1) if s else (l,r,0)
through=(f(L),f(R),0);quiet=(Z,Z,1)
def fade(b,down):
 g=[1-(i+1)/N if down else (i+1)/N for i in range(N)]
 got=[struct.unpack('<32f',b[k]) for k in (0,1)]
 return b[2]==0 and all(abs(x-s*q)<1e-5 for c,src in zip(got,(L,R)) for x,s,q in zip(c,src,g))
# As stock: Auto, or before the M4 wrote the line
for name,u in (('stock',node(stock)),('Auto',node(on=0)),('Auto with the loop on',node(on=1)),('no line yet',node(magic=0))):
 check(block(u)==block(u)==through and block(u,1)==through and block(u,0)==through,name+': the input is heard with no take playing, armed or not')
# Armed
u=node()
check(fade(block(u),True),'Armed, not armed, no take playing: the input fades out over one block')
check(block(u)==quiet and block(u)==quiet,'and then the track is silent')
check(block(u,stereo=False)==quiet and block(u,silent=1)==quiet,'a mono input and a track with no input too')
check(u32(u,track+4)==N,'the silent bus keeps the block\'s length, as the player leaves it')
check(fade(block(u,1),False),'arm: the input fades in over one block')
check(block(u)==through and block(u)==through,'and is heard untouched')
check(fade(block(u,0),True) and block(u)==quiet,'arm off: out again')
w32(u,LINE+4,3);check(block(u)==quiet,'with the loop on as well');w32(u,LINE+4,0)
check(fade(block(u),False) and block(u)==through,'set back to Auto: heard again')
# A take ends (after the last take, and Stop) on an unarmed track: no burst
u=node();b=block(u,playing=1);check(b[:2]==(Z,Z) or b[2],'playing, not armed: the input is not heard, as stock')
check(u.mem_read(P+0x94,1)==b'\0' and block(u)==quiet,'the take over: silent at once, not one block of input')
s=node(stock);block(s,playing=1);check(block(s)==through,'(stock: the input came back there)')
u=node();block(u,1);block(u);a=block(u,playing=1)
check(a==through and block(u)==through,'armed: the input while a take plays and after it, as stock')
del u,s
# The M4: setting -> line
u=machine();heap=[0xc0010000]
def alloc(u):
 a=heap[0];heap[0]=(a+u.reg_read(UC_ARM_REG_R0)+15)&~15;u.reg_write(UC_ARM_REG_R0,a)
stub(u,0x8103128,alloc);call(u,0x8134cb8,0);call(u,0x8120abc)
APP=0x300173d0;SETTINGS=APP+0x737c;SET=APP+0xe48;TMP=0x24008000
def cs(a):return bytes(u.mem_read(a,64)).split(b'\0')[0]
d=0xc0010000+ID*28
check(struct.unpack('<HB',u.mem_read(d,3))==(ID,5) and cs(u32(u,d+4))==b'Hear Inputs:' and cs(u32(u,d+24))==b'hearinputs','definition 0x158 Hear Inputs, settings key hearinputs')
call(u,0x8120a52,SETTINGS)
check(call(u,0x8120234,SETTINGS,ID)==0,'the default is Auto, as stock')
VT=0x080dfe20                                     # the transport set: type 8
w32(u,SET,VT);w32(u,VT,0x80dfe01);stub(u,0x80dfe00,lambda u:u.reg_write(UC_ARM_REG_R0,8))
u.mem_write(TMP,b'\x08');call(u,0x81202b8,SET,TMP);w32(u,SET,VT)
def sync():call(u,PC['loop_sync']);return u32(u,LINE),u32(u,LINE+4)
check(sync()==(MAGIC,0),'Auto: nothing set in the line')
call(u,0x8120264,SETTINGS,ID,1);check(sync()==(MAGIC,2),'Armed: bit 1')
call(u,0x8120264,SET,0x17d,1);check(sync()==(MAGIC,3),'the loop is its own bit')
G=0xc0400000;w32(u,0x388001d4,G);w32(u,0x388001d0,0x474c524e);w32(u,G,1)
check(sync()==(MAGIC,5),'Gate Learn listens (bit 2): the inputs are let through while it measures')
w32(u,G,2);check(sync()==(MAGIC,3),'and closed again when it is done')
call(u,0x8120264,SETTINGS,ID,0);check(sync()==(MAGIC,1),'Auto again')
print(H.checks,'Hear Inputs checks passed; the sound itself remains a hardware check.')
