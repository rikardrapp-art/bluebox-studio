"""The LFO page (LFO.md, step 130): A on MAIN opens it, its buttons, knobs,
Learn, picture and project. The EDIT view is stock's, built and drawn by
firmware code. PREVIEW=<folder> writes pictures."""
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

def knob(k,d):wait(300);u.mem_write(EV,struct.pack('<H10xHxxh',50,k,d));call(u,L['edit_page_notify'],V,EV)
def drag(q,to,ty=0x6e):u.mem_write(EV,struct.pack('<H10xHxxi',ty,0xff00+q,to));call(u,L['edit_page_notify'],V,EV)
u.mem_write(0x24010000,b'\x02');call(u,0x81202b8,APP+0xe78,0x24010000);w32(u,APP+0xe78,0x814ae3c)
MS=APP+0xe78;PG=APP+0x739a;went=[]
def show(q):p=q.reg_read(UC_ARM_REG_R1);went.append(p);q.mem_write(PG,bytes([p]))
stub(u,0x8122508,show)
LB=u32(u,BOX+68);LCOPY,LPASTE,ON,SYNC,RETRIG,CLR=0,1,15,6,17,18;ALL6={LCOPY,LPASTE,ON,SYNC,RETRIG,CLR}
SEL_AT=LB+480+64
sel=lambda:u32(u,SEL_AT);learns=lambda:u32(u,SEL_AT+4)
def box(k):tr=rect(TL);wait(1000);u.mem_write(0x24014000,struct.pack('<ii',tr[0]+12+tr[2]*(2*k+1)//8-k,tr[1]+tr[3]-14));call(u,L['edit_timeline_press'],TL,0x24014000)
line=lambda i:dict(zip('seq flags shape track id depth phase seq2 period inc base min max'.split(),struct.unpack('<BBBBHHHBxifiii',u.mem_read(LB+32*i,32))))
def main(ms=5):wait(ms);return call(u,A4['auto_main'],0)
def shown():u.mem_write(EV,struct.pack('<H30x',212));call(u,L['edit_page_notify'],V,EV)
check(LB&31==0 and u32(u,LB+448)==0x4c464f34,'the LFOs have their block, and the audio core can find it')
# in and out
MAINP=8;u.mem_write(PG,bytes([MAINP]))
u.reg_write(UC_ARM_REG_SP,0x2407f000)
r=[];w32(u,LINE+24,L['edit_page_flip']|1)
flip=lambda b:call(u,L['edit_page_flip'],b)
flip(3);shown();check(page()==5 and linked()==ALL6 and not {V+0x338c,V+0x3188}&set(kids()),'the page: six buttons, IN, OUT and PLAY FROM away')
check([txt(b) for b in (ON,CLR,SYNC,RETRIG,LCOPY,LPASTE)]==['ON','CLEAR','SYNC','RETRIG','COPY','PASTE'] and sel()==0 and lit(SYNC) and lit(RETRIG) and not lit(ON),'their words; LFO 1, with the song, off')
r=[rect(base+b*160) for b in ALL6]
apart=lambda r:all(a[0]+a[2]<=b[0] or b[0]+b[2]<=a[0] or a[1]+a[3]<=b[1] or b[1]+b[3]<=a[1] for i,a in enumerate(r) for b in r[:i])
check(all(x[0]>=146 and x[0]+x[2]<=290 and x[2]>=35 and x[3]>=38 for x in r) and apart(r),'none on another: '+str(sorted(r)))
u.mem_write(PG,b'\x1d');went.clear();A();check(went==[MAINP] and page()==1,'A: MAIN again')
flip(3);u.mem_write(PG,b'\x1d');went.clear();B();check(went==[MAINP],'B: too')
flip(3);u.mem_write(PG,b'\x1d');shown();check(page()==5,'shown by A on MAIN');shown();check(page()==1 and txt(LCOPY)=='LOOP' and [txt(b) for b in (LPASTE,ON,SNAP,CLR)]==['PUNCH','MUTE',txt(SNAP),'CLR'] and txt(SNAP) in ('OFF','1/16','1/8','1/4','BAR'),'the EDIT button: the timeline, its buttons with their own words')
A();check(page()==2,'and A goes on from there');A();flip(3);shown()
# the settings
main();button(ON);check(says()==16 and not lit(ON),'ON without a target: LEARN FIRST')
box(0);check(learns(),'a tap on a free box: LEARN');put(4,0x63,-300)
said=0
for _ in range(13):said|=main()
t=bytes(u.mem_read(call(u,A4['auto_text'],0x24015000,said) and 0x24015000,40)).split(b'\0')[0];check(said and t==b'LFO 1: TRACK 5 PAN','a knob turned on any page: "%s"'%t.decode())
l=line(0);check(l['seq']==l['seq2'] and not l['seq']&1 and (l['flags']&1,l['track'],l['id'],l['depth'],l['period'],l['base'],l['min'],l['max'])==(1,4,0x63,500,3840,-300,-1000,1000),'the audio core has it: on, around -30 %, 1 bar')
call(u,L['edit_timeline_draw'],TL,EV+64);check(lit(ON) and not learns(),'the buttons follow')
put(4,0x63,100);main();check(line(0)['base']==100 and get(4,0x63)==100,'the knob turned while it runs: a new middle, and the knob keeps saying it')
v=line(0);knob(0,-400);main();a=line(0)['period'];knob(0,400);knob(0,400);main();b=line(0)['period'];check(a<3840<b or (a<b),'RATE: the note lengths (%d, %d)'%(a,b))
knob(1,4000);main();check(line(0)['depth']>500,'DEPTH');[knob(2,400) for _ in range(6)];main();check(line(0)['shape']!=0,'SHAPE');[knob(3,-400) for _ in range(6)];main();check(500<line(0)['phase']<1000,'PHASE goes round')
drag(1,0,0x16a);drag(1,-1000);drag(1,-1000);main();check(line(0)['depth']==0,'dragged on the screen');drag(1,0,0x16a);drag(1,1,0x16a);main();check(line(0)['depth']==500,'two quick taps: 50 %')
for k in (2,3,0):drag(k,0,0x16a);drag(k,1,0x16a)
main();check((line(0)['shape'],line(0)['phase'],line(0)['period'])==(0,0,3840),'and Sine, 0 degrees, 1 bar')
button(SYNC);main();l=line(0);check(txt(SYNC)=='FREE' and l['period']==0 and abs(l['inc']*48000-1)<.02,'FREE: 1 Hz (%.3f)'%(l['inc']*48000))
drag(0,0,0x16a);drag(0,-1000);drag(0,-1000);main();lo=line(0)['inc']*48000;[drag(0,v) for v in (0,1000,2000)];main();hi=line(0)['inc']*48000;check(abs(lo-.02)<.001 and abs(hi-20)<.1,'from %.3f to %.2f Hz'%(lo,hi))
drag(0,0,0x16a);drag(0,1,0x16a);button(RETRIG);main();check(line(0)['flags']==1 and not lit(RETRIG),'RETRIG off');button(RETRIG);button(SYNC);check(txt(SYNC)=='SYNC','with the song again')
button(ON);main();l=line(0);check(not l['flags']&1 and l['id']==0x63,'ON pressed: off, its settings kept');main(40);button(ON);main();check(line(0)['flags']&1 and lit(ON),'and on')
def lset(k):return bytes(u.mem_read(LB+480+16*k,16))
was4=bytes(u.mem_read(LB+480,64));u.mem_write(LB+480,struct.pack('<6B5H',1,0,1,3,0,0,0x63,700,250,4,300)+struct.pack('<6B5H',0,1,1,0,6,0,0xda,500,0,9,566));button(LCOPY);box(1);z=lset(1);button(LPASTE);a,b=lset(0),lset(1)
check(b[:1]==z[:1] and b[4]==z[4] and b[6:8]==z[6:8] and b[1:4]==a[1:4] and b[8:]==a[8:] and b!=z and not learns(),'COPY, PASTE: the other one gets the wave and keeps what it moves')
box(3);n0=learns();button(LPASTE);b=lset(3);check(b[6:8]==bytes(2) and not b[0] and b[8:]==a[8:] and learns(),'on a free one: the wave, and LEARN waits (%d)'%n0);button(LPASTE);check(learns(),'again: it still waits');box(3);u.mem_write(LB+480,was4);box(0);main()
# another target: the old one is let go first, with its knob's value as it is by then
box(0);call(u,0x8120264,APP+0xc08+4*0x30,0x63,250)
for _ in range(3):main()
box(0);box(1);main(40);main();check(sel()==1 and learns() and not lit(ON),'LFO 2, free: LEARN')
knob(0,400);knob(0,400);knob(1,400);main();l=line(1);check(l['id'] and l['track']>0,'LEARN lit: the knobs choose the track and the target themselves (track %d, 0x%x)'%(l['track']+1,l['id']));box(1);main();check(not learns() and line(1)['flags']&1,'the box again: done, and on')
was=line(1);box(1);put(7,0x11f,640);seen=[]
for _ in range(26):main();seen.append(line(1))
off=[x for x in seen if x['id']==was['id'] and x['track']==was['track'] and not x['flags']&1];check(off and seen[-1]['id']==0x11f and seen[-1]['track']==7 and seen[-1]['flags']&1 and seen[-1]['base']==640,'another target: first off where it was, then the new one')
box(2);put(2,4,-9000);[main() for _ in range(14)];l=line(2);check((l['id'],l['track'])==(4,2),'a fader: the Level')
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

class P:pass
u.mem_write(TL+0x30c0,struct.pack('<qq',0,8*BAR));w32(u,ST+108,8*BAR)
u.mem_write(LB+128,struct.pack('<ffffIIII',.3,.4,.62,.1,0,0,5,0))
f3=paint('lfo-level');box(1);check(sel()==1 and not learns(),'a box with a target: chosen, no LEARN');f2=paint('lfo-eq');box(3);box(3);paint('lfo-empty');box(0);f1=paint('lfo-pan')
drag(2,0,0x16a);drag(2,1000);drag(2,2000);paint('lfo-random');drag(2,0,0x16a);drag(2,1,0x16a);button(SYNC);box(0);wait(300-clock[0]%300+310 if clock[0]//300%2 else 300-clock[0]%300);paint('lfo-learn');box(0);button(SYNC)
col=lambda i:struct.unpack('<I',u.mem_read(0x30000000+4*i,4))[0]&0xffffff
px=lambda f,x,y:struct.unpack_from('<I',f,((239-y)*320+x)*4)[0]&0xffffff
tr=rect(TL);cy=col(5);area=[(x,y) for x in range(tr[0],tr[0]+tr[2]) for y in range(tr[1]+4,tr[1]+tr[3]-28)]
check(all(sum(px(f,*p)==cy for p in area)>200 for f in (f1,f2,f3)) and f1!=f3,'the wave is drawn in the timeline\'s place')
def look():u.mem_write(TL+0x30d0,b'\0\0');u.mem_write(CTX,b'\0');call(u,L['edit_timeline_draw'],TL,CTX);return u.mem_read(TL+0x30d0,1)==b'\1'
look();a=look();wait(90);b=look();check((a,b)==(False,True),'drawn again twelve times a second while it is on, not more')
# a touch where the timeline was, and recording
PT=0x24014000;moved=[];stub(u,0x813a414,lambda q:moved.append(1));u.mem_write(PT,struct.pack('<ii',150,150));at=bytes(u.mem_read(APP+0x73e0,8));call(u,L['edit_timeline_press'],TL,PT);call(u,L['edit_timeline_touch'],TL,PT);check(not moved and bytes(u.mem_read(APP+0x73e0,8))==at,'a finger on the wave moves nothing')
u.mem_write(V+0x4537,b'\1');box(1);v=sel();box(0);check(v==1 and sel()==0,'also while a take is recorded');u.mem_write(V+0x4537,b'\0')
# CLEAR
box(1);keep=bytes(u.mem_read(LB+480,64));was=line(1);button(CLR);seen=[]
for _ in range(14):main();seen.append(line(1))
now=bytes(u.mem_read(LB+480,64));check(was['id'] and any(x['id']==was['id'] and not x['flags']&1 for x in seen) and seen[-1]['id']==0 and now[:16]==keep[:16] and now[32:]==keep[32:] and not lit(ON),'CLEAR: off where it was first, then free; the others stay')
button(CLR);main();check(bytes(u.mem_read(LB+480,64))==keep and lit(ON),'CLEAR again: back as it was');box(0)
# the project
w32(u,0x30000088,0xc1c00000);w32(u,0x3000008c,0xc0c00000);w32(u,0x30000090,0);STR=[0x24070000]
def s(t):a=STR[0];u.mem_write(a,t+b'\0');STR[0]+=0x40;return a
el=lambda x:call(u,u32(u,u32(u,x)),x) if x else 0
def newdoc(d):
 call(u,0x81078c0,d,1,0);r=el(call(u,0x8106c92,d,call(u,0x8107b16,d,s(b'document'))));return el(call(u,0x8106c92,r,call(u,0x8107b16,d,s(b'session'))))
SETS=LB+480;keep=bytes(u.mem_read(SETS,64));e0=newdoc(0x24060000);call(u,A4['auto_save'],e0,0x24060000,count=30000000);check(call(u,0x8106ae8,e0,s(b'lfos'))!=0,'<lfos> in the project')
e1=newdoc(0x24064000);call(u,A4['auto_load'],e1,count=30000000);new=bytes(u.mem_read(SETS,64));[main(40) for _ in range(3)];check(new!=keep and all(not line(i)['flags']&1 for i in range(4)),'a project without: four that are off')
call(u,A4['auto_save'],e1,0x24064000,count=30000000);check(call(u,0x8106ae8,e1,s(b'lfos'))==0,'and none are written')
call(u,A4['auto_load'],e0,count=30000000);check(bytes(u.mem_read(SETS,64))==keep,'the saved ones come back exactly')
call(u,A4['auto_wipe']);check(bytes(u.mem_read(SETS,64))==keep,'New from a template keeps them')
for i,v in ((0x2a8,7),(0x2a9,650),(0x2aa,4),(0x2ab,2)):call(u,0x8120264,MS,i,v)
call(u,A4['auto_load'],e1,count=30000000);[main(40) for _ in range(3)];l=line(0);check((l['flags']&1,l['track'],l['id'],l['depth'],l['period'],l['shape'])==(1,6,4,650,3840,2) and call(u,0x8120234,MS,0x2a8)==0,'a project from steps 120 to 129: its volume LFO is LFO 1')
print('%d checks'%H.checks)
