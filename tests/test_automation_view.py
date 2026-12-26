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
PREV,RANGE,SNAP,NEXT=2,5,6,4;MARK,COPY,PASTE=3,7,9;CURVE={AUTO,CLEAR,UNDO,DRAW,RANGE,SNAP,PREV,MARK,NEXT,COPY,PASTE};PLAY=V+0x3188+0xc4
knobs_on=lambda:len([w for w in kids() if u32(u,KN_AT)<=w<u32(u,KN_AT)+8*0x3d0])
A();B();check(page()==4 and linked()==CURVE and V+0x3188 in kids() and [txt(b) for b in (AUTO,CLEAR,DRAW,UNDO,COPY,PASTE,PREV,NEXT)]==['READ','CLR','DRW','UNDO','COPY','PASTE','<','>'] and not knobs_on(),"B on EDIT: the automation view, all its buttons on one side")
r=[rect(base+b*160) for b in CURVE]+[rect(INB),rect(OUTB),rect(PLAY)]
apart=lambda r:all(a[0]+a[2]<=b[0] or b[0]+b[2]<=a[0] or a[1]+a[3]<=b[1] or b[1]+b[3]<=a[1] for i,a in enumerate(r) for b in r[:i])
check(all(x[0]>=0 and x[0]+x[2]<=290 and x[2]>=45 and x[3]>=38 for x in r) and apart(r),'fourteen buttons of 38 px, none on another: '+str(r))
cols=lambda bs:[rect(b)[::2] for b in bs];BT=lambda b:base+b*160
check(cols(map(BT,(COPY,PASTE,DRAW,UNDO,CLEAR)))==cols([BT(PREV),PLAY,BT(MARK),BT(NEXT),BT(AUTO)]),'the middle and the lower row: the same five columns')
check(all(12*len(txt(b))-1+6<=rect(BT(b))[2] for b in (COPY,PASTE,DRAW,UNDO,CLEAR)) and rect(BT(AUTO))[2]>=12*5-1+5,'room around the words')
top=lambda:[rect(BT(RANGE)),rect(BT(SNAP)),rect(INB),rect(OUTB)];here=top();B();A();check(page()==1 and top()==here,'IN <CLP> OUT SNAP: where page 1 has them');A();B()
B();check(page()==2 and AUTO not in linked(),'B again with no take at the cursor: the page it came from');A();B()
A();check(page()==4 and linked()==CURVE,'A does nothing there')
u.mem_write(SEL,b'\1\0')
face=lambda:(txt(AUTO),lit(AUTO),u.mem_read(base+AUTO*160+0x8d,1)[0]);seen=[face()]
for _ in range(3):button(AUTO);seen.append(face())
check(seen[1][0]=='WRITE' and seen[1][1:]==(1,6) and seen[2][:2]==('OFF',0) and seen[3]==seen[0] and seen[0][0]=='READ' and seen[0][1:]==(1,5),'AUTO: READ cyan, WRITE red, OFF grey, one step a press: '+str(seen))
def knob(k,d):wait(300);u.mem_write(EV,struct.pack('<H10xHxxh',50,k,d));call(u,L['edit_page_notify'],V,EV)
# --- the boxes: a finger on them, as stock hands it over
PT=0x24014000;tr=rect(TL);moved=[]
stub(u,0x813a414,lambda q:moved.append(struct.unpack('<H',q.mem_read(q.reg_read(UC_ARM_REG_R1),2))[0]))
def press(x,y,after=1000):wait(after);u.mem_write(PT,struct.pack('<ii',x,y));call(u,L['edit_timeline_press'],TL,PT)
def move(x,y):wait(10);u.mem_write(PT,struct.pack('<ii',x,y));call(u,L['edit_timeline_touch'],TL,PT)
def box(k,after=1000):press(tr[0]+2+tr[2]*(2*k+1)//8,tr[1]+tr[3]-14,after)
learning=lambda:call(u,A4['auto_view_op'],6,0,0);chosen=lambda:u32(u,BOX+KNOB_AT);ident=lambda l:struct.unpack('<H',u.mem_read(BOX+192+2*l,2))[0]
KNOB_AT=(288+48*16384+36*24+31&~31)+32
put(1,4,-6000);put(1,0x63,0);cur=bytes(u.mem_read(APP+0x73e0,8));u.mem_write(TL+0x30c0,struct.pack('<qq',0,8*BAR))
box(1);a=(chosen(),learning());box(0);b=(chosen(),learning());box(0);c=(learning(),says());check((a,b,c)==((1,0),(0,0),(0,17)),'a tap on a box chooses its curve; on the Level once more: LEVEL IS FIXED '+str((a,b,c)))
box(2);a=(chosen(),learning(),says());check(a[:2]==(2,1),'a free box: LEARN at once');put(1,0xda,300);call(u,A4['auto_main'],0);check(ident(25)==0xda and not learning(),'the knob turned is learnt: FX1')
box(1);box(1);a=learning();[knob(1,400) for _ in range(4)];b=ident(13);[knob(1,-400) for _ in range(2)];c=ident(13);box(1);check((a,learning())==(1,0) and b!=0x63 and c!=b and bytes(u.mem_read(APP+0x73e0,8))==cur,'on the chosen box again: LEARN, the lower left knob steps through the parameters (%#x), the cursor stays; again: off'%b)
while ident(13)!=0x63:box(1);knob(1,-400 if ident(13)>0x63 else 400);box(1)
box(3);a=learning();box(0);check(a==1 and not learning() and chosen()==0,'another box ends LEARN')
move(tr[0]+100,tr[1]+40);move(tr[0]+200,tr[1]+60);check(bytes(u.mem_read(APP+0x73e0,8))==cur and u32(u,SEL)&0xffff==1 and not moved,'a finger that slides on from a box moves nothing')
box(0,50);box(0,50);check(page()==4,'two quick taps on a box do not open the clip view')
press(tr[0]+100,tr[1]+40);move(tr[0]+120,tr[1]+tr[3]-5);check(chosen()==0 and moved,'a finger that comes up from the timeline chooses no box');moved.clear()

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
put(1,4,-6000);wait(3000);f=paint('auto-view');x0=tr[0]+10;wd=tr[2]-15;y0=tr[1]+17;h=tr[3]-1-27-17-5
light=struct.unpack('<I',u.mem_read(0x30000000+4*22,4))[0]&0xffffff
yellow=struct.unpack('<I',u.mem_read(0x30000000+4*20,4))[0]&0xffffff
want=lambda t:next(a[1]+(b[1]-a[1])*(t-a[0])/(b[0]-a[0]) for a,b in zip(pts,pts[1:]) if a[0]<=t<b[0])
bad=[]
for x in range(2,wd-2,7):
 y=y0+int((want(x*8*BAR/wd)+60000)*h/66000)
 if not any(px(f,x0+x,y+d)==yellow for d in (-2,-1,0,1,2,3)):bad.append(x)
check(len(bad)<=1,'the Level written over the song is a line over the timeline: '+str(bad))
box(3);wait(300-clock[0]%300+310 if clock[0]//300%2 else 300-clock[0]%300);paint('auto-learn');box(3);box(0)
u.mem_write(TL+0x30d0,b'\0\0');u.mem_write(CTX,b'\0')
def look():u.mem_write(TL+0x30d0,b'\0\0');wait(100);u.mem_write(CTX,b'\0');call(u,L['edit_timeline_draw'],TL,CTX);return u.mem_read(TL+0x30d0,1)==b'\1'
look();a=look();put(1,0x63,250);b=look();c=look();check((a,b,c)==(False,True,False),'drawn again when a value changed, else not')
wait(2000);call(u,A4['auto_button']);look();check(txt(AUTO)=='WRITE' and lit(AUTO),'AUTO pressed on a controller: the button follows')
u.mem_write(V+0x4537,b'\1');box(1);a=chosen();box(0);check((a,chosen())==(1,0),'the boxes also while a take is recorded');u.mem_write(V+0x4537,b'\0')
u.mem_write(APP+0x73e0,struct.pack('<q',BAR))
def asset(i,track,start,end):
 a=APP+0xef8+i*20;call(u,0x8120202,a,patched[0x811e1aa-0x8040000])
 for k,v in ((0x164,track),(0x166,start),(0x167,end),(0x169,1),(0x16d,1),(0x16e,i)):call(u,0x812028e,a,k,v)
 nb=0x24016000+i*16;u.mem_write(nb,b'T%d.WAV\0'%i);w32(u,a+16,nb)
B();check(page() in (1,2),'B: out');B();check(page()==4,'B: in');wait(1000);asset(0,1,0,40*BAR)
u.mem_write(TL+0x30c0,struct.pack('<qq',4*BAR,8*BAR));u.mem_write(APP+0x73e0,struct.pack('<q',6*BAR))
B();CV=ST+116;at_=struct.unpack('<ii',u.mem_read(CV+16,8));check(page()==3 and at_==(4*BAR,8*BAR),'B with a take at the cursor: the clip view, zoomed and placed as the timeline was, not all of the 40 bars')
paint('clip-title');knob(3,-400);knob(3,-400);z=struct.unpack('<ii',u.mem_read(CV+16,8));check(z[1]<8*BAR and z[0]<=6*BAR<z[0]+z[1],'ZOOM: in on the cursor (%s)'%str((z[0]/BAR,z[1]/BAR)))
B();check(page() in (1,2),'B: the timeline')
B();B();check(page()==3,'round');B();B();u.mem_write(APP+0x73e0,struct.pack('<q',BAR))
# the ordinary knobs
v=get(1,4);z=u32(u,ST+68);knob(2,400);knob(2,400);t=u32(u,SEL)&0xffff;u.mem_write(SEL,b'\1\0');[knob(0,400) for _ in range(3)];check(page()==4 and t in (2,3) and u32(u,SEL)&0xffff==1 and u32(u,ST+68)!=z and get(1,4)==v,'the knobs are zoom, cursor, track and range')
at0=bytes(u.mem_read(APP+0x73e0,8));button(PREV);check(struct.unpack('<q',u.mem_read(APP+0x73e0,8))[0]==0,'<: the marker before, or the start, as on page 1');u.mem_write(APP+0x73e0,at0)
f=paint('auto-curve');check([bytes(u.mem_read(b+0x34+0x31,8)).split(b'\0')[0] for b in (INB,OUTB)]==[b'IN',b'OUT'],'IN and OUT keep their names there')
box(1)
# DRAW: stock's press and move; the ruler moves the cursor
n=lambda l:struct.unpack('<H',u.mem_read(BOX+96+2*l,2))[0]
u.mem_write(TL+0x30c0,struct.pack('<qq',0,8*BAR));press(x0+50,y0+20);check(n(13)==0 and moved,'without DRAW a finger on the timeline moves the cursor');moved.clear()
button(DRAW);press(x0+50,y0+20);[move(x0+50+5*i,y0+20+i) for i in range(1,30)];c=n(13);check(lit(DRAW) and c>25 and not moved,'DRAW: the finger writes %d points and the cursor stays'%c)
paint('auto-draw');press(x0+50,tr[1]+3);move(x0+80,y0+30);check(n(13)==c and moved,'a touch that begins in the ruler still moves the cursor')
button(UNDO);check(n(13)==0 and says()==19,'UNDO: the stroke is gone');button(UNDO);button(DRAW)
B();a=page();B();check(a==3 and page() in (1,2),'B: the clip view, B: the timeline')
B()
# CLEAR: once the chosen curve, twice at once the track's four; UNDO all of it
def lane(l,p):u.mem_write(BOX+288+l*16384,b''.join(struct.pack('<ii',*x) for x in p));u.mem_write(BOX+96+2*l,struct.pack('<H',len(p)))
def have():return [[struct.unpack('<ii',u.mem_read(BOX+288+l*16384+8*i,8)) for i in range(n(l))] for l in (1,13,25,37,2,14)]
def tap(b,ms):wait(ms);u.mem_write(EV,struct.pack('<H10xH',2,0x178+b));call(u,L['edit_page_event'],V,EV)
def rng(a,b):u.mem_write(APP+0x73f0,struct.pack('<qq',a,b))
for k,l in enumerate((1,13,25,2,14)):lane(l,[(i*960,(i*37+k)%300) for i in range(20)])
u.mem_write(SEL,b'\1\0');rng(0,0);box(1);full=have()
tap(CLEAR,1000);one=have();a=says();tap(CLEAR,1000);still=have();check(one==[full[0],[],full[2],[],full[4],full[5]] and still==one and a==18,'CLEAR: the chosen curve; slowly again: nothing more')
button(UNDO);check(have()==full,'UNDO')
tap(CLEAR,1000);tap(CLEAR,200);a=have();s1=says();check(a==[[],[],[],[],full[4],full[5]] and s1==22,'two quick taps: all four of the track, no other track')
button(UNDO);b=have();button(UNDO);c=have();button(UNDO);check((b,c,have())==(full,a,full),'UNDO: all four back; again: gone; again: back')
rng(3*960,6*960);tap(CLEAR,1000);tap(CLEAR,200);a=have();inside=lambda p:[x for x in p if 3*960<x[0]<6*960];check(all(not inside(p) and p[-1]==q[-1] and p[0]==q[0] for p,q in zip(a[:3],full)) and a[4:]==full[4:],'with IN and OUT: only between them');button(UNDO);check(have()==full,'UNDO')
rng(0,0);box(3);box(3);tap(CLEAR,1000);x=have();tap(CLEAR,200);check(x==full and have()[:3]==[[],[],[]],'twice with an empty box chosen: the others');button(UNDO);check(have()==full,'UNDO');box(0)
lane(2,[]);lane(14,[])
if page()==4:B()
while page() not in (1,2):B()
w32(u,TL+0x30d8,8);w32(u,TL+0x30dc,8);u.mem_write(TL+0x30c0,struct.pack('<qq',0,8*BAR));f=paint('marks');rh=u32(u,TL+0x30dc);y=tr[1]+tr[3]-1-2*(rh+2)+(2 if rh>4 else 1);row=lambda f,y:[px(f,x,y) for x in range(x0+1,x0+wd//2)]
a=row(f,y);dots=[i for i in range(len(a)) if a[i]==light];other=row(f,y-(rh+2));check(len(a)//5<len(dots)<len(a)//2 and light not in other,'on the ordinary timeline sparse light dots over the takes of the track that has automation, not the next: %d of %d'%(len(dots),len(a)))
print('%d checks'%H.checks)
