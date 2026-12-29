"""Step 139: Save on the template DEFAULT asks for the song's name and leaves
the template as it was. Stock's own code runs for the PROJ page's File menu
and the keyboard's answer (0x0813e0c0, 0x0813e5e8), the rename (0x08122468,
0x0811eb70), the save request and both jobs on PcmThread (0x0811fc2c); the
card is folders in memory."""
from firmware_harness import *
import firmware_harness as H
PC=M['symbols']['pcm4'];SD=M['symbols']['sd4']
SESSION=0x300173d0;SETTINGS=SESSION+0x737c;PM=0x30016fd0;VIEW=0x24040000;KB=0x24050000;EV=0x24012000
u=machine();heap=[0xc0100000]
def alloc(q):a=heap[0];heap[0]=(a+q.reg_read(UC_ARM_REG_R0)+15)&~15;q.reg_write(UC_ARM_REG_R0,a)
stub(u,0x8103128,alloc);stub(u,0x810311c,lambda q:None)
u.mem_write(0x30000000,bytes(u.mem_read(0x0814d230,0x400)))
call(u,0x8134cb8,0);call(u,0x8120a52,SETTINGS)
s=lambda p:bytes(u.mem_read(p,256)).split(b'\0')[0].decode()
R=lambda q,k:q.reg_read([UC_ARM_REG_R0,UC_ARM_REG_R1,UC_ARM_REG_R2,UC_ARM_REG_R3][k])
ret=lambda q,v:q.reg_write(UC_ARM_REG_R0,v)
# the card: path -> what is in the file
card={};dirs=set();log=[];norm=lambda p:p.replace('\\','/').split('Projects/')[-1]
def rename(q):
 a,b=norm(s(R(q,0))),norm(s(R(q,1)));log.append(('ren',a,b))
 if a in dirs:
  dirs.remove(a);dirs.add(b)
  for k in [k for k in card if k.startswith(a+'/')]:card[b+k[len(a):]]=card.pop(k)
  return ret(q,0)
 if a not in card:return ret(q,4)
 if b in card:return ret(q,8)
 if b.split('/')[0] not in dirs:return ret(q,5)
 card[b]=card.pop(a);ret(q,0)
def unlink(q):ret(q,0 if card.pop(norm(s(R(q,0))),None) is not None else 4)
def mkdir(q):
 d=norm(s(R(q,0)));new=d not in dirs;dirs.add(d);ret(q,0 if new else 8)
now=['template'];good=[1]
def writer(k):
 def w(q):
  p=norm(s(R(q,0)));log.append(('write',p))
  if good[0]:card[p]=now[0]+' '+k
  ret(q,good[0])
 return w
stub(u,0x811b2c2,rename);stub(u,0x811b086,unlink);stub(u,0x811b152,mkdir)
def files_rename(q):q.reg_write(UC_ARM_REG_R0,R(q,1));q.reg_write(UC_ARM_REG_R1,R(q,2));rename(q)
stub(u,0x8102194,files_rename)
stub(u,0x8120df0,writer('p'));stub(u,0x8121138,writer('a'))
stub(u,0x811e514,lambda q:None);stub(u,0x810a458,lambda q:None)
for f in (0x8101e9a,0x8101ee6):stub(u,f,lambda q:None)
for k,v in ((0x120,0),(0x124,0),(0x2a8,0),(0x2ac,0)):w32(u,PM+k,v)
for k in (8,12,24,28,0x37c,0x380)+tuple(0x28+16*i for i in range(16))+tuple(0x2c+16*i for i in range(16)):call(u,0x810523a,PM+k)
posted=[];stub(u,0x813a414,lambda q:posted.append((R(q,0),struct.unpack('<H',q.mem_read(R(q,1),2))[0])))
for f in (0x8138316,0x813fe4a,0x813ef68,0x813b4c8,0x813b294,0x8140508):stub(u,f,lambda q:None)
scans=[];stub(u,0x811f70c,lambda q:scans.append(set(dirs)))   # the job that reads the folders
def unique(q):                       # stock's 0x0811eda4: a name no project has, 'untitled' for none
 n=s(R(q,2)) or 'untitled';have={x.lower() for x in dirs};k=n;i=2
 while k.lower() in have:k='%s %d'%(n,i);i+=1
 q.mem_write(R(q,0),k.encode()+b'\0')
stub(u,0x811eda4,unique)
def text(p,t):u.mem_write(p,t.encode()+b'\0')
def current():call(u,0x8122458,SESSION,0x24013000);return s(0x24013000)
def load(n):text(0x24013100,n);call(u,0x810526c,PM+0x380,0x24013100)
w32(u,VIEW+0x1bd8,KB)
def save():
 posted.clear();u.reg_write(UC_ARM_REG_R4,VIEW);call(u,PC['pc_project_save_button'],SESSION)
def enter(t):
 """ENTER on the keyboard; None: Cancel."""
 u.mem_write(KB+0x1814,b'\0' if t is None else b'\1')
 if t is not None:text(KB+0x31,t)
 u.mem_write(EV,struct.pack('<HHIHHiii',0xd4,0,0,0,0,0,0,0));call(u,0x813e5e8,VIEW,EV)
def thread():
 for _ in range(8):call(u,SD['sd_idle'],PM)
tpl={'DEFAULT/project.xml':'template p','DEFAULT/assets.xml':'template a'}
def fresh():
 scans.clear();card.clear();dirs.clear();log.clear();dirs.add('DEFAULT');card.update(tpl);load('DEFAULT')
 card['DEFAULT/Track01.WAV']='take';card['DEFAULT/assets.xml']='song a';now[0]='song'

fresh();save()
check(posted==[(VIEW,0xd0)] and u.mem_read(VIEW+0x1bdc,1)==b'\1' and s(VIEW+0x1bdf)=='DEFAULT' and s(KB+0x31)=='' and not log,'Save on DEFAULT: the keyboard, empty; nothing written')
enter('My Song');check(current()=='My Song','ENTER: the project is the song');thread()
check(card=={'My Song/project.xml':'song p','My Song/assets.xml':'song a','My Song/assets.bak':'song a','My Song/Track01.WAV':'take','DEFAULT/project.xml':'template p'},'the song has its recordings and is saved; DEFAULT is the template as it was: '+str(card))
check(scans==[{'My Song','DEFAULT'}],'the list of projects is read again, with both on the card: '+str(scans))
n=len(log);now[0]='song2';save();thread();check(not posted and card['My Song/project.xml']=='song2 p' and card['DEFAULT/project.xml']=='template p' and card['My Song/project.bak']=='song p','Save again: the song, as always, with its backup')
fresh();save();enter(None);thread();check(current()=='DEFAULT' and not log and card['DEFAULT/project.xml']=='template p','Cancel: nothing changed')
save();enter('');thread();check(current()=='untitled' and card['untitled/project.xml']=='song p' and card['DEFAULT/project.xml']=='template p','no name: untitled')
fresh();dirs.add('My Song');save();enter('My Song');thread();check(current()=='My Song 2' and card['My Song 2/project.xml']=='song p' and card['DEFAULT/project.xml']=='template p','a name that is taken: the next free one')
for t in ('DEFAULT','default'):
 fresh();save();enter(t);thread();check(current()=='DEFAULT' and dirs=={'DEFAULT'} and card['DEFAULT/project.xml']=='song p' and card['DEFAULT/project.bak']=='template p',t+' typed: the template itself is saved')
# the write fails: what was there stays, with the recordings
fresh();save();good[0]=0;enter('My Song');thread();good[0]=1;check(card['My Song/project.xml']=='template p' and 'My Song/Track01.WAV' in card,'the write failed: the old file is back, the recordings are kept')
now[0]='song3';save();thread();check(card['My Song/project.xml']=='song3 p' and not any(k.startswith('DEFAULT/') for k in card),'and a later save does not make a template of it')
# File > Rename on DEFAULT is still a rename, also after a Save that was cancelled
fresh();save();enter(None)
def menu_name(q):q.mem_write(R(q,2),b'DEFAULT\0');ret(q,1)
stub(u,0x810204e,menu_name);u.mem_write(EV,struct.pack('<HHIHHiii',2,0,0,29,0,29,0,0));posted.clear();call(u,0x813e0c0,VIEW,EV)
check(posted==[(VIEW,0xd0)] and s(KB+0x31)=='DEFAULT','File > Rename: the keyboard with its name')
enter('Other');thread();check(dirs=={'Other'} and card['Other/project.xml']=='template p' and not any(x[0]=='write' for x in log),'renamed, not saved, and no DEFAULT made')
print('%d checks for Save on DEFAULT passed; a real card needs the box.'%H.checks)
