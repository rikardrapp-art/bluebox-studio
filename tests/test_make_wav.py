"""File -> Add (POINTER_CLIPS.md): the new take at the cursor, as long as its
file, read on PcmThread (Bounce, Reverse and the clip view's REV, which wrote
files, went in step 114). Firmware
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
LINE=0x38800ee0;blk=HEAP[0];HEAP[0]+=16*160+512;w32(u,LINE+12,blk)
st=HEAP[0];HEAP[0]+=262144;u.mem_write(st,struct.pack('<I',0x50494c43)+bytes(262140));w32(u,blk+16*160+64,st)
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
 paths.append(path);path=path if path.startswith('Samples\\') else '.\\'+path.split('\\')[-1]     # the card: Projects\<project>\<file>, kept by file name; Samples\ from the root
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
check(added==['Delete','Clean'],'the File menu: ... Delete, Clean (no To WAV; no Mark since step 113, no Bounce or Reverse since step 114): '+str(added))
def drop(q):
 i=u32(q,q.reg_read(UC_ARM_REG_R1));n=u32(q,APP+0xef8+i*20+16)
 if n:q.mem_write(n,b'\0')
stub(u,0x8126194,drop)     # stock take drop (its stream close needs the card)
import random
MS=0x3001eb3c
def wavf(k,rate=48000):
 """k: samples -1..1, mono 24 bit"""
 d=b''.join((max(-8388608,min(8388607,round(x*8388608)))&0xffffff).to_bytes(3,'little') for x in k)
 f=struct.pack('<HHIIHH',1,1,rate,rate*3,3,24)
 return b'RIFF'+struct.pack('<I',36+len(d))+b'WAVEfmt '+struct.pack('<I',16)+f+b'data'+struct.pack('<I',len(d))+d
def clear():
 for i in range(16):
  n=u32(u,APP+0xef8+i*20+16)
  if n:u.mem_write(n,b'\0')
rng=random.Random(3);A=96000;m1=[rng.uniform(-.2,.2) for _ in range(3*A)]   # 3 bars at 120 bpm
u.mem_write(APP+0x739a,b'\x1a')                    # the take list shows
# File -> Add: the new take at the cursor, as long as its file
check(bl_at(stock,0x81264b2)==0x8120264 and bl_at(patched,0x81264b2)==L['clip_added'],'stock Add sets Play through clip_added')
clear();card['.\\01-N.wav']=wavf(m1);take(9,0,0,0,1,'.\\01-N.wav');u.mem_write(APP+0x73e0,struct.pack('<q',5*BAR+960))
call(u,L['clip_added'],APP+0xef8+9*20,0x16d,1)
check((G(9,0x166),G(9,0x167),G(9,0x16d))==(5*BAR+960,8*BAR+960,1),'Add: at the cursor (bar 6 beat 2), 3 bars long as the file: '+str((G(9,0x166)/BAR,G(9,0x167)/BAR)))
call(u,L['clip_button'],3,0);check(not cstr(u,u32(u,APP+0xef8+9*20+16)) or not G(9,0x16d),'UNDO takes it away')
take(10,0,0,0,1,'.\\nothing.wav');call(u,L['clip_added'],APP+0xef8+10*20,0x16d,1)
check((G(10,0x166),G(10,0x167),G(10,0x16d))==(5*BAR+960,5*BAR+960,1),'a file it cannot read, no length: at the cursor (step 117)')
# step 117: a file from outside the project (stock keeps its path from the card's root)
paths.clear();card['Samples\\Kick.wav']=wavf(m1);take(11,0,0,0,1,'Samples\\Kick.wav');u.mem_write(APP+0x73e0,struct.pack('<q',2*BAR))
call(u,L['clip_added'],APP+0xef8+11*20,0x16d,1)
check(paths==['Samples\\Kick.wav'] and (G(11,0x166),G(11,0x167))==(2*BAR,5*BAR),'Add of a file outside the project: opened from the card root as stock names it, at the cursor, as long as the file (reported on the box: at the start): '+str((paths,G(11,0x166)/BAR,G(11,0x167)/BAR)))
take(8,0,0,BAR,1,'Samples\\Gone.wav');call(u,L['clip_added'],APP+0xef8+8*20,0x16d,1)
check((G(8,0x166),G(8,0x167))==(2*BAR,3*BAR),'a file it cannot read: at the cursor all the same, as long as stock made it: '+str((G(8,0x166)/BAR,G(8,0x167)/BAR)))
paths[:]=['Projects\\P\\x']
check(paths and all(p.startswith('Projects\\') and '\\.\\' not in p and p.count('\\')==2 for p in paths),'files are opened from the card root, Projects\\<project>\\<file>, as stock opens them (reported on the box: No file): '+paths[-1])
check(not onscreen and waits[0]>0,'every file call was made on PcmThread, none on the screen thread (step 78, the box restarted): %d waits, %s'%(waits[0],onscreen[:3]))
check(bl_at(stock,0x810bd06)==0x811fc2c and bl_at(patched,0x810bd06)==SD['sd_idle'],'the stock idle pass of PcmThread goes through sd_idle')
# PcmThread never takes the job: the screen gives up after 4 s, marking the watchdog meanwhile
w=machine(patched);u.mem_write(0x24019800,b'x\0')
for a,n in ((BANK,4),(BOX,64),(0x38800fd0,8)):w.mem_write(a,bytes(u.mem_read(a,n)))
marks=[0]
def late(q):marks[0]+=1;w32(q,MS,u32(q,MS)+100)
stub(w,0x8105b80,late);w32(w,MS,5);r=call(w,SD['sd_wav_ticks'],0x24019800,120,0x24019900)
check(r==0 and marks[0]>=40 and u32(w,BOX)==0,'no answer from PcmThread: given up after 4 s, the job taken back, the watchdog fed')
print(H.checks,'File -> Add checks passed; the SD card itself, speed and the stock file work alongside need hardware.')
