"""Step 128: a project save keeps the file before it (project.bak,
assets.bak), puts it back when the write failed, and asks before the
template DEFAULT is replaced. Stock's save job (0x0811f44c) runs as it is,
with the two XML writers, f_rename and f_unlink replaced by a card in memory."""
from firmware_harness import *
SD=M['symbols']['sd4']
PM=0x30016fd0;NAME=0x24010000
s_=lambda u,p:bytes(u.mem_read(p,256)).split(b'\0')[0].decode()
u=machine()
def bl_target(img,a):
 q=machine(img);h,l=struct.unpack('<HH',q.mem_read(a,4));s=h>>10&1;i1=1-((l>>13&1)^s);i2=1-((l>>11&1)^s);o=s<<24|i1<<23|i2<<22|(h&0x3ff)<<12|(l&0x7ff)<<1;return a+4+(o-(1<<25) if s else o)
check([bl_target(stock,a) for a in (0x811f4a4,0x811f410)]==[0x8120df0,0x8121138] and [bl_target(patched,a) for a in (0x811f4a4,0x811f410)]==[SD['sd_write_project'],SD['sd_write_assets']],'the save job writes both files through ours')
card={};log=[];result={'p':1,'a':1};fail=set()
ret=lambda q,v:q.reg_write(UC_ARM_REG_R0,v)
def rename(q):
 a,b=s_(q,q.reg_read(UC_ARM_REG_R0)),s_(q,q.reg_read(UC_ARM_REG_R1));log.append(('ren',a,b))
 if a not in card:return ret(q,4)
 if b in card:return ret(q,8)
 if (a,b) in fail:return ret(q,1)
 card[b]=card.pop(a);ret(q,0)
def unlink(q):a=s_(q,q.reg_read(UC_ARM_REG_R0));log.append(('del',a));ret(q,0 if card.pop(a,None) is not None else 4)
gen=[0];args=[]
def writer(k):
 def w(q):
  p=s_(q,q.reg_read(UC_ARM_REG_R0));args.append((k,)+tuple(q.reg_read(r) for r in (UC_ARM_REG_R1,UC_ARM_REG_R2,UC_ARM_REG_R3))+((struct.unpack('<i',q.mem_read(q.reg_read(UC_ARM_REG_SP),4))[0],) if k=='p' else ()))
  card[p]='%s%d'%(k,gen[0]) if result[k] else 'broken';ret(q,result[k])
 return w
stub(u,0x811b2c2,rename);stub(u,0x811b086,unlink);stub(u,0x8120df0,writer('p'));stub(u,0x8121138,writer('a'))
for f in (0x81021aa,0x8101e9a,0x8100b18):stub(u,f,lambda q:None)
for o,v in ((0x2b0,0x111),(0x2b4,0x222),(0x2c0,0x333)):w32(u,PM+o,v)
u.mem_write(NAME,b'Song\0')
def save():
 gen[0]+=1;log.clear();args.clear();call(u,0x811f44c,PM,NAME,1);return dict(card)
short=lambda c:{k.replace('\\','/').split('/')[-1]:v for k,v in c.items()}
c=save();check(short(c)=={'project.xml':'p1','assets.xml':'a1'} and all('Song' in k for k in c),'the first save: no backup to make: '+str(c))
check(args==[('p',0x111,0x222,0x333,-1),('a',0x111,0x222,0x333)],"the writers get stock's arguments")
check(short(save())=={'project.xml':'p2','assets.xml':'a2','project.bak':'p1','assets.bak':'a1'},'the second: the first is the .bak')
check(short(save())=={'project.xml':'p3','assets.xml':'a3','project.bak':'p2','assets.bak':'a2'},'the third: only the one before is kept')
result['p']=0;c=short(save());check(c['project.xml']=='p3' and c['assets.xml']=='a4' and 'project.old' not in c,'the project file could not be written: the old one is back: '+str(c))
result.update(p=1,a=0);save();c=short(save());check(c['assets.xml']=='a4','the same for assets.xml: '+str(c));result['a']=1
save();c=short(save());P=next(k for k in card if k.endswith('project.xml'));B=P[:-3]+'bak';O=P[:-3]+'old'
del card[P];had=card[B];save();check(card[B]==had and card[P]=='p%d'%gen[0],'project.xml missing: the backup stays')
card[O]='left';was=card[P];save();check(card[B]==was and O not in card,'a file left from a power cut is no hindrance')
fail.add((O,B));was=card[P];save();check(card[P]=='p%d'%gen[0] and O not in card,'the backup could not be made: saved all the same');fail.clear()
fail.add((P,O));bak=card.get(B);save();check(card[P]=='p%d'%gen[0] and card.get(B)==bak,'nor when the file cannot be moved');fail.clear()

print('The question for DEFAULT is checked in test_scenes.py; a real card needs the box.')
