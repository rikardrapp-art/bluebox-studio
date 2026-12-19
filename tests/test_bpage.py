"""B page list (POINTER_CLIPS.md step 3): the stock Edit Configuration list
builder 0x081293ac runs as firmware code over takes and clips set up with
the stock set code; the hooks list a row per file on a track under its real
name, sorted by start, count the takes that play it in column 2 (in place of
ACTIVE) and colour rows. Substituted: the two settings it reads (0x08121b50), the file name
lookup for the take rows and the table layout pass (drawing).
"""
from firmware_harness import *
import firmware_harness as H
L=M['symbols']['clip4']
APP=0x300173d0;BAR=3840;OFS=0x86;LOOP=0x87;PTR=0x40000000
HEAP=[0xc0010000]
def alloc(q):
 a=HEAP[0];HEAP[0]=(a+q.reg_read(UC_ARM_REG_R0)+15)&~15;q.reg_write(UC_ARM_REG_R0,a)
def bl_target(image,a):
 h1,h2=struct.unpack('<HH',image[a-0x8040000:a-0x8040000+4])
 s=(h1>>10)&1;j1=(h2>>13)&1;j2=(h2>>11)&1
 off=(s<<24)|((1-(j1^s))<<23)|((1-(j2^s))<<22)|((h1&0x3ff)<<12)|((h2&0x7ff)<<1)
 return a+4+(off-(1<<25) if s else off)
def cstr(q,a,n=84):return bytes(q.mem_read(a,n)).split(b'\0')[0].decode()
def machine_with(image):
 u=machine(image);HEAP[0]=0xc0010000
 stub(u,0x8103128,alloc);call(u,0x8134cb8,0)
 u.mem_write(0x24010000,b'\x06')
 for i in range(1024):
  a=APP+0xef8+i*20
  if i<16:call(u,0x8120202,a,image[0x811e1aa-0x8040000]);call(u,0x81202b8,a,0x24010000);call(u,0x810523a,a+16)
  else:u.mem_write(a,bytes(20));nb=HEAP[0];HEAP[0]+=16;u.mem_write(nb,bytes(16));w32(u,a+16,nb)
 calls=[0]
 def setting(q):
  w32(q,q.reg_read(UC_ARM_REG_R3),0 if calls[0]%2==0 else 2);calls[0]+=1   # then: 2 tracks
 stub(u,0x8121b50,setting)
 def name(q):                                     # the row name: the file name
  i=u32(q,q.reg_read(UC_ARM_REG_R1));q.mem_write(q.reg_read(UC_ARM_REG_R2),cstr(q,u32(q,APP+0xef8+i*20+16),64).encode()+b'\0');q.reg_write(UC_ARM_REG_R0,1)
 stub(u,0x81233b0,name)
 stub(u,0x813fa1a,lambda q:None)                  # the table's layout (drawing)
 u.view=HEAP[0];HEAP[0]+=0xa0000;u.mem_write(u.view,bytes(0xa0000))
 return u
def take(u,i,track,start,end,num,name,ofs=0,loop=0,play=1):
 a=APP+0xef8+i*20;nb=HEAP[0];HEAP[0]+=256;u.mem_write(nb,name.encode()+b'\0');call(u,0x810526c,a+16,nb)
 for k,v in ((0x164,track),(0x166,start),(0x167,end),(0x169,num),(0x16d,play),(OFS,ofs),(LOOP,loop)):call(u,0x8120264,a,k,v)
def rows(u):
 T=u.view+0x1a38;n=u32(u,T+0x8c13c);out={};ink={}
 for k in range(n):
  c=T+0x11c+k*272;r,col=struct.unpack('<HH',u.mem_read(c+50,4));out.setdefault(r,{})[col]=cstr(u,c+109);ink.setdefault(r,set()).add(u.mem_read(c+143,1)[0]);assert u32(u,T+(0x22046+r)*4+4) in (4,20),'row height changed'
 return [(out[r].get(1,''),out[r].get(2,''),next(iter(ink[r])) if len(ink[r])==1 else ink[r]) for r in sorted(out) if out[r].get(1,'')!='(NO FILES)']
s=machine_with(stock);u=machine_with(patched)
for q in (s,u):
 take(q,0,0,0,16*BAR,1,'T1.WAV');take(q,1,0,0,8*BAR,2,'T2.WAV',play=0);take(q,2,1,0,4*BAR,3,'T3.WAV')
call(s,0x81293ac,s.view);call(u,0x81293ac,u.view)
a=rows(s);b=rows(u)
check([x[0] for x in a]==[x[0] for x in b]==['T1.WAV','T2.WAV','T3.WAV'] and [x[1] for x in a]==['ACTIVE','','ACTIVE'],'takes without clips: the stock rows and names: '+str((a,b)))
check([x[1] for x in b]==['1 CLIP','UNUSED','1 CLIP'] and [x[2] for x in b]==[3,9,3],'column 2 counts what plays each file in place of ACTIVE; a file nothing plays in grey: '+str(b))
del s
# clips: a cut T1 (two parts), a paste of T3 on track 1 looping, a later take
u=machine_with(patched)
take(u,0,0,0,4*BAR,1,'T1.WAV');take(u,1,0,20*BAR,24*BAR,4,'T3.WAV',ofs=BAR,loop=PTR|BAR)
take(u,2,0,6*BAR,16*BAR,1,'T1.WAV',ofs=6*BAR,loop=PTR);take(u,3,0,8*BAR,9*BAR+BAR//2,5,'T5.WAV')
take(u,4,1,0,4*BAR,3,'T3.WAV')
call(u,0x81293ac,u.view)
b=rows(u)
check([x[0] for x in b]==['T1.WAV','T5.WAV','T3.WAV','T3.WAV'],'a row per file and track, by start time, under its real name; the clips are not listed: '+str(b))
check([x[1] for x in b]==['2 CLIPS','1 CLIP','2 CLIPS','2 CLIPS'] and [x[2] for x in b]==[3]*4,'the takes that play a file, on every track; all play: the stock colour: '+str(b))
# File menu
TS=APP+0xe48;u.mem_write(0x24018000,b'\x08');call(u,0x81202b8,TS,0x24018000)   # the transport set (type 8)
w32(u,TS,0x80dfe28);w32(u,0x80dfe28,0x80dfe21);stub(u,0x80dfe20,lambda q:q.reg_write(UC_ARM_REG_R0,8))   # its type method (the C++ constructor sets the vtable; a flash address as loop_transport_set checks)
def bl_at(image,a):
 h1,h2=struct.unpack('<HH',image[a-0x8040000:a-0x8040000+4]);s_=(h1>>10)&1;j1=(h2>>13)&1;j2=(h2>>11)&1
 off=(s_<<24)|((1-(j1^s_))<<23)|((1-(j2^s_))<<22)|((h1&0x3ff)<<12)|((h2&0x7ff)<<1)
 return a+4+(off-(1<<25) if s_ else off)
check(bl_at(stock,0x8129c66)==0x813dd90 and bl_at(patched,0x8129c66)==L['b_menu'] and struct.unpack('<I',patched[0x814b540-0x8040000:0x814b544-0x8040000])[0]==L['b_event']|1,'the File menu add of Delete goes through b_menu; the menu picks through b_event')
added=[];stub(u,0x813dd90,lambda q:added.append((cstr(q,q.reg_read(UC_ARM_REG_R1)),q.reg_read(UC_ARM_REG_R2))))
call(u,L['b_menu'],0x24019000,0x8146adc,0x128,15)
check(added==[('Delete',0x128),('Mark',0x12b),('Clean',0x1b3),('Bounce sel',0x1b5),('Reverse',0x1b4)],'the File menu: Add, Remove, Rename, Delete, then Mark (event 0x12b), Clean (0x1b3), Bounce (0x1b5) and Reverse (0x1b4), none longer than Remove: '+str(added))
shown=[];stub(u,0x813dc66,lambda q:shown.append(q.reg_read(UC_ARM_REG_R1)));stub(u,0x8138220,lambda q:None)
stockev=[];stub(u,0x8129790,lambda q:(stockev.append(1),q.reg_write(UC_ARM_REG_R0,1)))
ev=0x24017200;u.mem_write(ev,struct.pack('<H10xH',2,0x128)+bytes(8))
call(u,L['b_event'],u.view,ev)
check(stockev==[1],'other picks go to stock')
# highlight: what is heard while playing (the store as the EDIT page makes it)
LINE=0x38800ee0;blk=HEAP[0];HEAP[0]+=17*160+512;w32(u,LINE+12,blk)
st=HEAP[0];HEAP[0]+=262144;u.mem_write(st,struct.pack('<I',0x50494c43)+bytes(262140));w32(u,blk+17*160+64,st)
u.mem_write(st+4+64+20+12,b'\xff'*24)            # b_heard: none
stub(u,0x8122458,lambda q:q.mem_write(q.reg_read(UC_ARM_REG_R1),b'\0'))
def rebuild(u):                                   # a fresh table (stock clears the cells' drawing objects)
 u.mem_write(u.view,bytes(0xa0000));call(u,0x81293ac,u.view)
rebuild(u)
check(u32(u,st+4+64+20)==u.view and [x[2] for x in rows(u)]==[3]*4,'stopped: no highlight; the list remembers its view')
eng=HEAP[0];HEAP[0]+=0x8000;w32(u,0x3000a894,eng);u.mem_write(eng+0x78b0,struct.pack('<q',21*BAR));u.mem_write(APP+0x7408,b'\1')
w32(u,0x3001eb3c,1000);u.mem_write(u.view+0x1a30,b'\0');call(u,L['clip_tick'])
check(u.mem_read(u.view+0x1a30,1)==b'\1','playing: a change of what is heard asks the view to build its list again')
rebuild(u)
check([x[2] for x in rows(u)]==[3,3,5,3],'at bar 22 the looping T3 clip on track 1 is heard (step 64: cyan, as the highlighted clip); track 2 plays nothing there: '+str(rows(u)))
u.mem_write(u.view+0x1a30,b'\0');w32(u,0x3001eb3c,1050);u.mem_write(eng+0x78b0,struct.pack('<q',2*BAR));call(u,L['clip_tick'])
check(u.mem_read(u.view+0x1a30,1)==b'\0','checked 10 times a second, not more')
w32(u,0x3001eb3c,1100);call(u,L['clip_tick']);rebuild(u)
check([x[2] for x in rows(u)]==[5,3,3,5],'at bar 3: T1 on track 1 and T3 on track 2 are heard: '+str(rows(u)))
# stopped: what is at the cursor
u.mem_write(APP+0x7408,b'\0');u.mem_write(APP+0x7398,b'\0\0');w32(u,0x3001eb3c,2000);call(u,L['clip_tick']);u.mem_write(u.view+0x1a30,b'\0')
u.mem_write(APP+0x73e0,struct.pack('<q',8*BAR));w32(u,0x3001eb3c,2500);call(u,L['clip_tick']);asked=u.mem_read(u.view+0x1a30,1)[0];rebuild(u)
check(asked==1 and [x[2] for x in rows(u)]==[3,5,3,3],'stopped: the take at the cursor (T5 at bar 9) cyan, the list is built again by itself: '+str(rows(u)))
u.mem_write(u.view+0x1a30,b'\0');w32(u,0x3001eb3c,2650);call(u,L['clip_tick']);check(u.mem_read(u.view+0x1a30,1)==b'\0','and only once')
u.mem_write(APP+0x73e0,bytes(8));w32(u,0x3001eb3c,2800);call(u,L['clip_tick'])
# the recording off, its clip playing: still its row, in use
u.mem_write(st+4+64+20+12,b'\xff'*24)            # b_heard: none
call(u,0x8120264,APP+0xef8,0x16d,0);rebuild(u)
check(rows(u)[0]==('T1.WAV','1 CLIP',3),'T1 off with a clip of it playing: one row, one take plays it: '+str(rows(u)[0]))
call(u,0x8120264,APP+0xef8+40,0x16d,0);rebuild(u)
check(rows(u)[0]==('T1.WAV','UNUSED',9),'nothing plays it: UNUSED, in grey: '+str(rows(u)[0]))
call(u,0x8120264,APP+0xef8+40,0x16d,1);call(u,0x8120264,APP+0xef8,0x16d,1)
long=HEAP[0];HEAP[0]+=256;u.mem_write(long,b'01-1-00001_START-006-01.wav\0');keep=u32(u,APP+0xef8+16);w32(u,APP+0xef8+16,long);w32(u,APP+0xef8+40+16,long);rebuild(u)
check(rows(u)[0][0]=='01-1-00001_START-006-01.wav','the file\'s real name: '+rows(u)[0][0]);w32(u,APP+0xef8+16,keep);w32(u,APP+0xef8+40+16,keep)
# knobs: all move the selection, as stock; nothing is changed here
builds=[];stub(u,0x8124030,lambda q:builds.append(struct.unpack('<H',q.mem_read(q.reg_read(UC_ARM_REG_R1),2))[0]))
w32(u,0x3001eb3c,5000)
stub(u,0x8123454,lambda q:None);stub(u,0x8129a08,lambda q:q.reg_write(UC_ARM_REG_R0,7))
def knob(k,d):
 ev=0x24017000;u.mem_write(ev,struct.pack('<H10xHxxh',50,k,d)+bytes(8));u.mem_write(u.view+0x1a30,b'\0')
 return call(u,L['b_notify'],u.view,ev)
def tk(i):return (call(u,0x8120234,APP+0xef8+i*20,0x166)/BAR,call(u,0x8120234,APP+0xef8+i*20,0x167)/BAR,(call(u,0x8120234,APP+0xef8+i*20,LOOP)&0x3fffffff)/BAR)
w32(u,u.view+0x1a2c,1);evq=0x24017400
def rep(id_):
 u.mem_write(evq,struct.pack('<H10xH',2,id_)+bytes(8));u.mem_write(u.view+0x1a30,b'\0');return call(u,L['b_event'],u.view,evq)
was=[tk(i) for i in range(5)]
check([knob(k,300) for k in range(4)]==[7]*4 and [tk(i) for i in range(5)]==was and not builds,'knobs 0-3 are the stock list selection; no take changes')
def fname(i):
 a=u32(u,APP+0xef8+i*20+16)
 return cstr(u,a) if a else ''
texts={};stub(u,0x813820c,lambda q:texts.update({q.reg_read(UC_ARM_REG_R0):cstr(q,q.reg_read(UC_ARM_REG_R1))}))
# Del: the stock delete keeps a file another take (a clip) plays
u.mem_write(APP+0x7408,b'\0')
gone=[];stub(u,0x810a5d8,lambda q:gone.append(cstr(q,q.reg_read(UC_ARM_REG_R1))))
stub(u,0x8126194,lambda q:None);stub(u,0x81052aa,lambda q:q.reg_write(UC_ARM_REG_R0,u32(q,q.reg_read(UC_ARM_REG_R0))))
stub(u,0x811f0fc,lambda q:q.mem_write(q.reg_read(UC_ARM_REG_R0),cstr(q,q.reg_read(UC_ARM_REG_R2)).encode()+b'\0'))
check(bl_at(stock,0x81299da)==0x8126378 and bl_at(patched,0x81299da)==L['clip_del'],'B page Delete goes through clip_del first')
P=lambda i:call(u,0x8120234,APP+0xef8+i*20,0x16d)
u.mem_write(0x24017100,struct.pack('<I',0));call(u,0x8120264,APP+0xef8,0x16d,1);u.mem_write(APP+0x73a1,b'\0')
call(u,L['clip_del'],APP,0x24017100)
check(gone==[] and cstr(u,u32(u,APP+0xef8+16))=='T1.WAV' and P(0)==1 and P(2)==1,'Delete on T1, which plays: nothing goes')
u.mem_write(0x24017100,struct.pack('<I',3));call(u,L['clip_del'],APP,0x24017100)
check(gone==[],'nor T5, which plays')
call(u,0x8120264,APP+0xef8+60,0x16d,0);call(u,L['clip_del'],APP,0x24017100)
check(gone==['T5.WAV'],'T5 off, used by nothing else: the file is deleted as in stock: '+str(gone))
# reported on hardware (step 30): the list grew for every click of a knob.
# Here with the stock table (constructor, selection model, layout), the real
# list build through the draw hook 0x08129d74 and the stock selection rule.
def real(build):
 u=machine(patched);HEAP[0]=0xc0010000
 stub(u,0x8103128,alloc);call(u,0x8134cb8,0);call(u,0x8120abc);u.mem_write(0x24010000,b'\x06')
 for i in range(1024):
  a=APP+0xef8+i*20;call(u,0x8120202,a,patched[0x811e1aa-0x8040000]) if i<80 else None
  if i<80:call(u,0x81202b8,a,0x24010000);call(u,0x810523a,a+16)
  else:u.mem_write(a,bytes(20));nb=HEAP[0];HEAP[0]+=16;u.mem_write(nb,bytes(16));w32(u,a+16,nb)
 n=[0]
 def setting(q):w32(q,q.reg_read(UC_ARM_REG_R3),0 if n[0]%2==0 else 2);n[0]+=1
 stub(u,0x8121b50,setting)
 def nm(q):
  i=u32(q,q.reg_read(UC_ARM_REG_R1));q.mem_write(q.reg_read(UC_ARM_REG_R2),cstr(q,u32(q,APP+0xef8+i*20+16),64).encode()+b'\0');q.reg_write(UC_ARM_REG_R0,1)
 stub(u,0x81233b0,nm)
 for a in (0x8124030,0x8123454,0x813c384,0x8108784):stub(u,a,lambda q:None)
 stub(u,0x8122458,lambda q:q.mem_write(q.reg_read(UC_ARM_REG_R1),b'Proj\0'))
 blk=HEAP[0];HEAP[0]+=17*160+512;w32(u,0x38800ee0+12,blk);st=HEAP[0];HEAP[0]+=262144
 u.mem_write(st,struct.pack('<I',0x50494c43)+bytes(262140));w32(u,blk+17*160+64,st)
 u.view=HEAP[0];HEAP[0]+=0xa0000;u.mem_write(u.view,bytes(0xa0000));T=u.view+0x1a38
 call(u,0x813f818,T);u.mem_write(T+4,struct.pack('<4i',0,0,320,182));u.mem_write(T+56,struct.pack('<4i',0,0,320,182))
 u.mem_write(0x24010000,b'\x06')
 for i in range(6):take(u,i,0,i*4*BAR,(i*4+4)*BAR,i+1,'T%d.WAV'%(i+1))
 call(u,0x81293ac,u.view);call(u,0x813b294,T+0x90160,2);call(u,0x813fa1a,T);w32(u,u.view+0x1a2c,2)
 u.rebuild=lambda:call(u,build,u.view);return u
def turn(u,k,d):
 ev=0x24017000;u.mem_write(ev,struct.pack('<H10xHxxh',50,k,d)+bytes(8));call(u,L['b_notify'],u.view,ev)
 if u.mem_read(u.view+0x1a30,1)[0]:u.rebuild();u.mem_write(u.view+0x1a30,b'\0')
count=lambda u:sum(1 for i in range(80) if cstr(u,u32(u,APP+0xef8+i*20+16)))
check(bl_target(patched,0x8129d74)==L['b_build'] and bl_target(stock,0x8129d74)==0x81293ac,'the list build in the draw goes through the page')
u=real(L['b_build']);n=[count(u)]
for k,d in [(2,1)]*8+[(2,-1)]*3+[(1,1)]*2+[(3,1)]*6+[(3,-1)]*10:
 w32(u,0x3001eb3c,u32(u,0x3001eb3c)+200);turn(u,k,d);n.append(count(u))
check(set(n)=={6},'29 clicks of knobs 1-3: no clip is ever made from the list')
T=u.view+0x1a38
def clip_of(i,j):   # take i off, a clip with all of it in slot j (as an edit leaves them)
 take(u,j,0,i*4*BAR,(i*4+4)*BAR,i+1,'T%d.WAV'%(i+1),loop=PTR);call(u,0x8120264,APP+0xef8+i*20,0x16d,0)
w32(u,u.view+0x1a2c,3);clip_of(2,6);u.rebuild();n=u32(u,T+0x90154);listed=[u32(u,T+0x8e154+4*k) for k in range(n)];k=u32(u,T+0x8c150)
check(2 in listed and 6 not in listed and u32(u,u.view+0x1a2c)==3 and u32(u,T+0x8e154+4*k)==3,'the file keeps the recording\'s row, its clip is not listed; the highlight stays on its take: '+str(listed))
# Mark: taps on rows mark them; Remove and Delete take them all, one save
saves=[];dropped=[];gone=[];labels={}
stub(u,0x8123454,lambda q:saves.append(1));stub(u,0x813820c,lambda q:labels.update({q.reg_read(UC_ARM_REG_R0):cstr(q,q.reg_read(UC_ARM_REG_R1))}))
for a_ in (0x8138220,0x813dc66,0x810a73c,0x810a470,0x81247c8):stub(u,a_,lambda q:None)
stub(u,0x810a5d8,lambda q:gone.append(1));stub(u,0x811f0fc,lambda q:None)
ask=[];stub(u,0x81386f8,lambda q:ask.append(cstr(q,q.reg_read(UC_ARM_REG_R1))))
ev=0x24017200
def send(type_,id_,take_=0):
 u.mem_write(ev,struct.pack('<H10xII',type_,id_,take_)+bytes(8));r_=call(u,L['b_event'],u.view,ev)
 if u.mem_read(u.view+0x1a30,1)[0]:u.rebuild();u.mem_write(u.view+0x1a30,b'\0')
 return r_
F=u.view+0x16bc;alive=lambda:[i for i in range(80) if cstr(u,u32(u,APP+0xef8+i*20+16))]
for i in (1,3,5):call(u,0x8120264,APP+0xef8+i*20,0x16d,0)   # T2, T4, T6 off: unused
send(2,0x12b);one=labels[F]
for i in (0,3,5,0):send(326,0,i)
check((one,labels[F])==('* 0','* 2'),'Mark on: the File button counts files; four taps, one of them taking a mark back: '+str((one,labels[F])))
def name_of(i):u.mem_write(0x24017300,struct.pack('<I',i));return call(u,L['b_name'],APP,0x24017300,0x24017400) and cstr(u,0x24017400)
check(name_of(3)=='* T4.WAV' and name_of(0)=='T1.WAV','a marked row starts with *, then the real name: '+name_of(3))
had=alive();saves.clear();send(2,0x12a)
check(alive()==[i for i in had if i not in (3,5)] and len(saves)==1 and labels[F]=='File','Remove: both marked files go, one save, marking ends: '+str((alive(),len(saves))))
saves.clear();call(u,L['clip_button'],3,0)
check(alive()==had and len(saves)==1,'one UNDO brings both back, one save')
send(2,0x12b);send(326,0,2);saves.clear();send(2,0x12a)
check(alive()==had and ask[-1]=='Remove 1 file+1 clip?' and not saves,'Remove on marked T3, whose clip plays: a question that says the clip goes too (reported on the box: In use on the File button was missed): '+ask[-1])
send(293,0);check(alive()==had and not saves and labels[F]=='File','No (stock closes with 293): nothing goes, marking ends')
send(2,0x12a);check(ask[-1]=='Remove file+1 clip?','one file, not marked: the same question: '+ask[-1])
send(301,0);check(alive()==[i for i in had if i not in (2,6)] and len(saves)==1 and not gone,'Yes: T3 and its clip leave the project in one go, the file stays on the card: '+str(alive()))
call(u,L['clip_button'],3,0);check(alive()==had,'one UNDO brings both back')
w32(u,u.view+0x1a2c,0);send(2,0x128)
check(ask[-1]=='Del file+1 clip?' and labels[F]=='File','Delete on T1, which plays: a question that says its clip goes too: '+ask[-1])
gone.clear();send(293,0);check(alive()==had and not gone,'No: nothing is deleted')
send(2,0x12b)
for i in (1,3,5):send(326,0,i)
saves.clear();send(2,0x128);check(ask[-1]=='Del 3 files?' and alive()==had,'Delete asks for all of them first: '+ask[-1])
send(301,0);check(labels[F]=='File' and alive()==[i for i in had if i not in (1,3,5)] and len(gone)==3 and len(saves)==1,'confirmed: three files and their takes gone, one save: '+str((alive(),len(gone),len(saves))))
# Clean: every file nothing plays, with all its takes, after a question
call(u,0x8120264,APP+0xef8+80,0x16d,0);take(u,7,1,0,BAR,5,'T5.WAV',loop=PTR);call(u,0x8120264,APP+0xef8+140,0x16d,0);u.rebuild();had=alive()
gone.clear();saves.clear();send(2,0x1b3)
check(ask[-1]=='Clean 1 file?' and alive()==had,'Clean asks first, counting files: '+ask[-1])
send(301,0)
check(alive()==[i for i in had if i not in (4,7)] and len(gone)==1 and len(saves)==1,'confirmed: T5 and its clip gone, the file once, one save; T3, whose clip plays, stays: '+str((alive(),len(gone))))
send(2,0x1b3);check(ask[-1]=='No unused files' and labels[F]=='File','nothing left to clean: a notice');gone.clear();send(301,0);check(not gone,'Yes on it deletes nothing')
call(u,0x8120264,APP+0xef8,0x16d,0);send(2,0x1b3);n=len(gone);send(2,0x12b)
check(labels[F]=='* 0' and len(gone)==n,'Clean not answered: the next pick forgets it')
call(u,0x8120264,APP+0xef8,0x16d,1);send(2,0x12b)
send(2,0x12b);turn(u,0,1);check(labels[F]=='* 0','knob 1 moving the selection marks nothing')
send(2,0x12b);had=alive();w32(u,u.view+0x1a2c,2);gone.clear();saves.clear();send(2,0x128);q_=ask[-1];send(301,0)
check(q_=='Del file+1 clip?' and alive()==[i for i in had if i not in (2,6)] and len(gone)==1,'Delete on T3 and Yes: the file goes from the card once, with its recording and the clip that played it: '+str((q_,alive(),len(gone))))
print(H.checks,'B page checks passed; the B page look on the device needs hardware.')
