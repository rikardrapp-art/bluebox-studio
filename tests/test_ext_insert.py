"""External insert on Out 2 (EXT_INSERT.md). The patched firmware's own code
runs: the sidechain duck node's process pointer, the stock bus helpers and
the output node wrapper; only the two native node bodies are stubbed, to see
what they receive. The settings part runs the stock definition, default and
row-list builders."""
from firmware_harness import *
import firmware_harness as H
D7=M['symbols']['duck7'];C7=M['symbols']['cue7'];C4=M['symbols']['4'];PC=M['symbols']['pcm4']
TR2,RET2,TR3,RET3=0x1d1,0x1d2,0x1d3,0x1bf
OUT=0xc0001000;NODE=0xc0002000;VT=0x806a98c;BANK=0xc0010000;LINK=0x38800648
MAIN=CTX+0x150e4;INPUT=CTX+0x158a0;MODE=CTX+0x16552;DTCM=0x20004000;TRP=0x24010000
Q12=CTX+12*0x604+4;Q24=CTX+24*0x604+4
check(u32(machine(stock),VT+12)==0x804dc81 and u32(machine(patched),VT+12)==D7['ext_duck_process']|1,'the sidechain duck node (after EQ and gate) runs the insert first')
def close(a,b,e=1e-5):return len(a)==len(b) and all(abs(x-y)<=e for x,y in zip(a,b))
class Box:
 def __init__(s,stereo,limit=0x100000):
  u=s.u=machine(patched,double=True);s.out=None;s.duck=[]
  stub(u,0x804dc80,lambda u:(s.duck.append(u.reg_read(UC_ARM_REG_R0)),u.reg_write(UC_ARM_REG_R0,1)))
  stub(u,0x804e21c,lambda u:u.reg_write(UC_ARM_REG_R0,1))
  def alloc(u):a=u32(u,0x24000004);w32(u,0x24000004,a+u.reg_read(UC_ARM_REG_R0));u.reg_write(UC_ARM_REG_R0,a)
  stub(u,0x80412a4,alloc)
  w32(u,0x24000004,BANK);w32(u,0x24000000,BANK+limit)
  u.mem_write(BANK,b'\xa5'*4096);u.mem_write(LINK,b'\x5a'*24)
  u.mem_write(0x38800400,b'\x77'*0x248);u.mem_write(0x38800680,b'\x77'*64)
  call(u,D7['ext_allocate'])
  w32(u,OUT+0x18,12);w32(u,CTX,TRP);s.mode(stereo)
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
t,o,o3=b.settle({3:(A,B),4:(A,)},{5:(X,Y)},evs=[(TR2,4),(RET2,15)])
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
for v in range(18):
 src={i:([.1*(i+1)]*32,[-.1*(i+1)]*32) for i in range(6)}
 t,_,_=b.settle({3:(A,B)},src,evs=[(RET2,v)]);g=.1*(v//3+1)
 want=((g,-g),(g,g),(-g,-g))[v%3]
 if not(close(t[3][0],[want[0]]*32) and close(t[3][1],[want[1]]*32)):raise AssertionError('return %d'%v)
check(True,'all 18 returns: In1..In6 as stereo, L or R on both sides')

# Mono inserts.
b=Box(0);src={5:(X,Y)}
t,o,o3=b.settle({0:(A,),1:(B,),2:(A,B)},src,evs=[(TR2,1),(RET2,16),(TR3,2),(RET3,17)])
check(len(o)==1 and close(o[0],A) and len(o3)==1 and close(o3[0],B),'Mono: track 1 on OUT2 (left), track 2 on OUT3 (right), at full level')
check(len(t[0])==1 and close(t[0][0],X) and len(t[1])==1 and close(t[1][0],Y),'Mono: In6L and In6R come back, mono tracks stay mono: one input carries two inserts')
t,o,_=b.settle({2:(A,B)},src,evs=[(TR2,3),(TR3,0)])
check(close(o[0],[.1]*32) and close(t[2][0],X) and close(t[2][1],X),'stereo track, mono insert: (L+R)/2 out, the return on both sides')
t,o,_=b.settle({2:(A,B)},src,evs=[(RET2,15)])
check(close(o[0],[.1]*32) and close(t[2][0],X) and close(t[2][1],Y),'stereo track, mono send, stereo return: the effect\'s stereo image')
t,o,_=b.settle({2:(A,)},src)
check(close(o[0],A) and close(t[2][0],X) and close(t[2][1],Y),'mono track, mono send, stereo return: the track becomes stereo')
b=Box(0);t,o,o3=b.settle({7:(A,)},{0:(X,Y)},evs=[(TR2,8),(RET2,1),(TR3,8),(RET3,2)])
check(close(o[0],A) and close(o3[0],X) and close(t[7][0],Y),'both inserts on one track: two effects in series')

# Mode, clock and Off.
b=Box(1);b.settle({0:(A,B)},src,evs=[(TR2,1),(RET2,15),(TR3,2)])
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

# No room in the arena, and cleared settings.
b=Box(1,limit=64);t,o,_=b.settle({0:(A,B)},src,evs=[(TR2,1)])
check(u32(b.u,0x24000004)==BANK and close(t[0][0],A) and close(o[0],DC[0]),'no room at boot: nothing allocated, the insert stays Off')
b=Box(1);b.settle({0:(A,B)},src,evs=[(TR2,1)]);size=u32(b.u,0x24000004)-BANK
b.u.mem_write(BANK,bytes(size));t,_,_=b.settle({0:(A,B)},src)
check(size<=640 and close(t[0][0],X),'a cleared block (%d bytes) starts again from the settings'%size)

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
ins=[n for i in range(1,7) for n in ('In%d'%i,'In%dL'%i,'In%dR'%i)];trk=['Off']+['Track %d'%i for i in range(1,13)]
check([definition(i) for i in (TR2,RET2,TR3,RET3)]==[(TR2,5,'OUT2 Insert:',trk,'o2instrk'),(RET2,5,'OUT2 Return:',ins,'o2insret'),(TR3,5,'OUT3 Insert:',trk,'o3instrk'),(RET3,5,'OUT3 Return:',ins,'o3insret')],'four settings: tracks, and the inputs with the names of the Source list')
u.mem_write(0x24010000,b'\x02');call(u,0x81202b8,SES+0xe78,0x24010000)
def get(i):return call(u,0x8120234,SES+0xe78,i)
def put(i,v):call(u,0x8120264,SES+0xe78,i,v)
check([get(i) for i in (TR2,RET2,TR3,RET3)]==[0,15,0,17],'a new or older project: both Off, returns In6 and In6R')
n,cap=struct.unpack('<HH',u.mem_read(SES+0xe78+10,4));check(n<cap,'the main set has room (%d of %d)'%(n,cap))
LIST=0x24020000;CELL=0x24011800;APPV=0xc0400000;EDIT=APPV+0x1e978
w32(u,0x3000d9fc,APPV);w32(u,EDIT,0x814ca10)
def rows(fn=C4['ext_rows'],cell=12):
 u.mem_write(CELL,struct.pack('<H',cell));call(u,fn,SES,CELL,LIST);k=u32(u,LIST)
 return [struct.unpack('<H6xi',u.mem_read(LIST+4+12*i,12)) for i in range(k)]
put(TR2,4);put(RET3,16)
put(0x18c,1);st=rows(0x8121cf4);r=rows();i=[x for x,_ in r].index(0x18c)
check(r[i+1:i+3]==[(TR2,4),(RET2,15)] and r[:i+1]+r[i+3:]==st,'Stereo: OUT2 Insert and OUT2 Return under OUT2 Mode, every stock row in place')
put(0x18c,0);st=rows(0x8121cf4);r=rows()
check(r[i+1:i+5]==[(TR2,4),(RET2,15),(TR3,0),(RET3,16)] and r[:i+1]+r[i+5:]==st,'Mono: OUT3 Insert and OUT3 Return too')
check(rows(cell=13)==rows(0x8121cf4,13),'the other output pages are unchanged')
sent=[];stub(u,0x8124b44,lambda u:(sent.append((u.reg_read(UC_ARM_REG_R2),u.reg_read(UC_ARM_REG_R3))),put_now(u)))
def put_now(u):   # the stock knob path stores the value in the set
 a=u32(u,SES+0xe78+4)
 for k in range(struct.unpack('<H',u.mem_read(SES+0xe78+10,2))[0]):
  if struct.unpack('<H',u.mem_read(a+8*k,2))[0]==u.reg_read(UC_ARM_REG_R2):w32(u,a+8*k+4,u.reg_read(UC_ARM_REG_R3))
def knob(i,v):
 u.mem_write(EDIT+0xa3e2,b'\0');u.mem_write(CELL,struct.pack('<H',12));call(u,PC['pc_knob'],SES,CELL,i,v);return u.mem_read(EDIT+0xa3e2,1)[0]
check(knob(0x18c,1)==1 and knob(0x18c,1)==0 and knob(TR2,2)==0 and sent==[(0x18c,1),(0x18c,1),(TR2,2)],'every edit takes the stock path; only a changed OUT2 Mode rebuilds the page')
print('External insert checks:',H.checks)
