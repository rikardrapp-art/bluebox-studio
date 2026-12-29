"""Automation with the clips (AUTOMATION.md, step 126): COPY, CUT, PASTE, RIPL,
MOVE, UNDO and REDO on EDIT carry the points of the track's four knobs; COPY
and PASTE of one curve in the automation view. The clip code runs on stock's
own take sets (the setting-up is test_clip.py's), the automation code beside it."""
import pathlib,random
src=pathlib.Path(__file__).with_name('test_clip.py').read_text();exec(src[:src.index("\ns=machine_with(stock)")].replace("SLOTS=40\n","SLOTS=300\n"))
A4=M['symbols']['auto4'];REDO=5;NOW=0x3001eb3c
u=machine_with(patched)
def table(c,kind):u.mem_write(0x24010000,bytes([kind]));call(u,0x81202b8,APP+0xc08+c*0x30,0x24010000);w32(u,APP+0xc08+c*0x30,0x814ae3c)
for c in range(12):table(c,1)
u.mem_write(0x24010000,b'\x06')
bank=0xc1c00000;HEAP[0]=max(HEAP[0],0xc0600000);w32(u,0x3000008c,HEAP[0]);w32(u,0x30000088,0xc1c00000)
BOX=call(u,A4['auto_boot']);w32(u,0x38800fd0,0x53434e31);w32(u,0x38800fd4,bank);w32(u,bank+53748,BOX)
check(BOX and u32(u,BOX)==0x4155544f and HEAP[0]-BOX>1100000,'made at boot, with the part for the clips (%d kB together)'%((HEAP[0]-BOX)//1024))
ST=u32(u,LINE+12)+20*160
KN=0xf8;AT_CLIP=KN+4*9   # knobs, knob_spare, move_ms, move_dir, redraw, auto_back, auto_curve, draw, stroke, auto_clip
w32(u,ST+AT_CLIP,A4['auto_clip']|1);w32(u,ST+AT_CLIP+4,A4['auto_move']|1)
LANES=BOX+288
def lane(l,pts,id=None):
 u.mem_write(LANES+l*16384,b''.join(struct.pack('<ii',*p) for p in pts));u.mem_write(BOX+96+2*l,struct.pack('<H',len(pts)))
 if id is not None:u.mem_write(BOX+192+2*l,struct.pack('<H',id))
 w=BOX+12+2*(l//12);h=struct.unpack('<H',u.mem_read(w,2))[0];u.mem_write(w,struct.pack('<H',h|1<<l%12 if pts else h&~(1<<l%12)))
n=lambda l:struct.unpack('<H',u.mem_read(BOX+96+2*l,2))[0]
ident=lambda l:struct.unpack('<H',u.mem_read(BOX+192+2*l,2))[0]
points=lambda l:[struct.unpack('<ii',u.mem_read(LANES+l*16384+8*i,8)) for i in range(n(l))]
def f(P,t):
 """What the audio core plays at t."""
 i=sum(1 for p in P if p[0]<=t)
 if i==0:return P[0][1]
 if i==len(P):return P[-1][1]
 (a,x),(b,y)=P[i-1],P[i];return x+(y-x)*(t-a)/(b-a)
near=lambda P,Q,ts,by=0,tol=3:all(abs(f(P,t+by)-f(Q,t))<=tol for t in ts)
ordered=lambda P:all(a[0]<=b[0] for a,b in zip(P,P[1:]))
def everything():return [points(l) for l in range(48)],[ident(l) for l in range(48)]
check(ident(1)==4 and ident(13)==0x63,'the knobs of a new project')

# Two tracks with a clip each and curves
rnd=random.Random(5);curve=lambda a,b,lo,hi,k=40:sorted({(rnd.randrange(a,b),rnd.randrange(lo,hi)) for _ in range(k)})
take(u,0,1,0,16*BAR,1,'A.WAV');take(u,1,2,0,16*BAR,2,'B.WAV');select(u,1)
L1=curve(100,16*BAR,-60000,6000);P1=curve(BAR,15*BAR,-1000,1000);P2=curve(0,16*BAR,-1000,1000)
lane(1,L1);lane(13,P1);lane(14,P2);lane(25,[(30*BAR,100),(31*BAR,900)],0xda);before=everything()
IN,OUT_=4*BAR+17,6*BAR+100;T=OUT_-IN
transport(u,0,IN,OUT_);check(press(u,COPY)==1 and everything()==before,'COPY changes nothing')
transport(u,24*BAR,IN,OUT_);check(press(u,PASTE)==1,'PASTE');X=points(1)
check(near(X,L1,range(IN,OUT_-1,37),24*BAR-IN) and near(X,L1,range(0,24*BAR-1,97)) and near(X,L1,range(24*BAR+T,40*BAR,97)) and ordered(X),'the Level goes with it to bar 25; before and after as it was')
check(near(points(13),P1,range(IN,OUT_-1,37),24*BAR-IN) and points(14)==P2 and points(25)==before[0][25],'the Pan too; another track, and a knob with nothing in the range, not')
after=everything();check(press(u,UNDO)==1 and everything()==before,'UNDO: the points exactly as they were');check(press(u,REDO)==1 and everything()==after,'REDO');check(press(u,UNDO)==1 and everything()==before,'UNDO again')

# To another track: its own knob for the parameter, or a free one
lane(25,[(5*BAR,100),(5*BAR+400,900)],0xda);before=everything()
transport(u,0,IN,OUT_);press(u,COPY);select(u,3);transport(u,8*BAR,0,0);check(press(u,PASTE)==1 and ident(27)==0xda and near(points(27),before[0][25],range(IN,OUT_-1,37),8*BAR-IN) and near(points(3),L1,range(IN,OUT_-1,37),8*BAR-IN),'on track 4: the Level, the Pan, and FX1 on a free knob')
check(f(points(3),8*BAR-5)==f(points(3),8*BAR+T+5)==call(u,0x8120234,APP+0xc08+3*0x30,4),'a track without automation keeps its Level before and after');check(press(u,UNDO)==1 and everything()==before,'UNDO takes the knob back too');select(u,1)

# CUT: with and without RIPL
transport(u,0,IN,OUT_);check(press(u,CUT)==1,'CUT');X=points(1)
check(near(X,L1,[*range(0,IN-1,97),*range(OUT_+1,20*BAR,97)]) and not [p for p in X if IN<p[0]<OUT_] and ordered(X),'CUT: a straight line over the hole, the rest as it was')
transport(u,9*BAR,0,0);check(press(u,PASTE)==1 and near(points(1),L1,range(IN,OUT_-1,37),9*BAR-IN),'CUT and PASTE: moved');press(u,UNDO);press(u,UNDO);check(everything()==before,'two UNDO: as before')
ALL,RIPL=u.store+124,u.store+132
w32(u,RIPL,1);transport(u,0,IN,OUT_);check(press(u,CUT)==1,'RIPL');X=points(1)
check(near(X,L1,range(0,IN-1,97)) and near(X,L1,range(OUT_,18*BAR,97),-T) and ordered(X) and near(points(13),P1,range(OUT_,18*BAR,97),-T),'RIPL CUT: what comes after moves up with its clips')
check(press(u,UNDO)==1 and everything()==before,'UNDO');transport(u,10*BAR+7,IN,OUT_);press(u,COPY);check(press(u,PASTE)==1,'RIPL PASTE');X=points(1);A=10*BAR+7
check(near(X,L1,range(0,A-1,97)) and near(X,L1,range(IN,OUT_-1,37),A-IN) and near(X,L1,range(A+1,18*BAR,97),T) and ordered(X),'RIPL PASTE: room is made, the copied curve in it, the rest later')
check(press(u,UNDO)==1 and everything()==before,'UNDO')
w32(u,ALL,1);transport(u,0,IN,OUT_);press(u,CUT);check(near(points(14),P2,range(OUT_,18*BAR,97),-T) and near(points(1),L1,range(OUT_,18*BAR,97),-T),'ALL: every track');transport(u,OUT_,0,0);press(u,PASTE);check(near(points(14),P2,range(IN,OUT_-1,37),OUT_-IN) and near(points(1),L1,range(IN,OUT_-1,37),OUT_-IN),'pasted on the tracks it came from');press(u,UNDO);press(u,UNDO);check(everything()==before,'UNDO');w32(u,ALL,0);w32(u,RIPL,0)
transport(u,5*BAR,0,0);check(press(u,4)==1 and everything()==before,'SPLIT leaves it alone');press(u,UNDO)

# MOVE in the clip view: past other automation, which stays
V=HEAP[0];HEAP[0]+=256;u.mem_write(V,bytes(256));w32(u,NOW,10000)
take(u,2,5,2*BAR,4*BAR,3,'C.WAV');select(u,5);C=[(2*BAR+200,-3000),(3*BAR,2000),(4*BAR-300,-500)];D=[(6*BAR,-20000),(7*BAR,-10000)]
lane(5,C+D);lane(17,[(9*BAR,300)]);before=everything()
def op(o,d=0,ms=100):
 if o==0:w32(u,V+20,0)
 w32(u,NOW,u32(u,NOW)+ms);r=call(u,L['clip_view_op'],V,o,d&0xffffffff,count=6000000);return r-(1<<32) if r>>31 else r
OPEN,KNOB=0,6
def start(i):return get(u,i,0x166)
op(OPEN,3*BAR);w32(u,V+8,1);check(all(op(KNOB,1)==1 for _ in range(3)),'MOVE');i=u32(u,V);by=start(i)-2*BAR
check(by==3*BAR and near(points(5),C,range(2*BAR+200,4*BAR-300,53),by) and near(points(5),D,range(7*BAR,9*BAR,97)) and points(17)==before[0][17],'three bars later: its curve with it, another knob with nothing in it not')
[op(KNOB,1) for _ in range(4)];Y=points(5);check(start(i)==9*BAR and near(Y,C,range(2*BAR+200,4*BAR-300,53),7*BAR) and near(Y,D,range(6*BAR,7*BAR,53)) and ordered(Y),'on past the other curve at bar 7: that one stands as it was')
[op(KNOB,-1) for _ in range(7)];check(start(i)==2*BAR and everything()==before,'turned back: everything as before')
[op(KNOB,1) for _ in range(7)];w32(u,NOW,u32(u,NOW)+3000);op(KNOB,1);check(near(points(5),C,range(2*BAR+200,4*BAR-300,53),8*BAR),'a new turn goes on from there')
press(u,UNDO);check(points(5)==Y,'UNDO: that turn');press(u,UNDO);check(everything()==before,'UNDO: the first')

# many edits: the oldest go, no point astray
for k in range(60):
 for l in range(4):lane(l*12+7,curve(0,30*BAR,-900,900,300),(4,0x63,0xda,0xdb)[l])
 if not k:take(u,3,7,0,30*BAR,4,'D.WAV');select(u,7)
 before=everything();transport(u,(40+k)*BAR+50,(k%9)*BAR,(k%9+3)*BAR);press(u,COPY);check(press(u,PASTE)==1 and points(7)!=before[0][7],'edit %d'%k)
 if k%7==0 or k>50:check(press(u,UNDO)==1 and everything()==before,'edit %d of 1200 points: UNDO'%k)
lane(7,[(i*12,i%7*100) for i in range(2047)]);before=everything();transport(u,0,0,2*BAR);press(u,COPY);transport(u,2*BAR+5,0,0);press(u,PASTE);check(n(7)<=2048 and ordered(points(7)),'a full lane: %d points, no more'%n(7));press(u,UNDO);check(everything()==before,'UNDO')

# One curve, in the automation view
VO=A4['auto_view_op'];AC,AP,UN,PICK=9,10,7,8;vop=lambda o,k=0,d=0:call(u,VO,o,k,d&0xffffffff)
select(u,1);lane(37,[],0x11b);transport(u,0,0,0);vop(PICK,1);check(vop(AC)==10,'COPY without IN and OUT: NO RANGE');transport(u,0,IN,OUT_);check(vop(AC)==8,'COPY');before=everything()
transport(u,20*BAR,0,0);check(vop(AP)==9 and near(points(13),P1,range(IN,OUT_-1,37),20*BAR-IN) and points(1)==before[0][1],'PASTE at the cursor, that knob alone');check(vop(UN)==5 and everything()==before,'UNDO in the view')
cur=lambda:struct.unpack('<q',u.mem_read(APP+0x73e0,8))[0]
transport(u,20*BAR,0,0);one=[vop(AP),vop(AP)];D_=OUT_-IN;here=20*BAR-IN;check(one==[9,9] and near(points(13),P1,range(IN,OUT_-1,37),here) and near(points(13),P1,range(IN,OUT_-1,37),here+D_) and cur()==20*BAR+2*D_,'PASTE twice: one after the other, the cursor at the end')
two=points(13);vop(UN);less=points(13);c=cur();vop(AP);check(less!=two and points(13)==two and (c,cur())==(20*BAR+D_,20*BAR+2*D_),'UNDO, PASTE: the second again, the cursor with it');vop(UN);vop(UN);check(points(13)==two and cur()==20*BAR+2*D_,'UNDO twice: there again');transport(u,3*BAR,0,0);vop(UN);check(points(13)==less and cur()==3*BAR,'moved since: the cursor stays')
lane(13,before[0][13],before[1][13]);u.mem_write(APP+0x7408,b'\1');transport(u,20*BAR,0,0);one=[vop(AP),vop(AP)];check(points(13)==two and cur()==20*BAR,'while the song plays the cursor stays, the copies still go in a row');u.mem_write(APP+0x7408,b'\0');lane(13,before[0][13],before[1][13])
vop(PICK,0);transport(u,20*BAR,0,0);check(vop(AP)==9 and all(abs(f(points(1),t+20*BAR-IN)-(-60000+(f(P1,t)+1000)*33))<=80 for t in range(IN,OUT_-1,37)),'PASTE on another parameter: the same shape over its range');vop(UN)
transport(u,0,IN,OUT_);press(u,COPY);call(u,A4['auto_wipe']);transport(u,0,0,0);check(vop(AP)==1,'a new project: nothing to paste')
print('%d checks'%H.checks)
