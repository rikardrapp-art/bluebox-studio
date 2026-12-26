"""Step 132: SIDE, the ducking's On / Off on the FX pages, top right on every
effect (DUCK.md). The page is stock's view with real definitions, built, drawn
and pressed by firmware code. PREVIEW=<folder> writes a picture."""
src=open('tests/test_duck_view.py').read()
exec(src[:src.index("# --- what a new project")])
P=BOXAPP+0x69a80;w32(u,BOXAPP+0x2b4,P);call(u,0x812a98c,P);vt=u32(u,P)
u.mem_write(0x24010000,b'\2');call(u,0x81202b8,APP+0xe78,0x24010000)
main=lambda i,v:call(u,0x8120264,APP+0xe78,i,v)
main(0x113,12);main(0x18c,1)
fxset=lambda fx,i,v:call(u,0x8120264,APP+FX[fx],i,v&0xffffffff);fxget=lambda fx,i:S(call(u,0x8120234,APP+FX[fx],i))
u.mem_write(EV,struct.pack('<4i',0,0,320,220));call(u,u32(u,vt+32),P,EV)
SIDE=0x15b;TOG=lambda i:P+0x100b0+i*0x1d4;KNOB=lambda i:P+0xc3b0+i*0x3d0
def shown():      # id -> rect of every control on the page
 r={}
 for i in range(13):
  for w,o in ((TOG(i),0xfa),(KNOB(i),0x94)):
   if not u.mem_read(w+48,1)[0]:
    k=struct.unpack('<H',u.mem_read(w+o,2))[0];assert k not in r;r[k]=struct.unpack('<4i',u.mem_read(w+4,16))
 return r
def go(fx,mode):
 fxset(fx,(0x1a0,0x155)[fx],mode);u.mem_write(EV,struct.pack('<HxxIH22x',99,0x8148664,0x14+fx));call(u,u32(u,vt+52),P,EV)
 u.mem_write(EV,struct.pack('<H30x',212));call(u,u32(u,vt+52),P,EV);return shown()
def draw():
 u.mem_write(FB,bytes(320*240*4))
 for _ in range(3):
  w32(u,NOW,u32(u,NOW)+5000)
  for fn in (0,4):u.mem_write(CTX,b'\1\1\0\0'+struct.pack('<I',SURF));call(u,u32(u,vt+fn),P,CTX,count=90000000)
 return Image.frombytes('RGBA',(320,240),bytes(u.mem_read(FB,320*240*4)),'raw','BGRA').convert('RGB')
from PIL import Image
NAMES={0:'Warp',1:'Granular',2:'Tape',3:'Ducked',4:'RevDly',5:'Delay',6:'Stasis',7:'Flux',8:'Spiral'}
over=lambda a,b:a[0]<b[0]+b[2] and b[0]<a[0]+a[2] and a[1]<b[1]+b[3] and b[1]<a[1]+a[3]
ims=[]
for quad in (1,0):
 main(0x18c,quad)
 for fx,mode in [(0,m) for m in (0,1,2,3,4,5,6,7,8,2,5,0)]+[(1,s) for s in range(16)]:   # back and forth too: no place left over
  r=go(fx,mode);v=list(r.values())
  ok=r.get(SIDE)==(240,45,47,43) and not any(over(a,b) for i,a in enumerate(v) for b in v[:i]) and all(0<=a[0] and a[0]+a[2]<=290 for a in v)
  if not ok:raise AssertionError('%s %d quad %d: %r'%(('FX1','FX2')[fx],mode,quad,{hex(k):x for k,x in r.items()}))
  if quad and len(ims)<9+3 and (fx==0 and len(ims)<9 or fx==1 and mode in (0,5,15)):put(fx,0,3 if len(ims)%2 else -3);go(fx,mode);ims.append(draw())
check(True,'SIDE in the same place on every effect of FX1 and FX2, no control on another, with and without QUAD')
main(0x18c,1);r=go(0,0);check(0x4b not in r and len(r)==12 and {0x4a,0x36,0x37,0x35,0xca}<=set(r),'Warp: every control but the PITCH switch')
r=go(0,2);check(0x1ad in r and 0x37 in r,'Tape: WILD and QUAD still there');r=go(0,5);check(0x36 in r and 0x37 in r,'Delay: PING and QUAD still there')
# --- pressed: the widget posts through the page to the knob path
post=[]
u.hook_add(UC_HOOK_CODE,lambda q,*_:post.append(struct.unpack('<HxxIHxxIi',q.mem_read(q.reg_read(UC_ARM_REG_R1),20))),begin=0x813a414,end=0x813a415)
def side():return next(TOG(i) for i in range(13) if struct.unpack('<H',u.mem_read(TOG(i)+0xfa,2))[0]==SIDE and not u.mem_read(TOG(i)+48,1)[0])
def lit():return next(v for i,v in rows() if i==SIDE)
def rows():
 L_=0x24014000;u.mem_write(L_,bytes(1200));call(u,0x81384aa,L_);u.mem_write(0x24010000,struct.pack('<H',struct.unpack('<H',u.mem_read(P+0xc3a4,2))[0]));call(u,M['symbols']['4']['dly_parameters'],APP,0x24010000,L_)
 r=[]
 for i in range(16):
  if not call(u,0x8138504,L_,i,0x24010010,0x24010014,0):break
  r.append((struct.unpack('<H',u.mem_read(0x24010010,2))[0],S(u32(u,0x24010014))))
 return r
for fx,mode in ((0,0),(1,3)):
 put(fx,0,-3);go(fx,mode);a=lit();turn(0x14+fx,SIDE,1);b=(get(fx,0),lit());s1=[(e[0],S(e[2])) for e in sent];turn(0x14+fx,SIDE,1);again=len(sent);turn(0x14+fx,SIDE,0);c=(get(fx,0),lit())
 check((a,b,again,c)==(0,(3,1),0,(-3,0)) and s1==[(20+fx,3)],'FX%d: SIDE on and off, the trigger kept, sent once: %r'%(fx+1,(a,b,again,c,s1)))
# --- Pitch without its switch
C=[]
for mode in (0,3,1,8):
 fxset(0,0x1a0,mode);fxset(0,0x4b,0);fxset(0,0x4a,7);turn(0x14,0x4a,5);C.append((fxget(0,0x4b),fxget(0,0x4a)))
check(C==[(1,5),(1,5),(0,5),(0,5)],'Pitch on Warp and Ducked: off as saved until the knob is turned; other effects leave the switch: '+str(C))
# --- a mapped CC, from the audio core
def cc(cell,i,v):u.mem_write(0x24010100,struct.pack('<B7xIHxxi12x',0x39,cell,i,v));call(u,PC['pc_param_from_m7'],APP,0x24010100)
put(0,0,-14);cc(0x14,SIDE,1);a=get(0,0);cc(0x14,SIDE,0);b=get(0,0);put(1,0,5);cc(0x15,SIDE,0);c=get(1,0);fxset(0,0x1a0,0);fxset(0,0x4b,0);cc(0x14,0x4a,-7);check((a,b,c,fxget(0,0x4b),fxget(0,0x4a))==(14,-14,-5,1,-7),'a CC on SIDE and on Pitch does the same: %r'%((a,b,c),))
if os.environ.get('PREVIEW'):
 im=Image.new('RGB',(4*330,3*250),(80,0,80))
 for i,x in enumerate(ims):im.paste(x,(i%4*330,i//4*250))
 im.save(os.environ['PREVIEW']+'/side.png')
print('SIDE button checks:',H.checks)
