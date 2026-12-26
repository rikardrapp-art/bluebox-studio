"""The automation view on EDIT (AUTOMATION.md, step 122): B opens it, the
buttons, the knobs, Learn and what is drawn. The EDIT view is stock's, built and
drawn by firmware code; the main loop, the card and the audio core are not run.
PREVIEW=<folder> writes pictures."""
from firmware_harness import *
import firmware_harness as H,os,math
L=M['symbols']['edit4'];A4=M['symbols']['auto4'];PC=M['symbols']['pcm4']
LINE=0x38800ee0;APP=0x300173d0;SET=APP+0xe48;V=0xc0300000;EV=0x24011000;NOW=0x3001eb3c;BAR=3840;SEL=APP+0x7398
u=machine(patched);heap=[0xc0400000]
u.mem_write(0x30000000,bytes(patched[0x814d230-0x8040000:0x814d230-0x8040000+0x1000]))
def alloc(q):
 a=heap[0];heap[0]=(a+q.reg_read(UC_ARM_REG_R0)+15)&~15;q.reg_write(UC_ARM_REG_R0,a)
stub(u,0x8103128,alloc);call(u,0x8134cb8,0);call(u,0x8120abc);stub(u,0x8121f4c,lambda q:q.reg_write(UC_ARM_REG_R0,0))
def table(c):u.mem_write(0x24010000,b'\1');call(u,0x81202b8,APP+0xc08+c*0x30,0x24010000);w32(u,APP+0xc08+c*0x30,0x814ae3c)
for c in range(12):table(c)
u.mem_write(0x24010000,b'\x08');call(u,0x81202b8,SET,0x24010000);w32(u,SET,0x080dfe20);w32(u,0x080dfe20,0x80dfe01);stub(u,0x80dfe00,lambda q:q.reg_write(UC_ARM_REG_R0,8))
sent=[];stub(u,0x8108784,lambda q:sent.append(tuple(q.reg_read(r) for r in (UC_ARM_REG_R1,UC_ARM_REG_R2,UC_ARM_REG_R3))))
ui=[];stub(u,0x813c384,lambda q:ui.append(struct.unpack('<H',q.mem_read(q.reg_read(UC_ARM_REG_R1),2))[0]))
stub(u,0x8122458,lambda q:q.mem_write(q.reg_read(UC_ARM_REG_R1),b'\0'));stub(u,0x8123818,lambda q:None)
BANK=0xc0200000;BOX=call(u,A4['auto_boot']);w32(u,BANK+53748,BOX);w32(u,0x38800fd0,0x53434e31);w32(u,0x38800fd4,BANK)
clock=[10000];w32(u,NOW,clock[0])
def wait(ms):clock[0]+=ms;w32(u,NOW,clock[0])
call(u,L['edit_page_build'],V);u.mem_write(V+4,struct.pack('<4i',0,20,290,220));u.mem_write(EV,struct.pack('<H30x',212));call(u,u32(u,u32(u,V)+52),V,EV)
base=u32(u,LINE+12);ST=base+20*160;TL=V+0x98;w32(u,TL+0x30d8,12);u.mem_write(APP+0x739a,bytes([29]))
rect=lambda a:struct.unpack('<4i',u.mem_read(a+4,16));txt=lambda b:bytes(u.mem_read(base+b*160+0x34+0x31,32)).split(b'\0')[0].decode()
S=lambda v:v-(1<<32) if v>>31 else v
get=lambda c,id:S(call(u,0x8120234,APP+0xc08+c*0x30,id));put=lambda c,id,v:call(u,0x8120264,APP+0xc08+c*0x30,id,v&0xffffffff)
page=lambda:u32(u,ST);says=lambda:u32(u,ST+104)
def button(b):wait(1000);u.mem_write(EV,struct.pack('<H10xH',2,0x178+b));call(u,L['edit_page_event'],V,EV)
def linked():
 r=set();c=u32(u,V+28)
 while c:
  if base<=c<base+20*160 and (c-base)%160==0:r.add((c-base)//160)
  c=u32(u,c+36)
 return r
def kids():
 k=[];c=u32(u,V+28)
 while c:k.append(c);c=u32(u,c+36)
 return k
KN_AT=ST+0xf8
lit=lambda b:u.mem_read(base+b*160+0x96,1)[0]
def A():call(u,PC['pc_button_a'],APP,0)
def B():wait(1000);call(u,PC['pc_button_b_edit'],APP,0,0,0)
AUTO,LEARN,CLEAR,DRAW,UNDO=16,17,18,19,10;INB,OUTB=V+0x338c+0xc4,V+0x3590+0xc4
PREV,RANGE,SNAP,NEXT=2,5,6,4;MARK,COPY,PASTE=3,7,9;SIDE={AUTO,LEARN,CLEAR,UNDO};CURVE=SIDE|{DRAW,RANGE,SNAP,PREV,MARK,NEXT};KNOBS=SIDE|{COPY,PASTE};PLAY=V+0x3188+0xc4
knobs_on=lambda:len([w for w in kids() if u32(u,KN_AT)<=w<u32(u,KN_AT)+8*0x3d0])
A();B();check(page()==4 and linked()==CURVE and V+0x3188 in kids() and [txt(b) for b in (AUTO,LEARN,CLEAR,DRAW,UNDO,PREV,NEXT)]==['READ','LEVEL','CLEAR','DRAW','UNDO','<','>'] and not knobs_on(),"B on EDIT: the automation view, the curve's side, its name on a button")
r=[rect(base+b*160) for b in CURVE]+[rect(INB),rect(OUTB),rect(PLAY)]
apart=lambda r:all(a[0]+a[2]<=b[0] or b[0]+b[2]<=a[0] or a[1]+a[3]<=b[1] or b[1]+b[3]<=a[1] for i,a in enumerate(r) for b in r[:i])
check(all(x[0]>=0 and x[0]+x[2]<=290 and x[2]>=53 and x[3]>=38 for x in r) and apart(r),'thirteen buttons of 38 px, none on another: '+str(r))
places=lambda:{b:rect(base+b*160) for b in (RANGE,SNAP,UNDO,PREV,MARK,NEXT,AUTO)}|{b:rect(b) for b in (INB,OUTB,PLAY)}
here=places();B();A();check(page()==1 and places()==here,'IN <CLP> OUT SNAP, UNDO, < S M > AUTO: where page 1 has them');A();B()
B();check(page()==2 and AUTO not in linked() and txt(LEARN)=='LEARN','B again with no take at the cursor: the page it came from');A();B()
A();check(page()==4 and linked()==KNOBS and txt(LEARN)=='LEARN' and knobs_on()==4 and not {V+0x338c,V+0x3188}&set(kids()),"A: the knobs' side: four knobs, COPY, PASTE, LEARN, no <TR TR>")
r=[rect(base+b*160) for b in KNOBS];check(all(x[0]>=146 and x[0]+x[2]<=290 and x[2]>=71 for x in r) and apart(r),'six buttons in the right half')
u.mem_write(SEL,b'\1\0')
button(AUTO);a=txt(AUTO);button(AUTO);b=txt(AUTO);button(AUTO);u.mem_write(EV,struct.pack('<H10xH',2,0x178+AUTO));wait(200);call(u,L['edit_page_event'],V,EV);c=txt(AUTO);wait(2000);button(AUTO)
check((a,b,c,txt(AUTO))==('REC','READ','OFF','READ'),'AUTO says REC, READ, OFF: '+str((a,b,c)))
def knob(k,d):wait(300);u.mem_write(EV,struct.pack('<H10xHxxh',50,k,d));call(u,L['edit_page_notify'],V,EV)
put(1,4,-6000);put(1,0x63,0);sent.clear()
for _ in range(30):knob(0,400)
for _ in range(30):knob(1,-400)
check(get(1,4)>-6000 and get(1,0x63)<0 and {(c,i) for c,i,_ in sent if i!=0x16d}=={(1,4),(1,0x63)},'the real knobs 1 and 2: Level and Pan of the track (%d, %d)'%(get(1,4),get(1,0x63)))
v=get(1,4);[knob(2,400) for _ in range(4)];check(says()==16,'a free knob: LEARN FIRST')
button(LEARN);put(1,0xda,300);call(u,A4['auto_main'],0)
[knob(2,-400) for _ in range(8)];check(get(1,0xda)<300,'knob 3 learnt: FX1')

def drag(q,to,ty=0x6e):u.mem_write(EV,struct.pack('<H10xHxxi',ty,0xff00+q,to));call(u,L['edit_page_notify'],V,EV)
v=get(1,0xda);drag(2,0,0x16a);drag(2,700);check(get(1,0xda)-v==200,'a drag on the screen turns it as far as the finger goes')
drag(1,0,0x16a);drag(1,1,0x16a);check(get(1,0x63)==0,'two quick taps on Pan: the middle')

# drawn
FB=0xc0180000;CTX=0x24012000;SURF=CTX+0x100
def fill(q):
 col=q.reg_read(UC_ARM_REG_R1);r=q.reg_read(UC_ARM_REG_R2);w,h,x,y=struct.unpack('<HHHH',q.mem_read(r+4,8));row=struct.pack('<I',col|0xff000000)*w
 for yy in range(240-y-h,240-y):
  if 0<=yy<240:q.mem_write(FB+(yy*320+x)*4,row[:max(0,min(w,320-x))*4])
stub(u,0x8101408,fill)
u.mem_write(SURF,struct.pack('<IHHBBH',FB,320,240,1,1,4))
def paint(name=None):
 u.mem_write(FB,bytes(320*240*4));u.mem_write(CTX,b'\1\1\0\0'+struct.pack('<I',SURF));call(u,0x813a1f8,V,CTX,count=30000000);f=bytes(u.mem_read(FB,320*240*4))
 if name and os.environ.get('PREVIEW'):
  from PIL import Image
  Image.frombytes('RGBA',(320,240),f,'raw','BGRA').convert('RGB').resize((960,720),Image.Resampling.NEAREST).save(os.environ['PREVIEW']+'/'+name+'.png')
 return f
u.mem_write(TL+0x30c0,struct.pack('<qq',0,8*BAR));w32(u,ST+108,8*BAR)
pts=[(i*480,int(-30000+25000*math.sin(i/6))) for i in range(65)];l=1
u.mem_write(BOX+288+l*16384,b''.join(struct.pack('<ii',*p) for p in pts));u.mem_write(BOX+96+2*l,struct.pack('<H',65));u.mem_write(BOX+12,struct.pack('<H',2));u.mem_write(BOX+20+l,b'\4')
px=lambda f,x,y:struct.unpack_from('<I',f,((239-y)*320+x)*4)[0]&0xffffff
drag(0,0,0x16a);f=paint('auto-view');tr=rect(TL);x0=tr[0]+10;wd=tr[2]-15;y0=tr[1]+17;h=tr[3]-1-17-12
light=struct.unpack('<I',u.mem_read(0x30000000+4*22,4))[0]&0xffffff
yellow=struct.unpack('<I',u.mem_read(0x30000000+4*20,4))[0]&0xffffff
want=lambda t:next(a[1]+(b[1]-a[1])*(t-a[0])/(b[0]-a[0]) for a,b in zip(pts,pts[1:]) if a[0]<=t<b[0])
bad=[]
for x in range(2,wd-2,7):
 y=y0+int((want(x*8*BAR/wd)+60000)*h/66000)
 if not any(px(f,x0+x,y+d)==yellow for d in (-2,-1,0,1,2,3)):bad.append(x)
check(len(bad)<=1,'the Level written over the song is a line over the timeline: '+str(bad))
drag(2,0,0x16a);button(LEARN);wait(300-clock[0]%300+310 if clock[0]//300%2 else 300-clock[0]%300);paint('auto-learn');button(LEARN)
u.mem_write(TL+0x30d0,b'\0\0');u.mem_write(CTX,b'\0')
def look():u.mem_write(TL+0x30d0,b'\0\0');wait(100);u.mem_write(CTX,b'\0');call(u,L['edit_timeline_draw'],TL,CTX);return u.mem_read(TL+0x30d0,1)==b'\1'
look();a=look();put(1,0x63,250);b=look();c=look();check((a,b,c)==(False,True,False),'drawn again when a value changed, else not')
wait(2000);call(u,A4['auto_button']);look();check(txt(AUTO)=='REC' and lit(AUTO),'AUTO pressed on a controller: the button follows')
u.mem_write(V+0x4537,b'\1');v=get(1,4);knob(0,-400);knob(0,-400);check(get(1,4)<v,'also while a take is recorded');u.mem_write(V+0x4537,b'\0')
u.mem_write(APP+0x73e0,struct.pack('<q',BAR))
def asset(i,track,start,end):
 a=APP+0xef8+i*20;call(u,0x8120202,a,patched[0x811e1aa-0x8040000])
 for k,v in ((0x164,track),(0x166,start),(0x167,end),(0x169,1),(0x16d,1),(0x16e,i)):call(u,0x812028e,a,k,v)
 nb=0x24016000+i*16;u.mem_write(nb,b'T%d.WAV\0'%i);w32(u,a+16,nb)
B();check(page() in (1,2),'B: out');B();check(page()==4,'B: in');wait(1000);asset(0,1,0,40*BAR)
u.mem_write(TL+0x30c0,struct.pack('<qq',4*BAR,8*BAR));u.mem_write(APP+0x73e0,struct.pack('<q',6*BAR))
B();CV=ST+116;at_=struct.unpack('<ii',u.mem_read(CV+16,8));check(page()==3 and at_==(4*BAR,8*BAR),'B with a take at the cursor: the clip view, zoomed and placed as the timeline was, not all of the 40 bars')
knob(3,-400);knob(3,-400);z=struct.unpack('<ii',u.mem_read(CV+16,8));check(z[1]<8*BAR and z[0]<=6*BAR<z[0]+z[1],'ZOOM: in on the cursor (%s)'%str((z[0]/BAR,z[1]/BAR)))
B();check(page() in (1,2),'B: the timeline')
B();B();check(page()==3,'round');B();B();u.mem_write(APP+0x73e0,struct.pack('<q',BAR))
# the curve's side: the ordinary knobs
v=get(1,4);z=u32(u,ST+68);knob(2,400);t=u32(u,SEL)&0xffff;knob(2,-400);knob(0,400);check(page()==4 and t==2 and u32(u,SEL)&0xffff==1 and u32(u,ST+68)!=z and get(1,4)==v,"the curve's side: the knobs are zoom, cursor, track and range")
seen=[txt(LEARN)]
for _ in range(3):button(LEARN);seen.append(txt(LEARN))
check(set(seen)=={'LEVEL','PAN','FX1'} and seen[0]==seen[3] and linked()==CURVE,"the curve's name pressed: the track's next curve, not the free knob: "+str(seen))
at0=bytes(u.mem_read(APP+0x73e0,8));button(PREV);check(struct.unpack('<q',u.mem_read(APP+0x73e0,8))[0]==0 and txt(LEARN)==seen[0],'<: the marker before, or the start, as on page 1');u.mem_write(APP+0x73e0,at0)
while txt(LEARN)!='LEVEL':button(LEARN)
f=paint('auto-curve');check([bytes(u.mem_read(b+0x34+0x31,8)).split(b'\0')[0] for b in (INB,OUTB)]==[b'IN',b'OUT'],'IN and OUT keep their names there')
A();knob(0,-400);knob(0,400);knob(0,400);check(get(1,4)!=v,'its knobs turn the Level');A()
while txt(LEARN)!='PAN':button(LEARN)
# DRAW: stock's press and move; the ruler moves the cursor
PT=0x24014000;moved=[];stub(u,0x813a414,lambda q:moved.append(struct.unpack('<H',q.mem_read(q.reg_read(UC_ARM_REG_R1),2))[0]))
def press(x,y):wait(1000);u.mem_write(PT,struct.pack('<ii',x,y));call(u,L['edit_timeline_press'],TL,PT)
def move(x,y):wait(10);u.mem_write(PT,struct.pack('<ii',x,y));call(u,L['edit_timeline_touch'],TL,PT)
n=lambda l:struct.unpack('<H',u.mem_read(BOX+96+2*l,2))[0]
u.mem_write(TL+0x30c0,struct.pack('<qq',0,8*BAR));press(x0+50,y0+20);check(n(13)==0 and moved,'without DRAW a finger on the timeline moves the cursor');moved.clear()
button(DRAW);press(x0+50,y0+20);[move(x0+50+5*i,y0+20+i) for i in range(1,30)];c=n(13);check(lit(DRAW) and c>25 and not moved,'DRAW: the finger writes %d points and the cursor stays'%c)
paint('auto-draw');press(x0+50,tr[1]+3);move(x0+80,y0+30);check(n(13)==c and moved,'a touch that begins in the ruler still moves the cursor')
button(UNDO);check(n(13)==0 and says()==19,'UNDO: the stroke is gone');button(UNDO);button(DRAW)
A();A();check(page()==4 and not lit(DRAW),'DRAW off');B();a=page();B();check(a==3 and page() in (1,2),'B: the clip view, B: the timeline')
w32(u,TL+0x30d8,8);w32(u,TL+0x30dc,8);u.mem_write(TL+0x30c0,struct.pack('<qq',0,8*BAR));f=paint('marks');rh=u32(u,TL+0x30dc);y=tr[1]+tr[3]-1-2*(rh+2)+(2 if rh>4 else 1);row=lambda f,y:[px(f,x,y) for x in range(x0+1,x0+wd//2)]
a=row(f,y);dots=[i for i in range(len(a)) if a[i]==light];other=row(f,y-(rh+2));check(len(a)//5<len(dots)<len(a)//2 and light not in other,'on the ordinary timeline sparse light dots over the takes of the track that has automation, not the next: %d of %d'%(len(dots),len(a)))
print('%d checks'%H.checks)
