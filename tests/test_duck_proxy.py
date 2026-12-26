"""FX2 duck proxy (duck_engine_m7.c, DUCK.md): while FX2 ducks, a proxy node is
linked in the reverb's obj+8 for the reverb's call to its next node. Runs
the real duck7 code with a stand-in reverb (it calls obj+8's process, as the
stock styles and Gazer end) and a recorded next node.
Step 94: a block that starts before the last one ended finds the proxy
already linked; it must not become its own next node (an endless loop, the
crash on the box with eight stereo tracks and FX2 Duck on a track)."""
from firmware_harness import *
import firmware_harness as H
D7=M['symbols']['duck7']
OBJ=0x24030000;VT=0x24030100;NEXT=0x24030200;NVT=0x24030300;CODE=0x24030400;PORT=CODE+0x20;NEXT_FN=CODE+0x40
INNER=CODE   # ldr r2,[r0,#8]; mov r0,r2; ldr r3,[r2]; ldr r3,[r3,#12]; bx r3
u=machine(patched,double=True)
w32(u,0x240006c0,0);u.mem_write(0x38800648,bytes(24));call(u,D7['ext_allocate']);call(u,D7['duck_allocate'])
DB=u32(u,0x38800e64);check(0x20000000<=DB<0x2001f800,'FX duck block in DTCM')
u.mem_write(INNER,struct.pack('<5H',0x6882,0x4610,0x6813,0x68db,0x4718))
u.mem_write(PORT,struct.pack('<2H',0x200e,0x4770))   # movs r0,#14; bx lr
w32(u,OBJ,VT);w32(u,VT+0x54,PORT|1);w32(u,OBJ+0x18,14);w32(u,OBJ+8,NEXT)
w32(u,NEXT,NVT);w32(u,NVT+12,NEXT_FN|1)
calls=[];links=[]
def nextnode(q):calls.append(q.reg_read(UC_ARM_REG_R0));links.append(u32(q,OBJ+8));q.reg_write(UC_ARM_REG_R0,7)
stub(u,NEXT_FN,nextnode)
for ch in range(24):u.mem_write(CTX+0x150e4+20*ch,struct.pack('<IIIIBBxx',32,32,0x24038000+ch*256,0x24038080+ch*256,1,0))
Q=CTX+14*0x604+4
def events(evs):
 for i,(pid,v) in enumerate(evs):u.mem_write(Q+i*24,struct.pack('<B11xHHiI',0x39,pid,0,v-(1<<32) if v>>31 else v,0))
 w32(u,Q+0x600,len(evs))
def reverb():
 del calls[:];del links[:];r=call(u,D7['duck_reverb'],OBJ,CTX,INNER|1);w32(u,Q+0x600,0);return r
# Duck Off: the reverb as it is, nothing linked.
r=reverb()
check(r==7 and calls==[NEXT] and links==[NEXT] and u32(u,OBJ+8)==NEXT,'FX2 Duck Off: the reverb calls its own next node, obj+8 untouched')
# FX2 Duck Src = track 1, Depth full: the proxy is linked for the call and taken out after.
events([(0x1f6,1),(0x152,1000)]);r=reverb()
P=links[0] if links else 0
check(r==7 and calls==[NEXT] and P not in (0,NEXT) and u32(u,P+8)==NEXT and u32(u,OBJ+8)==NEXT,'FX2 Duck on: the next node is reached through the proxy (%#x), obj+8 back afterwards'%P)
# Step 94: the proxy already linked (a block begun before the last one ended).
w32(u,OBJ+8,P);r=reverb()
check(r==7 and calls==[NEXT] and u32(u,P+8)==NEXT and u32(u,OBJ+8)==P,'already linked: the next node once, the proxy never its own next, obj+8 left as found')
w32(u,OBJ+8,NEXT);r=reverb()
check(r==7 and calls==[NEXT] and u32(u,OBJ+8)==NEXT,'and the next block as before')
# A proxy left pointing at itself: no endless loop.
w32(u,P+8,P);w32(u,OBJ+8,P);r=call(u,u32(u,u32(u,P)+12),P,CTX,count=200000)
check(r==1 and calls==[NEXT],'a proxy whose next is itself returns at once')
# Step 131: a MIDI trigger takes its channel's one note; a choice from before any note.
FL=lambda:struct.unpack('<H',u.mem_read(0x38800e68,2))[0]>>15
stub(u,0x804f0c4,lambda q:None);w32(u,OBJ+8,NEXT);w32(u,P+8,NEXT);MSG=0x24031000
def note(ch,n,vel=100):u.mem_write(MSG,bytes([0x90|ch,n,vel]));call(u,D7['duck_midi_dispatch'],0,MSG,CTX);a=FL();reverb();return a!=FL()
events([(0x1f6,64+9*128+60)]);reverb()
check([note(9,60),note(9,61),note(8,60),note(9,60,0),note(9,60)]==[1,0,0,0,1],'MIDI channel 10, note 60: only that note triggers, and turns the bit the view reads')
events([(0x1f6,27)]);reverb();check([note(9,60),note(9,1),note(8,60)]==[1,1,0],'channel 10 from before: every note')
events([(0x1f6,-27&0xffffffff)]);reverb();check([note(9,60)]==[0],'negative: Off')
print('FX2 duck proxy checks:',H.checks)
