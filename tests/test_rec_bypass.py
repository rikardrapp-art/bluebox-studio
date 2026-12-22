"""Rec Source Post Bypass (REC_BYPASS.md). The patched firmware's own code
runs with the stock bus helpers (clear, add, frames, stereo) and the stock
graph bus lookup; the strip's native fader is stubbed (x0.5) to see what is
kept before pan, and the stock definition call to see the names."""
from firmware_harness import *
import firmware_harness as H
D7=M['symbols']['duck7'];C4=M['symbols']['4'];C7=M['symbols']['cue7']
BANK=0xc0010000;MAIN=CTX+0x150e4;DT=0x20004000;MIX=0xc0006000;PLAYER=0xc0007000;OUT=0xc0001000;GAIN=0xc0008000
Q12=CTX+12*0x604+4
def close(a,b,e=1e-6):return a is not None and len(a)==len(b) and all(abs(x-y)<=e for x,y in zip(a,b))
def bl_target(img,at):
 h1,h2=struct.unpack_from('<HH',img,at-0x8040000);s=(h1>>10)&1;j1=(h2>>13)&1;j2=(h2>>11)&1
 off=(s<<24)|((1-(j1^s))<<23)|((1-(j2^s))<<22)|((h1&1023)<<12)|((h2&2047)<<1)
 return (at+4+(off-(1<<25) if s else off))&0xffffffff
for at,old,new in ((0x080573c0,0x0804ce80,D7['rb_play_hook']),(0x0804f81a,0x08052198,D7['rb_fader']),
                   (0x08057590,0x08057098,D7['rb_voice']),(0x0805759e,0x08057098,D7['rb_voice']),
                   (0x0804fa38,0x0804ce18,D7['rb_stereo']),(0x0804fb8a,0x0804cd5c,D7['ext_post_mono']),(0x08135bf8,0x08134c38,C4['rec_source_def']),
                   (0x080575e6,0x08055c5c,D7['rb_input_hook']),(0x08057600,0x08055c5c,D7['rb_input_hook'])):
 if not(bl_target(stock,at)==old and bl_target(patched,at)==new&~1):raise AssertionError(hex(at))
check(True,'nine calls patched: the player\'s two direct voice renders, its voice add and its two copies of an armed track\'s input, the strip\'s fader and its two Post Fader takes, the Rec Source definition')

# The names: the stock definition call, captured.
u=machine();seen=[]
stub(u,0x8134c38,lambda u:seen.append((u.reg_read(UC_ARM_REG_R1),u.reg_read(UC_ARM_REG_R3),u32(u,u.reg_read(UC_ARM_REG_SP)))))
u.mem_write(0x2407e000,struct.pack('<II',2,0));sp=0x2407f000
def cstr(u,a):return bytes(u.mem_read(a,16)).split(b'\0')[0].decode()
u.reg_write(UC_ARM_REG_SP,sp);u.mem_write(sp,struct.pack('<II',2,0x81475c0))
u.reg_write(UC_ARM_REG_R0,0x24010000);u.reg_write(UC_ARM_REG_R1,0x18b);u.reg_write(UC_ARM_REG_R2,0x81475a4);u.reg_write(UC_ARM_REG_R3,0x806b37c)
u.reg_write(UC_ARM_REG_LR,RET|1);u.emu_start(C4['rec_source_def']|1,RET,count=100000)
pid,names,count=seen[0]
check(pid==0x18b and count==3 and [cstr(u,u32(u,names+4*i)) for i in range(3)]==['Pre Fader','Post Fader','Post Bypass'],'Rec Source: Pre Fader, Post Fader, Post Bypass (2)')

class Box:
 def __init__(s):
  u=s.u=machine(patched,double=True)
  w32(u,0x240006c0,0);w32(u,0x24000004,BANK);w32(u,0x24000000,BANK+0x100000)
  u.mem_write(0x38800648,b'\x5a'*24);call(u,D7['ext_allocate']);call(u,D7['duck_allocate'])
  w32(u,OUT+0x18,12);w32(u,CTX,0x24010000)
  w32(u,MIX,0x806af2c);w32(u,0x3880066c,MIX)
  stub(u,0x8052198,s.fader);s.faded=0
  stub(u,0x804e21c,lambda u:u.reg_write(UC_ARM_REG_R0,1))   # the native output node body
  for ch in range(18):s.bus(MAIN+20*ch,None)
 def fader(s,u):
  i,o=u.reg_read(UC_ARM_REG_R1),u.reg_read(UC_ARM_REG_R2);v=s.read(i);s.faded+=1
  s.bus(o,*([x*.5 for x in c] for c in v)) if v else s.bus(o,None)
 def mode(s,v):
  s.u.mem_write(Q12,struct.pack('<B7xIHHiI',0x39,12,0x18b,0,v,0));w32(s.u,Q12+0x600,1)
  call(s.u,C7['cue_out_process'],OUT,CTX);w32(s.u,Q12+0x600,0)
  w32(s.u,0x3880066c,MIX)   # cue_state.mixer: the mixer wrapper sets it every block
 def bus(s,b,l,r=None):
  a=DT+((b>>2)%64)*256 if not(MIX<=b<MIX+0x1000) else 0xc0009000+((b-MIX)//0x130)*256;c=a+128
  if l is None:s.u.mem_write(b,struct.pack('<IIIIBBxx',32,32,a,c,1,0));return
  s.u.mem_write(a,struct.pack('<32f',*l));s.u.mem_write(c,struct.pack('<32f',*(r or [7.]*32)))
  s.u.mem_write(b,struct.pack('<IIIIBBxx',32,32,a,c,0,int(r is not None)))
 def read(s,b):
  _,n,a,c,silent,st=struct.unpack('<IIIIBBxx',s.u.mem_read(b,20))
  if silent:return None
  n=n or 32;l=list(struct.unpack('<%df'%n,s.u.mem_read(a,4*n)));return (l,list(struct.unpack('<%df'%n,s.u.mem_read(c,4*n)))) if st else (l,)
 def play(s,ch,dst,voice):
  VOICE=0xc000a000;s.bus(VOICE,*voice);s.u.mem_write(PLAYER+30,struct.pack('<H',ch))
  s.u.reg_write(UC_ARM_REG_R5,PLAYER);call(s.u,D7['rb_play_hook'],dst,VOICE)
 def mix(s):call(s.u,D7['rb_mix'],CTX)
A=[.4]*32;B=[-.2]*32;X=[.01*i for i in range(32)]

# One voice (the usual case): the player renders it straight into the track's
# bus, which it cleared first. The renderer is stubbed as stock's behaves: it
# marks the bus full (0x0804ce64: n = cap, stereo) and writes the block.
VOICE=0xc000b000
def render(u):
 bus=u.reg_read(UC_ARM_REG_R2);cap,n,a,c=struct.unpack('<IIII',u.mem_read(bus,16))
 if not u.mem_read(u.reg_read(UC_ARM_REG_R1),1)[0]:return
 k=n or cap;u.mem_write(a,struct.pack('<%df'%k,*[.3]*k));u.mem_write(c,struct.pack('<%df'%k,*[-.3]*k))
 u.mem_write(bus+4,struct.pack('<I',cap));u.mem_write(bus+16,b'\0\1')
def one(b,ch,on=1):
 b.u.mem_write(VOICE,bytes([on]));b.u.mem_write(PLAYER+30,struct.pack('<H',ch));T=MAIN+20*ch
 call(b.u,D7['rb_voice'],PLAYER,VOICE,T,CTX)
b=Box();stub(b.u,0x8057098,render);b.mode(1);T=MAIN+20*3
one(b,3);t=b.read(T)
check(t and close(t[0],[.3]*32) and close(t[1],[-.3]*32),'Post Fader, one voice: rendered into the track\'s bus, as stock')
b=Box();stub(b.u,0x8057098,render);b.mode(2);b.bus(T,None)
one(b,3)
check(b.read(T) is None,'Post Bypass, one voice: the track\'s bus stays empty for EQ, insert, gate and compressor')
b.bus(T,B,B);b.mix();t=b.read(T)
check(t and len(t[0])==32 and close(t[0],[.1]*32) and close(t[1],[-.5]*32),'the mixer gets the effects\' output plus the voice: 32 frames, as long as the track\'s block')
b.bus(T,None);one(b,3);b.mix();t=b.read(T)
check(t and close(t[0],[.3]*32),'every block: on a silent track too')
b.bus(T,None);one(b,3,on=0);b.mix()
check(b.read(T) is None,'a voice that is off: nothing on either bus')

# Step 92: an armed track hears its input in place of the take. After the
# voices the player copies the input it kept over part of the track's bus
# (the real stock copy, 0x08055c5c(src, n, dst), r4 = the player); in Post
# Bypass the same part of the side bus goes silent.
INP=0x2407d000;Y=[.05]*32
def armed(b,ch,first,n):
 T=MAIN+20*ch;b.bus(T,None);one(b,ch)
 cap,_,l,r=struct.unpack('<IIII',b.u.mem_read(T,16));b.u.mem_write(T+4,struct.pack('<I',32));b.u.mem_write(T+16,b'\0\1')   # 0x0804ce64: the bus full
 b.u.mem_write(INP,struct.pack('<32f',*Y))
 for dst in (l,r):b.u.reg_write(UC_ARM_REG_R4,PLAYER);call(b.u,D7['rb_input_hook'],INP,n,dst+4*first)
 b.mix();return b.read(T)
b=Box();stub(b.u,0x8057098,render);b.mode(2)
t=armed(b,3,16,16)
check(t and close(t[0],[.3]*16+Y[:16]) and close(t[1],[-.3]*16+Y[:16]),'Post Bypass, armed, inside the punch: the input in place of the take, before it the take')
t=armed(b,3,0,32)
check(t and close(t[0],Y) and close(t[1],Y),'Post Bypass, armed and stopped or playing: only the input, as stock')
b=Box();stub(b.u,0x8057098,render);b.mode(1)
t=armed(b,3,16,16)
check(t and close(t[0],[.3]*16+Y[:16]) and close(t[1],[-.3]*16+Y[:16]),'Post Fader: the stock copy alone, as before')

# Post Fader: the voice goes on the track's bus, as stock.
b=Box();b.mode(1);T=MAIN+20*3
b.play(3,T,(A,));b.mix()
check(close(b.read(T)[0],A),'Post Fader: the take is added to the track before its effects, as stock')
# Post Bypass: past the effects, back before the mixer.
b=Box();b.mode(2)
b.play(3,T,(A,));b.play(3,T,(X,))
check(b.read(T) is None,'Post Bypass: the take does not reach EQ, insert, gate and compressor (the track\'s bus stays silent)')
b.bus(T,B);b.mix()
check(close(b.read(T)[0],[x+y+z for x,y,z in zip(A,X,B)]),'the mixer gets the track\'s input after its effects plus both voices of the take')
b.bus(T,B);b.mix()
check(close(b.read(T)[0],B),'once per block: the side bus is empty afterwards')
b.play(4,MAIN+20*4,(A,B));b.mix();t=b.read(MAIN+20*4)
check(close(t[0],A) and close(t[1],B),'a stereo take stays stereo')
b.play(12,MAIN+20*12,(A,));check(close(b.read(MAIN+20*12)[0],A),'a player that is not a track\'s: as stock')
# The FX duck hears the take: FX1 Duck Src = track 6.
call(b.u,D7['duck_event1'],0x1e1,6);DB=u32(b.u,0x38800e64)
b.play(5,MAIN+20*5,(A,));b.mix()
words=[u32(b.u,DB+4*k) for k in range(256)]
check(any(w==0x20 and abs(f32(b.u,DB+4*k+4+20)-.4)<1e-6 for k,w in enumerate(words)),'a take on a track that keys an FX duck sets its peak')
# Turning Post Bypass off drops what waits.
b.play(3,T,(A,));b.mode(1);b.bus(T,B);b.mix()
check(close(b.read(T)[0],B),'Post Fader again: nothing left over from Post Bypass')

# The take: after the level, before pan.
def strip(i):return MIX+0x20+i*0x130
b=Box();b.mode(2);S2=strip(2);SB=S2+0x14;IN=MAIN+40
def fade(pan,armed,src):
 b.u.mem_write(S2,struct.pack('<f',pan));b.u.mem_write(S2+9,bytes([armed]));b.bus(IN,*src)
 call(b.u,D7['rb_fader'],S2+40,IN,SB)
 b.bus(SB,[1.]*32,[2.]*32)          # pan, as stock does after the fader: the strip's own bus changes
def take_mono():p=call(b.u,D7['ext_post_mono'],SB);return list(struct.unpack('<32f',b.u.mem_read(p,128)))
def take_stereo():
 P=0x2407e800;call(b.u,D7['rb_stereo'],SB,P,P+4);return [list(struct.unpack('<32f',b.u.mem_read(u32(b.u,P+4*k),128))) for k in (0,1)]
fade(.5,1,(A,))
check(close(take_mono(),[x*.5 for x in A]),'Post Bypass, panned and armed: the mono take has the level and not the pan')
check(close(take_mono(),[1.5]*32),'once: the next take in the block is the strip\'s own (stock\'s (L+R)/2)')
fade(-.5,1,(A,B));l,r=take_stereo()
check(close(l,[x*.5 for x in A]) and close(r,[x*.5 for x in B]),'Post Bypass, a stereo track with balance: the stereo take is before it')
fade(0.,1,(A,))
check(close(take_mono(),[1.5]*32),'no pan: the strip\'s own bus, nothing copied')
fade(.5,0,(A,));check(close(take_mono(),[1.5]*32),'not armed: nothing copied')
b.mode(1);fade(.5,1,(A,));check(close(take_mono(),[1.5]*32),'Post Fader: the take has pan, as stock')
check(b.faded==5,'the stock fader runs every time')
b=Box();b.u.mem_write(0x38800648,bytes(24));w32(b.u,0x240006c0,0x1f800-0x4000);call(b.u,D7['ext_allocate'])   # room for the insert, not for Post Bypass and 16 KB after it
b.mode(2);b.play(3,T,(A,));check(close(b.read(T)[0],A) and u32(b.u,0x3880065c)==0,'no room at boot: Post Bypass plays as Post Fader')
print('Post Bypass checks:',H.checks)
