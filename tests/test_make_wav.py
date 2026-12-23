"""Bounce sel (POINTER_CLIPS.md step 47): the B page File menu entry mixes the
takes between IN and OUT, on one track or all, into one new file. Firmware
code: the hooks (clip4, wav4) and the stock set code; the stock FatFs calls
(f_open, f_read, f_write, f_lseek, f_close) are replaced by an SD card in
memory, the menu and track build by stubs.
"""
from firmware_harness import *
import firmware_harness as H
L=M['symbols']['clip4'];W=M['symbols']['wav4'];SD=M['symbols']['sd4']
APP=0x300173d0;BAR=3840;OFS=0x86;LOOP=0x87;PTR=0x40000000
HEAP=[0xc0010000]
def alloc(q):
 a=HEAP[0];HEAP[0]=(a+q.reg_read(UC_ARM_REG_R0)+15)&~15;q.reg_write(UC_ARM_REG_R0,a)
def cstr(q,a,n=200):return bytes(q.mem_read(a,n)).split(b'\0')[0].decode()
u=machine(patched);stub(u,0x8103128,alloc);call(u,0x8134cb8,0)
u.mem_write(0x24010000,b'\x06')
for i in range(1024):
 a=APP+0xef8+i*20
 if i<12:call(u,0x8120202,a,patched[0x811e1aa-0x8040000]);call(u,0x81202b8,a,0x24010000);call(u,0x810523a,a+16)
 else:u.mem_write(a,bytes(20));nb=HEAP[0];HEAP[0]+=16;u.mem_write(nb,bytes(16));w32(u,a+16,nb)
call(u,0x8120202,APP+0xe68,8);call(u,0x812028e,APP+0xe68,0x85,120)   # tempo 120
def take(i,track,start,end,num,name,ofs=0,loop=0,play=1):
 a=APP+0xef8+i*20;nb=HEAP[0];HEAP[0]+=256;u.mem_write(nb,name.encode()+b'\0');call(u,0x810526c,a+16,nb)
 for k,v in ((0x164,track),(0x166,start),(0x167,end),(0x169,num),(0x16d,play),(OFS,ofs),(LOOP,loop)):call(u,0x8120264,a,k,v)
G=lambda i,k:call(u,0x8120234,APP+0xef8+i*20,k)
# the store, as the EDIT page makes it
LINE=0x38800ee0;blk=HEAP[0];HEAP[0]+=17*160+512;w32(u,LINE+12,blk)
st=HEAP[0];HEAP[0]+=262144;u.mem_write(st,struct.pack('<I',0x50494c43)+bytes(262140));w32(u,blk+17*160+64,st)
stub(u,0x8122458,lambda q:q.mem_write(q.reg_read(UC_ARM_REG_R1),b'P\0'))
for a in (0x813dc66,0x8138220,0x8123454):stub(u,a,lambda q:None)
built=[];stub(u,0x8124030,lambda q:built.append(1))
view=HEAP[0];HEAP[0]+=0xa0000;u.mem_write(view,bytes(0xa0000))
# the SD card: a 48 kHz stereo 24-bit file with a 44-byte header, frame k = k
def wav44(frames):
 data=b''.join((k&0xffffff).to_bytes(3,'little')*2 for k in range(frames))
 fmt=struct.pack('<HHIIHH',1,2,48000,48000*6,6,24)
 return b'RIFF'+struct.pack('<I',36+len(data))+b'WAVE'+b'fmt '+struct.pack('<I',16)+fmt+b'data'+struct.pack('<I',len(data))+data
SRC='.\\01-DR-00001.wav'
card={SRC:wav44(4*96000)}
fil={}
paths=[]
def f_open(q):
 fp,path,mode=q.reg_read(UC_ARM_REG_R0),cstr(q,q.reg_read(UC_ARM_REG_R1)),q.reg_read(UC_ARM_REG_R2)
 paths.append(path);path='.\\'+path.split('\\')[-1]     # the card: Projects\<project>\<file>, kept by file name
 if mode&2:
  if path in card and mode&4:q.reg_write(UC_ARM_REG_R0,8);return   # FR_EXIST
  card[path]=bytearray();fil[fp]=[path,0,True]
 else:
  if path not in card:q.reg_write(UC_ARM_REG_R0,4);return          # FR_NO_FILE
  fil[fp]=[path,0,False]
 q.reg_write(UC_ARM_REG_R0,0)
def f_read(q):
 fp,buf,n,br=(q.reg_read(r) for r in (UC_ARM_REG_R0,UC_ARM_REG_R1,UC_ARM_REG_R2,UC_ARM_REG_R3))
 f=fil[fp];b=bytes(card[f[0]][f[1]:f[1]+n]);f[1]+=len(b);q.mem_write(buf,b);w32(q,br,len(b));q.reg_write(UC_ARM_REG_R0,0)
def f_write(q):
 fp,buf,n,bw=(q.reg_read(r) for r in (UC_ARM_REG_R0,UC_ARM_REG_R1,UC_ARM_REG_R2,UC_ARM_REG_R3))
 f=fil[fp];c=card[f[0]];c[f[1]:f[1]+n]=bytes(q.mem_read(buf,n));f[1]+=n;w32(q,bw,n);w32(q,0x3001eb3c,u32(q,0x3001eb3c)+15);q.reg_write(UC_ARM_REG_R0,0)
def f_lseek(q):
 fp=q.reg_read(UC_ARM_REG_R0);fil[fp][1]=q.reg_read(UC_ARM_REG_R2)|q.reg_read(UC_ARM_REG_R3)<<32;q.reg_write(UC_ARM_REG_R0,0)
closed=[]
def f_close(q):
 fp=q.reg_read(UC_ARM_REG_R0);closed.append(fil.pop(fp,[None])[0]);q.reg_write(UC_ARM_REG_R0,0)
# Two threads (sd_m4.h, step 78): the scene bank with the mailbox; PcmThread's
# idle pass runs between ticks, and while the screen thread waits for a job.
BANK=HEAP[0];BOX=BANK+53480;HEAP[0]+=53736;w32(u,BANK,0x53434e31);u.mem_write(BOX,bytes(64));w32(u,0x38800fd0,0x53434e31);w32(u,0x38800fd4,BANK)
pcm=[0];onscreen=[];waits=[0];ends=set()
def sd_in(q,a,n,d):
 pcm[0]=1;lr=q.reg_read(UC_ARM_REG_LR)&~1
 if lr not in ends:ends.add(lr);q.hook_add(UC_HOOK_CODE,lambda q,a,n,d:pcm.__setitem__(0,0),begin=lr,end=lr)
u.hook_add(UC_HOOK_CODE,sd_in,begin=SD['sd_idle'],end=SD['sd_idle'])
stub(u,0x811fc2c,lambda q:None)
def waiting(q,a,n,d):waits[0]+=1;q.reg_write(UC_ARM_REG_PC,SD['sd_idle']|1)   # PcmThread takes over, then back to the wait
u.hook_add(UC_HOOK_CODE,waiting,begin=0x8105b80,end=0x8105b80)
def thread(f):
 def g(q):
  if not pcm[0]:onscreen.append(f.__name__)
  f(q)
 return g
f_open,f_read,f_write,f_lseek,f_close=map(thread,(f_open,f_read,f_write,f_lseek,f_close))
for a,f in ((0x811a190,f_open),(0x811a4ac,f_read),(0x811a64c,f_write),(0x811a9dc,f_lseek),(0x811a86e,f_close)):stub(u,a,f)
def bl_at(image,a):
 h1,h2=struct.unpack('<HH',image[a-0x8040000:a-0x8040000+4]);s_=(h1>>10)&1;j1=(h2>>13)&1;j2=(h2>>11)&1
 off=(s_<<24)|((1-(j1^s_))<<23)|((1-(j2^s_))<<22)|((h1&0x3ff)<<12)|((h2&0x7ff)<<1)
 return a+4+(off-(1<<25) if s_ else off)
added=[];stub(u,0x813dd90,lambda q:added.append(cstr(q,q.reg_read(UC_ARM_REG_R1))))
call(u,L['b_menu'],0x24019000,0x8146adc,0x128,15)
check(added==['Delete','Clean','Bounce','Reverse'],'the File menu: ... Delete, Clean, Bounce sel, Reverse (no To WAV, no Mark since step 113): '+str(added))
ev=0x24017200
dropped=[]
def drop(q):
 i=u32(q,q.reg_read(UC_ARM_REG_R1));dropped.append(i);n=u32(q,APP+0xef8+i*20+16)
 if n:q.mem_write(n,b'\0')
stub(u,0x8126194,drop)     # stock take drop (its stream close needs the card)
word=[];stub(u,0x813820c,lambda q:word.append(cstr(q,q.reg_read(UC_ARM_REG_R1))))
def box_(q):                         # step 51: how a bounce ended is a box (stock's question box), not the File button
 t=cstr(q,q.reg_read(UC_ARM_REG_R1));word.append({'Nothing to bounce':'Nothing'}.get(t,t[8:] if t.startswith('Bounce: ') else t));boxes.append(t)
boxes=[];stub(u,0x81386f8,box_)
# the mixer: every track a set with level, pan, mute and solo; a turn of a knob
import random
from array import array
CH=lambda t:APP+0xc08+t*0x30
for t in range(12):
 call(u,0x8120202,CH(t),8)
 for k in (4,0x63,0x160,0x161):call(u,0x812028e,CH(t),k,0)
def mixer(t,**kw):
 for k,v in kw.items():call(u,0x8120264,CH(t),dict(level=4,pan=0x63,mute=0x160,solo=0x161)[k],v)
knobs=[]
def knob(q):
 sp=q.reg_read(UC_ARM_REG_SP);t=struct.unpack('<H',q.mem_read(q.reg_read(UC_ARM_REG_R1),2))[0];k=q.reg_read(UC_ARM_REG_R2);v=struct.unpack('<i',struct.pack('<I',q.reg_read(UC_ARM_REG_R3)))[0]
 knobs.append((t,k,v));a=u32(q,CH(t)+4);n=struct.unpack('<H',q.mem_read(CH(t)+10,2))[0]
 for j in range(n):
  if struct.unpack('<H',q.mem_read(a+8*j,2))[0]==k:q.mem_write(a+8*j+4,struct.pack('<i',v))
stub(u,0x8124b44,knob)
levels=lambda t:tuple(struct.unpack('<i',struct.pack('<I',G_(CH(t),k)&0xffffffff))[0] for k in (4,0x63))
G_=lambda a,k:call(u,0x8120234,a,k)
MS=0x3001eb3c;ALL=st+124;ON=69536;ST_B=lambda:u32(u,st+124048)   # clip_params.h, struct bounce (step 65: clip_piece + 8 bytes, fade and lead, 256 of them; step 97: + slip)
def menu(id_):u.mem_write(ev,struct.pack('<H10xH',2,id_)+bytes(8));return call(u,L['b_event'],view,ev)
def tick():
 w32(u,MS,u32(u,MS)+50);call(u,SD['sd_idle'],0,count=400000000);call(u,L['clip_tick'],count=400000000)
def bounce(sel,a,b,all_=0,n=4000):
 u.mem_write(APP+0x7398,struct.pack('<H',sel));u.mem_write(APP+0x73f0,struct.pack('<qq',int(a*BAR),int(b*BAR)));w32(u,ALL,all_)
 old=set(card);word.clear();menu(0x1b5);on=u32(u,ST_B()+ON) if ST_B() else 0
 while n and ST_B() and u32(u,ST_B()+ON):tick();n-=1
 return sorted(set(card)-old)
def wavf(k,ch=1,bits=24,real=0,rate=48000):
 """k: samples -1..1, the channels after one another"""
 if real:d=array('f',k).tobytes()
 elif bits==16:d=array('h',[max(-32768,min(32767,round(x*32768))) for x in k]).tobytes()
 else:d=b''.join((max(-8388608,min(8388607,round(x*8388608)))&0xffffff).to_bytes(3,'little') for x in k)
 f=struct.pack('<HHIIHH',3 if real else 1,ch,rate,rate*ch*bits//8,ch*bits//8,bits)
 return b'RIFF'+struct.pack('<I',36+len(d))+b'WAVEfmt '+struct.pack('<I',16)+f+b'data'+struct.pack('<I',len(d))+d
def sound(name):
 f=card[name];ch=f[22];check(f[:4]==b'RIFF' and f[504:508]==b'data' and struct.unpack('<I',f[508:512])[0]==len(f)-512 and f[34]==24 and struct.unpack('<I',f[24:28])[0]==48000,name+': stock header, 24 bit, 48 kHz')
 d=bytes(f[512:]);return [int.from_bytes(d[n:n+3],'little',signed=True)/8388608 for n in range(0,len(d),3)]
F=24000                                            # frames a beat at 120 bpm
def clear():
 for i in range(16):
  n=u32(u,APP+0xef8+i*20+16)
  if n:u.mem_write(n,b'\0')
def put(i,track,a,b,name,ofs=0,loop=0,no=None,ptr=PTR):take(i,track,int(a*BAR),int(b*BAR),i+1 if no is None else no,name,ofs=int(ofs*BAR),loop=ptr|int(loop*BAR) if ptr or loop else 0)
def rows():return sorted((G(i,0x164),G(i,0x166)/BAR,G(i,0x167)/BAR,cstr(u,u32(u,APP+0xef8+i*20+16)),bool(G(i,LOOP)&PTR)) for i in range(32) if u32(u,APP+0xef8+i*20+16) and cstr(u,u32(u,APP+0xef8+i*20+16)) and G(i,0x16d))
clear();rng=random.Random(3);A=96000
noise=lambda n:[rng.uniform(-.2,.2) for _ in range(n)];m1=noise(3*A);m2=noise(4*A);m3=noise(2*A)
card.update({'.\\01-A.wav':wavf(m1),'.\\02-B.wav':wavf(m2,2,16),'.\\03-C.wav':wavf(m3,1,32,1)})
m1=[round(x*8388608)/8388608 for x in m1];m2=[round(x*32768)/32768 for x in m2]
def lap(out,at,src,first,n,g,ch=1):              # what the player does: fade in, on past the end while fading out
 w=len(g)
 for k in range(min(n+256,len(src)//ch-first,len(out)//w-at)):
  e=min(k/256,1)*(1 if k<n else (n+256-k)/256)
  for c in range(w):out[(at+k)*w+c]+=src[(first+k)*ch+(c if ch==2 else 0)]*e*g[c]
far=lambda a,b:max(abs(x-y) for x,y in zip(a,b)) if len(a)==len(b) else 9
u.mem_write(APP+0x739a,b'\x1a')                    # the take list shows
# one track: volume and pan stay with the track
put(0,0,0,1,'.\\01-A.wav',no=1,ptr=0);put(1,0,1,2,'.\\01-A.wav',ofs=1,no=2);put(2,0,3,4.5,'.\\01-A.wav',ofs=2,loop=.5,no=3);before=rows();mixer(0,level=-6000,pan=500)
new=bounce(0,0,4.5);check(new==['.\\01-A-BNC1.wav'],'Bounce, ALL off: one file, named by the first file and BNC: '+str(new));o=sound(new[0])
want=[0.]*int(4.5*A)
for at,src,n in ((0,0,2*A),(3*A,2*A,A//2),(int(3.5*A),2*A,A//2),(4*A,2*A,A//2)):lap(want,at,m1,src,n,[1])
check(far(o,want)<2.5e-7,'mono, without volume and pan; parts that go on from each other seamless, laps crossfaded, silence between: '+str(far(o,want)))
check(rows()==[(0,0,4.5,new[0],False)] and levels(0)==(-6000,500) and not knobs and word[0].endswith('%') and word[-1]=='File' and len(set(word))>5 and not fil,'one ordinary take in their place; the knobs stay; the File button counted: '+str((rows(),word[-3:],len(word))))
call(u,L['clip_button'],3,0);check(rows()==before and new[0] in card,'one UNDO: the takes again');call(u,L['clip_button'],5,0);check(rows()==[(0,0,4.5,new[0],False)],'REDO');call(u,L['clip_button'],3,0)
# IN, OUT inside takes; ALL: volume, pan, mute
put(3,1,0,2,'.\\02-B.wav',no=4);put(4,2,1,3,'.\\03-C.wav',no=5);put(5,3,0,3,'.\\01-A.wav',no=6);mixer(1,level=3000,pan=-250);mixer(3,mute=1);before=rows()
db=lambda x:10**(x/20)
new=bounce(5,.5,2.5,1);check(new==['.\\01-A-BNC2.wav'],'ALL: one file, the next number free: '+str(new));o=sound(new[0]);want=[0.]*(4*A)
for at,src,f0,n,g,ch in ((0,m1,A//2,3*A//2,[db(-6)*.5,db(-6)],1),(0,m2,A//2,3*A//2,[db(3),db(3)*.75],2),(A//2,m3,0,3*A//2,[1,1],1)):lap(want,at,src,f0,n,g,ch)
check(far(o,want)<4e-7,'IN-OUT of every track, mixed with volume and pan, without the muted one: mono 24, stereo 16 and float files: '+str(far(o,want)))
check(rows()==sorted([(0,0,.5,'.\\01-A.wav',True),(0,3,4.5,'.\\01-A.wav',True),(1,0,.5,'.\\02-B.wav',True),(2,2.5,3,'.\\03-C.wav',True),(3,0,3,'.\\01-A.wav',True),(5,.5,2.5,new[0],False)]),'the range cut out of those tracks, the muted one left, the new take on the selected track: '+str(rows()))
check(levels(5)==(0,0) and levels(0)==(-6000,500),'the selected track at 0 dB and centre, the others as they were')
mixer(5,level=0);call(u,L['clip_button'],3,0);check(rows()==before,'UNDO: all tracks')
# onto a track with its own sound, volume and pan; solo; louder than full scale
mixer(1,solo=1,level=6000,pan=0);mixer(2,solo=1,level=-12000,pan=700);knobs.clear();loud=[.9]*(4*A);card['.\\02-B.wav']=wavf(loud,2);new=bounce(2,0,2,1);o=sound(new[0])
check(levels(2)[1]==0 and 5000<=levels(2)[0]<=6000 and max(map(abs,o))<=1,'solo: those tracks alone; the file turned down to fit and the track up as much: '+str(levels(2)))
check(max(abs(x*db(levels(2)[0]/1000)-.9*db(6)) for x in o[A//2:A//2+2])<1e-3,'it sounds as loud as the mix did: '+str(o[A//2:A//2+2]))
call(u,L['clip_button'],3,0);check(rows()==before and levels(2)==(-12000,700),'UNDO gives the track its volume and pan back');call(u,L['clip_button'],5,0);check(5000<=levels(2)[0]<=6000,'REDO');call(u,L['clip_button'],3,0)
check(bounce(0,0,2,1)==[] and word[-1]=='Track is muted' and rows()==before,'a selected track that is not heard (another is soloed): says Track is muted')
mixer(1,solo=0);mixer(2,solo=0)
# what ends it
def start(a,b):u.mem_write(APP+0x7398,b'\0\0');u.mem_write(APP+0x73f0,struct.pack('<qq',int(a*BAR),int(b*BAR)));w32(u,ALL,0);word.clear();menu(0x1b5);tick();check(u32(u,ST_B()+ON)==1,'(running)')
start(0,4);u.mem_write(APP+0x7408,b'\1');tick();u.mem_write(APP+0x7408,b'\0');check(u32(u,ST_B()+ON)==0 and word[-1]=='Stopped' and rows()==before and not fil,'PLAY ends it: nothing changed, every file closed')
start(0,4);menu(0x1b5);check(u32(u,ST_B()+ON)==0 and rows()==before and not fil,'Bounce again ends it')
start(0,4);call(u,L['clip_button'],3,0);tick();check(u32(u,ST_B()+ON)==0 and not fil,'an edit ends it');call(u,L['clip_button'],5,0)
card['.\\01-A.wav']=wavf(m1,rate=44100);card['.\\01-X.wav']=wavf(m1);put(6,0,2,3,'.\\01-X.wav',no=9);r=rows();check(bounce(0,0,4)==[] and word[-1]=='Format' and rows()==r and not fil,'files of different rates: says Format (the reason, not only Failed), nothing written')
check(bounce(7,0,4)==[] and word[-1]=='Nothing','an empty track: Nothing')
check('Bounce: Format' in boxes and 'Nothing to bounce' in boxes,'how a bounce ended shows in a box, not on the File button (reported on the box, step 51): '+str(boxes[-2:]))
check(paths and all(p.startswith('Projects\\') and '\\.\\' not in p and p.count('\\')==2 for p in paths),'files are opened from the card root, Projects\\<project>\\<file>, as stock opens them (reported on the box: No file): '+paths[-1])
clear();put(0,0,0,4,'.\\01-GONE.wav',loop=1,no=1);r=rows();check(bounce(0,0,4)==[] and word[-1]=='No file' and rows()==r and not fil,'a file not on the card: says No file: '+str(word[-1:]))
clear();put(0,0,0,1,SRC,no=1,ptr=0);put(1,0,1,2,'.\\01-A-BNC2.wav',no=2,ptr=0);new=bounce(0,0,2)
check(new==['.\\01-DR-BNC1.wav'],'a recording\'s name (track-name-take) gives the track and name only: '+str(new))
clear();put(0,0,0,1,'.\\01-A-BNC2.wav',no=1,ptr=0);new=bounce(0,0,1);check(len(new)==1 and new[0].startswith('.\\01-A-BNC') and new[0].count('BNC')==1,'a bounce of a bounce does not grow its name: '+str(new))
# File -> Add: the new take at the cursor, as long as its file
check(bl_at(stock,0x81264b2)==0x8120264 and bl_at(patched,0x81264b2)==L['clip_added'],'stock Add sets Play through clip_added')
clear();card['.\\01-N.wav']=wavf(m1);take(9,0,0,0,1,'.\\01-N.wav');u.mem_write(APP+0x73e0,struct.pack('<q',5*BAR+960))
call(u,L['clip_added'],APP+0xef8+9*20,0x16d,1)
check((G(9,0x166),G(9,0x167),G(9,0x16d))==(5*BAR+960,8*BAR+960,1),'Add: at the cursor (bar 6 beat 2), 3 bars long as the file: '+str((G(9,0x166)/BAR,G(9,0x167)/BAR)))
call(u,L['clip_button'],3,0);check(not cstr(u,u32(u,APP+0xef8+9*20+16)) or not G(9,0x16d),'UNDO takes it away')
take(10,0,0,0,1,'.\\nothing.wav');call(u,L['clip_added'],APP+0xef8+10*20,0x16d,1)
check((G(10,0x166),G(10,0x167),G(10,0x16d))==(0,0,1),'a file it cannot read: as stock')
# step 56: File -> Reverse, the selected row's file backwards; its takes play it mirrored
def reverse(sel,n=4000):
 old=set(card);word.clear();boxes.clear();w32(u,view+0x1a2c,sel);menu(0x1b4)
 while n and ST_B() and u32(u,ST_B()+ON):tick();n-=1
 return sorted(set(card)-old)
clear();card['.\\05-R.wav']=wavf(m2,2,16)
put(0,0,0,1,'.\\05-R.wav',no=1,ptr=0);put(1,1,4,5,'.\\05-R.wav',ofs=.5,no=2);put(2,0,8,10,'.\\05-R.wav',ofs=1,loop=.5,no=3)
new=reverse(0);check(new==['.\\05-R-REV1.wav'],'Reverse: a new file, <name>-REV1: '+str(new))
f=card['.\\05-R.wav'];r=card[new[0]];d=bytes(f[44:]);e=bytes(r[512:])
check(r[:4]==b'RIFF' and r[504:508]==b'data' and r[22]==2 and r[34]==16 and struct.unpack('<I',r[24:28])[0]==48000,'in the format of the file (16 bit stereo) with the stock header')
check(len(e)==len(d) and all(e[k:k+4]==d[len(d)-k-4:len(d)-k] for k in range(0,len(d),4)),'every frame, backwards')
F4=len(d)//4/24000*960   # ticks of the file at 120 bpm
got=sorted((G(i,0x164),G(i,0x166)/BAR,G(i,0x167)/BAR,G(i,OFS)/BAR,(G(i,LOOP)&0xffffff)/BAR) for i in range(32) if u32(u,APP+0xef8+i*20+16) and cstr(u,u32(u,APP+0xef8+i*20+16))==new[0] and G(i,0x16d))
want=sorted([(0,0,1,F4/BAR-1,0),(1,4,5,F4/BAR-1.5,0),(0,8,10,F4/BAR-1.5,.5)])
check(got==want,'its takes play the new file mirrored, where they were: '+str(got)+' '+str(want))
check(not any(G(i,0x16d) and cstr(u,u32(u,APP+0xef8+i*20+16))=='.\\05-R.wav' for i in range(32)),'the old takes are off')
call(u,L['clip_button'],3,0)
check(sum(1 for i in range(32) if G(i,0x16d) and cstr(u,u32(u,APP+0xef8+i*20+16))=='.\\05-R.wav')==3,'UNDO: the old takes back')
# step 65: the clip fades are rendered, as heard: fade in half a bar, fade out a beat
def fades(i,fin,fout):
 v=(int(fin*BAR)//15)|((int(fout*BAR)//15)<<15);call(u,0x8120264,APP+0xef8+i*20,0x89,v)
 if G(i,0x89)!=v:call(u,0x812028e,APP+0xef8+i*20,0x89,v)
mixer(0,level=0,pan=0)
def faded(a0,a1):                                  # the take 0..2 bars, IN..OUT a0..a1 (frames)
 want=[0.]*(a1-a0);lap(want,0,m1,a0,a1-a0,[1])
 return [x*max(0,min((a0+k)/(A/2),1))*max(0,min((2*A-a0-k)/(A/4),1)) for k,x in enumerate(want)]
card['.\\01-A.wav']=wavf(m1);clear();put(0,0,0,2,'.\\01-A.wav',no=1,ptr=0);fades(0,.5,.25);before=rows()
new=bounce(0,0,2);o=sound(new[0])
check(far(o,faded(0,2*A))<2.5e-7,'Bounce of a clip with FADE IN and FADE OUT: the fades are in the file: '+str(far(o,faded(0,2*A))))
check(G([i for i in range(32) if G(i,0x16d) and u32(u,APP+0xef8+i*20+16)][0],0x89)==0,'the new take has no fades of its own (they are in the sound)')
call(u,L['clip_button'],3,0)
new=bounce(0,.25,1.875);o=sound(new[0])
check(far(o,faded(A//4,15*A//8))<2.5e-7,'IN and OUT inside the fades: the part of the curve that is heard there: '+str(far(o,faded(A//4,15*A//8))))
call(u,L['clip_button'],3,0);check(rows()==before,'UNDO')
clear()
# step 58: the clip view's REV, this clip alone
CVV=blk+17*160+116   # the EDIT page's own clip view (edit_state.cv): REV moves it to the new take (step 60)
def cvop(clip,k,d):
 if clip is not None:w32(u,CVV,clip)
 clip=u32(u,CVV);w32(u,CVV+4,G(clip,0x166));return call(u,L['clip_view_op'],CVV,10+k,d&0xffffffff)   # step 64: CV_REV (CV_KNOB+4)
clear();card['.\\06-S.wav']=wavf(m1)
put(0,0,0,1,'.\\06-S.wav',no=1,ofs=.5);put(1,1,2,3,'.\\06-S.wav',no=2);u.mem_write(APP+0x7398,b'\0\0')
old=set(card);r_=cvop(0,0,1)
while ST_B() and u32(u,ST_B()+ON):tick()
new=sorted(set(card)-old);cl=u32(u,CVV)
names=lambda:sorted((G(i,0x164),cstr(u,u32(u,APP+0xef8+i*20+16)),G(i,OFS)/BAR) for i in range(32) if u32(u,APP+0xef8+i*20+16) and cstr(u,u32(u,APP+0xef8+i*20+16)) and G(i,0x16d))
F6=len(m1)/24000*960/BAR
check(r_==1 and new==['.\\06-S-REV1.wav'] and names()==[(0,'.\\06-S-REV1.wav',F6-1.5),(1,'.\\06-S.wav',0)],'REV on: the reversed file is made, this clip plays it mirrored, the other clip of the file stays: '+str((new,names())))
i0=[i for i in range(32) if G(i,0x16d) and G(i,0x164)==0 and u32(u,APP+0xef8+i*20+16)][0]
check(cl==i0,'the clip view follows to the reversed take, so REV turns off on it: '+str((cl,i0)))
old=set(card);check(cvop(None,0,-1)==1 and set(card)==old and names()==[(0,'.\\06-S.wav',.5),(1,'.\\06-S.wav',0)],'REV off: back to the file it came from, where it was: '+str(names()))
i0=[i for i in range(32) if G(i,0x16d) and G(i,0x164)==0 and u32(u,APP+0xef8+i*20+16)][0]
check(cvop(None,0,0)==1 and set(card)==old and names()[0]==(0,'.\\06-S-REV1.wav',F6-1.5),'a tap: REV on again, with the file already there (none made)')
check(not onscreen and waits[0]>0,'every file call was made on PcmThread, none on the screen thread (step 78, the box restarted): %d waits, %s'%(waits[0],onscreen[:3]))
check(bl_at(stock,0x810bd06)==0x811fc2c and bl_at(patched,0x810bd06)==SD['sd_idle'],'the stock idle pass of PcmThread goes through sd_idle')
# PcmThread never takes the job: the screen gives up after 4 s, marking the watchdog meanwhile
w=machine(patched);u.mem_write(0x24019800,b'x\0')
for a,n in ((BANK,4),(BOX,64),(0x38800fd0,8)):w.mem_write(a,bytes(u.mem_read(a,n)))
marks=[0]
def late(q):marks[0]+=1;w32(q,MS,u32(q,MS)+100)
stub(w,0x8105b80,late);w32(w,MS,5);r=call(w,SD['sd_wav_ticks'],0x24019800,120,0x24019900)
check(r==0 and marks[0]>=40 and u32(w,BOX)==0,'no answer from PcmThread: given up after 4 s, the job taken back, the watchdog fed')
print(H.checks,'Bounce and Add checks passed; the SD card itself, speed and the stock file work alongside need hardware.')
