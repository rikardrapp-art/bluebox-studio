"""Clip fades (FADE.md, step 59). M4: the take field 0x89 (trackfade), its
default, and the track build sending a segment's fades after its offset
(stock track build, stream open and the M7 mailbox substituted). M7: the
stock transport at 120 BPM, the stock track player constructed and fed its
messages through stock's own switch cases, its segment start and its voice
render run as firmware with a stream that reads 1.0: the blocks that come
out are the gain. Compared with the exact fade lines and, without fades,
with stock sample for sample.
"""
from firmware_harness import *
import firmware_harness as H
L7=M['symbols']['loop7'];C=M['symbols']['clip4']
APP=0x300173d0;BAR=3840;OFS=0x86;LOOP=0x87;FADE=0x89;PTR=0x40000000
def cs(u,a):return bytes(u.mem_read(a,64)).split(b'\0')[0]
def pack(fin,fout):return fin//15|(fout//15)<<15
def bl_target(image,a):
 h1,h2=struct.unpack('<HH',image[a-0x8040000:a-0x8040000+4])
 s=(h1>>10)&1;j1=(h2>>13)&1;j2=(h2>>11)&1
 off=(s<<24)|((1-(j1^s))<<23)|((1-(j2^s))<<22)|((h1&0x3ff)<<12)|((h2&0x7ff)<<1)
 return a+4+(off-(1<<25) if s else off)

# ---- patches ----
check(all(bl_target(stock,a)==0x8056e34 and bl_target(patched,a)==L7['fade_start'] for a in (0x8057052,0x805706c,0x805708a,0x80571c8)),'all four segment starts of the track player go through fade_start')
check(bl_target(stock,0x805713e)==0x805ce20 and bl_target(patched,0x805713e)==L7['fade_ramp'],'the voice block goes through fade_ramp after stock\'s ramp')
tbl=lambda image,i:struct.unpack('<I',image[0x805749c+4*(i-0x162)-0x8040000:][:4])[0]
check([tbl(stock,i) for i in (0x169,0x16a,0x16b)]==[0x8057251,0x8057251,0x80576a5] and [tbl(patched,i) for i in (0x169,0x16a,0x16b)]==[L7['fade_msg_in']|1,L7['fade_msg_out']|1,L7['fade_msg_index']|1],'player messages 0x169 / 0x16a (nothing in stock) and 0x16b go to the fade cases')
check(bl_target(patched,0x812428c)==C['clip_fade_send_shim'],'the track build sends the fades after each segment\'s offset')

# ---- M4: definition, default, capacity ----
def defs(image):
 u=machine(image);stub(u,0x8103128,lambda u:u.reg_write(UC_ARM_REG_R0,0xc0010000));call(u,0x8134cb8,0);return u
old=defs(stock);new=defs(patched);d=0xc0010000+FADE*28
check(bytes(old.mem_read(d,28))==bytes(28) and struct.unpack('<H',new.mem_read(d,2))[0]==FADE and cs(new,u32(new,d+24))==b'trackfade','definition 0x89 (unused in stock), assets.xml key trackfade')
del old,new
check([patched[a-0x8040000] for a in (0x811e1aa,0x811e2b4)]==[10,10] and patched[0x8126d20-0x8040000:0x8126d24-0x8040000]==bytes.fromhex('4ff00a09'),'room for 10 fields a take at the three boot sites')
u=machine();stub(u,0x8103128,lambda q:q.reg_write(UC_ARM_REG_R0,0xc0010000));u.mem_write(0x24010000,b'\x06');call(u,0x81202b8,0x24020000,0x24010000)
n=struct.unpack('<H',u.mem_read(0x2402000a,2))[0];e=u32(u,0x24020004)
f=[struct.unpack('<H2xi',u.mem_read(e+i*8,8)) for i in range(n)]
check(f[-5:]==[(OFS,0),(LOOP,0),(0x88,0),(FADE,0),(0x8a,0)] and n<=10,'take defaults end with fades 0 (none): '+str(f))
del u

# ---- M4: the track build sends the fades ----
HEAP=[0xc0010000]
def alloc(q):
 a=HEAP[0];HEAP[0]=(a+q.reg_read(UC_ARM_REG_R0)+15)&~15;q.reg_write(UC_ARM_REG_R0,a)
def machine_with(image):
 u=machine(image);HEAP[0]=0xc0010000
 stub(u,0x8103128,alloc);call(u,0x8134cb8,0);call(u,0x8120abc)
 for t in range(12):
  buf=HEAP[0];HEAP[0]+=255*6+16;w32(u,APP+t*276+0x5f0c,buf);u.mem_write(APP+t*276+0x5f10,b'\0\0')
 segs=HEAP[0];HEAP[0]+=255*40+16;w32(u,APP+0x740c,segs);u.mem_write(APP+0x740c+0x204,bytes(8))
 u.mem_write(APP+0x7618,bytes(64))
 stub(u,0x81052aa,lambda q:q.reg_write(UC_ARM_REG_R0,u32(q,q.reg_read(UC_ARM_REG_R0)+0)))
 stub(u,0x810a470,lambda q:None)
 for a in (0x811f0fc,0x81438ac,0x810311c,0x8123454):stub(u,a,lambda q:None)
 u.sent=[];stub(u,0x8108784,lambda q:u.sent.append((q.reg_read(UC_ARM_REG_R1),q.reg_read(UC_ARM_REG_R2),q.reg_read(UC_ARM_REG_R3))))
 call(u,0x8120202,APP+0xee8,8);call(u,0x812028e,APP+0xee8,0x165,9)
 u.mem_write(0x24010000,b'\x06')
 return u
def take(u,i,track,start,end,num,name,ofs=0,loop=0,fade=0):
 a=APP+0xef8+i*20;call(u,0x81202b8,a,0x24010000)
 for k,v in ((0x164,track),(0x166,start),(0x167,end),(0x169,num),(0x16d,1),(OFS,ofs),(LOOP,loop),(FADE,fade)):call(u,0x8120264,a,k,v)
 nb=HEAP[0];HEAP[0]+=256;u.mem_write(nb,name+b'\0');w32(u,a+16,nb)
def build(u,t):
 u.sent=[];u.mem_write(0x24010010,struct.pack('<H',t));call(u,0x8124030,APP,0x24010010)
 out=[];cur=None
 for _,k,v in u.sent:
  if k==0x16b:cur={};out.append(cur)
  elif cur is not None and k in (0x166,0x167,0x169,0x16a):cur[k]=v
 return [(c[0x166]/BAR,c[0x167]/BAR,c.get(0x169),c.get(0x16a)) for c in out],[k for _,k,_ in u.sent]
s=machine_with(stock);u=machine_with(patched)
for q in (s,u):take(q,0,0,0,8*BAR,1,b'T1.WAV');take(q,1,1,0,4*BAR,2,b'T2.WAV')
check(build(s,0)==build(u,0) and build(s,1)==build(u,1),'takes without fades: the very messages stock sends')
take(u,1,1,0,4*BAR,2,b'T2.WAV',fade=pack(BAR,BAR//2))
g,ids=build(u,1);i=ids.index(0x168)
check(g==[(0,4,BAR<<16,(BAR//2)<<16)] and ids[i+1:i+3]==[0x169,0x16a],'a take with a 1 bar fade in and a 1/2 bar fade out: 0x169 (from its start 0, 3840) and 0x16a (to its end 0, 1920) right after the offset: '+str(g))
# a clip looping 1 bar over 4 bars: the fades reach the laps they lie in
take(u,2,2,8*BAR,12*BAR,3,b'T3.WAV',ofs=BAR,loop=PTR|BAR,fade=pack(2*BAR,3*BAR//2))
g,_=build(u,2)
check(g==[(8,9,2*BAR<<16,None),(9,10,BAR|2*BAR<<16,None),(10,11,None,BAR|(3*BAR//2)<<16),(11,12,None,(3*BAR//2)<<16)],'a clip looping 1 bar, fade in 2 bars, fade out 1 1/2 bars: laps 1-2 get the fade in (0, 1 bar in), laps 3-4 the fade out (1 bar, 0 before the end), nothing else: '+str(g))
# two clips of one file on one track (one stream, the segments name the owner): each its own fades
take(u,3,3,0,2*BAR,4,b'T4.WAV',fade=pack(BAR,0));take(u,4,3,4*BAR,6*BAR,5,b'T4.WAV',ofs=BAR,loop=PTR,fade=pack(0,BAR))
g,_=build(u,3)
check(g==[(0,2,BAR<<16,None),(4,6,None,BAR<<16)],'two clips of one file share its stream; each segment gets the fades of its own take: '+str(g))
# a newer take over the start of a faded take: the part left knows where it is in the fade
take(u,5,1,0,BAR//2,6,b'T5.WAV')
g,_=build(u,1)
check(g==[(0,0.5,None,None),(0.5,4,(BAR//2)|BAR<<16,(BAR//2)<<16)],'a newer take over the first half bar: the rest starts half a bar into its fade in: '+str(g))
del s,u

# ---- M7: the track player ----
T=0xc0100000;TPP=0x24000100;P=0xc0200000;OBJ=0x24000200;VT=0x24000240
BLK=0x24000300;LBUF=0x24001000;RBUF=0x24002000;N=32;SPB=25   # 120 BPM: 25 samples a tick
READ=0x80dff80;SEEK=0x80dff90
def player(image):
 u=machine(image,double=True);call(u,0x805808c,T)
 u.mem_write(T+0x158,struct.pack('<q',0));u.mem_write(T+0x178,b'\0');call(u,0x80585fc,T)
 w32(u,TPP,T);call(u,0x8056d54,P);w32(u,P+0x90,OBJ);w32(u,OBJ,VT);w32(u,VT+8,READ|1);w32(u,VT+0x14,SEEK|1)
 def read(q):
  sp=q.reg_read(UC_ARM_REG_SP);l,r,n=u32(q,sp+4),u32(q,sp+8),u32(q,sp+12)
  q.mem_write(l,struct.pack('<f',1.)*n);q.mem_write(r,struct.pack('<f',1.)*n);q.reg_write(UC_ARM_REG_R0,1)
 stub(u,READ,read);stub(u,SEEK,lambda q:q.mem_write(q.reg_read(UC_ARM_REG_R0),struct.pack('<q',1<<30)))   # the file's length: long
 w32(u,BLK,N);w32(u,BLK+4,0);w32(u,BLK+8,LBUF);w32(u,BLK+12,RBUF);u.mem_write(BLK+0x10,b'\0\0')
 return u
def msg(u,i,v):
 u.reg_write(UC_ARM_REG_R4,P);sp=0x2407e000;u.reg_write(UC_ARM_REG_SP,sp);w32(u,sp+0x30,v)
 u.emu_start(u32(u,0x805749c+4*(i-0x162))|1,0x8057250,count=20000)
 if u.reg_read(UC_ARM_REG_PC)!=0x8057250:raise AssertionError('message case %#x'%i)
def segments(u,segs,fades=True):
 msg(u,0x16c,0)
 for k,(a,b,ofs,fin,fout) in enumerate(segs):
  msg(u,0x16b,k);msg(u,0x16f,0);msg(u,0x166,a);msg(u,0x167,b);msg(u,0x168,ofs)
  if fades and fin is not None:msg(u,0x169,fin)
  if fades and fout is not None:msg(u,0x16a,fout)
def play(u,blocks):
 call(u,0x8056f98,P,0,TPP)
 out=[]
 for _ in range(blocks):
  acc=[0.]*N
  for v in (P+0x20,P+0x58):
   if not u.mem_read(v,1)[0]:continue
   u.mem_write(LBUF,bytes(4*N));u.mem_write(RBUF,bytes(4*N))
   call(u,0x8057098,P,v,BLK,TPP)
   l=struct.unpack('<%df'%N,u.mem_read(LBUF,4*N));r=struct.unpack('<%df'%N,u.mem_read(RBUF,4*N))
   if l!=r:raise AssertionError('left and right differ')
   acc=[x+y for x,y in zip(acc,l)]
  out+=acc;call(u,0x8058230,T,N)
 return out
def line(k,a,b):return 0. if k<a else 1. if k>=b else (k-a)/(b-a)
# without fades: as stock, sample for sample (one segment, and laps)
for segs in ([(0,BAR,0,None,None)],[(0,BAR//4,0,None,None),(BAR//4,BAR//2,0,None,None)]):
 a=player(stock);segments(a,segs,False);b=player(patched);segments(b,segs)
 x=play(a,BAR//2*SPB//N+40);y=play(b,BAR//2*SPB//N+40)
 check(x==y and min(x[300:BAR//4*SPB])==1.,'no fades, %d segment(s): the blocks are stock\'s, sample for sample (full level)'%len(segs))
# one take: bars 1-2, fade in 1 bar, fade out 1/2 bar
u=player(patched);segments(u,[(0,2*BAR,0,BAR<<16,(BAR//2)<<16)])
o=play(u,2*BAR*SPB//N+20);L=2*BAR*SPB
want=[line(k,0,BAR*SPB)*(1-line(k,L-BAR//2*SPB,L)) for k in range(len(o))]
err=max(abs(o[k]-want[k]) for k in range(256,L))
check(err<2e-3,'fade in 1 bar (96000 samples) and out 1/2 bar on a 2 bar take: the exact lines, worst %.5f'%err)
check(abs(o[BAR*SPB//2]-.5)<2e-3 and o[BAR*SPB+10]>.999 and abs(o[L-BAR*SPB//4]-.5)<2e-3 and max(o[L:])<1e-3,'half way through the fade in 0.5, then 1, half way through the fade out 0.5, silent after the end')
# a clip looping 1 bar over 4 laps: fade in 2 bars, fade out 1 1/2 bars, through four segments
# (the joins are compared with stock's own blocks there: its crossfade of the
# two voices is not exactly 1 in this harness, 0.90 .. 1.13 for 256 samples)
laps=[(0,BAR,0,2*BAR<<16,None),(BAR,2*BAR,0,BAR|2*BAR<<16,None),(2*BAR,3*BAR,0,None,BAR|(3*BAR//2)<<16),(3*BAR,4*BAR,0,None,(3*BAR//2)<<16)]
a=player(stock);segments(a,laps,False);ref=play(a,4*BAR*SPB//N+20)
u=player(patched);segments(u,laps);o=play(u,4*BAR*SPB//N+20);L=4*BAR*SPB
want=[ref[k]*line(k,0,2*BAR*SPB)*(1-line(k,L-3*BAR//2*SPB,L)) for k in range(len(o))]
err=max(abs(o[k]-want[k]) for k in range(256,L))
edges=[max(abs(o[k]-want[k]) for k in range(j*BAR*SPB-300,j*BAR*SPB+300)) for j in (1,2,3)]
check(err<4e-3,'four laps of 1 bar: one fade in over the first two and one fade out over the last 1 1/2 (stock\'s blocks times the lines), worst %.5f, at the joins %s'%(err,['%.4f'%x for x in edges]))
# a segment that starts after the transport (a newer take before it): its delay
u=player(patched);segments(u,[(BAR//2,BAR,0,(BAR//2)|BAR<<16,None)])
o=play(u,BAR*SPB//N+20)
want=[line(k,0,BAR*SPB) if k>=BAR//2*SPB and k<BAR*SPB else 0. for k in range(len(o))]
err=max(abs(o[k]-want[k]) for k in range(BAR//2*SPB+256,BAR*SPB))
check(err<2e-3 and max(o[:BAR//2*SPB])==0.,'a segment from half a bar, half way into its take\'s 1 bar fade in: silent before, then from 0.5 up the same line, worst %.5f'%err)
# 0x16b clears what a segment had before
u=player(patched);segments(u,[(0,BAR,0,BAR<<16,BAR<<16)]);segments(u,[(0,BAR,0,None,None)])
o=play(u,BAR*SPB//N+20)
check(min(o[256:BAR*SPB-32])>.999,'a segment set again without fades plays at full level (0x16b cleared the old ones)')
# a stop half way through the fade in (stock: the voice ending, its ramp to 0 over 256 samples)
u=player(patched);segments(u,[(0,2*BAR,0,BAR<<16,None)])
o=play(u,BAR*SPB//2//N);last=o[-1]
v=P+0x20;u.mem_write(v+1,b'\1');u.mem_write(v+0x28+8,struct.pack('<fi',0.,256))
tail_=[]
for _ in range(10):
 u.mem_write(LBUF,bytes(4*N));u.mem_write(RBUF,bytes(4*N));call(u,0x8057098,P,v,BLK,TPP)
 tail_+=struct.unpack('<%df'%N,u.mem_read(LBUF,4*N))
check(abs(last-.5)<2e-3 and max(tail_)<=last+1e-4 and tail_[256]<1e-6 and all(b<=a+1e-6 for a,b in zip(tail_,tail_[1:])),'a stop half way through the fade in: from 0.5 straight down to 0 with stock\'s 256-sample ramp, never up')
print(H.checks,'fade checks passed; how it sounds needs the box.')
