"""Automation (AUTOMATION.md, steps 121 and 122). Two emulated cores share the
SDRAM: the interface core runs the patched main loop with stock's own knob
path, MIDI report handler and project XML; the audio core runs rb_mix once per
32-sample block and stock's own fader setter. The song position, events
between the cores and the clock are the test's."""
from firmware_harness import *
import firmware_harness as H,ctypes
PC=M['symbols']['pcm4'];A4=M['symbols']['auto4'];D7=M['symbols']['duck7'];C7=M['symbols']['cue7'];E4=M['symbols']['edit4']
SES=0x300173d0;SETTINGS=SES+0x737c;NOW=0x3001eb3c;ENG=0x38004000;LOADBUF=0x24048000
MIX=0xc1f00000;TR=0x24010000;OUT=0xc1f04000;Q12=CTX+12*0x604+4;BAR=3840
sd=ctypes.create_string_buffer(0x2000000)
def share(u):u.mem_unmap(0xc0000000,0x2000000);u.mem_map_ptr(0xc0000000,0x2000000,UC_PROT_ALL,ctypes.addressof(sd))
u=machine();share(u);heap=[0xc0100000]
def alloc(u):
 a=heap[0];heap[0]=(a+u.reg_read(UC_ARM_REG_R0)+15)&~15;u.reg_write(UC_ARM_REG_R0,a)
stub(u,0x8103128,alloc);u.mem_write(0x30000000,bytes(u.mem_read(0x0814d230,0xec)));call(u,0x8134cb8,0)
def taddr(c):return SES+(0xc08+c*0x30 if c<12 else 0xe78+(c-12)*0x10 if c<=0x12 else 0xe48+(c-0x14)*0x10)
def table(c,kind):u.mem_write(0x24010000,bytes([kind]));call(u,0x81202b8,taddr(c),0x24010000);w32(u,taddr(c),0x814ae3c)
for c in range(12):table(c,1)
table(12,2)
for c in range(13,19):table(c,3)
table(0x14,4);table(0x15,5);table(0x16,8)
w32(u,0x080dfe20,0x80dfe01);stub(u,0x80dfe00,lambda u:u.reg_write(UC_ARM_REG_R0,8));w32(u,taddr(0x16),0x080dfe20)   # the transport set
call(u,0x8120a52,SETTINGS);w32(u,0x3001734c,LOADBUF);w32(u,0x3000a894,ENG)
for a in (0x8100730,0x811b78a,0x811e920,0x81247c8):stub(u,a,lambda u:None)
shown=[];stub(u,0x813c384,lambda q:shown.append(struct.unpack('<H2xIH',q.mem_read(q.reg_read(UC_ARM_REG_R1),10))[::2]))
# The audio core
a7=machine(patched,double=True);share(a7);w32(a7,0x24000004,0xc1e00000);w32(a7,0x24000000,0xc1ef0000);a7.mem_write(0x38800648,b'\x5a'*24)
call(a7,D7['ext_allocate']);w32(a7,CTX,TR);w32(a7,MIX,0x806af2c);w32(a7,OUT+0x18,12);stub(a7,0x804e21c,lambda u:u.reg_write(UC_ARM_REG_R0,1))
strip=lambda c:MIX+0x48+c*0x130
for c in range(12):a7.mem_write(strip(c),b'\1')
MAIN=CTX+0x150e4
for ch in range(18):a7.mem_write(MAIN+20*ch,struct.pack('<IIIIBBxx',32,32,0x20004000,0x20004100,1,0))
sets=[]
a7.hook_add(UC_HOOK_CODE,lambda q,a,s,d:sets.append((q.reg_read(UC_ARM_REG_R0)-MIX-0x48)//0x130),begin=0x805211c,end=0x805211c)
events=[]
stub(u,0x8108784,lambda q:events.append(tuple(q.reg_read(r) for r in (UC_ARM_REG_R1,UC_ARM_REG_R2,UC_ARM_REG_R3))))
S=lambda v:v-(1<<32) if v>>31 else v
def deliver():
 """What stock's mailbox carries: Main's settings to the output node, a Level to its fader."""
 for cell,id,v in events:
  if cell==12:
   a7.mem_write(Q12,struct.pack('<B7xIHHII',0x39,12,id,0,v,0));w32(a7,Q12+0x600,1);call(a7,C7['cue_out_process'],OUT,CTX);w32(a7,Q12+0x600,0);w32(a7,0x3880066c,MIX)
  elif cell<12 and id==4:heard.append((cell,S(v)));setdb(cell,S(v)/1000)
 events.clear()
def setdb(c,db):
 a7.reg_write(UC_ARM_REG_S0,struct.unpack('<I',struct.pack('<f',db))[0]);call(a7,0x805211c,strip(c));sets.pop()
heard=[];pos=[0.];play=[0];clock=[10000];BPM=120.;loop=[None]
def db(c):return f32(a7,strip(c)+8)
def level(c):return S(call(u,0x8120234,taddr(c),4))
def block():
 a7.mem_write(TR+0x30,struct.pack('<q',int(pos[0])));a7.mem_write(TR+0x38,bytes([play[0]]));call(a7,D7['rb_mix'],CTX)
 if play[0]:
  pos[0]+=32*BPM*16/48000
  if loop[0] and pos[0]>=loop[0][1]:pos[0]-=loop[0][1]-loop[0][0]
def main(ms=5):
 clock[0]+=ms;w32(u,NOW,clock[0]);u.mem_write(SES+0x7408,bytes([play[0]]));u.mem_write(ENG+0x78b0,struct.pack('<q',int(pos[0])))
 call(u,PC['pc_main'],0x30000180);deliver()
trace=[]
def step(blocks=8,see=None):
 for _ in range(blocks):
  p=pos[0];block()
  if see is not None:trace.append((p,db(see)))
 main()
def knob(c,v):
 u.mem_write(0x24011000,struct.pack('<H',c));u.reg_write(UC_ARM_REG_SP,0x2407f000);u.mem_write(0x2407f000,bytes(4));call(u,PC['pc_knob'],SES,0x24011000,4,v&0xffffffff);deliver()
def report(c,v):   # a mapped CC: the audio core sets its fader and tells the interface core (stock 0x081252e0)
 setdb(c,v/1000);u.mem_write(0x24011100,struct.pack('<B7xIHHi',0x39,c,4,0,v));call(u,0x81252e0,SES,0x24011100)
def start(at=0):pos[0]=float(at);play[0]=1
def stop():play[0]=0;block();main()
def until(t,move=None,see=None):
 while pos[0]<t:
  if move:
   v=move(pos[0])
   if v is not None and v!=level(move.c):(report if move.cc else knob)(move.c,v)
  step(see=see)
def mover(c,f,cc=0):
 m=lambda p:f(p);w=type('m',(),{'__call__':lambda s,p:f(p),'c':c,'cc':cc})();return w
BOX=u32(u,u32(u,0x38800fd4)+53748);LANES=BOX+288
n=lambda c:struct.unpack('<H',u.mem_read(BOX+96+2*c,2))[0]
def points(c):
 k=n(c);d=struct.unpack('<%di'%(2*k),u.mem_read(LANES+c*2048*8,16*k//2)) if k else ();return list(zip(d[::2],d[1::2]))
def at(c,t):
 p=points(c)
 if t<p[0][0]:return p[0][1]
 for a,b in zip(p,p[1:]):
  if a[0]<=t<b[0]:return a[1]+(b[1]-a[1])*(t-a[0])/(b[0]-a[0])
 return p[-1][1]
def auto():clock[0]+=1000;w32(u,NOW,clock[0]);call(u,A4['auto_button'])   # one tap: READ, REC
OFF,READ,REC=range(3);mode=lambda:call(u,A4['auto_mode'])
on=lambda:call(u,A4['auto_is_on'])
check(u32(u,BOX)==0x4155544f and not BOX&31 and all(n(c)==0 for c in range(48)) and mode()==READ and not on(),'the block: made at boot, on a cache line, no points, READ')
main(1100);A7=[a for a in range(0x20000000,0x20001000,4) if u32(a7,a)==BOX]
check(len(A7)==1,'the audio core is told where the block is')
for c in range(12):knob(c,-6000)
start();until(BAR);stop()
check(sets==[] and [db(c) for c in range(12)]==[-6]*12,'no automation: the audio core never touches a fader')
knob(2,-10000);start();until(BAR//2);knob(2,-3000);until(BAR);stop()
check(n(2)==0 and level(2)==-3000 and db(2)==-3,'AUTO off, no points: a move is only a move')

# Record a ride.
import math
ride=lambda p:int(round((-12000+9000*math.sin(p*2*math.pi/(2*BAR)))/100))*100
auto();knob(2,-12000);start();until(BAR,see=2);m=mover(2,lambda p:ride(p-BAR));trace.clear();until(5*BAR,m,2);stop();rec=list(trace)
k=n(2);P=points(2)
check(P[0][1]==-12000 and all(a[0]<=b[0] for a,b in zip(P,P[1:])) and k<140,'AUTO on: 4 bars of a constantly moving fader are kept as %d points'%k)
check(all(n(c)==0 for c in range(12) if c!=2),'only the track that was moved')
trace.clear();heard.clear();shown.clear();u.mem_write(SES+0x73a1,b'\0');auto();start();until(BAR//2,see=2);first=level(2);until(5*BAR,see=2);last=level(2)
e=max(abs(d*1000-(ride(p-BAR) if p>=BAR else -12000)) for p,d in trace if p<BAR or p>BAR+30)
check(e<300,'played back: within %.2f dB of the hand, every block (the ride moves up to 0.2 dB per look at the fader)'%(e/1000))
old=dict((round(p),d) for p,d in rec);sm=max(abs(b[1]-a[1]) for a,b in zip(trace,trace[1:]))
check(sm<.2,'the fader moves in steps of at most %.3f dB per block'%sm)
check(heard==[] and u.mem_read(SES+0x73a1,1)==b'\0' and first==-12000 and abs(last-at(2,5*BAR))<=300 and (0x66,2) in shown,'the fader on the screen follows, sends nothing to the audio core and does not mark the project changed')
stop();check(abs(level(2)-1000*db(2))<=100,'at Stop the screen shows what is heard')

# Latch: a short touch in the middle writes until Stop, the rest is as before.
before=points(2);auto();start(2*BAR);until(2.5*BAR);knob(2,-30000);until(3.5*BAR);check(db(2)==-30 and level(2)==-30000,'latch: the touched position stays, the old points are not played under it')
stop();T=pos[0];now=points(2)
check(all(abs(at(2,t)-(-30000))<1 for t in range(int(2.5*BAR)+40,int(3.5*BAR)-20,50)),'written over from the touch to Stop')
f=lambda P,t:next((a[1]+(b[1]-a[1])*(t-a[0])/(b[0]-a[0]) for a,b in zip(P,P[1:]) if a[0]<=t<b[0]),P[-1][1])
check(max(abs(f(before,t)-f(now,t)) for t in [*range(0,int(2.5*BAR)-20,37),*range(int(T)+40,6*BAR,37)])<2,'before the touch and after Stop: as it was')
check(all(a[0]<=b[0] for a,b in zip(now,now[1:])),'points in order')

# Loop: writing ends at the loop's end; the lane plays in the next pass.
call(u,0x8120264,taddr(0x16),0x17d,1);u.mem_write(SES+0x73f0,struct.pack('<qq',0,2*BAR))
knob(5,-20000);loop[0]=(0,2*BAR);start();until(BAR);knob(5,-5000);p0=0
while pos[0]>=p0:p0=pos[0];step()
step();until(BAR//2);x=db(5);until(int(1.5*BAR));y=db(5);w=n(5);until(int(1.7*BAR));z=n(5)
check((x,y)==(-20,-5) and w==z,'loop: the second pass plays the first (-20 dB, then -5 dB) and writes nothing')
check(at(5,2*BAR-1)==-5000,'written to the very end of the loop')
knob(5,-8000);until(int(1.9*BAR));check(db(5)==-8,'a new touch in the next pass writes again')
stop();loop[0]=None;call(u,0x8120264,taddr(0x16),0x17d,0)
check(at(5,1.8*BAR)==-8000 and at(5,1.5*BAR)==-5000,'only from that touch')
# A marker jump forward: nothing is written over what was skipped.
start(0);until(BAR//2);knob(5,-40000);w32(u,0x38800ee0+20,0);w32(u,0x38800ee0+16,3+1);until(BAR-20);pos[0]=3.*BAR+5;step();until(int(3.5*BAR));x=db(5);stop()
check(at(5,1.5*BAR)==-5000 and at(5,.9*BAR)==-40000 and x==at(5,3.4*BAR)/1000,'a marker jump ends the writing; the bars jumped over keep theirs')

# AUTO off: the hand takes over until Stop.
auto();check(not on(),'AUTO off');P2=points(5);start(0);until(BAR//4);x=db(5);heard.clear();report(5,-15000);step();step();y=db(5);until(3*BAR);z=db(5)
check(x!=-15 and y==z==-15 and (5,-15000) in heard and points(5)==P2,'AUTO off: a MIDI move takes the fader over at once and keeps it, nothing is written')
stop();start(0);until(BAR//4);check(abs(db(5)-x)<.01,'the next Play: the automation again');stop()
# The mapped CC records like the knob.
auto();knob(7,0);start();until(BAR,mover(7,lambda p:-int(p/BAR*20)*1000,1));stop();check(n(7)>10 and abs(at(7,BAR*.5+30)+10000)<=1000,'AUTO on: a mapped CC is recorded as the knob is')
# AUTO turned off in the middle: writing ends there, the fader stays.
start(2*BAR);until(2.25*BAR);knob(7,-33000);until(2.5*BAR);auto();P3=points(7);until(3*BAR);check(db(7)==-33 and points(7)==P3,'AUTO off while writing: the writing ends, the hand keeps the fader until Stop');stop()
# Mute
a7.mem_write(strip(7),b'\0');w32(a7,strip(7)+20,0);start();until(BAR//2);check(f32(a7,strip(7)+20)==0. and f32(a7,strip(7)+4)>0,'a muted track stays silent, its automation goes on underneath');stop();a7.mem_write(strip(7),b'\1')

# Cache: every line read from the block was dropped first, in the same block; and the cost.
for c in range(12):
 w=[(i*77+c*13,-(i*7919+c)%60000-1000) for i in range(2048)];u.mem_write(LANES+c*16384,b''.join(struct.pack('<ii',t,-(v%60000)) for t,v in w));u.mem_write(BOX+96+2*c,struct.pack('<H',2048))
u.mem_write(BOX+4+8,struct.pack('<H',0xfff));seqs=bytearray(u.mem_read(BOX+20,12));u.mem_write(BOX+20,bytes((s+2)&255 for s in seqs))
clean=set();bad=[];count=[0]
def wr(q,acc,a,s,v,d):clean.add(v&~31) if a==0xe000ef5c else bad.append(hex(a)) if BOX<=a<BOX+288+786432 else None
def rd(q,acc,a,s,v,d):
 if a&~31 not in clean:bad.append(hex(a))
h=[a7.hook_add(UC_HOOK_MEM_WRITE,wr),a7.hook_add(UC_HOOK_MEM_READ,rd,begin=BOX,end=BOX+288+786432)]
start();cost=[]
hc=a7.hook_add(UC_HOOK_CODE,lambda q,a,s,d:count.__setitem__(0,count[0]+1))
for i in range(900):clean.clear();count[0]=0;block();cost.append(count[0])
a7.hook_del(hc);[a7.hook_del(x) for x in h]
check(bad==[],'the audio core drops its cached copy of every line before reading it, and never writes there')
check(max(cost)<9000,'twelve tracks with 2048 points each: %d instructions per block on average, at most %d (a block is about 320 000 cycles)'%(sum(cost)/len(cost),max(cost)))
play[0]=0;block()
call(u,A4['auto_clear']);count[0]=0;hc=a7.hook_add(UC_HOOK_CODE,lambda q,a,s,d:count.__setitem__(0,count[0]+1));play[0]=1;block();a7.hook_del(hc);print('no points: %d instructions per block'%count[0]);play[0]=0;main()

# A full lane.
auto();u.mem_write(LANES+16384*3,b''.join(struct.pack('<ii',i,0) for i in range(2047)));u.mem_write(BOX+96+6,struct.pack('<H',2047));u.mem_write(BOX+12,struct.pack('<H',8))
start(4*BAR);step();knob(3,-9000);step();until(5*BAR);check(n(3)<=2048 and db(3)==-9 and not u.mem_read(BOX+4,2)==b'\0\0','a full lane: nothing written, the hand has the fader');stop();call(u,A4['auto_clear'])

# The button and the MIDI control.
auto();L=lambda:n(4)
u.mem_write(SES+0x7398,b'\4\0');start();until(BAR//2);knob(4,-7000);until(BAR);stop();auto();P4=points(4)
def tap(ms):clock[0]+=ms;w32(u,NOW,clock[0]);call(u,A4['auto_button']);return mode()
check(P4 and (tap(2000),tap(2000),tap(2000))==(REC,READ,REC),'the button: one tap is READ or REC, never OFF')
check((tap(2000),tap(200),tap(2000))==(READ,OFF,READ) and (tap(2000),tap(200),tap(2000))==(REC,OFF,READ),'two quick taps: OFF; the next tap: READ')
start(0);until(BAR//4);x=db(4);tap(2000);tap(200);main();y=mode();knob(4,-11000);until(BAR);z=db(4);tap(2000);until(1.2*BAR);w=db(4);stop();tap(2000);tap(2000)
check(x!=-11 and y==OFF and z==-11 and points(4)==P4 and abs(w-at(4,1.2*BAR)/1000)<.001,'OFF: the points are not played and the fader is an ordinary one; READ in the middle of the song plays them again')
call(u,0x8120264,SETTINGS,0x2ac,1+59);main(300);bank=u32(u,0x38800fd4)
u.mem_write(0x24012000,bytes([0xb0,59,127,0,3]));src=[[1]]
def parse(q):
 port=q.reg_read(UC_ARM_REG_R0);m=q.reg_read(UC_ARM_REG_R1);q.reg_write(UC_ARM_REG_R0,0)
 if src and port==0x30002c50:q.mem_write(m,bytes(src.pop(0)));q.reg_write(UC_ARM_REG_R0,1)
stub(u,0x810329e,parse)
def press(v):src[:]=[[0xb0,59,v,0,3]];call(u,PC['mo_next'],0x30002c50,0x24012100,0x24012200);main()
clock[0]+=2000;press(127);x=on();press(0);y=on();clock[0]+=2000;press(127);z=on()
check((x,y,z)==(1,1,0),'MIDI Controls "Auto:": each press of the learnt CC is a tap')
x=mode();clock[0]+=2000;press(0);press(127);press(0);press(127);check(mode()==OFF,'two quick presses: OFF');press(0);clock[0]+=2000;press(127);press(0);check(mode()==READ,'and READ again')

# The other knobs (step 122): lanes 12.. are Pan until another parameter is learnt, 24.. and 36.. free.
ident=lambda l:struct.unpack('<H',u.mem_read(BOX+192+2*l,2))[0]
call(u,A4['auto_clear']);u.mem_write(SES+0x7398,b'\3\0')
check([ident(l) for l in (0,3,12,15,24,39)]==[4,4,0x63,0x63,0,0],'each track: Level, Pan, two free')
TURN,DRAG,TOUCH,HOME,LEARN,CLEAR,LEARNING=range(7);UNDO=7;OK,NOTHING,FIRST,FIXED,CLEARED,BACK,RANGE,FULL=range(8)
op=lambda o,k=0,d=0:(call(u,A4['auto_view_op'],o,k,d&0xffffffff),deliver())[0]
def get(c,id):return S(call(u,0x8120234,taddr(c),id))
def say(n):
 u.mem_write(0x24013000,bytes(40));call(u,A4['auto_text'],0x24013000,n);return bytes(u.mem_read(0x24013000,40)).split(b'\0')[0].decode()
def turn(c,id,v):
 u.mem_write(0x24011000,struct.pack('<H',c));u.reg_write(UC_ARM_REG_SP,0x2407f000);u.mem_write(0x2407f000,bytes(4));call(u,PC['pc_knob'],SES,0x24011000,id,v&0xffffffff);deliver()
check(op(LEARN)==FIXED and op(TURN,2,1)==FIRST,'the first knob is always the Level; a free one asks for Learn')
op(TOUCH,2);op(LEARN);main();check(op(LEARNING)==1,'Learn waits');turn(3,0xda,400);r=call(u,A4['auto_main'],0)
check(ident(27)==0xda and op(LEARNING)==0 and say(r)=='AUTO KNOB 3: FX1','Learn, then any knob of the track: FX1 is on knob 3 ("%s")'%say(r))
op(TOUCH,3);op(LEARN);turn(5,0xdb,100);main();check(op(LEARNING)==1 and ident(39)==0,"another track's knob is not it")
u.mem_write(0x24011100,struct.pack('<B7xIHHi',0x39,3,0x11f,0,650));call(u,0x81252e0,SES,0x24011100);r=call(u,A4['auto_main'],0)
check(ident(39)==0x11f and say(r)=='AUTO KNOB 4: EQ2 FREQ','a mapped CC teaches it too: "%s"'%say(r))
op(TOUCH,3);op(LEARN);turn(3,0x63,-200);r=call(u,A4['auto_main'],0);check(ident(39)==0x11f and op(LEARNING)==0 and say(r)=='AUTO KNOB 2: PAN','one that already has a knob keeps it: that knob is chosen')
op(TOUCH,3);op(LEARN);op(TURN,3,1);a=ident(39);op(TURN,3,-1);b=ident(39);op(LEARN);check((a,b)==(0x120,0x11f),'while Learn waits the knob itself steps through the parameters')
v=get(3,0xda);op(TURN,2,3);x=get(3,0xda);op(TURN,2,-1000);y=get(3,0xda);op(TURN,2,1000);z=get(3,0xda);op(HOME,1);check((v,x,y,z,get(3,0x63))==(400,415,0,1000,0),'the knobs turn their parameters, within their range; two quick taps: 0')
was=level(3);u.mem_write(0x24013100,bytes(4));[(call(u,A4['auto_view_drag'],0,1,0x24013100)) for _ in range(100)];deliver();check(level(3)-was==6600,'a drag of a tenth of the knob: a tenth of the range');knob(3,-6000)

# Recorded and played: the audio core puts the values in the track's own event queue.
stub(a7,0x804d1d8,lambda q:None);queue=[];got={};went=set()
def first():
 for c in range(56):w32(a7,CTX+4+c*0x604+0x600,0)
 call(a7,D7['ext_input_process'],MIX+0x3000,CTX)
 for c in range(13):
  for i in range(u32(a7,CTX+4+c*0x604+0x600)):
   k,cell,id,_,v=struct.unpack('<B7xIHHi',a7.mem_read(CTX+4+c*0x604+24*i,20));went.add((c,cell,id));got[cell,id]=v
   if c==12:queue.append((pos[0],k,cell,id,v))
 for c in range(13):w32(a7,CTX+4+c*0x604+0x600,0)
native=block
def block():
 a7.mem_write(TR+0x30,struct.pack('<q',int(pos[0])));a7.mem_write(TR+0x38,bytes([play[0]]));first();native()
sweep=lambda p:int(900*math.sin(p*2*math.pi/BAR))
auto();turn(3,0x63,0);turn(3,0xda,0);turn(3,0x11f,300);start(0);until(BAR)
while pos[0]<3*BAR:turn(3,0x63,sweep(pos[0]));turn(3,0xda,int((pos[0]-BAR)/BAR*400));step()
stop();rec=points(15);check(n(15)>8 and n(27)<12 and n(39)==0 and n(3)==0,'REC: pan and FX1 of a track are written at the same time (%d and %d points)'%(n(15),n(27)))
auto();queue.clear();got.clear();went.clear();turn(3,0x63,555);start(0);until(3*BAR)
q=[e for e in queue if e[3]==0x63];e=max(abs(v-(sweep(p) if p>=BAR else 0)) for p,_,_,_,v in q if p<BAR or p>BAR+60)
check({(k,c) for _,k,c,_,_ in queue}=={(0x39,3)} and {e[3] for e in queue}=={0x63,0xda} and e<=25,'played back into the track\'s event queue, as a knob\'s: pan within %d of the hand (of 1000)'%e)
def routed(cell,id):   # stock's own router, for a knob
 for c in range(56):w32(a7,CTX+4+c*0x604+0x600,0)
 a7.mem_write(0x24020000,struct.pack('<B7xIHHi',0x39,cell,id,0,1));call(a7,0x8051a8c,CTX-0x50c8,0x24020000);return {(c,cell,id) for c in range(56) if u32(a7,CTX+4+c*0x604+0x600)}
check(went==routed(3,0x63)|routed(3,0xda) and len(went)==4,'in the same queues as stock puts a knob\'s: the mixer\'s and the track\'s own')
gap=min(b[0]-a[0] for a,b in zip(q,q[1:]));check(gap>=3.9*32*BPM*16/48000,'at most every fourth block')
check(abs(get(3,0x63)-got[3,0x63])<=130 and abs(get(3,0xda)-got[3,0xda])<=30,'the screen follows (25 times a second)')
turn(3,0x63,-777);step();queue.clear();until(3.5*BAR);check(not [e for e in queue if e[3]==0x63] and points(15)==rec and get(3,0x63)==-777,'READ: the hand has the pan until Stop');stop()
# Step 130: an LFO on the same pan: around the automation's value, which the knob and the points keep.
LFOS=u32(u,BOX+68)+480;SQ=lambda on:u.mem_write(LFOS,struct.pack('<6B5H',on,1,1,4,3,0,0x63,100,0,14,566))
SQ(1);main();queue.clear();got.clear();start(0);until(3*BAR);q=[e for e in queue if e[3]==0x63];e=max(abs(v-100-(sweep(p) if p>=BAR else 0)) for p,v in {e[0]:e[4] for e in q}.items() if 60<p<BAR or p>BAR+60)   # the last one of a block is what sounds
stop();check(e<=25 and points(15)==rec and abs(get(3,0x63)+100-got[3,0x63])<=130,'an LFO of +10 %% on the automated pan: within %d of the automation plus 100; the points and the knob are as before'%e)
auto();step();turn(3,0x63,-300);main();start(3.2*BAR);until(3.6*BAR);stop();last=points(15)[-1][1];check(last==-300 and got[3,0x63]==-200,'REC writes the hand (-300), the ear hears it with the LFO (-200)');auto()
SQ(0);main();clock[0]+=50;main();[first() for _ in range(40)];main()
hc=a7.hook_add(UC_HOOK_CODE,lambda q,a,s,d:count.__setitem__(0,count[0]+1));big=0
for l in range(12,48):u.mem_write(LANES+l*16384,b''.join(struct.pack('<ii',i*7+l,(i*37+l)%1000) for i in range(2048)));u.mem_write(BOX+96+2*l,struct.pack('<H',2048));u.mem_write(BOX+192+2*l,struct.pack('<H',0xda));u.mem_write(BOX+20+l,bytes([(u.mem_read(BOX+20+l,1)[0]+2)&255]))
u.mem_write(BOX+4+8,struct.pack('<4H',0,0xfff,0xfff,0xfff));play[0]=1;pos[0]=0.;cost=[]
for i in range(400):count[0]=0;first();pos[0]+=32*BPM*16/48000;a7.mem_write(TR+0x30,struct.pack('<q',int(pos[0])));a7.mem_write(TR+0x38,b'\1');cost.append(count[0])
a7.hook_del(hc);play[0]=0;print('36 more lanes: %d instructions per block on average, at most %d'%(sum(cost)/len(cost),max(cost)));check(max(cost)<20000,'their cost')
block();call(u,A4['auto_clear']);main()

# CLEAR.
u.mem_write(SES+0x7398,b'\3\0');auto();start();turn(3,0x63,100);until(BAR//2);turn(3,0x63,300);step();turn(3,0x63,-300);until(BAR);stop();P=points(15);op(TOUCH,1);u.mem_write(SES+0x73f0,bytes(16))
check(P and op(CLEAR)==CLEARED and points(15)==[] and op(CLEAR)==NOTHING and op(UNDO)==BACK and points(15)==P and op(UNDO)==BACK and points(15)==[] and op(UNDO)==BACK and points(15)==P,"CLEAR: the chosen knob's automation goes; UNDO: it is back, and again as it was")
op(LEARN);turn(3,0x15d,500);main();check(ident(15)==0x15d and n(15)==0 and op(UNDO)==BACK and ident(15)==0x63 and points(15)==P,'another parameter learnt over written automation: UNDO brings both back')
op(TOUCH,2);check(op(CLEAR)==NOTHING,'nothing to clear')

# Step 123: CLEAR between IN and OUT.
def rng(a,b):u.mem_write(SES+0x73f0,struct.pack('<qq',int(a),int(b)))
def lane(l,pts):
 u.mem_write(LANES+l*16384,b''.join(struct.pack('<ii',*p) for p in pts));u.mem_write(BOX+96+2*l,struct.pack('<H',len(pts)));u.mem_write(BOX+20+l,bytes([(u.mem_read(BOX+20+l,1)[0]+2)&255]))
 w=l//12;h=struct.unpack('<H',u.mem_read(BOX+12+2*w,2))[0];u.mem_write(BOX+12+2*w,struct.pack('<H',h|1<<l%12))
op(TOUCH,1);Q=[(i*BAR//4,(i*37%19-9)*100) for i in range(33)];lane(15,Q);rng(2*BAR+100,4*BAR+300);r=op(CLEAR);X=points(15)
check(r==RANGE and all(abs(f(X,t)-f(Q,t))<2 for t in [*range(0,2*BAR+99,53),*range(4*BAR+300,8*BAR,53)]) and not [p for p in X if 2*BAR+100<p[0]<4*BAR+300] and sorted(X,key=lambda p:p[0])==X,'CLEAR with a range: only between IN and OUT, the rest exactly as it was')
check(op(UNDO)==BACK and points(15)==Q,'UNDO');rng(9*BAR,10*BAR);check(op(CLEAR)==NOTHING and points(15)==Q,'a range without points: nothing');rng(0,0)

# DRAW: the finger. The timeline's lines are from y=17 up, 100 px high here.
GEO=0x24014000;u.mem_write(GEO,struct.pack('<8i',10,280,129,0,0,8*BAR,12,4))
def draw(t,v,first=0,lo=-1000,hi=1000):return call(u,A4['auto_draw'],GEO,int(t),17+round((v-lo)*100/(hi-lo)),first)
hit=lambda P,t,v:abs(f(P,t)-v)<=10 or any(a==t and abs(b-v)<=10 for a,b in P)   # at a step: either side
line=[(int(3*BAR+i*300),500-i*40) for i in range(12)];rr=[draw(t,v,i==0) for i,(t,v) in enumerate(line)];X=points(15)
check(set(rr)=={OK} and all(hit(X,t,v) for t,v in line) and all(abs(f(X,t)-f(Q,t))<2 for t in [*range(0,3*BAR-1,53),*range(line[-1][0]+1,8*BAR,53)]) and sorted(X,key=lambda p:p[0])==X,'DRAW to the right: the line is the finger\'s, before and after it as it was')
check(op(UNDO)==BACK and points(15)==Q,'UNDO takes the whole stroke');[draw(t,v,i==0) for i,(t,v) in enumerate(line[::-1])];Y=points(15)
check(all(hit(Y,t,v) for t,v in line) and all(abs(f(Y,t)-f(Q,t))<2 for t in [*range(0,3*BAR-1,53),*range(line[-1][0]+1,8*BAR,53)]) and sorted(Y,key=lambda p:p[0])==Y,'and to the left')
[draw(*p) for p in line];Z=points(15);check(all(hit(Z,t,v) for t,v in line) and len(Z)<=len(Y)+4 and all(abs(f(Z,t)-f(Q,t))<2 for t in range(line[-1][0]+1,8*BAR,53)),'back and forth in one stroke: no points left over (%d, %d)'%(len(Y),len(Z)))
W=points(15);draw(5*BAR,0,1);draw(5*BAR,300);draw(5*BAR,-300);check(points(15)==W and op(UNDO)==BACK and points(15)==Q,'a tap or straight up writes nothing, and UNDO is still the last stroke')
op(UNDO);draw(5*BAR,0,1);draw(5*BAR,-300);draw(5*BAR+500,-300);R=points(15);check(abs(f(R,5*BAR+250)+300)<=10 and all(abs(f(R,t)-f(W,t))<2 for t in [*range(0,5*BAR-1,53),*range(5*BAR+501,8*BAR,53)]),'then sideways: from the height it came to')
lane(15,[]);draw(BAR,-200,1);draw(2*BAR,600);check(points(15)==[(BAR,-200),(2*BAR,600)],'on an empty knob');op(TOUCH,3)
check(ident(39) or draw(0,0,1)==FIRST,'a free knob: LEARN FIRST')

# Turned in REC while stopped: written from where Play starts.
call(u,A4['auto_clear']);main();turn(3,0x63,0);main();turn(3,0x63,50);main();auto();main();start();until(BAR//4);stop();check(n(15)==0,'turned before REC: nothing written')
main();turn(3,0x63,-400);main();knob(3,-20000);main();check(n(15)==0,'turned in REC, stopped: nothing yet');start(BAR);until(2*BAR);stop()
check(n(15) and n(3) and at(15,1.5*BAR)==-400 and at(3,1.5*BAR)==-20000 and points(15)[0][0]<=BAR+60,'Play: written from there, until Stop');P=points(15);start(3*BAR);until(4*BAR);stop();check(points(15)==P,'the next Play only plays')
turn(3,0x63,-100);main();auto();auto();main();start(5*BAR);until(6*BAR);stop();check(points(15)==P,'REC off in between: forgotten')
call(u,A4['auto_clear']);main();auto()
auto()

# The project.
auto();start();until(3*BAR,mover(9,lambda p:-int(30000+29000*math.sin(p/700))//100*100));knob(0,-60000);until(3.2*BAR);knob(0,6000);until(3.5*BAR);stop();op(TOUCH,2);op(LEARN);turn(3,0xdb,77);main();op(TOUCH,3);op(LEARN);turn(3,0x1bb,77);main()
start();turn(3,0xdb,100);until(BAR//2);turn(3,0xdb,300);step();turn(3,0xdb,0);until(BAR);stop()
keep={c:points(c) for c in range(48)};ids=[ident(l) for l in range(48)]
STR=[0x24070000]
def s(t):a=STR[0];u.mem_write(a,t+b'\0');STR[0]+=0x40;return a
el=lambda x:call(u,u32(u,u32(u,x)),x) if x else 0
def newdoc(d):
 call(u,0x81078c0,d,1,0);r=el(call(u,0x8106c92,d,call(u,0x8107b16,d,s(b'document'))));return el(call(u,0x8106c92,r,call(u,0x8107b16,d,s(b'session'))))
w32(u,0x30000088,0xc1c00000);w32(u,0x3000008c,0xc0c00000);w32(u,0x30000090,0)   # stock's work memory, from the top of the heap down
sess=newdoc(0x24060000)
call(u,A4['auto_save'],sess,0x24060000,count=30000000)
check(call(u,0x8106ae8,sess,s(b'autom'))!=0,'<autom> in the project')
call(u,0x8120264,SETTINGS,0x2ac,0)
call(u,A4['auto_load'],sess,count=30000000)
if {c:points(c) for c in range(48)}!=keep:print([(c,len(keep[c]),len(points(c)),keep[c][:4],points(c)[:4]) for c in range(48) if keep[c]!=points(c)])
check({c:points(c) for c in range(48)}==keep and sum(map(len,keep.values()))>60 and not on(),'all %d points of %d tracks come back exactly; READ after a load'%(sum(map(len,keep.values())),sum(1 for v in keep.values() if v)))
check(mode()==READ and [ident(l) for l in range(48)]==ids and ids[27]==0xdb and ids[39]==0x1bb,'and what the knobs are, also without points')
call(u,A4['auto_wipe']);check(not any(n(c) for c in range(48)) and [ident(l) for l in range(48)]==ids,'New from a template: the points go, the knobs stay')
call(u,A4['auto_load'],sess,count=30000000)
e2=newdoc(0x24064000);call(u,A4['auto_load'],e2);check(all(n(c)==0 for c in range(12)),'a project without automation has none')
call(u,A4['auto_save'],e2,0x24064000);check(call(u,0x8106ae8,e2,s(b'autom'))==0,'and saves none')
print('%d checks'%H.checks)
