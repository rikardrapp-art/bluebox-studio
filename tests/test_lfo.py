"""The four LFOs (LFO.md, step 130), audio core and settings. Part one: the
patched graph hooks run once per 32-sample block with a line per LFO written by
the test; native fader (x0.5), transport and event queues are the test's.
Part two: both cores, the interface core's own lines, Learn and project XML."""
from firmware_harness import *
import firmware_harness as H,math
D7=M['symbols']['duck7'];C7=M['symbols']['cue7'];A4=M['symbols']['auto4'];PC=M['symbols']['pcm4'];C4=M['symbols']['4']
BANK=0xc0010000;MAIN=CTX+0x150e4;DT=0x20004000;MIX=0xc0006000;OUT=0xc0001000;TR=0x24010000;ABOX=0xc1000000;LBOX=0xc1200000
INOBJ=0xc0009f00;MAGIC_AT=448
Q12=CTX+12*0x604+4;PAN,FX1,FREQ,LEVEL=0x63,0xda,0x11f,4
SINE,TRI,FALL,RISE,SQUARE,RANDOM=range(6)
LIMITS={LEVEL:(-60000,6000),PAN:(-1000,1000),FX1:(0,1000),FREQ:(0,1000)}
class Box:
 def __init__(s,full=False,linked=True):
  u=s.u=machine(patched,double=True);s.pos=0.;s.play=0;s.bpm=120.;s.faded=0;s.posts=[];s.lines={};s.seq=0
  try:u.mem_read(ABOX,4)
  except UcError:u.mem_map(ABOX,0x400000)
  w32(u,0x240006c0,0x1f800-64 if full else 0);w32(u,0x24000004,BANK);w32(u,0x24000000,BANK+0x100000)
  u.mem_write(0x38800648,b'\x5a'*24);call(u,D7['ext_allocate']);call(u,D7['duck_allocate'])
  w32(u,OUT+0x18,12);w32(u,CTX,TR);w32(u,MIX,0x806af2c)
  stub(u,0x8052198,s.fader);stub(u,0x804e21c,lambda u:u.reg_write(UC_ARM_REG_R0,1))
  stub(u,0x804e1e8,lambda u:s.posts.append(((u.reg_read(UC_ARM_REG_R0)-CTX-4)//0x604,)+struct.unpack('<IIi',u.mem_read(u.reg_read(UC_ARM_REG_R1)+8,12))))
  stub(u,0x804d1d8,lambda u:None)
  for ch in range(18):s.bus(MAIN+20*ch,None)
  if linked:
   w32(u,ABOX,0x4155544f);w32(u,ABOX+32+36,LBOX);u.mem_write(LBOX,b'\xa5'*640);u.mem_write(LBOX,bytes(160));w32(u,LBOX+MAGIC_AT,0x4c464f34);s.set((0x2ad,ABOX))
 def fader(s,u):
  i,o=u.reg_read(UC_ARM_REG_R1),u.reg_read(UC_ARM_REG_R2);v=s.read(i);s.faded+=1
  s.bus(o,*([x*.5 for x in c] for c in v)) if v else s.bus(o,None)
 def set(s,*kv):
  for k,(i,v) in enumerate(kv):s.u.mem_write(Q12+24*k,struct.pack('<B7xIHHII',0x39,12,i,0,v&0xffffffff,0))
  w32(s.u,Q12+0x600,len(kv));call(s.u,C7['cue_out_process'],OUT,CTX);w32(s.u,Q12+0x600,0);w32(s.u,0x3880066c,MIX)
 def lfo(s,n=0,**kv):
  l=s.lines.setdefault(n,dict(on=1,retrig=0,shape=SINE,track=2,id=LEVEL,depth=1000,phase=0,period=960,hz=1.,base=0));l.update(kv);s.seq=s.seq+2&255
  s.u.mem_write(LBOX+32*n,struct.pack('<BBBBHHHBBifiii',s.seq,l['on']|2*l['retrig'],l['shape'],l['track'],l['id'],l['depth'],l['phase'],s.seq,0,l['period'],0 if l['period'] else l['hz']/48000,l['base'],*LIMITS[l['id']]))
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
  s.posts.clear();w32(s.u,INOBJ,0);call(s.u,D7['ext_input_process'],INOBJ,CTX);call(s.u,D7['rb_mix'],CTX)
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
b=Box();check(near(b.run(4),[1.]*128) and not b.posts,'no LFO: the fader alone')
b.lfo(on=0);check(near(b.run(4),[1.]*128),'off: settings change nothing')
b.play=1;b.lfo(on=1)
def follows(b,per,shape,depth=1.,secs=1.,skip=.03,phase=0.):
 bad=0.;n=0
 for k in range(int(secs*1500)):
  p=b.pos/per+phase;g=b.run(1)[-1]
  if k<skip*1500 or (shape>=2 and min(p%1,1-p%1,abs(p%1-.5))*per/(b.bpm*16)<.008):continue   # 5 ms slew at the steps
  bad=max(bad,abs(g-(1-depth*(1-wave(shape,p)))));n+=1
 return bad if n else 9
e=follows(b,960,0);check(e<.02,'Level, Sine 1/4, depth 100 %%: follows the song from its start, top on the beat (off by at most %.4f)'%e)
check(near(b.strip(3)[0],[.5]*32) and not b.posts,'another track is left alone, and a Level sends no events')
res=[]
for shape in range(5):
 b=Box();b.play=1;b.lfo(depth=600,period=1920,shape=shape);res.append(follows(b,1920,shape,.6,1.6))
check(max(res)<.02,'all five waves at 1/2, depth 60 %%: %s'%' '.join('%.4f'%x for x in res))
b=Box();b.play=1;b.lfo(phase=250);e=follows(b,960,0,phase=.25);check(e<.02,'PHASE 90 degrees (%.4f)'%e)
res=[]
for bpm in (60.,97.3,174.,240.):
 for per in (120,160,480,11520):
  b=Box();b.play=1;b.bpm=bpm;b.lfo(period=per);res.append(follows(b,per,0,1.,.6,.1))
check(max(res)<.2 and max(res[1::4]+res[2::4]+res[3::4])<.12,'1/32, 1/16T, 1/8, 3 bars at 60, 97.3, 174 and 240 BPM: %s'%' '.join('%.3f'%x for x in res))
b=Box();b.play=1;b.bpm=97.3;b.lfo(period=240);b.run(400);g=b.run(600);w=2*math.pi*b.bpm*16/240/48000/2
d=[g[i+1]-g[i] for i in range(len(g)-1)];dd=[abs(d[i+32]-d[i]) for i in range(0,len(d)-32,8)]
check(max(map(abs,d))<w*1.25 and max(dd)<w*.25,'1/16: no grain from the ticks (slope %.2f of the wave\'s own, change per block %.3f)'%(max(map(abs,d))/w,max(dd)/w))
b=Box();b.play=1;b.lfo(shape=SQUARE);g=b.run(1500)
check(max(abs(y-x) for x,y in zip(g,g[1:]))<=1/240+1e-4 and min(g)<1e-6 and max(g)==1.,'Square: silent and full, never faster than 5 ms')
b=Box();b.play=1;b.lfo(period=3840,shape=RANDOM);one=[]
for k in range(2):b.pos=3840.*4;one.append(b.run(4500)[1024:])
check(near(*one,2e-3) and len({round(x,2) for x in one[0]})>1 and all(0<=x<=1 for x in one[0]),'Random: the same levels every time the song passes the same bars')
b=Box();b.play=1;b.lfo();b.run(300);b.pos=960*8.;b.run(8);e=follows(b,960,0,1.,.5,0);check(e<.02,'after a jump it is back on the song (%.4f)'%e)
g=b.run(700);b.play=0;t=b.run(1500);check(max(t)-min(t)>.95 and max(abs(y-x) for x,y in zip(g[-1:]+t,t))<=1/240+1e-4,'stopped: it runs on, without a step')
# Free
b=Box();b.lfo(period=0,hz=5.,shape=TRI);g=[b.run(1)[-1] for _ in range(3000)];low=[i for i in range(1,2999) if g[i]<g[i-1] and g[i]<=g[i+1]]
check(len(low)==10 and all(abs(y-x-300)<=1 for x,y in zip(low,low[1:])),'FREE 5 Hz, song stopped: ten turns in two seconds')
for rt in (0,1):
 b=Box();b.lfo(period=0,hz=1.,shape=FALL,retrig=rt);b.run(700);b.play=1;b.run(15);g=b.run(1)[-1];check(abs(g-(1-16/1500 if rt else 1-716/1500))<.02,['RETRIG off: Play leaves it alone','RETRIG: Play starts it from the top'][rt])
# RETRIG with the song (step 132): counted from where Play was pressed
def synced(b,org,secs,skip=.01):
 bad=0.
 for k in range(int(secs*1500)):
  p=(b.pos-org)/3840;g=b.run(1)[-1]
  if k>=skip*1500:bad=max(bad,abs(g-wave(0,p)))
 return bad
res=[]
for rt in (0,1):
 b=Box();b.lfo(period=3840,retrig=rt);b.pos=5000.;b.run(400);b.play=1;res.append(synced(b,5000. if rt else 0.,1.))
 b.play=0;b.run(700);b.pos=7300.;b.play=1;res.append(synced(b,7300. if rt else 0.,1.))
 b.pos=960.;res.append(synced(b,7300. if rt else 0.,1.))   # a loop back to before that place
check(max(res)<.02,'SYNC: with RETRIG every Play starts the wave from the top, a loop does not; without it the song\'s position counts: %s'%' '.join('%.4f'%x for x in res))
# Other parameters
def feed(b,blocks):
 out=[]
 for _ in range(blocks):b.tick();out.append((b.pos,list(b.posts)))
 return out
b=Box();b.play=1;b.lfo(id=PAN,depth=500,base=200,period=1920);f=feed(b,3000)
check(all({p[0] for p in ps} in (set(),{12,2}) and all(p[1:3]==(2,PAN) for p in ps) for _,ps in f),'Pan of track 3: events to the mixer\'s queue and the track\'s own, as stock\'s')
per=32*b.bpm*16/48000;last=200;bad=0
for k,(p,ps) in enumerate(f):
 if ps:last=ps[-1][3]
 if k>60:bad=max(bad,abs(last-(200+500*(2*wave(0,(p-per)/1920)-1))))
check(bad<25,'around the knob, up to half the range each way at 100 %%: off by at most %.0f of 2000'%bad)
b.lfo(base=800);f=feed(b,3000);v=[ps[-1][3] for _,ps in f[60:] if ps];check(max(v)==1000 and 300<=min(v)<=310,'the knob turned: a new middle; it stops at the knob\'s end (%d..%d)'%(min(v),max(v)))
feed(b,750);b.lfo(on=0);f=feed(b,60);v=[ps[-1][3] for _,ps in f if ps];check(v[-1]==800 and not any(ps for _,ps in f[-20:]) and max(abs(y-x) for x,y in zip(v,v[1:]))<=270,'off: back to the knob\'s value in a few ms, then silent')
b=Box();b.play=1;b.lfo(id=FREQ,base=500,period=960);f=feed(b,2000);k=[i for i,(_,ps) in enumerate(f) if ps];check(len({i%4 for i in k[2:]})<=2 and len(k)<=560,'EQ: at most every fourth block (%d of 2000)'%len(k))
b.lfo(base=600);b.tick();check(b.posts and b.posts[-1][2]==FREQ,'a turned knob: its place at once, not the bare middle')
b=Box();b.play=1;b.lfo(0,id=PAN,depth=200,shape=SQUARE,period=3840);b.lfo(1,id=PAN,depth=400,shape=SQUARE,period=3840);f=feed(b,60);check(f[-1][1]==[] and [ps for _,ps in f if ps][-1][-1][3]==600 and all(len(ps)<=2 for _,ps in f),'two on one knob: added, sent once')
b=Box();b.play=1;b.lfo(0,shape=SQUARE,depth=500,phase=500,period=7680);b.lfo(1,shape=SQUARE,depth=500,phase=500,period=7680);g=b.run(60);check(abs(g[-1]-.25)<1e-3,'two on one Level: both')
b=Box();b.play=1
for i,(t,p) in enumerate(((0,LEVEL),(1,PAN),(2,FX1),(3,FREQ))):b.lfo(i,track=t,id=p,base=0 if p!=FREQ else 500)
f=feed(b,400);seen={p[1:3] for _,ps in f for p in ps};check(seen=={(1,PAN),(2,FX1),(3,FREQ)} and b.strip(0)[0][0]!=.5,'four at once, each its own')
n=[0]
def cost(b):
 n[0]=0;h=b.u.hook_add(UC_HOOK_CODE,lambda *a:n.__setitem__(0,n[0]+1),begin=0x80cf000,end=0x80cffff);r=[]
 for _ in range(64):n[0]=0;b.tick();r.append(n[0])
 b.u.hook_del(h);return max(r)
idle=Box();idle.tick();c0,c4=cost(idle),cost(b)
check(c0<1200 and c4<2400,'cost per block, of 320 000 cycles: %d instructions with none on, %d with four'%(c0,c4))
# a torn line, and the memory it must not trust
b=Box();b.play=1;b.lfo(shape=SQUARE,period=7680);b.run(20);b.u.mem_write(LBOX,b'\x33');b.u.mem_write(LBOX+6,b'\0\0');check(near(b.run(2),[1.]*64),'a line half written: the last whole one')
b=Box(linked=False);b.play=1;check(near(b.run(30),[1.]*960) and not b.posts,'no block from the interface core: no LFO')
b=Box();b.play=1;b.lfo();b.run(300);sh=struct.unpack('<ffffIIII',b.u.mem_read(LBOX+128,32));check(0<sh[0]<1,'where the wave is, for the page')
b=Box();b.play=1;b.lfo(shape=RISE,period=1920);b.run(60);b.lfo(track=4);t=[];o=[]
for _ in range(40):b.tick();t+=b.strip(2)[0];o+=b.strip(4)[0]
check(t[-1]==.5 and max(abs(y-x) for x,y in zip(t,t[1:]))<.003 and min(o)<.3 and max(abs(y-x) for x,y in zip(o,o[1:]))<.003,'another track: the first goes back to its level, then the next begins, no clicks')
# Takes: the level, never the LFO (it plays on the take too).
A=[.4]*32;B=[-.2]*32
def low():
 b=Box();b.lfo(shape=RISE,period=3840);b.play=1;b.run(30);return b
def mono(b,ch=2):p=call(b.u,D7['ext_post_mono'],MIX+0x20+ch*0x130+0x14);return list(struct.unpack('<32f',b.u.mem_read(p,128)))
def stereo(b,ch=2):
 P=0x2407e800;call(b.u,D7['rb_stereo'],MIX+0x20+ch*0x130+0x14,P,P+4);return [list(struct.unpack('<32f',b.u.mem_read(u32(b.u,P+4*k),128))) for k in (0,1)]
for mode,name in ((1,'Post Fader'),(2,'Post Bypass')):
 b=low();b.set((0x18b,mode));b.tick();o=b.strip(2,(A,),0.,1)
 check(max(o[0])<.1 and near(mono(b),[.2]*32),name+': heard with the LFO, recorded without')
 b.tick();b.strip(2,(A,B),.5,1);l,r=stereo(b);k=.5 if mode==1 else 1.
 check(near(l,[.2*k]*32) and near(r,[-.1]*32),name+', panned stereo track: the take '+('has the pan, as stock' if mode==1 else 'has no pan, as before'))
b=low();b.tick();b.strip(2,(A,),0.,1);b.lfo(on=0);b.run(30);b.tick();o=b.strip(2,(B,),0.,1);check(near(mono(b),o[0]),'a copy no take fetched is not left for a later one')
b=low();b.tick();b.strip(2,([1.]*32,[1.]*32));l,r=b.read(MIX+0x20+2*0x130+0x14);check(near(l,r) and max(l)<.2,'both sides of a stereo track')
b.bus(MAIN+40,None);b.tick();check(b.strip(2,(None,)) is None,'a silent track stays silent')
b=Box(full=True);b.play=1;b.lfo();check(near(b.run(30),[1.]*960),'no memory block at boot: no LFO, the track as usual')
