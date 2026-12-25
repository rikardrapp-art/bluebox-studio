"""External insert on Out 2 (EXT_INSERT.md). The patched firmware's own code
runs: the sidechain duck node's process pointer, the stock bus helpers and
the output node wrapper; only the two native node bodies are stubbed, to see
what they receive. The settings part runs the stock definition, default and
row-list builders."""
from firmware_harness import *
import firmware_harness as H
D7=M['symbols']['duck7'];C7=M['symbols']['cue7'];C4=M['symbols']['4'];PC=M['symbols']['pcm4']
TR2,RET2,TR3,RET3,POS2,POS3=0x1d1,0x1d2,0x1d3,0x1bf,0x1da,0x1db
P6,P6L,P6R,P6S=20,21,22,23   # returns In6, In6L, In6R, In6 L+R
OUT=0xc0001000;NODE=0xc0002000;VT=0x806a98c;BANK=0xc0010000;LINK=0x38800648
MAIN=CTX+0x150e4;INPUT=CTX+0x158a0;MODE=CTX+0x16552;DTCM=0x20004000;TRP=0x24010000
Q12=CTX+12*0x604+4;Q24=CTX+24*0x604+4
check(u32(machine(stock),VT+12)==0x804dc81 and u32(machine(patched),VT+12)==D7['ext_duck_process']|1,'the sidechain duck node (after EQ and gate) runs the insert first')
def close(a,b,e=1e-5):return len(a)==len(b) and all(abs(x-y)<=e for x,y in zip(a,b))
class Box:
 def __init__(s,stereo,limit=0x100000,full=False):
  u=s.u=machine(patched,double=True);s.out=None;s.duck=[]
  stub(u,0x804dc80,lambda u:(s.duck.append(u.reg_read(UC_ARM_REG_R0)),u.reg_write(UC_ARM_REG_R0,1)))
  stub(u,0x804e21c,lambda u:u.reg_write(UC_ARM_REG_R0,1))
  w32(u,0x240006c0,0x1f800-64 if full else 0)   # the stock allocator's DTCM pool: room, as on the box, or full; the allocator itself is not stubbed
  w32(u,0x24000004,BANK);w32(u,0x24000000,BANK+limit)
  u.mem_write(BANK,b'\xa5'*4096);u.mem_write(0x20000000,b'\xa5'*0x8000);u.mem_write(LINK,b'\x5a'*24)
  u.mem_write(0x38800400,b'\x77'*0x248);u.mem_write(0x38800680,b'\x77'*64)
  call(u,D7['ext_allocate'])
  w32(u,OUT+0x18,12);w32(u,CTX,TRP);s.mode(stereo)
  s.set([(POS2,1),(POS3,1)]);call(u,C7['cue_out_process'],OUT,CTX);s.set(())
  for i in range(24):
   for base in (MAIN,INPUT):s.bus(base+20*i,None) if base==MAIN or i<6 else None
 def mode(s,stereo):s.u.mem_write(MODE,bytes([stereo]))
 def addr(s,b):k=(b-MAIN)//20 if b<INPUT else 24+(b-INPUT)//20;return DTCM+k*256,DTCM+k*256+128
 def bus(s,b,l,r=None):
  a,c=s.addr(b)
  if l is None:
   s.u.mem_write(a,struct.pack('<64f',*[9.]*64));s.u.mem_write(b,struct.pack('<IIIIBBxx',32,32,a,c,1,0));return
  s.u.mem_write(a,struct.pack('<32f',*l));s.u.mem_write(c,struct.pack('<32f',*(r if r is not None else [7.]*32)))
  s.u.mem_write(b,struct.pack('<IIIIBBxx',32,32,a,c,0,int(r is not None)))
 def read(s,b):
  _,n,a,c,silent,st=struct.unpack('<IIIIBBxx',s.u.mem_read(b,20))
  if silent:return None
  l=list(struct.unpack('<32f',s.u.mem_read(a,128)));return (l,list(struct.unpack('<32f',s.u.mem_read(c,128)))) if st else (l,)
 def set(s,evs,clk=()):
  for q,t,items in ((Q12,12,evs),(Q24,24,clk)):
   for i,(pid,v) in enumerate(items):s.u.mem_write(q+24*i,struct.pack('<B7xIHHiI',0x39,t,pid,0,v,0))
   w32(s.u,q+0x600,len(items))
 def block(s,tracks,inputs={},sends=None,evs=(),clk=()):
  """tracks/inputs: index -> None (silent), (l,) or (l,r); returns track buses, bus 16, bus 17"""
  for i in range(6):s.bus(INPUT+20*i,*(inputs.get(i) or (None,)))
  for b in (16,17):s.bus(MAIN+20*b,*(sends or ([.1]*32,)))
  out={}
  for ch,v in tracks.items():
   s.bus(MAIN+20*ch,*(v or (None,)))
   w32(s.u,NODE,VT);w32(s.u,NODE+0x18,ch);s.u.mem_write(NODE+0x1e,struct.pack('<H',ch))
   call(s.u,u32(s.u,VT+12),NODE,CTX);out[ch]=s.read(MAIN+20*ch)
  s.set(evs,clk);call(s.u,C7['cue_out_process'],OUT,CTX);s.set(())
  return out,s.read(MAIN+320),s.read(MAIN+340)
 def settle(s,tracks,inputs={},n=20,**k):
  for i in range(n):r=s.block(tracks,inputs,**(k if i==0 else {}))
  return r
A=[.4]*32;B=[-.2]*32;X=[.01*i for i in range(32)];Y=[-.02*i for i in range(32)];DC=([.1]*32,)

# Off: nothing is touched.
b=Box(1);t,o,o3=b.settle({0:(A,B),5:None})
check(t[0]==(A,B) or close(t[0][0],A) and close(t[0][1],B),'Off: the track is unchanged')
check(t[5] is None and len(o)==1 and close(o[0],DC[0]),'Off: a silent track stays silent, OUT2 keeps the sends')
check(len(b.duck)==40,'the stock sidechain duck still runs, once per track and block')
check(b.u.mem_read(0x38800400,0x248)==b'\x77'*0x248 and b.u.mem_read(0x38800680,64)==b'\x77'*64,'gate bank and diagnostics next to the settings are untouched')

# Stereo insert.
t,o,o3=b.settle({3:(A,B),4:(A,)},{5:(X,Y)},evs=[(TR2,4),(RET2,P6)])
check(close(o[0],A) and close(o[1],B),'Stereo: track 4 left and right leave on Out 2 left and right, instead of the sends')
check(close(t[3][0],X) and close(t[3][1],Y),'Stereo: In6 left and right replace the track')
check(close(t[4][0],A) and len(t[4])==1,'other tracks are unchanged (mono stays mono)')
check(len(o3)==1 and close(o3[0],DC[0]),'Stereo: OUT3 is untouched')
t,o,_=b.settle({3:(A,)},{5:(X,Y)})
check(close(o[0],A) and close(o[1],A) and close(t[3][0],X) and close(t[3][1],Y),'mono track, stereo insert: the same signal on both outputs, stereo back')
t,o,_=b.settle({3:None},{5:(X,Y)})
check(close(o[0],[0.]*32) and close(o[1],[0.]*32) and close(t[3][0],X) and close(t[3][1],Y),'silent track: silence out, the effect tail still comes back')
t,o,_=b.settle({3:(A,B)},{})
check(close(t[3][0],[0.]*32) and close(t[3][1],[0.]*32) and close(o[0],A),'nothing on the return: the track is silent, the send goes on')
for v in range(24):
 src={i:([.1*(i+1)]*32,[-.3*(i+1)]*32) for i in range(6)}
 t,_,_=b.settle({3:(A,B)},src,evs=[(RET2,v)]);g=.1*(v//4+1)
 want=((g,-3*g),(g,g),(-3*g,-3*g),(-g,-g))[v%4]
 if not(close(t[3][0],[want[0]]*32) and close(t[3][1],[want[1]]*32)):raise AssertionError('return %d'%v)
check(True,'all 24 returns: In1..In6 as stereo, L, R or (L+R)/2 on both sides')

# Mono inserts.
b=Box(0);src={5:(X,Y)}
t,o,o3=b.settle({0:(A,),1:(B,),2:(A,B)},src,evs=[(TR2,1),(RET2,P6L),(TR3,2),(RET3,P6R)])
check(len(o)==1 and close(o[0],A) and len(o3)==1 and close(o3[0],B),'Mono: track 1 on OUT2 (left), track 2 on OUT3 (right), at full level')
check(len(t[0])==1 and close(t[0][0],X) and len(t[1])==1 and close(t[1][0],Y),'Mono: In6L and In6R come back, mono tracks stay mono: one input carries two inserts')
t,o,_=b.settle({2:(A,B)},src,evs=[(TR2,3),(TR3,0)])
check(close(o[0],[.1]*32) and close(t[2][0],X) and close(t[2][1],X),'stereo track, mono insert: (L+R)/2 out, the return on both sides')
t,o,_=b.settle({2:(A,B)},src,evs=[(RET2,P6)])
check(close(o[0],[.1]*32) and close(t[2][0],X) and close(t[2][1],Y),'stereo track, mono send, stereo return: the effect\'s stereo image')
t,o,_=b.settle({2:(A,)},src)
check(close(o[0],A) and close(t[2][0],X) and close(t[2][1],Y),'mono track, mono send, stereo return: the track becomes stereo')
b=Box(0);t,o,o3=b.settle({7:(A,)},{0:(X,Y)},evs=[(TR2,8),(RET2,1),(TR3,8),(RET3,2)])
check(close(o[0],A) and close(o3[0],X) and close(t[7][0],Y),'both inserts on one track: two effects in series')

# Mode, clock and Off.
b=Box(1);b.settle({0:(A,B)},src,evs=[(TR2,1),(RET2,P6),(TR3,2)])
t,o,o3=b.settle({0:(A,B),1:(A,)},src)
check(close(t[1][0],A) and close(o3[0],DC[0]),'Stereo: an OUT3 Insert left from Mono is not used')
b.mode(0);t,o,o3=b.settle({0:(A,B),1:(A,)},src)
check(close(o[0],[.1]*32) and close(o3[0],A) and close(t[1][0],Y),'changing OUT2 Mode to Mono: one insert on each side')
t,o,o3=b.settle({0:(A,B),1:(B,)},src,clk=[(0x111,6)])
check(close(t[1][0],B) and close(t[0][0],X) and close(o[0],[.1]*32),'Mono, Clk Out R on: the clock wins OUT3, track 2 sounds as usual, the OUT2 insert goes on')
check(all(x in (0.,1.) for x in o3[0]),'Mono, Clk Out R on: no audio on OUT3')
b.mode(1);t,o,_=b.settle({0:(A,B)},src)
check(close(t[0][0],A) and close(t[0][1],B),'Stereo with a clock on either side: the insert is off, the track sounds as usual')
b.settle({0:(A,B)},src,clk=[(0x111,0)]);t,o,_=b.settle({0:(A,B)},src)
check(close(t[0][0],X) and close(o[1],B),'clock Off again: the insert is back')
t,o,_=b.settle({0:(A,B)},src,evs=[(TR2,0)])
check(close(t[0][0],A) and len(o)==1 and close(o[0],DC[0]),'Off: the track and the sends are back')
t,_,_=b.settle({0:(A,B)},src,evs=[(TR2,13),(RET2,99)])
check(close(t[0][0],A),'a track out of range is Off')

# Fades: no jump larger than a 5 ms ramp, in and out and between tracks.
b=Box(1);one=[1.]*32;track=[];send=[]
for i in range(60):
 t,o,_=b.block({0:(one,one),1:(one,one)},{5:([-1.]*32,[-1.]*32)},sends=([0.]*32,),evs={5:[(TR2,1)],30:[(TR2,2)]}.get(i,()))
 track+=t[0][0];send+=o[0]
check(max(abs(x-y) for x,y in zip(track,track[1:]))<=2/240+1e-5 and min(track)<-.999 and track[-1]==1.,'in and out: the track fades over 5 ms, no clicks')
check(max(abs(x-y) for x,y in zip(send,send[1:]))<=1/240+1e-5 and max(send)>.999,'the send fades the same way when the insert moves to another track')

# Ins Pos Input: the real input node and recorder; the recorder's sink and its
# next node (the players) are stubbed.
INP,REC,SINK,NXT,MIX=0xc0003000,0xc0004000,0xc0005000,0xc0005100,0xc0006000
class Rec(Box):
 def __init__(s,stereo):
  Box.__init__(s,stereo);u=s.u;s.takes=[];s.played=[]
  call(u,0x804d33c,INP);call(u,0x8055864,REC)
  for o in (INP,REC):w32(u,o+0x18,12)
  w32(u,INP+8,REC);w32(u,REC+8,NXT);w32(u,NXT,NXT+0x40);w32(u,NXT+0x4c,0x80dfe01)
  stub(u,0x80dfe00,lambda u:(s.played.append(s.read(MAIN)),u.reg_write(UC_ARM_REG_R0,1)))
  w32(u,REC+0x50,SINK);w32(u,SINK,SINK+0x40);w32(u,SINK+0x40,0x80dfe41)
  def sink(u):
   rg=u.reg_read;n=u32(u,rg(UC_ARM_REG_SP));rd=lambda p:list(struct.unpack('<%df'%n,u.mem_read(p,4*n))) if p else None
   s.takes.append((rg(UC_ARM_REG_R1),rd(rg(UC_ARM_REG_R2)),rd(rg(UC_ARM_REG_R3))))
  stub(u,0x80dfe40,sink)
  w32(u,MIX,0x806af2c);w32(u,0x3880066c,MIX)
  u.mem_write(TRP+0x38,b'\1');u.mem_write(TRP+0x143,b'\1')   # playing and recording
  s.events=[(12,0x113,12),(12,0x18b,0),(0,3,0),(1,3,0),(0,0x112,2),(0,0x162,1),(0,0x16a,7)]   # 12 tracks, Pre Fader; track 1: 0 dB, In1L, armed, take 7
  s.evs=[(POS2,0),(POS3,0)]
 def go(s,inputs,evs=(),n=40,track=()):
  evs=s.evs+list(evs);s.evs=[]
  for k in range(n):
   for i in range(6):s.bus(INPUT+20*i,*(inputs.get(i) or (None,)))
   s.bus(MAIN,None)
   for b in (16,17):s.bus(MAIN+20*b,[.1]*32)
   q=[(t,i,v) for t,i,v in s.events]+list(track);s.events=[];track=()
   for j,(t,i,v) in enumerate(q):s.u.mem_write(Q12+24*j,struct.pack('<B7xIHHiI',0x39,t,i,0,v,0))
   w32(s.u,Q12+0x600,len(q))
   del s.takes[:];del s.played[:];call(s.u,u32(s.u,0x806a924),INP,CTX)
   heard=s.played[0];w32(s.u,NODE,VT);w32(s.u,NODE+0x18,0);s.u.mem_write(NODE+0x1e,b'\0\0')
   call(s.u,u32(s.u,VT+12),NODE,CTX);after=s.read(MAIN)
   s.set(evs if k==0 else ());call(s.u,C7['cue_out_process'],OUT,CTX);s.set(())
  return s.takes[-1] if s.takes else None,heard,after,s.read(MAIN+320),s.read(MAIN+340)
E=([.3]*32,[-.1]*32)
b=Rec(1);take,heard,_,o,_=b.go({0:(A,B),5:E},n=80)
check(take==(7,heard[0],None) and close(heard[0],A) and len(heard)==1 and close(o[0],DC[0]),'no insert: the input is recorded and played on as stock')
take,heard,after,o,_=b.go({0:(A,B),5:E},[(TR2,1),(RET2,P6)])
check(close(o[0],A) and close(o[1],A),'Input: the track\'s input (In1L) leaves on both sides of Out 2')
check(take[0]==7 and close(take[1],E[0]) and close(take[2],E[1]),'Input, return In6: a mono track records the effect in stereo')
check(close(heard[0],E[0]) and close(heard[1],E[1]) and after==heard,'monitoring hears the effect once: nothing is added after the player')
check(b.u.mem_read(MIX+0x26,1)[0]==3,'the mixer (Post Fader) takes the track as stereo too')
for r,want in ((P6L,.3),(P6R,-.1),(P6S,.1)):
 take,heard,_,_,_=b.go({0:(A,B),5:E},[(RET2,r)])
 if not(close(take[1],[want]*32) and take[2] is None and len(heard)==1):raise AssertionError(r)
check(b.u.mem_read(MIX+0x26,1)[0]==1,'Input, return In6L, In6R, In6 L+R: a mono take of the left, the right or (L+R)/2')
take,heard,_,_,_=b.go({0:(A,B),5:E},track=[(0,0x112,1)]);
check(close(take[1],[.1]*32) and close(take[2],[.1]*32),'stereo Source, L+R return: both sides of the stereo take the same')
take,heard,_,o,_=b.go({5:E})
check(close(o[0],[0.]*32) and close(heard[0],[.1]*32),'silent input: the effect tail still comes back and is recorded')
take,heard,_,o,_=b.go({0:(A,B),5:E},[(TR2,0)])
check(close(take[1],A) and close(take[2],B) and close(o[0],DC[0]),'Off: the dry input again')
b.go({0:(A,B),5:E},[(TR2,1),(RET2,P6)],track=[(0,0x112,2)]);take,_,_,_,_=b.go({0:(A,B),5:E},[(TR2,2)])
check(close(take[1],A) and take[2] is None and b.u.mem_read(MIX+0x26,1)[0]==1,'insert moved to another track: the track records in mono as before')
b.go({0:(A,B),5:E},[(TR2,1)]);take,heard,_,o,_=b.go({0:(A,B),5:E},track=[(0,0x112,0)])
check(take is None and heard is None and close(o[0],[0.]*32),'no Source: nothing is sent, returned or recorded')
# Step 87: a track with the return as Source hears silence there while the insert runs.
b=Rec(1);b.events+=[(1,0x112,16)]   # track 2: Source In6
_,_,_,_,_=b.go({0:(A,B),5:E},[(TR2,1),(RET2,P6)]);t2=b.read(MAIN+20)
check(t2 is None,'insert returns on In6: track 2 with Source In6 is silent, no second copy')
b.go({0:(A,B),5:E},[(RET2,P6L)]);t2=b.read(MAIN+20)
check(close(t2[0],[0.]*32) and close(t2[1],E[1]),'return In6L: track 2 (In6) keeps the right side only')
b.go({0:(A,B),5:E},track=[(1,0x112,18)]);t2=b.read(MAIN+20)
check(close(t2[0],E[1]) and len(t2)==1,'track 2 on In6R: untouched')
b.go({0:(A,B),5:E},[(TR2,0)],track=[(1,0x112,16)]);t2=b.read(MAIN+20)
check(close(t2[0],E[0]) and close(t2[1],E[1]),'insert Off: track 2 hears In6 again')
b=Rec(1);take,heard,after,o,_=b.go({0:(A,B),5:E},[(TR2,1),(RET2,P6),(POS2,1)])
check(close(take[1],A) and take[2] is None and close(heard[0],A) and close(after[0],E[0]),'Ins Pos Track: the take is dry and mono, the effect comes after')
b=Rec(0);take,heard,_,o,o3=b.go({0:(A,B),5:E},[(TR3,1),(RET3,P6R)])
check(close(o3[0],A) and close(o[0],DC[0]) and close(take[1],E[1]) and take[2] is None,'Mono, OUT3 Insert on the input: out on Out 2 right, In6R recorded')

# Post Fader on a mono track: both sides, through the patched mixer call.
u=b.u;b.bus(MAIN,A,B);p=call(u,D7['ext_post_mono'],MAIN);check(close(struct.unpack('<32f',u.mem_read(p,128)),[.1]*32) and u.mem_read(MAIN+17,1)[0]==0,'Post Fader, a mono track made stereo: (L+R)/2')
b.bus(MAIN,A);p=call(u,D7['ext_post_mono'],MAIN);check(close(struct.unpack('<32f',u.mem_read(p,128)),A),'Post Fader, a mono track: as stock')
b.bus(MAIN,None);p=call(u,D7['ext_post_mono'],MAIN);check(struct.unpack('<32f',u.mem_read(p,128))==(0.,)*32,'Post Fader, a silent track: silence')
src={5:(X,Y)}

# No room in the DTCM pool, and cleared settings.
b=Box(1,full=True);t,o,_=b.settle({0:(A,B)},src,evs=[(TR2,1)])
check(u32(b.u,0x240006c0)==0x1f800-64 and u32(b.u,0x24000004)==BANK and close(t[0][0],A) and close(o[0],DC[0]),'no room at boot: nothing allocated, the insert stays Off')
b=Box(1);b.settle({0:(A,B)},src,evs=[(TR2,1)]);size=u32(b.u,0x240006c0)
check(u32(b.u,0x24000004)==BANK,'the shared SDRAM arena is left alone')
b.u.mem_write(0x20000000,bytes(size));t,_,_=b.settle({0:(A,B)},src)
check(size<=640+7000 and close(t[0][0],X),'a cleared block (%d bytes) starts again from the settings'%size)

# Step 91: the insert, Post Bypass and FX duck blocks come from the stock
# DTCM pool (the stock allocator serves small blocks there); the shared SDRAM
# arena is left to stock: a block taken from it at boot (steps 86-90) made the
# box crash later, when inputs were changed. Memory as the stock start code
# leaves it (its copy table at 0x08040520): arena 0xc0000000..0xc4000000, DTCM empty.
data0,ram0,ram1=struct.unpack_from('<3I',stock,0x520)
def booted():
 u=machine(patched,double=True);u.mem_map(0xc2000000,0x2000000);u.mem_write(ram0,bytes(u.mem_read(data0,ram1-ram0)));return u   # all 64 MB of SDRAM
u=booted();check((u32(u,0x24000000),u32(u,0x24000004),u32(u,0x240006c0))==(0xc4000000,0xc0000000,0),'boot: arena 0xc0000000..0xc4000000, DTCM pool empty')
for used in (0,0x8000,0x1f800-0x4000-0x2000):
 u=booted();w32(u,0x240006c0,used);call(u,D7['duck_allocate'])
 e,d,r,top=u32(u,LINK+4),u32(u,0x38800e64),u32(u,0x3880065c),u32(u,0x240006c0)
 check(u32(u,LINK)==0x45494e31 and u32(u,0x38800e60)==0x4455434b and 0x20000000+used<=e<r<d<0x20000000+top<=0x2001f800-0x4000 and u32(u,0x24000004)==0xc0000000,'boot with %#x of the DTCM pool used: insert, Post Bypass and FX duck blocks there, the arena untouched'%used)
u=booted();w32(u,0x240006c0,0x1f800-0x4000-0x1000);call(u,D7['duck_allocate'])
check(u32(u,LINK)==0x45494e31 and u32(u,0x38800e60)==0x4455434b and u32(u,0x3880065c)==0 and u32(u,0x240006c0)<0x1f800 and u32(u,0x24000004)==0xc0000000,'less than 16 KB would be left after Post Bypass: it is not taken; the insert and the ducks are')
u=booted();w32(u,0x240006c0,0x1f800-0x40);call(u,D7['duck_allocate'])
check(u32(u,LINK)==0 and u32(u,0x38800e64)==0 and u32(u,0x240006c0)==0x1f800-0x40 and u32(u,0x24000004)==0xc0000000,'a full DTCM pool: nothing allocated, nothing from the arena')

# The whole start: the real delay constructor with every block before ours, the real allocator, then the insert.
u=booted();stub(u,0x8052478,lambda u:u.reg_write(UC_ARM_REG_R0,42));call(u,M['symbols']['delay7']['dly_construct'],0xc1800000,count=200000000)
e=struct.unpack('<2I',u.mem_read(LINK,8))
check(e[0]==0x45494e31 and 0x20000000<=e[1]<0x2001f800 and u32(u,0x38800e60)==0x4455434b and u32(u,0x38800e64)>e[1],'after the real delay constructor from boot: insert block at %#x in DTCM, FX duck linked'%e[1])
b=Box(1);b.u.mem_write(LINK,bytes(24));w32(b.u,0x24000000,0xc4000000);w32(b.u,0x24000004,BANK);call(b.u,D7['ext_allocate'])
t,o,_=b.settle({0:(A,B),1:(B,)},src,evs=[(TR2,1),(RET2,P6),(POS2,1)])
check(close(o[0],A) and close(o[1],B) and close(t[0][0],X) and close(t[0][1],Y) and close(t[1][0],B),'with the limit of the box: the track leaves on Out 2 in place of the sends, In6 replaces it')

# Cost of an unused insert, per track: a test in front of the stock node.
b=Box(1);b.block({0:(A,)});n=[0];h=b.u.hook_add(UC_HOOK_CODE,lambda *a:n.__setitem__(0,n[0]+1),begin=D7['ext_duck_process']&~1,end=(D7['ext_duck_process']&~1)+200)
w32(b.u,NODE+0x18,0);call(b.u,D7['ext_duck_process'],NODE,CTX);b.u.hook_del(h)
check(n[0]<=20,'Off: %d instructions per track and block'%n[0])

# Settings: definitions, defaults, rows, knob path.
SES=0x300173d0;u=machine(patched);heap=[0xc0010000]
def alloc(u):a=heap[0];heap[0]=(a+u.reg_read(UC_ARM_REG_R0)+15)&~15;u.reg_write(UC_ARM_REG_R0,a)
stub(u,0x8103128,alloc);call(u,0x8134cb8,0)
def cs(a):return bytes(u.mem_read(a,32)).split(b'\0')[0].decode()
def definition(i):
 d=struct.unpack('<HHIIIIII',u.mem_read(0xc0010000+i*28,28));return d[0],d[1]&255,cs(d[2]),[cs(u32(u,d[3]+4*k)) for k in range(d[4])],cs(d[7])
ins=[n for i in range(1,7) for n in ('In%d'%i,'In%dL'%i,'In%dR'%i,'In%d L+R'%i)];trk=['Off']+['Track %d'%i for i in range(1,13)];pos=['Input','Track']
IDS=(TR2,POS2,RET2,TR3,POS3,RET3)
check([definition(i) for i in IDS]==[(TR2,5,'OUT2 Insert:',trk,'o2instrk'),(POS2,5,'OUT2 Ins Pos:',pos,'o2inspos'),(RET2,5,'OUT2 Return:',ins,'o2insret'),(TR3,5,'OUT3 Insert:',trk,'o3instrk'),(POS3,5,'OUT3 Ins Pos:',pos,'o3inspos'),(RET3,5,'OUT3 Return:',ins,'o3insret')],'six settings: tracks, Input or Track, and each input as a pair, L, R or L+R')
u.mem_write(0x24010000,b'\x02');call(u,0x81202b8,SES+0xe78,0x24010000)
def get(i):return call(u,0x8120234,SES+0xe78,i)
def put(i,v):call(u,0x8120264,SES+0xe78,i,v)
check([get(i) for i in IDS]==[0,0,P6,0,0,P6R],'a new or older project: both Off, Input, returns In6 and In6R')
n,cap=struct.unpack('<HH',u.mem_read(SES+0xe78+10,4));check(n<cap,'the main set has room (%d of %d)'%(n,cap))
LIST=0x24020000;CELL=0x24011800;APPV=0xc0400000;EDIT=APPV+0x1e978
w32(u,0x3000d9fc,APPV);w32(u,EDIT,0x814ca10)
def rows(fn=C4['ext_rows'],cell=12):
 u.mem_write(CELL,struct.pack('<H',cell));call(u,fn,SES,CELL,LIST);k=u32(u,LIST)
 return [struct.unpack('<H6xi',u.mem_read(LIST+4+12*i,12)) for i in range(k)]
put(TR2,4);put(RET3,P6L)
put(0x18c,1);st=rows(0x8121cf4);r=rows();i=[x for x,_ in r].index(0x18c)
check(r[i+1:i+4]==[(TR2,4),(POS2,0),(RET2,P6)] and r[:i+1]+r[i+8:]==st,'Stereo: OUT2 Insert, Ins Pos and Return under OUT2 Mode, every stock row in place')
put(0x18c,0);st=rows(0x8121cf4);r=rows()
check(r[i+1:i+7]==[(TR2,4),(POS2,0),(RET2,P6),(TR3,0),(POS3,0),(RET3,P6L)] and r[:i+1]+r[i+11:]==st,'Mono: the three OUT3 rows too')
check(rows(cell=13)==rows(0x8121cf4,13),'the other output pages are unchanged')
sent=[];stub(u,0x8124b44,lambda u:(sent.append((u.reg_read(UC_ARM_REG_R2),u.reg_read(UC_ARM_REG_R3))),put_now(u)))
def put_now(u):   # the stock knob path stores the value in the set
 a=u32(u,SES+0xe78+4)
 for k in range(struct.unpack('<H',u.mem_read(SES+0xe78+10,2))[0]):
  if struct.unpack('<H',u.mem_read(a+8*k,2))[0]==u.reg_read(UC_ARM_REG_R2):w32(u,a+8*k+4,u.reg_read(UC_ARM_REG_R3))
def knob(i,v):
 u.mem_write(EDIT+0xa3e2,b'\0');u.mem_write(CELL,struct.pack('<H',12));call(u,PC['pc_knob'],SES,CELL,i,v);return u.mem_read(EDIT+0xa3e2,1)[0]
check(knob(0x18c,1)==1 and knob(0x18c,1)==0 and knob(TR2,2)==0 and sent==[(0x18c,1),(0x18c,1),(TR2,2)],'every edit takes the stock path; only a changed OUT2 Mode rebuilds the page')

# Arming: the stock code makes the file; its channel count follows the return.
for c in range(12):u.mem_write(0x24010000,b'\x01');call(u,0x81202b8,SES+0xc08+c*48,0x24010000)
def tget(c,i):return call(u,0x8120234,SES+0xc08+c*48,i)
def tput(c,i,v):call(u,0x8120264,SES+0xc08+c*48,i,v)
files=[];closed=[]
stub(u,0x812326c,lambda u:None);stub(u,0x811f0fc,lambda u:None);stub(u,0x81438ac,lambda u:None);stub(u,0x8108784,lambda u:None);stub(u,0x8123090,lambda u:None)
stub(u,0x810a680,lambda u:files.append((u.reg_read(UC_ARM_REG_R1),u.reg_read(UC_ARM_REG_R3))))
stub(u,0x810a73c,lambda u:closed.append((u.reg_read(UC_ARM_REG_R0),u.reg_read(UC_ARM_REG_R1))))
SLOT=lambda c:SES+0x5f00+c*276
def arm(c,source,stereo=1,**v):
 """Disarm everything, set the insert, arm track c: the channels of its file."""
 for t in range(12):tput(t,0x162,0);u.mem_write(SLOT(t),bytes(276))
 u.mem_write(SES+0x7618,bytes(64))
 for i,x in zip(IDS,(0,0,P6,0,0,P6R)):put(i,x)
 for k,x in v.items():put(globals()[k],x)
 put(0x18c,stereo);tput(c,0x112,source);tput(c,0x162,1);del files[:];del closed[:]
 call(u,0x81247c8,SES,0);return [n for _,n in files]
check([arm(3,x) for x in range(1,19)]==[[2],[1],[1]]*6,'no insert: a stereo Source makes a stereo file, a mono one a mono file, as stock')
check(arm(3,0)==[],'no Source: no file')
check([arm(3,2,TR2=4,RET2=x) for x in (P6,P6L,P6R,P6S)]==[[2],[1],[1],[1]],'mono Source, insert on the input: stereo return In6 makes a stereo take, L, R and L+R a mono one')
check(arm(3,1,TR2=4,RET2=P6L)==[2],'stereo Source, mono return: still a stereo take')
check(arm(3,2,TR2=4,POS2=1)==[1] and arm(3,2,TR2=5)==[1],'Ins Pos Track, or another track: as stock')
check(arm(3,2,0,TR3=4,RET3=P6)==[2] and arm(3,2,1,TR3=4,RET3=P6)==[1],'OUT3 Insert counts in Mono only')
def edit(i,v,cell=12):
 del files[:];del closed[:];u.mem_write(CELL,struct.pack('<H',cell));call(u,PC['pc_knob'],SES,CELL,i,v);return closed[:],[n for _,n in files]
def edit_set(i,v):return edit(i,v)
arm(3,2,TR2=4,RET2=P6L);take=u32(u,SLOT(3)+4)
check(edit(RET2,P6)==([(0x3000ab38,take)],[2]) and u.mem_read(SLOT(3),1)[0]==1,'armed, return changed from In6L to In6: the empty file is closed and made again in stereo')
# No free take (0x08124004 is the stock search): the slot is left exactly as the stock disarm leaves it.
def slot_after(how):
 arm(3,2,TR2=4,RET2=P6L);t=u32(u,SLOT(3)+4);u.mem_write(SLOT(3)+18,b'x')
 if how=='stock':tput(3,0x162,0);call(u,0x81247c8,SES,0)
 else:
  old=bytes(u.mem_read(0x8124004,4));u.mem_write(0x8124004,bytes.fromhex('00207047'));u.ctl_flush_tb();edit(RET2,P6);u.mem_write(0x8124004,old);u.ctl_flush_tb()
 return bytes(u.mem_read(SLOT(3),20)),u.mem_read(SES+0x7618+t,1)[0]
check(slot_after('stock')==slot_after('ours'),'closing the file leaves the track as the stock disarm does')
arm(3,2,TR2=4,RET2=P6)
check(edit(RET2,16)==([],[]) and edit(RET2,P6S)[1]==[1] and edit(POS2,1)==([],[]),'changes that keep the channel count leave the file alone')
u.mem_write(SES+0x73d7,b'\1');old=get(RET2)
check(edit(RET2,P6)==([],[]) and get(RET2)==old and edit(0x18c,0)==([],[]) and get(0x18c)==1,'while recording the insert and OUT2 Mode stay as they are')
put(TR2,0);edit(0x18c,0);check(get(0x18c)==0,'without an insert OUT2 Mode can be changed as before');u.mem_write(SES+0x73d7,b'\0')
print('External insert checks:',H.checks)
