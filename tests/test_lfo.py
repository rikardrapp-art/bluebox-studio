"""Track volume LFO (LFO.md, step 120). The patched firmware's own code runs:
the output node's wrapper takes the settings, rb_mix moves the LFO a block on
and the strip's fader hook applies it; the native fader is stubbed (x0.5), the
transport is a tick counter. The settings part runs the stock builders."""
from firmware_harness import *
import firmware_harness as H,math
D7=M['symbols']['duck7'];C4=M['symbols']['4'];C7=M['symbols']['cue7'];PC=M['symbols']['pcm4']
TRACK,DEPTH,RATE,SHAPE=0x2a8,0x2a9,0x2aa,0x2ab
BANK=0xc0010000;MAIN=CTX+0x150e4;DT=0x20004000;MIX=0xc0006000;OUT=0xc0001000;TR=0x24010000
Q12=CTX+12*0x604+4
class Box:
 def __init__(s,full=False):
  u=s.u=machine(patched,double=True);s.pos=0.;s.play=0;s.bpm=120.;s.faded=0
  w32(u,0x240006c0,0x1f800-64 if full else 0);w32(u,0x24000004,BANK);w32(u,0x24000000,BANK+0x100000)
  u.mem_write(0x38800648,b'\x5a'*24);call(u,D7['ext_allocate']);call(u,D7['duck_allocate'])
  w32(u,OUT+0x18,12);w32(u,CTX,TR);w32(u,MIX,0x806af2c)
  stub(u,0x8052198,s.fader);stub(u,0x804e21c,lambda u:u.reg_write(UC_ARM_REG_R0,1))
  for ch in range(18):s.bus(MAIN+20*ch,None)
 def fader(s,u):
  i,o=u.reg_read(UC_ARM_REG_R1),u.reg_read(UC_ARM_REG_R2);v=s.read(i);s.faded+=1
  s.bus(o,*([x*.5 for x in c] for c in v)) if v else s.bus(o,None)
 def set(s,*kv):
  for k,(i,v) in enumerate(kv):s.u.mem_write(Q12+24*k,struct.pack('<B7xIHHiI',0x39,12,i,0,v,0))
  w32(s.u,Q12+0x600,len(kv));call(s.u,C7['cue_out_process'],OUT,CTX);w32(s.u,Q12+0x600,0);w32(s.u,0x3880066c,MIX)
 def bus(s,b,l,r=None):
  a=DT+((b>>2)%64)*256 if not(MIX<=b<MIX+0x1000) else 0xc0009000+((b-MIX)//0x130)*256;c=a+128
  if l is None:s.u.mem_write(b,struct.pack('<IIIIBBxx',32,32,a,c,1,0));return
  s.u.mem_write(a,struct.pack('<32f',*l));s.u.mem_write(c,struct.pack('<32f',*(r or [7.]*32)))
  s.u.mem_write(b,struct.pack('<IIIIBBxx',32,32,a,c,0,int(r is not None)))
 def read(s,b):
  _,n,a,c,silent,st=struct.unpack('<IIIIBBxx',s.u.mem_read(b,20))
  if silent:return None
  l=list(struct.unpack('<32f',s.u.mem_read(a,128)));return (l,list(struct.unpack('<32f',s.u.mem_read(c,128)))) if st else (l,)
 def tick(s):
  s.u.mem_write(TR+0x30,struct.pack('<q',int(math.floor(s.pos))));s.u.mem_write(TR+0x38,bytes([s.play]))
  call(s.u,D7['rb_mix'],CTX)
  if s.play:s.pos+=32*s.bpm*960/60/48000
 def strip(s,ch,src=([1.]*32,),pan=0.,armed=0):
  S=MIX+0x20+ch*0x130;s.u.mem_write(S,struct.pack('<f',pan));s.u.mem_write(S+9,bytes([armed]));s.bus(MAIN+20*ch,*src)
  call(s.u,D7['rb_fader'],S+40,MAIN+20*ch,S+0x14);return s.read(S+0x14)
 def run(s,blocks,ch=2):
  out=[]
  for _ in range(blocks):s.tick();out+=[x*2 for x in s.strip(ch)[0]]   # the gain itself: 1 = the fader's level
  return out
def near(a,b,e=1e-6):return a is not None and len(a)==len(b) and all(abs(x-y)<=e for x,y in zip(a,b))
def wave(shape,p):
 p%=1;return {0:.5+.5*math.cos(2*math.pi*p),1:abs(1-2*p),2:1-p,3:p,4:float(p<.5)}[shape]
PER=[240*2**i for i in range(8)]
b=Box();check(near(b.run(4),[1.]*128),'Off (default): the fader alone')
b.set((DEPTH,1000),(RATE,2),(SHAPE,0));check(near(b.run(4),[1.]*128),'settings without a track change nothing')
b.play=1;b.set((TRACK,3))
def follows(b,rate,shape,depth=1.,secs=1.,skip=.03,tol=.02):
 """The gain against the ideal wave at the song's position, ends of blocks."""
 bad=0.;n=0
 for k in range(int(secs*1500)):
  p=b.pos/PER[rate];g=b.run(1)[-1]
  if k<skip*1500 or (shape>=2 and min(p%1,1-p%1,abs(p%1-.5))*PER[rate]/(b.bpm*16)<.008):continue   # 5 ms slew at the steps
  bad=max(bad,abs(g-(1-depth*(1-wave(shape,p)))));n+=1
 return bad if n else 9
e=follows(b,2,0);check(e<.02,'Sine 1/4, depth 100 %%: follows the song from its start, top on the beat (off by at most %.4f)'%e)
check(near(b.strip(3)[0],[.5]*32),'another track is left alone')
res=[]
for shape in range(5):
 b=Box();b.play=1;b.set((TRACK,3),(DEPTH,600),(RATE,3),(SHAPE,shape));res.append(follows(b,3,shape,.6,1.6))
check(max(res)<.02,'all five waves at 1/2, depth 60 %%: %s'%' '.join('%.4f'%x for x in res))
res=[]
for bpm in (60.,97.3,174.,240.):
 b=Box();b.play=1;b.bpm=bpm;b.set((TRACK,3),(DEPTH,1000),(RATE,1),(SHAPE,0));res.append(follows(b,1,0,1.,1.5,.1,.05))
check(max(res)<.06,'1/8 at 60, 97.3, 174 and 240 BPM: %s'%' '.join('%.4f'%x for x in res))
# Smooth: the position comes in whole ticks, the gain must not step with them.
b=Box();b.play=1;b.bpm=97.3;b.set((TRACK,3),(DEPTH,1000),(RATE,0),(SHAPE,0));b.run(400);g=b.run(600);w=2*math.pi*b.bpm*16/240/48000/2
d=[g[i+1]-g[i] for i in range(len(g)-1)];dd=[abs(d[i+32]-d[i]) for i in range(0,len(d)-32,8)]
check(max(map(abs,d))<w*1.25 and max(dd)<w*.25,'1/16: no grain from the ticks (slope %.2f of the wave\'s own, change per block %.3f)'%(max(map(abs,d))/w,max(dd)/w))
b=Box();b.play=1;b.set((TRACK,3),(DEPTH,1000),(RATE,2),(SHAPE,4));g=b.run(1500)
check(max(abs(y-x) for x,y in zip(g,g[1:]))<=1/240+1e-4 and min(g)<1e-6 and max(g)==1.,'Square: silent and full, never faster than 5 ms')
# A loop jump and a second pass.
b=Box();b.play=1;b.set((TRACK,3),(DEPTH,1000),(RATE,4),(SHAPE,5));b.pos=3840.*4
one=[];
for k in range(2):
 b.pos=3840.*4;one.append(b.run(4500)[1024:])
check(near(*one,2e-3) and len({round(x,2) for x in one[0]})>1,'Random: the same levels every time the song passes the same bars')
check(all(0<=x<=1 for x in one[0]),'never above the fader')
b=Box();b.play=1;b.set((TRACK,3),(DEPTH,1000),(RATE,2),(SHAPE,0));b.run(300);b.pos=960*8.;b.run(8);e=follows(b,2,0,1.,.5,0);check(e<.02,'after a jump it is back on the song (%.4f)'%e)
g=b.run(700);b.play=0;s=b.run(1500);check(max(s)-min(s)>.95 and max(abs(y-x) for x,y in zip(g[-1:]+s,s))<=1/240+1e-4,'stopped: it runs on, without a step')
# Changing track, and Off.
b=Box();b.play=1;b.set((TRACK,3),(DEPTH,1000),(RATE,3),(SHAPE,3));b.run(60);b.set((TRACK,5));t=[];o=[]
for _ in range(40):b.tick();t+=b.strip(2)[0];o+=b.strip(4)[0]
check(t[-1]==.5 and max(abs(y-x) for x,y in zip(t,t[1:]))<.003 and min(o)<.3 and max(abs(y-x) for x,y in zip(o,o[1:]))<.003,'another track: the first goes back to its level, then the next begins, no clicks')
b.set((TRACK,0));b.run(20,4);check(near(b.run(2,4),[1.]*64),'Off: back at the fader')
n=[0];h=b.u.hook_add(UC_HOOK_CODE,lambda *a:n.__setitem__(0,n[0]+1));b.u.reg_write(UC_ARM_REG_R0,0);call(b.u,D7['rb_mix'],CTX);b.u.hook_del(h);off=n[0]
b.set((TRACK,3),(SHAPE,0));b.run(40);n[0]=0;h=b.u.hook_add(UC_HOOK_CODE,lambda *a:n.__setitem__(0,n[0]+1));b.tick();mv=n[0];b.u.hook_del(h)
check(off<80 and mv<500,'cost per block: %d instructions Off, %d running (plus the gain on 32 samples)'%(off,mv))
# Takes: the level, never the LFO (it plays on the take too).
A=[.4]*32;B=[-.2]*32
def low():
 b=Box();b.set((TRACK,3),(DEPTH,1000),(RATE,4),(SHAPE,3));b.play=1;b.run(30);return b
def mono(b,ch=2):p=call(b.u,D7['ext_post_mono'],MIX+0x20+ch*0x130+0x14);return list(struct.unpack('<32f',b.u.mem_read(p,128)))
def stereo(b,ch=2):
 P=0x2407e800;call(b.u,D7['rb_stereo'],MIX+0x20+ch*0x130+0x14,P,P+4);return [list(struct.unpack('<32f',b.u.mem_read(u32(b.u,P+4*k),128))) for k in (0,1)]
for mode,name in ((1,'Post Fader'),(2,'Post Bypass')):
 b=low();b.set((0x18b,mode));b.tick();o=b.strip(2,(A,),0.,1)
 check(max(o[0])<.1 and near(mono(b),[.2]*32),name+': heard with the LFO, recorded without')
 b.tick();b.strip(2,(A,B),.5,1);l,r=stereo(b);k=.5 if mode==1 else 1.
 check(near(l,[.2*k]*32) and near(r,[-.1]*32),name+', panned stereo track: the take '+('has the pan, as stock' if mode==1 else 'has no pan, as before'))
b=low();b.tick();b.strip(2,(A,),0.,1);b.set((TRACK,0));b.run(30);b.tick();o=b.strip(2,(B,),0.,1);check(near(mono(b),o[0]),'a copy no take fetched is not left for a later one')
b=low();b.tick();b.strip(2,([1.]*32,[1.]*32));l,r=b.read(MIX+0x20+2*0x130+0x14);check(near(l,r) and max(l)<.2,'both sides of a stereo track')
b.bus(MAIN+40,None);b.tick();check(b.strip(2,(None,)) is None,'a silent track stays silent')
b=Box(full=True);b.play=1;b.set((TRACK,3),(DEPTH,1000));check(near(b.run(30),[1.]*960),'no memory block at boot: no LFO, the track as usual')

# Settings.
SES=0x300173d0;u=machine(patched);heap=[0xc0010000]
def alloc(u):a=heap[0];heap[0]=(a+u.reg_read(UC_ARM_REG_R0)+15)&~15;u.reg_write(UC_ARM_REG_R0,a)
stub(u,0x8103128,alloc);call(u,0x8134cb8,0)
def cs(a):return bytes(u.mem_read(a,32)).split(b'\0')[0].decode()
def rec(i):return struct.unpack('<HHIIIIII',u.mem_read(0xc0010000+i*28,28))
names=lambda i:[cs(u32(u,rec(i)[3]+4*k)) for k in range(rec(i)[4])]
check([(rec(i)[0],cs(rec(i)[2]),cs(rec(i)[7])) for i in (TRACK,DEPTH,RATE,SHAPE)]==[(TRACK,'LFO Vol:','lfotrk'),(DEPTH,'LFO Depth:','lfodepth'),(RATE,'LFO Rate:','lforate'),(SHAPE,'LFO Shape:','lfoshape')],'four settings in the project, by name')
check(names(TRACK)==['Off']+['Track %d'%i for i in range(1,13)] and names(RATE)==['1/16','1/8','1/4','1/2','1 Bar','2 Bars','4 Bars','8 Bars'] and names(SHAPE)==['Sine','Triangle','Fall','Rise','Square','Random'] and rec(DEPTH)[5:7]==(0,1000),'their values')
u.mem_write(TR,b'lfotrk\0');check(call(u,0x8136164,TR)==TRACK,'the project reader finds them')
u.mem_write(TR,b'\x02');call(u,0x81202b8,SES+0xe78,TR);get=lambda i:call(u,0x8120234,SES+0xe78,i)
check([get(i) for i in (TRACK,DEPTH,RATE,SHAPE)]==[0,500,4,0],'a new or older project: Off, 50 %, 1 Bar, Sine')
LIST=0x24020000;CELL=0x24011800;w32(u,0x3000d9fc,0xc0400000)
for mode,at in ((1,4),(0,7)):
 call(u,0x8120264,SES+0xe78,0x18c,mode);u.mem_write(CELL,struct.pack('<H',12));call(u,C4['ext_rows'],SES,CELL,LIST)
 ids=[struct.unpack('<H',u.mem_read(LIST+4+12*i,2))[0] for i in range(u32(u,LIST))];i=ids.index(0x18c)
 check(ids[i+at:i+at+4]==[TRACK,DEPTH,RATE,SHAPE] and len(ids)<=47,'Main\'s B page: under the OUT2 rows (OUT2 Mode %s)'%('Stereo' if mode else 'Mono'))
sent=[];stub(u,0x8108784,lambda u:sent.append(tuple(u.reg_read(r) for r in (UC_ARM_REG_R1,UC_ARM_REG_R2,UC_ARM_REG_R3))));stub(u,0x813c384,lambda u:None);stub(u,0x81247c8,lambda u:None)
def knob(i,v):del sent[:];u.mem_write(CELL,struct.pack('<H',12));call(u,PC['pc_knob'],SES,CELL,i,v)
for i,v in ((TRACK,7),(DEPTH,800),(RATE,1),(SHAPE,5)):
 knob(i,v)
 if not(sent==[(12,i,v)] and get(i)==v):raise AssertionError((hex(i),sent,get(i)))
check(True,'a turn is stored and sent to the audio core (stock knob path)')
u.mem_write(SES+0x73b3,b'\1');knob(TRACK,2);check(sent==[] and get(TRACK)==7,'MIDI Learn on: not learned (the audio core\'s table ends before them)')
print('LFO checks:',H.checks)
