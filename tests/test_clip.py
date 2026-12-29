"""Pointer clips (POINTER_CLIPS.md): COPY, CUT, PASTE, UNDO on EDIT page 2
change the takes themselves. Stock code runs for the take sets and their
file names, the new-take allocator 0x08123218, the take drop 0x08126194 and
the track build 0x08124030 (with the clip hook before its resolver);
substituted: stream open / close, the M7 mailbox (whose messages are the
result), the assets.xml save, the UI notification and the project name.
"""
from firmware_harness import *
import firmware_harness as H
L=M['symbols']['clip4']
APP=0x300173d0;BAR=3840;LINE=0x38800ee0;OFS=0x86;LOOP=0x87;PTR=0x40000000;SPLIT=4
HEAP=[0xc0010000]
def alloc(q):
 a=HEAP[0];HEAP[0]=(a+q.reg_read(UC_ARM_REG_R0)+15)&~15;q.reg_write(UC_ARM_REG_R0,a)
def bl_target(image,a):
 h1,h2=struct.unpack('<HH',image[a-0x8040000:a-0x8040000+4])
 s=(h1>>10)&1;j1=(h2>>13)&1;j2=(h2>>11)&1
 off=(s<<24)|((1-(j1^s))<<23)|((1-(j2^s))<<22)|((h1&0x3ff)<<12)|((h2&0x7ff)<<1)
 return a+4+(off-(1<<25) if s else off)
check(bl_target(stock,0x81241e4)==0x811fe7e and bl_target(patched,0x81241e4)==L['clip_resolve_shim'],'track play list resolver call goes through the clips')
def cstr(q,a):return bytes(q.mem_read(a,256)).split(b'\0')[0].decode()
SLOTS=40
def machine_with(image):
 u=machine(image);HEAP[0]=0xc0010000
 stub(u,0x8103128,alloc);call(u,0x8134cb8,0);call(u,0x8120abc)
 for t in range(12):                               # lanes: 255 entries of 6 bytes
  buf=HEAP[0];HEAP[0]+=255*6+16;w32(u,APP+t*276+0x5f0c,buf);u.mem_write(APP+t*276+0x5f10,b'\0\0')
 segs=HEAP[0];HEAP[0]+=255*40+16;w32(u,APP+0x740c,segs);u.mem_write(APP+0x740c+0x204,bytes(8))
 u.mem_write(APP+0x7618,bytes(64))
 u.mem_write(0x24010000,b'\x06')
 for i in range(1024):                             # empty takes (a project load: type 6, empty name)
  a=APP+0xef8+i*20
  if i<SLOTS:call(u,0x8120202,a,image[0x811e1aa-0x8040000]);call(u,0x81202b8,a,0x24010000);call(u,0x810523a,a+16)
  else:u.mem_write(a,bytes(20));nb=HEAP[0];HEAP[0]+=16;u.mem_write(nb,bytes(16));w32(u,a+16,nb)
 u.opened=0;u.closed=0;u.saves=0
 stub(u,0x810a470,lambda q:setattr(u,'opened',u.opened+1));stub(u,0x810a73c,lambda q:setattr(u,'closed',u.closed+1))
 stub(u,0x811f0fc,lambda q:None);stub(u,0x810311c,lambda q:None);stub(u,0x813c384,lambda q:None)
 stub(u,0x8123454,lambda q:setattr(u,'saves',u.saves+1))
 u.sent=[];stub(u,0x8108784,lambda q:u.sent.append((q.reg_read(UC_ARM_REG_R1),q.reg_read(UC_ARM_REG_R2),q.reg_read(UC_ARM_REG_R3))))
 u.mem_write(0x24010000,b'\x07');call(u,0x81202b8,APP+0xee8,0x24010000);call(u,0x8120264,APP+0xee8,0x165,3);u.mem_write(0x24010000,b'\x06')
 # EDIT page block: buttons, then struct edit_state {page, title[32], copy(24), store*}
 blk=HEAP[0];HEAP[0]+=20*160+512;w32(u,LINE+12,blk)
 st=HEAP[0];HEAP[0]+=262144;u.mem_write(st,struct.pack('<I',0x50494c43)+bytes(262140))
 w32(u,blk+20*160+64,st);u.store=st
 stub(u,0x8125440,lambda q:q.mem_write(APP+0x73e0,bytes(q.mem_read(q.reg_read(UC_ARM_REG_R1),35))))   # stock's transport write: the cursor PASTE moves
 u.name='Proj'
 stub(u,0x8122458,lambda q:q.mem_write(q.reg_read(UC_ARM_REG_R1),u.name.encode()+b'\0'))
 return u
def take(u,i,track,start,end,num,name,ofs=0,loop=0):
 a=APP+0xef8+i*20;nb=HEAP[0];HEAP[0]+=256;u.mem_write(nb,name.encode()+b'\0');call(u,0x810526c,a+16,nb)
 for k,v in ((0x164,track),(0x166,start),(0x167,end),(0x169,num),(0x16d,1),(OFS,ofs),(LOOP,loop)):call(u,0x8120264,a,k,v)
def get(u,i,k):return call(u,0x8120234,APP+0xef8+i*20,k)
def name(u,i):return cstr(u,u32(u,APP+0xef8+i*20+16))
def takes(u,t):
 out=[]
 for i in range(SLOTS):
  if name(u,i) and get(u,i,0x164)==t and get(u,i,0x16d):
   out.append((name(u,i),get(u,i,0x166)/BAR,get(u,i,0x167)/BAR,get(u,i,OFS)/BAR,(get(u,i,LOOP)&0x3fffffff)/BAR,bool(get(u,i,LOOP)&PTR),get(u,i,0x169)))
 return sorted(out,key=lambda x:(x[1],x[6]))
def build(u,t):
 u.sent=[];u.mem_write(0x24010010,struct.pack('<H',t));call(u,0x8124030,APP,0x24010010)
 out=[];cur=None
 for _,k,v in u.sent:
  if k==0x16b:cur={};out.append(cur)
  elif cur is not None and k in (0x16f,0x166,0x167,0x168):cur[k]=v
 return [(c[0x166]/BAR,c[0x167]/BAR,c[0x168]/BAR) for c in out]
def transport(u,cursor,i,o):u.mem_write(APP+0x73e0,struct.pack('<qqqq',cursor,0,i,o))
def select(u,t):u.mem_write(APP+0x7398,struct.pack('<H',t))
COPY,CUT,PASTE,UNDO=range(4)
def press(u,which):return call(u,L['clip_button'],which,0,count=6000000)   # CUT of everything on every track: about 3.5 M (step 58)

s=machine_with(stock);u=machine_with(patched)
for q in (s,u):take(q,0,0,0,16*BAR,1,'T1.WAV');take(q,1,1,0,8*BAR,2,'T2.WAV')
check(build(s,0)==build(u,0)==[(0,16,0)] and build(s,1)==build(u,1),'no clips: tracks build exactly as stock')
del s
select(u,0);transport(u,0,4*BAR,6*BAR)
check(press(u,CUT)==1,'CUT bars 5-7 on track 1 is done')
check(takes(u,0)==[('T1.WAV',0,4,0,0,True,1),('T1.WAV',6,16,6,0,True,1)],'CUT in the middle: two clips of the file (same take number, pointers): bars 1-5, and bars 7-17 from bar 7 of the file: '+str(takes(u,0)))
check(get(u,0,0x16d)==0 and name(u,0)=='T1.WAV' and get(u,0,0x166)==0 and get(u,0,0x167)==16*BAR and not get(u,0,LOOP)&PTR,'the recorded take stays as it was, inactive (Play off)')
check(build(u,0)==[(0,4,0),(6,16,6)] and u.saves>=1 and u.mem_read(APP+0x73a1,1)==b'\1','the track plays the two parts through one stream; assets.xml saved and the project marked changed as after a take')
check(press(u,UNDO)==1 and takes(u,0)==[('T1.WAV',0,16,0,0,False,1)] and build(u,0)==[(0,16,0)],'UNDO: one take again, the new clip gone: '+str(takes(u,0)))
transport(u,0,0,16*BAR)
check(press(u,CUT)==1 and takes(u,0)==[] and build(u,0)==[] and name(u,0)=='T1.WAV' and get(u,0,0x16d)==0,'CUT over a whole take: it goes inactive, nothing plays (the take and file stay)')
check(press(u,UNDO)==1 and takes(u,0)==[('T1.WAV',0,16,0,0,False,1)],'UNDO brings it back with its file name and fields: '+str(takes(u,0)))
# COPY to another track
transport(u,0,2*BAR,4*BAR)
check(press(u,COPY)==1,'COPY bars 3-5 of track 1')
select(u,1);transport(u,20*BAR,0,0)
check(press(u,PASTE)==1,'PASTE at bar 21 on track 2')
t1=takes(u,1)
check(t1[:1]==[('T2.WAV',0,8,0,0,False,2)] and [x[:6] for x in t1[1:]]==[('T1.WAV',20,22,2,0,True)] and t1[1][6]==3,'PASTE: a new clip of T1.WAV on track 2 at bar 21 from bar 3 of the file, with the next take number (on top): '+str(t1))
check(build(u,1)==[(0,8,0),(20,22,2)],'track 2 plays its take and the clip')
check(press(u,UNDO)==1 and takes(u,1)==[('T2.WAV',0,8,0,0,False,2)],'UNDO removes the pasted clip')
# steps 135, 138: PASTE leaves the cursor at the end of the copy: pressed again, the next one goes after it
cursor=lambda:struct.unpack('<q',u.mem_read(APP+0x73e0,8))[0]/BAR;transport(u,20*BAR,2*BAR,4*BAR)
spans=lambda t:sorted((x[1],x[2]) for x in takes(u,t) if x[1]>=20)
r=[press(u,PASTE) for _ in range(3)];check(r==[1]*3 and spans(1)==[(20,22),(22,24),(24,26)],'PASTE three times: three in a row: '+str(spans(1)));check(cursor()==26,'the cursor at the end of the last')
press(u,UNDO);c=cursor();press(u,PASTE);check(c==24 and cursor()==26 and spans(1)==[(20,22),(22,24),(24,26)],'UNDO: the cursor back with it; PASTE: the third again')
press(u,UNDO);press(u,UNDO);c=cursor();press(u,5);d=cursor();press(u,PASTE);check((c,d,cursor())==(22,24,26) and spans(1)==[(20,22),(22,24),(24,26)],'UNDO twice, REDO, PASTE: the cursor goes along')
transport(u,10*BAR,2*BAR,4*BAR);press(u,UNDO);check(cursor()==10 and spans(1)==[(20,22),(22,24)],'moved since: UNDO leaves the cursor');press(u,5);check(cursor()==10 and len(spans(1))==3,'and REDO')
transport(u,40*BAR,2*BAR,4*BAR);press(u,PASTE);check([x for x in spans(1) if x[0]>=40]==[(40,42)],'the cursor moved: there')
for _ in range(4):press(u,UNDO)
check(takes(u,1)==[('T2.WAV',0,8,0,0,False,2)],'and all of it back');transport(u,20*BAR,2*BAR,4*BAR)
# move: CUT + PASTE
select(u,0);transport(u,0,8*BAR,16*BAR)
press(u,CUT);transport(u,24*BAR,0,0);press(u,PASTE)
check([x[:6] for x in takes(u,0)]==[('T1.WAV',0,8,0,0,True),('T1.WAV',24,32,8,0,True)] and build(u,0)==[(0,8,0),(24,32,8)],'CUT + PASTE moves bars 9-17 to bar 25: '+str(takes(u,0)))
press(u,UNDO);press(u,UNDO)
check(takes(u,0)==[('T1.WAV',0,16,0,0,False,1)],'two UNDOs: as before the move')
# paste on top: what is heard is copied (the newest take)
take(u,2,0,4*BAR,6*BAR,9,'T9.WAV')
transport(u,0,3*BAR,7*BAR);press(u,COPY);transport(u,30*BAR,0,0);press(u,PASTE)
got=[x[:5] for x in takes(u,0) if x[1]>=30]
check(got==[('T1.WAV',30,31,3,0),('T9.WAV',31,33,0,0),('T1.WAV',33,34,6,0)],'COPY copies what is heard: T1, then the newer T9 on top, then T1 again; PASTE makes one clip per piece: '+str(got))
press(u,UNDO)
# a looping clip: one bar of the file from bar 3, over bars 9-13
select(u,2);take(u,3,2,8*BAR,12*BAR,10,'T3.WAV',ofs=2*BAR,loop=PTR|BAR)
check(build(u,2)==[(8,9,2),(9,10,2),(10,11,2),(11,12,2)],'a looping clip plays four laps from the same place in the file')
transport(u,0,9*BAR+BAR//2,10*BAR+BAR//2)
press(u,CUT)
got=[x[:5] for x in takes(u,2)]
check(got==[('T3.WAV',8,9.5,2,1),('T3.WAV',10.5,12,2,1)] and sorted(get(u,i,0x88) for i in range(SLOTS) if name(u,i)=='T3.WAV' and get(u,i,0x16d))==[0,BAR//2],'CUT inside the laps: two looping clips, the second starting half a lap in (phase), no extra piece: '+str(got))
check(build(u,2)==[(8,9,2),(9,9.5,2),(10.5,11,2.5),(11,12,2)],'it plays the same audio around the gap')
press(u,UNDO)
transport(u,0,9*BAR,12*BAR);press(u,COPY);transport(u,40*BAR,0,0);press(u,PASTE)
got=[x[:5] for x in takes(u,2) if x[1]>=40]
check(got==[('T3.WAV',40,43,2,1)],'COPY of whole laps stays one looping clip: '+str(got))
press(u,UNDO)
transport(u,0,9*BAR+BAR//2,12*BAR);press(u,COPY);transport(u,40*BAR,0,0);press(u,PASTE)
got=[x[:5] for x in takes(u,2) if x[1]>=40]
check(got==[('T3.WAV',40,42.5,2,1)] and build(u,2)[-3:]==[(40,40.5,2.5),(40.5,41.5,2),(41.5,42.5,2)],'reported: COPY from the middle of a lap stays one clip, which plays from there: '+str((got,build(u,2)[-3:])))
press(u,UNDO)
# refused while playing, and a new project starts over
u.mem_write(APP+0x7408,b'\1');transport(u,0,0,4*BAR)
check(press(u,CUT)==0 and takes(u,2)==[('T3.WAV',8,12,2,1,True,10)],'nothing while playing')
u.mem_write(APP+0x7408,b'\0');u.name='Other'
check(press(u,UNDO)==0 and press(u,PASTE)==0,'another project: no UNDO and an empty clipboard')
# CUT on an empty range: nothing, and the clipboard is kept
u=machine_with(patched);take(u,0,0,0,8*BAR,1,'T1.WAV');select(u,0);transport(u,0,2*BAR,4*BAR)
first=(press(u,CUT),takes(u,0));again=(press(u,CUT),takes(u,0));transport(u,10*BAR,2*BAR,4*BAR);pasted=press(u,PASTE)
check(first[0]==1 and again==(0,first[1]) and pasted==1 and (10.0,12.0) in [(x[1],x[2]) for x in takes(u,0)],'CUT twice: the second does nothing (NOTHING), PASTE still has the first')
press(u,UNDO);back=press(u,UNDO);transport(u,0,2*BAR,4*BAR)
check(back==1 and press(u,CUT)==1 and takes(u,0)==first[1],'CUT, UNDO, CUT on the same range: cut again')
# SPLIT at the cursor: the piece stays where it is and sounds the same
u=machine_with(patched);take(u,0,0,0,8*BAR,1,'T1.WAV');select(u,0);transport(u,3*BAR,0,0)
done=press(u,SPLIT);got=[x[:6] for x in takes(u,0)]
check(done==1 and got==[('T1.WAV',0,3,0,0,True),('T1.WAV',3,8,3,0,True)] and get(u,0,0x16d)==0 and build(u,0)==[(0,3,0),(3,8,3)],'SPLIT a recorded take at bar 4: two clips, the second from bar 4 of the file; the recording is kept, off: '+str(got))
check(press(u,SPLIT)==0 and [x[:6] for x in takes(u,0)]==got,'on a split already: nothing')
transport(u,5*BAR,0,0);press(u,SPLIT);transport(u,0,3*BAR,5*BAR)
check(press(u,CUT)==1 and [x[1:4] for x in takes(u,0)]==[(0,3,0),(5,8,5)],'SPLIT again, the piece between as IN-OUT, CUT: it is gone, the rest untouched')
for _ in range(3):press(u,UNDO)
check(takes(u,0)==[('T1.WAV',0,8,0,0,False,1)],'three UNDOs: the recording as it was: '+str(takes(u,0)))
transport(u,20*BAR,0,0);check(press(u,SPLIT)==0,'SPLIT where nothing plays: nothing')
select(u,2);take(u,3,2,8*BAR,12*BAR,10,'T3.WAV',ofs=2*BAR,loop=PTR|BAR);before=build(u,2)
transport(u,10*BAR,0,0);press(u,SPLIT)
check([x[:5] for x in takes(u,2)]==[('T3.WAV',8,10,2,1),('T3.WAV',10,12,2,1)] and build(u,2)==before,'a looping clip on a lap: two looping clips, the same sound')
press(u,UNDO);transport(u,9*BAR+BAR//2,0,0);press(u,SPLIT);got=[x[:5] for x in takes(u,2)]
check(got==[('T3.WAV',8,9.5,2,1),('T3.WAV',9.5,12,2,1)] and build(u,2)==[(8,9,2),(9,9.5,2),(9.5,10,2.5),(10,11,2),(11,12,2)],'inside a lap: two looping clips, nothing else, the same sound: '+str(got))
press(u,UNDO)
take(u,4,0,2*BAR,4*BAR,9,'T9.WAV');select(u,0);transport(u,3*BAR,0,0);press(u,SPLIT)
check(sorted(x[:3] for x in takes(u,0))==[('T1.WAV',0,8),('T9.WAV',2,3),('T9.WAV',3,4)],'takes over each other: only the one that is heard is split')
u.mem_write(APP+0x7408,b'\1');check(press(u,SPLIT)==0,'nothing while playing');u.mem_write(APP+0x7408,b'\0')
# ALL: every track at once, one UNDO
def fresh():
 u=machine_with(patched);take(u,0,0,0,8*BAR,1,'T1.WAV');take(u,1,1,0,8*BAR,2,'T2.WAV');take(u,2,4,4*BAR,6*BAR,3,'T5.WAV');take(u,3,7,20*BAR,24*BAR,4,'T8.WAV')
 select(u,0);w32(u,u.store+124,1);return u
every=lambda u:[takes(u,t) for t in range(12)]
span=lambda u:{t:[x[:4] for x in takes(u,t)] for t in range(12) if takes(u,t)}
u=fresh();was=every(u);transport(u,0,2*BAR,5*BAR);n=u.saves
check(press(u,CUT)==1 and span(u)=={0:[('T1.WAV',0,2,0),('T1.WAV',5,8,5)],1:[('T2.WAV',0,2,0),('T2.WAV',5,8,5)],4:[('T5.WAV',5,6,1)],7:[('T8.WAV',20,24,0)]} and u.saves==n+1,'ALL, CUT: the range goes on every track, the rest untouched, one save: '+str(span(u)))
check([build(u,t) for t in (0,1,4)]==[[(0,2,0),(5,8,5)],[(0,2,0),(5,8,5)],[(5,6,1)]],'the tracks play that')
cutted=every(u);select(u,9);transport(u,30*BAR,0,0)
check(press(u,PASTE)==1 and {t:[x for x in v if x[1]>=30] for t,v in span(u).items() if t!=7}=={0:[('T1.WAV',30,33,2)],1:[('T2.WAV',30,33,2)],4:[('T5.WAV',32,33,0)]} and not takes(u,9),'PASTE: each piece on the track it came from, at its place in the range, whatever track is selected: '+str(span(u)))
check(press(u,UNDO)==1 and every(u)==cutted and press(u,UNDO)==1 and every(u)==was,'one UNDO takes PASTE back on every track, one more CUT')
w32(u,u.store+124,0);check(press(u,PASTE)==1 and {t for t in range(12) if any(x[1]>=30 for x in takes(u,t))}=={0,1,4},'ALL off afterwards: what it copied still goes to its own tracks');press(u,UNDO)
select(u,0);transport(u,0,2*BAR,4*BAR);press(u,COPY);w32(u,u.store+124,1);select(u,9);transport(u,30*BAR,0,0)
check(press(u,PASTE)==1 and [x[:4] for x in takes(u,9)]==[('T1.WAV',30,32,2)] and len(takes(u,0))==1,'copied without ALL: to the selected track, as before');press(u,UNDO)
transport(u,5*BAR,0,0);check(press(u,SPLIT)==1 and [len(takes(u,t)) for t in (0,1,4,7)]==[2,2,2,1],'ALL, SPLIT: every track that plays at the cursor');check(press(u,UNDO)==1 and every(u)==was,'one UNDO')
transport(u,12*BAR,0,0);check(press(u,SPLIT)==0 and every(u)==was,'nothing plays there: nothing')
transport(u,0,10*BAR,12*BAR);check(press(u,CUT)==0 and press(u,COPY)==0 and every(u)==was,'an empty range on every track: nothing')
transport(u,40*BAR,0,0);check(press(u,PASTE)==1,'and the clipboard is kept');press(u,UNDO)
# no room on a later track: every track as it was, and the edit before stays undoable
for what,tr in ((CUT,(0,2*BAR,5*BAR)),(SPLIT,(5*BAR,0,0)),(PASTE,(30*BAR,0,0))):
 for room in (0,1,2,3):
  u=fresh();select(u,0);transport(u,0,20*BAR,22*BAR);press(u,CUT);transport(u,0,2*BAR,5*BAR);press(u,COPY);was=every(u)
  left=[room]
  def short(q,a,size,_):
   if a!=0x8123218:return
   left[0]-=1
   if left[0]<0:q.reg_write(UC_ARM_REG_R0,0);q.reg_write(UC_ARM_REG_PC,q.reg_read(UC_ARM_REG_LR))
  hk=u.hook_add(UC_HOOK_CODE,short,begin=0x8123218,end=0x8123218);transport(u,*tr);r=press(u,what);u.hook_del(hk)
  bad=r!=0xffffffff or every(u)!=was;back=press(u,UNDO)
  if what==PASTE and room==3:check(not bad or r==1,'PASTE with room for all three');continue
  check(not bad and back==1 and takes(u,7)==[('T8.WAV',20,24,0,0,False,4)],'%s with room for %d new clips: FULL, every track as it was; UNDO then takes back the edit before'%(['COPY','CUT','PASTE','UNDO','SPLIT'][what],room))
REDO=5
# RIPL: CUT closes the gap, PASTE makes room; with ALL on every track, markers and START too
MK=(0x17e,0x17f,0x181,0x189);SETT=APP+0xe48
def ripple(all_):
 u=fresh();w32(u,u.store+124,all_);w32(u,u.store+132,1);u.mem_write(0x24010000,b'\x08');call(u,0x81202b8,SETT,0x24010000);u.mem_write(0x24010000,b'\x06')
 w32(u,SETT,0x080dfe20);w32(u,0x080dfe20,0x80dfe01);stub(u,0x80dfe00,lambda q:q.reg_write(UC_ARM_REG_R0,8))   # its type method
 stub(u,0x8125440,lambda q:q.mem_write(APP+0x73e0,bytes(q.mem_read(q.reg_read(UC_ARM_REG_R1),35))))
 bars=(1,2,3,5,21,22);f=[b*4+1 for b in bars]+[0,0]
 for k in range(4):call(u,0x8120264,SETT,MK[k],f[2*k]|f[2*k+1]<<15)
 return u
def marks(u):
 v=[call(u,0x8120234,SETT,k) for k in MK];return sorted((x-1)/4 for a in v for x in (a&0x7fff,a>>15&0x7fff) if x)
play=lambda u:struct.unpack('<q',u.mem_read(APP+0x73e8,8))[0]/BAR
def go(u,c,i,o,f=0):u.mem_write(APP+0x73e0,struct.pack('<qqqq',c,f,i,o))
u=ripple(1);was=every(u);go(u,0,2*BAR,5*BAR,22*BAR)
check(press(u,CUT)==1 and span(u)=={0:[('T1.WAV',0,2,0),('T1.WAV',2,5,5)],1:[('T2.WAV',0,2,0),('T2.WAV',2,5,5)],4:[('T5.WAV',2,3,1)],7:[('T8.WAV',17,21,0)]},'RIPL and ALL, CUT of 3 bars: what comes after moves 3 bars earlier on every track: '+str(span(u)))
check(marks(u)==[1,2,18,19] and play(u)==19,'markers and START too; the marker in the range goes, two in one place become one: '+str((marks(u),play(u))))
check([build(u,t) for t in (0,4,7)]==[[(0,2,0),(2,5,5)],[(2,3,1)],[(17,21,0)]],'the tracks play that')
after=every(u);check(press(u,UNDO)==1 and every(u)==was and marks(u)==[1,2,3,5,21,22] and play(u)==22,'one UNDO: takes, markers and START')
check(press(u,REDO)==1 and every(u)==after and marks(u)==[1,2,18,19] and play(u)==19,'one REDO')
go(u,2*BAR,0,0,19*BAR);select(u,9)
check(press(u,PASTE)==1 and [[y[:4] for y in x] for x in every(u)]==[[('T1.WAV',0,2,0),('T1.WAV',2,5,2),('T1.WAV',5,8,5)],[('T2.WAV',0,2,0),('T2.WAV',2,5,2),('T2.WAV',5,8,5)],[],[],[('T5.WAV',4,5,0),('T5.WAV',5,6,1)],[],[],[('T8.WAV',20,24,0)]]+[[]]*4 and marks(u)==[1,5,21,22] and play(u)==22,'PASTE there: everything is back where it was: '+str((span(u),marks(u))))
press(u,UNDO);check(every(u)==after and marks(u)==[1,2,18,19],'and UNDO')
go(u,BAR,0,0,0);press(u,PASTE);check([x[:4] for x in takes(u,0)]==[('T1.WAV',0,1,0),('T1.WAV',1,4,2),('T1.WAV',4,5,1),('T1.WAV',5,8,5)],'PASTE in a clip: it opens there: '+str([x[:4] for x in takes(u,0)]))
u=ripple(0);go(u,0,2*BAR,5*BAR,22*BAR);select(u,7);was=every(u)
check(press(u,CUT)==1 and span(u)[7]==[('T8.WAV',17,21,0)] and len(span(u)[0])==1 and marks(u)==[1,2,3,5,21,22] and play(u)==22 and get(u,3,0x16d)==1,'without ALL: the selected track alone, its empty bars go; markers and START stay')
press(u,UNDO);check(every(u)==was,'UNDO');select(u,0);go(u,0,10*BAR,12*BAR);check(press(u,CUT)==0 and press(u,COPY)==0 and every(u)==was,'nothing there and nothing after: nothing')
take(u,6,0,BAR,6*BAR,9,'OVER.WAV');select(u,0);go(u,0,6*BAR,8*BAR);press(u,COPY);go(u,3*BAR,0,0);press(u,PASTE)
check(sorted(x[:4] for x in takes(u,0))==[('OVER.WAV',1,3,0),('OVER.WAV',5,8,2),('T1.WAV',0,3,0),('T1.WAV',3,5,6),('T1.WAV',5,10,3)],'PASTE where takes lie over each other: all of them open: '+str(sorted(x[:4] for x in takes(u,0))))
w32(u,u.store+132,0);press(u,UNDO)
# REDO: there and back over several edits, on every track
everything=lambda u:[(i,name(u,i),get(u,i,0x164),get(u,i,0x166),get(u,i,0x167),get(u,i,0x169),get(u,i,0x16d),get(u,i,OFS),get(u,i,LOOP)) for i in range(SLOTS) if name(u,i)]
u=fresh();check(press(u,REDO)==0,'REDO with nothing taken back: nothing');steps=[everything(u)]
for what,tr in ((CUT,(0,2*BAR,5*BAR)),(PASTE,(30*BAR,0,0)),(SPLIT,(31*BAR,0,0)),(CUT,(0,0,40*BAR))):transport(u,*tr);check(press(u,what)==1,'an edit');steps.append(everything(u))
for n in (4,2,4,1,3):
 for _ in range(n):press(u,UNDO)
 a=everything(u)==steps[4-n];c=[]
 for k in range(n):press(u,REDO);c.append(everything(u)==steps[5-n+k])
 check(a and all(c),'UNDO %d times, REDO %d times: every take as it was at each step'%(n,n))
check(press(u,REDO)==0 and [build(u,t) for t in range(12)]==[[]]*12,'nothing more to do again')
press(u,UNDO);press(u,UNDO);transport(u,33*BAR,0,0);transport(u,32*BAR,0,0);press(u,SPLIT);check(press(u,REDO)==0,'a new edit after UNDO: no REDO of the old ones')
u.name='Other';check(press(u,REDO)==0 and press(u,UNDO)==0,'another project: neither')
# a recording: UNDO turns it off, REDO on
NOW=0x3001eb3c
def tick(ms=200):w32(u,NOW,u32(u,NOW)+ms);call(u,L['clip_tick'])
def record(i,track,a,b,no,nm):
 u.mem_write(APP+0x7408,b'\1');u.mem_write(APP+0x73d7,b'\1');take(u,i,track,a,a,no,nm);tick();tick()
 u.mem_write(APP+0x73d7,b'\0');tick(10);call(u,0x8120264,APP+0xef8+i*20,0x167,b);u.mem_write(APP+0x7408,b'\0')
u=machine_with(patched);w32(u,NOW,10000);take(u,0,0,0,8*BAR,1,'T1.WAV');take(u,5,0,0,8*BAR,2,'OFF.WAV');call(u,0x8120264,APP+0xef8+5*20,0x16d,0);select(u,0);tick();tick()
transport(u,0,2*BAR,4*BAR);press(u,CUT);tick();was=everything(u)
record(10,0,8*BAR,16*BAR,7,'R7.WAV');record(11,3,8*BAR,16*BAR,7,'R8.WAV');done=everything(u)
check(press(u,UNDO)==1 and get(u,10,0x16d)==get(u,11,0x16d)==0 and name(u,10)=='R7.WAV' and [x for x in everything(u) if x[0]<10]==was and build(u,3)==[],'UNDO right after recording two tracks: both are off, the takes and files stay, the edit before is untouched')
check(press(u,REDO)==1 and everything(u)==done and build(u,3)==[(8,16,0)],'REDO: they play again, whole')
for _ in range(5):tick()
check(press(u,UNDO)==1 and press(u,UNDO)==1 and takes(u,0)==[('T1.WAV',0,8,0,0,False,1)],'two UNDOs: the recording, then the CUT before it')
check(press(u,REDO)==1 and press(u,REDO)==1 and everything(u)==done,'and REDO both')
record(12,0,16*BAR,20*BAR,8,'R9.WAV')
for _ in range(6):tick()
check(press(u,REDO)==0 and press(u,UNDO)==1 and everything(u)[:-1]==done and get(u,12,0x16d)==0 and get(u,5,0x16d)==0,'noted half a second after the stop as well; a take that was off before is not part of it')
# a recording in the place of a take that an edit had dropped
u=machine_with(patched);w32(u,NOW,10000);take(u,0,0,0,4*BAR,1,'A.WAV',loop=PTR);take(u,1,0,4*BAR,8*BAR,2,'B.WAV',loop=PTR);select(u,0);tick();tick();first=takes(u,0)
transport(u,0,0,2*BAR);press(u,CUT);transport(u,0,0,4*BAR);press(u,CUT);tick();gone=takes(u,0)
record(0,0,12*BAR,16*BAR,9,'C.WAV');tick(600);both=takes(u,0)
for _ in range(3):press(u,UNDO)
check(takes(u,0)==first and name(u,0)=='C.WAV','its slot is another take now: UNDO puts the old one in a free slot, once: '+str(takes(u,0)))
for _ in range(3):press(u,REDO)
check(takes(u,0)==both,'REDO three times: as after the recording: '+str(takes(u,0)))
# the clip view's knobs (clip_view_op)
u=machine_with(patched);u.mem_write(0x24010000,b'\x08');call(u,0x81202b8,APP+0xe48,0x24010000);u.mem_write(0x24010000,b'\x06')
V=HEAP[0];HEAP[0]+=256;u.mem_write(V,bytes(256));NOW=0x3001eb3c;w32(u,NOW,10000)
OPEN,NEXT,FIT,RANGE,CLOSE,PICK,KNOB=range(7)
stub(u,0x8125440,lambda q:q.mem_write(APP+0x73e0,bytes(q.mem_read(q.reg_read(UC_ARM_REG_R1),35))))
def op(o,d=0,ms=100):
 if o==OPEN:w32(u,V+20,0)   # no timeline here: all of the take (step 125: else as the timeline was)
 w32(u,NOW,u32(u,NOW)+ms);r=call(u,L['clip_view_op'],V,o,d&0xffffffff);return r-(1<<32) if r>>31 else r
def kn(k,d=1,ms=100):return op(KNOB+k,d,ms)
def at_set(n):w32(u,V+8,n)
def cur():i=u32(u,V);return get(u,i,0x166)/BAR if get(u,i,0x166)<1<<31 else (get(u,i,0x166)-(1<<32))/BAR,get(u,i,0x167)/BAR,get(u,i,OFS)/BAR,(get(u,i,LOOP)&0x3fffffff)/BAR
take(u,0,0,0,8*BAR,1,'R1.WAV');take(u,1,0,12*BAR,16*BAR,2,'R2.WAV');select(u,0)
check(op(OPEN,10*BAR)==0 and op(OPEN,3*BAR)==1 and u32(u,V)==0,'OPEN: the take at the tick; none in a gap')
check(kn(2,1)==0 and takes(u,0)[0][:3]==('R1.WAV',0,8),'END to the right on a recording: it ends there, nothing happens')
check(kn(2,-1)==1 and cur()==(0,7,0,0) and get(u,0,0x16d)==0 and bool(get(u,u32(u,V),LOOP)&PTR),'END to the left: a clip a bar shorter, the recording is off and whole')
for i in range(2):kn(2,-1)
check(cur()==(0,5,0,0),'and on, the same clip')
check(kn(2,9)==1 and cur()==(0,8,0,0),'back out: at most the end of the recording')
kn(0,2);check(cur()==(2,8,2,0),'START: the sound stays in its place')
check(press(u,UNDO)==1 and op(FIT) and cur()==(0,8,0,0) and press(u,UNDO)==1 and op(FIT) and takes(u,0)[0][:3]==('R1.WAV',0,8) and get(u,0,0x16d)==1 and u32(u,V)==0,'UNDO: one for each knob turned; then the recording is back and shown')
kn(2,-4);kn(1,1);check(cur()==(0,8,0,4),'END to 4 bars, REPEAT: 2 laps');kn(1,1)
check(cur()==(0,12,0,4) and kn(1,1)==1 and cur()==(0,16,0,4),'REPEAT: 4 laps, over the next recording')
check(takes(u,0)[0][6]>2 and [x[:3] for x in takes(u,0)]==[('R1.WAV',0,16),('R2.WAV',12,16)],'it lies on top; the other is whole under it')
check(build(u,0)==[(0,4,0),(4,8,0),(8,12,0),(12,16,0)],'and covers it in the sound: '+str(build(u,0)))
kn(1,-1);check((12,16,0) in build(u,0) and cur()==(0,12,0,4),'shorter again: the other is back')
kn(2,-2,3000);check(cur()==(0,6,0,2),'END of a loop: the lap 2 bars, still 3 laps (reported on the box, step 49: REPEAT made the first lap whole again): '+str(cur()))
at_set(1);kn(1,1);check(cur()==(0,6,1,2),'SLIP (step 64: lower left of the second group): from bar 2 of the file')
kn(1,20);check(cur()==(0,6,6,2),'SLIP: not past the end of the file')
kn(0,3);check(cur()==(3,9,6,2),'MOVE');kn(0,-9);check(cur()==(0,6,6,2),'MOVE: not before bar 1');at_set(0)
kn(0,1);check(cur()==(1,4,7,1) and build(u,0)[:2]==[(1,2,7),(2,3,7)],'START of a loop: by SNAP, START..END is the lap that repeats, still 3 laps: '+str((cur(),build(u,0)[:2])))
u.mem_write(APP+0x7408,b'\1');check(kn(0,1)==-1 and cur()==(1,4,7,1),'playing: says stop');u.mem_write(APP+0x7408,b'\0')
kn(2,-1);check(cur()==(1,2.5,7,.5) and build(u,0)[:2]==[(1,1.5,7),(1.5,2,7)],'END of a loop: the first lap shorter (the grid halves to fit), the 3 laps repeat it: '+str((cur(),build(u,0)[:2])))
kn(2,1);check(cur()==(1,4,7,1),'END back out: not past the end of the file')
kn(1,1);check(cur()==(1,5,7,1),'REPEAT: one lap more of it')
# a clip of one bar with SNAP on Bar: START and END take the halves
for i in range(SLOTS):
 if name(u,i):call(u,0x81202b8,APP+0xef8+i*20,0x24010000);nb=HEAP[0];HEAP[0]+=256;u.mem_write(nb,bytes(256));w32(u,APP+0xef8+i*20+16,nb)
take(u,0,0,0,32*BAR,1,'R1.WAV');take(u,1,0,40*BAR,41*BAR,2,'R1.WAV',ofs=BAR,loop=PTR)
op(OPEN,40*BAR);check(kn(0,1,3000)==1 and cur()==(40.5,41,1.5,0) and kn(0,1)==1 and cur()==(40.75,41,1.75,0),'START of a clip of one bar, SNAP Bar: half a bar, then a quarter note more: '+str(cur()))
kn(0,-9);check(cur()==(39,41,0,0) and kn(0,-1)==0,'START back: to the start of the recording, not before it: '+str(cur()))
kn(0,1);check(kn(2,-1,3000)==1 and cur()==(40,40.5,1,0),'END the same: '+str(cur()))
op(OPEN,5*BAR);z=[struct.unpack('<i',u.mem_read(V+20,4))[0]/960]
while kn(3,-1) and len(z)<40:z.append(struct.unpack('<i',u.mem_read(V+20,4))[0]/960)
check(z[:5]==[192,128,96,64,48] and z[-1]==.25 and len(z)==20,'ZOOM of 32 bars: opens at 48 bars (the closest it fits in), turned left down to a sixteenth: '+str(z))
while kn(3,1):pass
check(struct.unpack('<i',u.mem_read(V+20,4))[0]==256*BAR,'turned right out to 256 bars (reported on the box: 6 bars was not enough, and it turned the other way than the timeline)')
# step 109: SLIP is how far into the recording START is: 0 its start (Rikard: START and END moved and SLIP as much back = a MOVE: 0)
OFS_=OFS
def slip():return get(u,u32(u,V),OFS_)
for i in range(SLOTS):
 if name(u,i):call(u,0x81202b8,APP+0xef8+i*20,0x24010000);nb=HEAP[0];HEAP[0]+=256;u.mem_write(nb,bytes(256));w32(u,APP+0xef8+i*20+16,nb)
take(u,0,0,100,32*BAR,1,'R1.WAV');take(u,1,0,8*BAR,10*BAR,2,'R1.WAV',loop=PTR)
op(OPEN,9*BAR);at_set(1)
check(slip()==0,'a clip from the start of its recording: SLIP 0')
st0=get(u,u32(u,V),0x166);at_set(0);kn(0,1,3000);kn(2,1,3000)
d=get(u,u32(u,V),0x166)-st0
check(d>0 and slip()==d,'START and END moved forward: SLIP shows how far (the sound stayed): '+str((d,slip())))
at_set(1);n=0
while slip()>0 and n<64:kn(1,-1,3000);n+=1
check(slip()==0 and get(u,u32(u,V),0x166)==st0+d,'SLIP back as much: 0, as a MOVE (the clip later, its recording from the start)')
check(kn(1,-1,3000)==0,'not before the start of the recording')
kn(1,1,3000);kn(1,1,3000);check(slip()>0,'SLIP right: + '+str(slip()))
sl=slip();st=get(u,u32(u,V),0x166);kn(0,3,3000)
check(slip()==sl and get(u,u32(u,V),0x166)!=st,"MOVE: SLIP unchanged")
kn(1,0x4000,3000);check(slip()==0,'a double tap: SLIP back to 0')
check(kn(1,0x4000)==0,'and nothing more there')
press(u,UNDO);op(FIT);check(slip()!=0,'UNDO brings the SLIP back: '+str(slip()))
at_set(0)
# a take that lies on the one changed stays on it
for i in range(SLOTS):
 if name(u,i):call(u,0x81202b8,APP+0xef8+i*20,0x24010000);nb=HEAP[0];HEAP[0]+=256;u.mem_write(nb,bytes(256));w32(u,APP+0xef8+i*20+16,nb)
take(u,0,0,0,8*BAR,1,'R1.WAV',loop=PTR|4*BAR);take(u,1,0,2*BAR,3*BAR,5,'R2.WAV',loop=PTR);take(u,2,0,8*BAR,12*BAR,6,'R3.WAV',loop=PTR)
op(OPEN,BAR);kn(1,1,3000);o=sorted(takes(u,0),key=lambda x:x[6])
check([x[0] for x in o]==['R3.WAV','R1.WAV','R2.WAV'] and o[1][1:3]==(0,12),'a longer clip goes over its neighbour, what lay on it stays there: '+str(o))
check(press(u,UNDO)==1 and [(x[0],x[2],x[6]) for x in sorted(takes(u,0),key=lambda x:x[6])]==[('R1.WAV',8,1),('R2.WAV',3,5),('R3.WAV',12,6)],'one UNDO puts all of it back')
# out of the view: what the clip has grown over goes, and only that
def empty():
 for i in range(SLOTS):
  if name(u,i):call(u,0x81202b8,APP+0xef8+i*20,0x24010000);nb=HEAP[0];HEAP[0]+=256;u.mem_write(nb,bytes(256));w32(u,APP+0xef8+i*20+16,nb)
brief=lambda t=0:[(x[0],x[1],x[2],x[3]) for x in takes(u,t)]
empty();take(u,0,0,0,4*BAR,5,'R1.WAV',loop=PTR|4*BAR);take(u,1,0,6*BAR,10*BAR,2,'R2.WAV');take(u,2,0,10*BAR,12*BAR,3,'R3.WAV',loop=PTR);take(u,3,0,0,2*BAR,1,'R0.WAV');transport(u,BAR,0,0)
was=takes(u,0);op(OPEN,BAR);kn(1,1,3000);check(('R2.WAV',6,10,0) in brief(),'still in the view: what it covers is whole under it')
n=u.saves;check(op(CLOSE)==1 and brief()==[('R0.WAV',0,2,0),('R1.WAV',0,8,0),('R2.WAV',8,10,2),('R3.WAV',10,12,0)] and u.saves==n,'CLOSE: the recording under it starts after it now; what it lay on when it was opened stays: '+str(brief()))
check(build(u,0)==[(0,4,0),(4,8,0),(8,10,2),(10,12,0)],'the sound as before the close')
check(press(u,UNDO)==1 and takes(u,0)==was,'one UNDO: REPEAT and what it took away: '+str(brief()))
op(OPEN,BAR);kn(1,2,3000);op(CLOSE);check(brief()==[('R0.WAV',0,2,0),('R1.WAV',0,12,0)],'clips all under it go')
press(u,UNDO);check(takes(u,0)==was,'and come back with UNDO')
op(OPEN,BAR);kn(1,2,3000);kn(1,-2);op(CLOSE);check([x[:4] for x in takes(u,0)]==[x[:4] for x in was],'rolled back in the view: nothing is lost')
op(OPEN,BAR);op(CLOSE);check([x[:4] for x in takes(u,0)]==[x[:4] for x in was],'only looked at: nothing changes');press(u,UNDO)
op(OPEN,BAR);kn(1,1,3000);op(NEXT,1);check(('R2.WAV',8,10,2) in brief(),'> to the next clip: the same as leaving')
press(u,UNDO);press(u,UNDO);op(OPEN,BAR);v0=bytes(u.mem_read(V+16,8));check(op(PICK,2*BAR)==0 and op(PICK,11*BAR)==1 and u32(u,V)==2 and bytes(u.mem_read(V+16,8))==v0 and op(PICK,30*BAR)==0 and u32(u,V)==2,'PICK: the clip tapped, the view stays; itself or a gap: nothing')
# the hop knob's points: what shows
empty();take(u,0,0,0,8*BAR,1,'R1.WAV');take(u,1,0,2*BAR,10*BAR,4,'R2.WAV',loop=PTR|2*BAR);take(u,2,0,3*BAR,5*BAR,2,'R3.WAV');take(u,3,0,14*BAR,15*BAR,3,'R4.WAV')
def walk(p,d):
 out=[]
 while len(out)<20:
  p=call(u,L['clip_edge'],p,d&0xffffffff)
  if p>>31:break
  out.append(p/BAR)
 return out
check(walk(0,1)==[2,4,6,8,10,14,15],'hop forward: edges that show and each lap, none of the clips under (3, 5): '+str(walk(0,1)))
check(walk(16*BAR,-1)==[15,14,10,8,6,4,2,0],'and back the same: '+str(walk(16*BAR,-1)))
empty()
# step 59: FADE IN / FADE OUT, the second group's (step 64) upper and lower right knob, by SNAP (FADE.md)
FADE=0x89
def fade():f=get(u,u32(u,V),FADE);return (f&0x7fff)*15/BAR,(f>>15&0x7fff)*15/BAR
empty();take(u,0,0,0,8*BAR,1,'R1.WAV');select(u,0);transport(u,0,0,0)
op(OPEN,BAR);at_set(1)
check(kn(2,1,3000)==1 and fade()==(1,0) and get(u,0,0x16d)==0 and bool(get(u,u32(u,V),LOOP)&PTR),'FADE IN a bar (SNAP Bar) on a recording: its clip gets it, the recording is off and whole')
kn(2,2);check(fade()==(3,0),'turned on: 3 bars, the same UNDO step')
check(kn(3,-1,3000)==1 and fade()==(3,1),'FADE OUT (step 66: left makes it longer, its start moves left): a bar')
kn(3,-20,3000);check(fade()==(3,8),'not longer than the clip (8 bars): '+str(fade()))
check(kn(2,-9,3000)==1 and fade()==(0,8) and kn(2,-1)==0,'FADE IN back to OFF, no further')
u.mem_write(APP+0x7408,b'\1');check(kn(2,1)==-1 and fade()==(0,8),'playing: says stop');u.mem_write(APP+0x7408,b'\0')
press(u,UNDO);op(FIT);check(fade()==(3,8),'UNDO: one turn back: '+str(fade()))
press(u,UNDO);op(FIT);check(fade()==(3,1),'and the one before')
press(u,REDO);op(FIT);check(fade()==(3,8),'REDO')
transport(u,4*BAR,0,0);press(u,SPLIT)
got=sorted((get(u,i,0x166)//BAR,get(u,i,0x167)//BAR,get(u,i,FADE)) for i in range(SLOTS) if name(u,i) and get(u,i,0x16d))
check(got==[(0,4,(3*BAR)//15),(4,8,((8*BAR)//15)<<15)],'SPLIT: the fade in stays on the first part, the fade out goes with the second: '+str(got))
check(press(u,UNDO)==1 and sorted((get(u,i,0x166)//BAR,get(u,i,0x167)//BAR,get(u,i,FADE)) for i in range(SLOTS) if name(u,i) and get(u,i,0x16d))==[(0,8,(3*BAR)//15|((8*BAR)//15)<<15)],'UNDO of the split: one clip with both fades again')
# step 60: COPY / PASTE keep the fades of what they copy: fade in if it starts with the clip, fade out if it ends with it
FI,FO=(3*BAR)//15,((8*BAR)//15)<<15
def pasted(at):return sorted((get(u,i,0x166)//BAR,get(u,i,0x167)//BAR,get(u,i,FADE)) for i in range(SLOTS) if name(u,i) and get(u,i,0x16d) and get(u,i,0x166)>=at*BAR)
transport(u,0,0,8*BAR);press(u,COPY);transport(u,20*BAR,0,0);press(u,PASTE)
check(pasted(20)==[(20,28,FI|FO)],'COPY of the whole clip, PASTE: both fades with it: '+str(pasted(20)))
press(u,UNDO);transport(u,0,0,4*BAR);press(u,COPY);transport(u,20*BAR,0,0);press(u,PASTE)
check(pasted(20)==[(20,24,FI)],'its first half: the fade in only: '+str(pasted(20)))
press(u,UNDO);transport(u,0,2*BAR,6*BAR);press(u,COPY);transport(u,20*BAR,0,0);press(u,PASTE)
check(pasted(20)==[(20,24,0)],'the middle: no fade: '+str(pasted(20)))
press(u,UNDO);transport(u,0,6*BAR,8*BAR);press(u,COPY);transport(u,20*BAR,0,0);press(u,PASTE)
check(pasted(20)==[(20,22,(2*BAR//15)<<15)],'the last two bars: the fade out, no longer than the piece: '+str(pasted(20)))
press(u,UNDO)
empty()
# count-in
take(u,3,1,0,4*BAR,9,'R4.WAV');call(u,0x8120264,APP+0xef8+3*20,0x166,-BAR&0xffffffff);select(u,1)
check(op(OPEN,0)==1 and kn(0,-1,3000)==0 and kn(0,1)==1 and cur()==(0,4,1,0),'a recording with a count-in: START goes to 1:1, what was before it is cut: '+str(cur()))
# the save waits for the knob to rest
blk=u32(u,LINE+12)+20*160;w32(u,blk+116+40,u32(u,V+40));n=u.saves;w32(u,NOW,u32(u,V+40)+300);call(u,L['clip_tick']);a=u.saves;w32(u,NOW,u32(u,V+40)+800);call(u,L['clip_tick']);call(u,L['clip_tick'])
check((a-n,u.saves-n)==(0,1),'assets.xml is saved once, when the knob has rested')
# <-> and then COPY, CUT: a whole take, with its laps
for i in range(SLOTS):
 if name(u,i):call(u,0x81202b8,APP+0xef8+i*20,0x24010000);nb=HEAP[0];HEAP[0]+=256;u.mem_write(nb,bytes(256));w32(u,APP+0xef8+i*20+16,nb)
take(u,0,0,0,8*BAR,1,'R1.WAV');take(u,1,0,2*BAR,6*BAR,2,'R2.WAV',ofs=BAR,loop=PTR|2*BAR);select(u,0);transport(u,10*BAR,0,8*BAR)
rng=lambda:struct.unpack('<qq',u.mem_read(APP+0x73f0,16))
check(op(RANGE,3*BAR)==1 and rng()==(2*BAR,6*BAR),'<->: the edges of the clip heard')
check(press(u,COPY)==1 and press(u,PASTE)==1 and [x[:5] for x in takes(u,0)]==[('R1.WAV',0,8,0,0),('R2.WAV',2,6,1,2),('R2.WAV',10,14,1,2)],'COPY: one clip with its laps; PASTE puts it at the cursor: '+str(takes(u,0)))
check(press(u,CUT)==1 and [x[1:3] for x in takes(u,0) if x[0]=='R2.WAV']==[(10,14)],'CUT takes it away: '+str(takes(u,0)))
check(press(u,UNDO)==1 and len(takes(u,0))==3,'UNDO '+str(takes(u,0)))
take(u,3,1,0,8*BAR,9,'R4.WAV');select(u,1);check(press(u,CUT)==1 and [x[1:3] for x in takes(u,1)]==[(0,2),(6,8)] and len(takes(u,0))==3,'another track: CUT takes the same bars there: '+str(takes(u,1)))
# step 114: MUTE in the clip view (REV's place): the clip stays, the track does not play it
u=machine_with(patched);V=HEAP[0];HEAP[0]+=256;u.mem_write(V,bytes(256));w32(u,NOW,10000)
stub(u,0x8125440,lambda q:None)
take(u,0,0,0,4*BAR,1,'M1.WAV');take(u,1,0,4*BAR,8*BAR,2,'M2.WAV');select(u,0)
check(build(u,0)==[(0,4,0),(4,8,0)],'two clips play: '+str(build(u,0)))
op(OPEN,5*BAR);MUTE=KNOB+4;FADE=0x89
check(op(MUTE)==1 and get(u,1,FADE)&0x40000000 and get(u,1,0x16d)==1 and build(u,0)==[(0,4,0)],'MUTE: the clip is still there (Play on, on the timeline) but not played: '+str(build(u,0)))
check([x[:3] for x in takes(u,0)]==[('M1.WAV',0,4),('M2.WAV',4,8)],'nothing else changes: '+str(takes(u,0)))
check(press(u,UNDO)==1 and not get(u,1,FADE)&0x40000000 and build(u,0)==[(0,4,0),(4,8,0)],'UNDO: heard again')
check(press(u,REDO)==1 and build(u,0)==[(0,4,0)],'REDO: muted again')
op(MUTE);check(build(u,0)==[(0,4,0),(4,8,0)] and get(u,1,FADE)==0,'MUTE again: on, no fade left behind')
op(MUTE);transport(u,6*BAR,6*BAR,6*BAR);check(press(u,SPLIT)==1 and all(get(u,i,FADE)&0x40000000 for i in range(40) if name(u,i)=='M2.WAV' and get(u,i,0x16d)) and build(u,0)==[(0,4,0)],'SPLIT of a muted clip: both parts muted')
print(H.checks,'pointer clip checks passed; sound at clip edges and the B page need hardware.')
