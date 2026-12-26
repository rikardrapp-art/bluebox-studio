"""Step 131: FX1's and FX2's duck in stock's own duck view (DUCK.md). The view
is built, drawn and turned by firmware code with real definitions; the main
loop, the event queues and the audio core are not run.
PREVIEW=<folder> writes pictures."""
src=open('tests/test_automation_view.py').read()
exec(src[:src.index("call(u,L['edit_page_build'],V)")])
i=src.index('# drawn\n');j=src.index("u.mem_write(TL+0x30c0,struct.pack('<qq',0,8*BAR));w32(u,ST+108");exec('\n'.join(l for l in src[i:j].splitlines() if 'TL' not in l and 'V+' not in l))
H.checks=0;S=lambda v:v-(1<<32) if v>>31 else v
C4=M['symbols']['4'];BOXAPP=0xc0a00000;D=BOXAPP+0x54138;FLAGS=0x38800e68
w32(u,BANK,0x53434e31);w32(u,BANK+53752,1<<2|36<<13);w32(u,BANK+53756,1<<2|36<<13);w32(u,0x3000d9fc,BOXAPP);w32(u,0x3000a894,0x38004000);w32(u,BOXAPP+0x2b4,D);call(u,0x81284f0,D)
FX=(0xe48,0xe58);IDS=((0x1e1,0x1e2,0x1e3,0x1e4,0x1e5,0x1f5),(0x1f6,0x151,0x152,0x153,0x154,0x156))
VT=0x080dfe40;w32(u,VT,0x80dfd01);stub(u,0x80dfd00,lambda q:q.reg_write(UC_ARM_REG_R0,4))
for off,kind in zip(FX,(4,5)):u.mem_write(0x24010000,bytes([kind]));call(u,0x81202b8,APP+off,0x24010000);w32(u,APP+off,VT)
get=lambda fx,w:S(call(u,0x8120234,APP+FX[fx],IDS[fx][w]));put=lambda fx,w,v:call(u,0x8120264,APP+FX[fx],IDS[fx][w],v&0xffffffff)
posted=[];stub(u,0x813c384,lambda q:posted.append(struct.unpack('<HxxIHxxI',q.mem_read(q.reg_read(UC_ARM_REG_R1),16))))
shown=[];stub(u,0x8122508,lambda q:shown.append(tuple(q.reg_read(r) for r in (UC_ARM_REG_R1,UC_ARM_REG_R2,UC_ARM_REG_R3))))
CELL=0x24011800;IDP=0x24011810;OUT=0x24011820
def view(cell,i):
 u.mem_write(CELL,struct.pack('<H',cell));u.mem_write(IDP,struct.pack('<H',i));w32(u,OUT,0xdeadbeef)
 return S(u32(u,OUT)) if call(u,0x8121b50,APP,CELL,IDP,OUT)==1 else None
def turn(cell,i,v):del sent[:];del posted[:];u.mem_write(CELL,struct.pack('<H',cell));call(u,PC['pc_knob'],APP,CELL,i,v&0xffffffff,0)
def pg(p):u.mem_write(APP+0x739a,bytes([p]))
def opened(cell,mode):u.mem_write(D+0xbc9c,struct.pack('<H',cell));call(u,0x81285ec,D,mode);u.mem_write(EV,struct.pack('<H30x',212));call(u,u32(u,u32(u,D)+52),D,EV)

# --- what a new project has: Off, stock's own values
pg(14);all_=lambda c:{i:view(c,i) for i in range(31,41)}
stock_={i:view(0,i) for i in range(31,41)}
print(stock_)
for fx,c in ((0,0x1d),(1,0x1e)):
 v=all_(c);check({k:x for k,x in v.items() if k!=35 and k!=37}=={k:x for k,x in stock_.items() if k!=35 and k!=37} and v[35]==0 and v[37]==0 and get(fx,0)==0,'FX%d, new project: the values of a track\'s duck, Off'%(fx+1))
check(view(0x1f,31) is None and view(0x1d,41) is None and view(0x1d,30) is None,'other cells and ids: nothing, as stock')

# --- every step of every knob comes back as it was set
for fx,c in ((0,0x1d),(1,0x1e)):
 for i,top in ((31,200),(32,5000),(33,5000),(34,1000),(38,1000),(36,4),(37,11),(39,127),(40,16)):
  bad=[]
  for v in range(1 if i in (38,40) else 0,top+1,1 if top<=1000 else 7):
   turn(c,i,v)
   if view(c,i)!=v or [(e[0],e[2]) for e in posted][-1]!=(0x66,c) or sent[0][0]!=20+fx:bad.append((v,view(c,i)))
  check(not bad,'FX%d id %d: each step is stored, sent to the FX and shown again %r'%(fx+1,i,bad[:3]))
turn(0x1d,38,0);check(view(0x1d,38)==1,'Threshold 0 is its lowest, 0.1 %')

# --- values from before: shown and kept until turned
for w,v,i,s in ((3,500,31,5000),(4,30,32,300),(5,2000,33,20000),(3,5,31,50),(1,-24000,38,63)):
 put(0,w,v);check(view(0x1d,i)==s and get(0,w)==v,'old value %d of setting %d: shown as %d, not changed'%(v,w,s))

# --- Src and the list: every old choice, On and Off, the kinds not in use
want=lambda t,**k:(t,)+tuple(k.values())
for src_ in range(1,34):
 put(1,0,src_);k=view(0x1e,35)
 v=(k,view(0x1e,{0:36,1:37,2:40}[k]))
 check(v==((1,src_-1) if src_<13 else (0,src_-13) if src_<18 else (2,src_-17)),'old Src %d'%src_)
put(0,0,3);turn(0x1d,35,0);turn(0x1d,36,3);check(get(0,0)==16,'track 3, then Trigger Clock and 1/2')
turn(0x1d,35,2);turn(0x1d,40,10);turn(0x1d,39,60);check(get(0,0)==64+9*128+60,'Trigger MIDI: channel 10, note 60')
turn(0x1d,35,1);check(get(0,0)==3 and view(0x1d,37)==2,'Audio again: still track 3')
turn(0x1d,35,2);check(get(0,0)==64+9*128+60,'MIDI again: channel 10, note 60')
put(0,0,20);turn(0x1d,40,5);check(get(0,0)==22,'an old MIDI choice takes every note, with a new channel too');turn(0x1d,39,40);check(get(0,0)==64+4*128+40,'until a note is chosen')

# --- B: On and Off; elsewhere the list of FX types
opened(0x1d,0);put(0,0,3);b=lambda:(sent.clear(),posted.clear(),shown.clear(),call(u,PC['pc_fx_b'],APP,18,1,0))
b();check(get(0,0)==-3 and sent and S(sent[0][2])==-3 and not shown and posted[-1][0]==0x66 and view(0x1d,37)==2 and view(0x1d,35)==1,'B: Off, the trigger stays on the screen')
turn(0x1d,37,6);check(get(0,0)==-7,'a new source while Off: still Off');b();check(get(0,0)==7,'B: On')
put(0,0,0);w32(u,BANK+53752,1<<2|36<<13);b();check(get(0,0)==14,'B in a new project: Clock 1/8, as stock starts');b();check(get(0,0)==-14,'and Off')
w32(u,BOXAPP+0x2b4,BOXAPP+0x1000);b();check(len(shown)==1 and shown[0][0]==18 and get(0,0)==-14,'B on an FX page: the list of FX types');w32(u,BOXAPP+0x2b4,D)

# --- A and the FX button
def A():del posted[:];call(u,PC['pc_button_a'],APP,0);return [(e[0],e[2],e[3]) for e in posted]
opened(0x1d,0);r=[A()];opened(0x1d,1);r.append(A());pg(16);opened(0x1e,0);r.append(A());check(r==[[(0x8f,0x1d,1)],[(0x8f,0x1d,0)],[(0x8f,0x1e,1)]],'A: list, curve, FX2 its own')
opened(3,0);check(A()==[],"a track's duck: A is stock's")
def F():del posted[:];del shown[:];call(u,PC['pc_button_fx'],APP);return shown[0][0],[(e[0],e[2],e[3]) for e in posted]
w32(u,BOXAPP+0x2b4,BOXAPP+0x1000);pg(14);r=[F()];pg(16);r.append(F());pg(19);r.append(F());pg(14);w32(u,BOXAPP+0x2b4,D);opened(0x1d,1);r.append(F());pg(16);opened(0x1e,0);r.append(F())
check(r==[(16,[]),(19,[]),(14,[(0x8f,0x1d,0)]),(16,[(0x8f,0x1e,0)]),(14,[])],'FX: FX1, FX2, XY, FX1 Duck, FX2 Duck, FX1: '+str(r))

# --- a tap on a meter, Learn
NOT=u32(u,u32(u,D)+52);cell=lambda:struct.unpack('<H',u.mem_read(D+0xbc9c,2))[0]
def note99(c):u.mem_write(EV,struct.pack('<HxxIH22x',99,0x8148664,c));call(u,NOT,D,EV);return cell()
pg(14);opened(0x1d,0);check(note99(4)==0x1d and note99(0x1e)==0x1e,"a tap on a track's meter leaves the FX's duck there");pg(3);check(note99(4)==4,"on a track's page the view follows the track")
learnt=[];stub(u,0x8123e44,lambda q:learnt.append(struct.unpack('<HH',q.mem_read(APP+0x73ba,4))))
for tgt in ((31,0x1d),(38,0x1e),(35,0x1d),(31,3),(4,0x1d)):u.mem_write(APP+0x73ba,struct.pack('<HH',*tgt));call(u,PC['pc_learn_cc'],APP,EV)
check(learnt==[(0x1e4,0x14),(0x151,0x15),(0x1e1,0x14),(31,3),(4,0x1d)],"Learn: a CC goes to the FX's own setting: "+str(learnt))

# --- drawn
u.mem_write(0x24010000,b'\2');call(u,0x81202b8,APP+0xe78,0x24010000);call(u,0x8120264,APP+0xe78,0x113,12)
from PIL import Image
u.mem_write(D+4,struct.pack('<4i',0,0,320,220))
u.mem_write(EV,struct.pack('<4i',0,0,320,220));call(u,u32(u,u32(u,D)+32),D,EV)
def draw(name=None):
 u.mem_write(FB,bytes(320*240*4))
 for _ in range(3):
  w32(u,NOW,u32(u,NOW)+20);u.mem_write(D+0xbcbc,b'\1')
  for fn in (0,4):u.mem_write(CTX,b'\1\1\0\0'+struct.pack('<I',SURF));call(u,u32(u,u32(u,D)+fn),D,CTX,count=60000000)
 u.mem_write(0x24011900,struct.pack('<5I',FB,320,240,1,4));call(u,PC['duck_label'],0x24011900)
 im=Image.frombytes('RGBA',(320,240),bytes(u.mem_read(FB,320*240*4)),'raw','BGRA').convert('RGB')
 if name and os.environ.get('PREVIEW'):im.resize((960,720),0).save(os.environ['PREVIEW']+'/duck_'+name+'.png')
 return im
for w,v in ((0,3),(1,-6020),(2,800),(3,10050),(4,10100),(5,12000)):put(0,w,v)
pg(14);opened(0x1d,0);a=draw('curve');put(0,2,200);b_=draw();check(a.tobytes()!=b_.tobytes(),'the curve is drawn and follows Depth');put(0,2,800)
opened(0x1d,1);draw('audio');turn(0x1d,35,2);draw('midi')
put(0,0,-get(0,0));draw('off');put(0,0,3);put(0,3,500);put(0,5,2000);opened(0x1d,0);draw('old')
for fx in (0,1):
 opened(0x1d+fx,0);w16=lambda v:u.mem_write(FLAGS,struct.pack('<H',v));w16(0);draw();run=lambda:u.mem_read(D+0xbd24,1)[0]
 r=[run()];w16(0x4000<<(1-fx));draw();r.append(run());w16(0xc000);draw();r.append(run());check(r==[0,0,1],'FX%d: its own trigger runs along the curve: %r'%(fx+1,r))
# --- the box's own knobs
up=[];u.hook_add(UC_HOOK_CODE,lambda q,*_:up.append(struct.unpack('<HxxIHxxIi',q.mem_read(q.reg_read(UC_ARM_REG_R1),20))),begin=0x813a414,end=0x813a415)
def turned(k,d):
 del up[:];u.mem_write(EV,struct.pack('<HxxIHxxhxxh14x',50,0x8148664,0,k,d));call(u,NOT,D,EV);e=[x for x in up if x[0]==0x6e];return e[-1][2:] if e else None
for fx in (0,1):
 for w,v in ((2,800),(3,10050),(4,10100),(5,12000)):put(fx,w,v)
 opened(0x1d+fx,0);draw();r=[turned(k,800) for k in range(4)];ids=sorted(x[1] for x in r if x)
 check(ids==[31,32,33,34] and all(x[0]==0x1d+fx for x in r) and all(x[2]>view(0x1d+fx,x[1]) for x in r),'FX%d: the four knobs are Attack, Release, Hold and Depth: %r'%(fx+1,r))
put(0,5,2000);opened(0x1d,0);draw();r=turned([x[1] for x in r].index(33),-800);check(r[1]==33 and r[2]<5000,'2000 ms from before: the first turn goes on from 500 ms: %r'%(r,))
print('Duck view checks:',H.checks)
