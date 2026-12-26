"""The EDIT page (EDIT_PAGE.md, MARKERS.md): IN / OUT, <CLP>, ALL, PUNCH, LOOP,
the markers, the knobs (zoom, cursor, IN, OUT) and SNAP. The stock EDIT view is built, laid out, refreshed and drawn by
firmware code, and the stock transport writer 0x08125440 runs; substituted:
arena allocation, clip-name lookup (no SD), the M7 mailbox, UI notifications,
the hardware fill (DMA2D) and the transport set's type method. Writes
tests/edit-page-preview.png.
"""
from firmware_harness import *
import firmware_harness as H
from PIL import Image
L=M['symbols']['edit4']
LINE=0x38800ee0;APP=0x300173d0;SET=APP+0xe48;V=0xc0300000;EV=0x24011000
COL=[0x3188,0x338c,0x3590];CUR=APP+0x73e0;IN=APP+0x73f0;OUT=APP+0x73f8
BAR=3840;BEAT=960;MARK_IDS=(0x17e,0x17f,0x181,0x189)
def bl_target(image,a):
 h1,h2=struct.unpack('<HH',image[a-0x8040000:a-0x8040000+4])
 s=(h1>>10)&1;j1=(h2>>13)&1;j2=(h2>>11)&1
 off=(s<<24)|((1-(j1^s))<<23)|((1-(j2^s))<<22)|((h1&0x3ff)<<12)|((h2&0x7ff)<<1)
 return a+4+(off-(1<<25) if s else off)
sent=[]
def view(image,build):
 u=machine(image);heap=[0xc0010000]
 u.mem_write(0x30000000,bytes(image[0x814d230-0x8040000:0x814d230-0x8040000+0x1000])) # M4 .data: palette, font
 def alloc(u):
  a=heap[0];heap[0]=(a+u.reg_read(UC_ARM_REG_R0)+15)&~15;u.reg_write(UC_ARM_REG_R0,a)
 stub(u,0x8103128,alloc);call(u,0x8134cb8,0);call(u,0x8120abc)
 stub(u,0x8121f4c,lambda u:u.reg_write(UC_ARM_REG_R0,0))
 u.mem_write(0x24010000,b'\x08');call(u,0x81202b8,SET,0x24010000)
 w32(u,SET,0x080dfe20);w32(u,0x080dfe20,0x80dfe01);stub(u,0x80dfe00,lambda u:u.reg_write(UC_ARM_REG_R0,8))
 stub(u,0x8108784,lambda q:sent.append((q.reg_read(UC_ARM_REG_R2),q.reg_read(UC_ARM_REG_R3))))
 stub(u,0x813c384,lambda q:None);stub(u,0x8122458,lambda q:q.mem_write(q.reg_read(UC_ARM_REG_R1),b'\0'))   # the project name
 call(u,build,V);u.mem_write(V+4,struct.pack('<4i',0,20,290,220))
 u.mem_write(EV,struct.pack('<H30x',212));call(u,u32(u,u32(u,V)+52),V,EV)
 return u
def rect(u,a):return struct.unpack('<4i',u.mem_read(a+4,16))
def txt(u,a):return bytes(u.mem_read(a+0x31,32)).split(b'\0')[0].decode()
check([bl_target(stock,a) for a in (0x8134a98,0x8130f20)]==[0x8130bbc,0x8130e24] and [bl_target(patched,a) for a in (0x8134a98,0x8130f20)]==[L['edit_page_build'],L['edit_page_layout']],'EDIT view build and layout calls go through the page')
check(struct.unpack('<II',stock[0x814b9fc-0x8040000:0x814ba04-0x8040000])==(0x813041d,0x8130ed9) and struct.unpack('<II',patched[0x814b9fc-0x8040000:0x814ba04-0x8040000])==(L['edit_page_event']|1,L['edit_page_notify']|1),'EDIT view vtable: button, knob and refresh methods go through the page')
s=view(stock,0x8130bbc);u=view(patched,L['edit_page_build'])
base=u32(u,LINE+12);B=[base+i*160 for i in range(5)]  # LOOP PUNCH < MARK >
RNG=base+5*160;ALL=base+12*160;ST=base+20*160;AU=base+16*160            # |-|; ALL; struct edit_state
kids=[];c=u32(u,V+28)
while c:kids.append(c);c=u32(u,c+36)
check(base and all(b in kids for b in B) and [txt(u,b+0x34) for b in B]==['LOOP','PUNCH','<','M','>'] and [u32(u,b+0x14) for b in B]==[0x178,0x179,0x17a,0x17b,0x17c],'five buttons: children of the EDIT view, events 0x178..0x17c')
t0=rect(s,V+COL[0]+0x34);bottom=rect(s,V+COL[0]+0x164)[1]
STARTB=V+COL[0]+0xc4;INB=V+COL[1]+0xc4;OUTB=V+COL[2]+0xc4;SN=base+6*160
E=[base+i*160 for i in range(7,12)]   # COPY CUT PASTE UNDO SPLIT
UN=E[3];RE=base+13*160;RI=base+14*160;TOP=[INB,RNG,OUTB,SN]
PAGE1=[TOP,[B[1],B[0],UN,RE],[B[2],STARTB,B[3],B[4],AU]];PAGE2=[TOP,[ALL,RI,UN,RE],[E[4],E[0],E[1],E[2]]]
W1=[['IN','<CLP>','OUT','BAR'],['PUNCH','LOOP','UNDO','REDO'],['<','S','M','>','READ']];W2=[W1[0],['ALL','RIPL','UNDO','REDO'],['SPLIT','COPY','CUT','PASTE']]
def look(rows,words,n):
 r=[[rect(u,b) for b in row] for row in rows]
 check([[txt(u,b+0x34) for b in row] for row in rows]==words,'page %d: %s'%(n,words))
 check(all(len({(x[1],x[3]) for x in q})==1 for q in r) and all(q[0][0]==0 and q[-1][0]+q[-1][2]==290 and all(a[0]+a[2]+1==b[0] for a,b in zip(q,q[1:])) for q in (r[0],r[2])),'page %d: rows over the whole width, 1 px between: %s'%(n,r))
 check(all(x[3]>=38 and x[2]>=53 and x[2]>=12*len(txt(u,b+0x34))+2 for row,q in zip(rows,r) for b,x in zip(row,q)),'page %d: every button at least 53 x 38 px (12 x 8.5 mm) and wider than its word'%n)
 return r
R=look(PAGE1,W1,1);undo1=rect(u,UN)
tlr=rect(u,V+0x98);ys=sorted((r[0][1],r[0][3]) for r in R)
check(ys[0][0]==bottom and all(a[0]+a[1]+1==b[0] for a,b in zip(ys,ys[1:])) and ys[2][0]+ys[2][1]<=tlr[1]<=ys[2][0]+ys[2][1]+2 and tlr[1]+tlr[3]==sum(rect(s,V+0x98)[1::2]) and tlr[3]==rect(s,V+0x98)[3]+27,'three rows from the bottom to the timeline, which is 27 px higher than stock: '+str((ys,tlr)))
def children(q,g):
 out=[];c=u32(q,g+28)
 while c:out.append(c);c=u32(q,c+36)
 return out
check(all(V+c+o in children(s,V+c) and V+c+o not in children(u,V+c) for c in COL for o in (0x34,0x8c,0x164)),'stock titles and Enable buttons unlinked: not drawn, not touched (PUNCH sets both)')
def get(id):return call(u,0x8120234,SET,id)
quick=0
def button(id):
 if id in (0x170,0x171,0x172,0x17d) and not quick and 'clock' in globals() and not globals().get('n1'):clock[0]+=1000;w32(u,NOW,clock[0])
 u.mem_write(EV,struct.pack('<H10xIi',2,id,0)+bytes(16));return call(u,L['edit_page_event'],V,EV)
lit=lambda b:u.mem_read(b+0x96,1)[0]
check(get(0x17d)==0 and not lit(B[0]),'Loop Off by default, LOOP not lit')
u.mem_write(APP+0x73a1,b'\0');button(0x178)
check(get(0x17d)==1 and lit(B[0]) and u.mem_read(APP+0x73a1,1)==b'\1','LOOP tap: Loop On, lit, project marked changed')
sent.clear();button(0x179)
check(u.mem_read(APP+0x7401,2)==b'\1\1' and lit(B[1]) and (0x187,1) in sent and (0x188,1) in sent,'PUNCH tap: both stock punch enables on, sent to the M7, lit')
button(0x179);check(u.mem_read(APP+0x7401,2)==b'\0\0' and not lit(B[1]),'PUNCH tap again: both off')
u.mem_write(APP+0x7402,b'\1');u.mem_write(EV,struct.pack('<H30x',107));call(u,L['edit_page_notify'],V,EV)
check(lit(B[1]),'PUNCH lit when either stock enable is on (old projects)')
u.mem_write(APP+0x7402,b'\0')
u.mem_write(V+0x4537,b'\1');button(0x178);busy=(get(0x17d),lit(B[0]));button(0x179);busy+=(u.mem_read(APP+0x7401,2),);button(0x178);u.mem_write(V+0x4537,b'\0')
check(busy==(0,0,b'\0\0') and get(0x17d)==1,'recording (stock locks the page): LOOP still turns off and on, PUNCH stays locked (reported on the box: the loop could not be left)')
# touch: stock finds the button under a point (slot 10, 0x0813a25e) through
# the child list's other direction than drawing: no hidden button may be there
def hit(q,x,y):
 q.mem_write(0x24017000,struct.pack('<iii',x,y,0));call(q,0x813a25e,V,0x24017000,0x24017008);return u32(q,0x24017008)
hit_=hit
def touches(q,buttons):
 bad=[]
 for b in buttons:
  x,y,w,h=rect(q,b)
  for px,py in ((x+w//2,y+h//2),(x+2,y+2),(x+w-3,y+2),(x+2,y+h-3),(x+w-3,y+h-3)):
   if hit_(q,px,py)!=b:bad.append((txt(q,b+0x34),px,py,hex(hit_(q,px,py))))
 return bad
def hidden(page):return [b for b in [base+i*160 for i in range(16)]+[V+COL[0]] if b in children(u,V) and b not in sum(page,[]) and not (b==V+COL[0] and page is PAGE1)]
t1=touches(u,sum(PAGE1,[]));h1=hidden(PAGE1);call(u,L['edit_page_flip'],0);R2=look(PAGE2,W2,2);t2=touches(u,sum(PAGE2,[]));h2=hidden(PAGE2)
check(R2[0]==R[0] and rect(u,UN)==undo1,'the top row and UNDO at the same place on both')
call(u,L['edit_page_flip'],0);t3=touches(u,sum(PAGE1,[]));check(not t1 and not t2 and not t3 and not h1 and not h2,'a touch anywhere on a button reaches that button, page 1, 2 and 1 again, nothing hidden under them: '+str((t1,t2,t3,h1,h2)))
# markers
def marks():
 out=[]
 for k in MARK_IDS:
  v=get(k);out+=[f-1 for f in (v&0x7fff,(v>>15)&0x7fff) if f]
 return sorted(out)
def at(t):u.mem_write(CUR,struct.pack('<q',t))
check(marks()==[] and all(i in [x for x,_ in kind] for i in MARK_IDS) if (kind:=[struct.unpack('<H2xi',u.mem_read(u32(u,SET+4)+8*i,8)) for i in range(struct.unpack('<H',u.mem_read(SET+10,2))[0])]) else False,'marker settings in the transport set, none set')
at(16*BAR+2*BEAT+400);u.mem_write(APP+0x73a1,b'\0');button(0x17b)
check(marks()==[17*4] and u.mem_read(APP+0x73a1,1)==b'\1','MARK sets a marker on the nearest bar (17:3 -> 18:1), project changed')
at(16*BAR+BEAT);button(0x17b);check(marks()==[16*4,17*4],'MARK elsewhere adds one (17:2 -> 17:1)')
at(17*BAR-300);button(0x17b);check(marks()==[16*4],'MARK on a marker (nearest bar) removes it')
for b in (1,2,3,5,6,7,8,9):at(b*BAR);button(0x17b)
check(len(marks())==8 and 36 not in marks(),'at most 8 markers: '+str(marks()))
at(3*BAR+10);button(0x17b);at(9*BAR);button(0x17b);check(len(marks())==8 and 36 in marks() and 12 not in marks(),'with 8, removing one makes room')
M_=lambda: struct.unpack('<q',u.mem_read(CUR,8))[0]
# stopped: the cursor moves at once (markers at bars 2,3,6,7,8,9,10,17)
sent.clear();at(3*BAR+5);button(0x17c);check(M_()==5*BAR and (0x182,5*BAR) in sent,'stopped: > moves the cursor to the next marker now, sent to the M7')
button(0x17a);check(M_()==2*BAR,'stopped: < goes to the marker before')
at(BAR//2);button(0x17a);check(M_()==0,'< before every marker goes to the start')
at(16*BAR+1);button(0x17c);check(M_()==16*BAR+1,'> after the last marker does nothing')
u.mem_write(APP+0x73e8,struct.pack('<q',3*BAR+BEAT));at(2*BAR+5);button(0x17c);a=M_();u.mem_write(APP+0x7400,b'\1')
at(2*BAR+5);button(0x17c);b=M_();button(0x17c);c=M_();button(0x17a);d=M_();u.mem_write(APP+0x7400,b'\0')
check((a,b,c,d)==(5*BAR,3*BAR+BEAT,5*BAR,3*BAR+BEAT),'< and > stop at START too, while it is on')
# playing: a request for the M7, done at the next bar line
ENG=0x24070000;w32(u,0x3000a894,ENG);u.mem_write(APP+0x7408,b'\1')
def req():return struct.unpack('<II',u.mem_read(LINE+16,8))
u.mem_write(ENG+0x78b0,struct.pack('<q',3*BAR+2*BEAT));at(0);sent.clear();button(0x17c)
check(req()==(5+1,3) and M_()==0 and not sent,'playing in bar 4: > asks the M7 for bar 6 when bar 4 ends; no cursor move now')
button(0x17a);check(req()==(2+1,3),'playing in bar 4: < asks for the marker before bar 4 (bar 3)')
u.mem_write(ENG+0x78b0,struct.pack('<q',1*BAR+BEAT));button(0x17a);check(req()==(0+1,1),'playing in bar 2, no marker before: < asks for the start')
u.mem_write(APP+0x7408,b'\0')
# knobs (both pages): 0 zoom, 1 cursor, 2 IN, 3 OUT, in SNAP steps from where the point is
NOW=0x3001eb3c;clock=[0]
def knob(k,delta,ms=300):
 clock[0]+=ms;w32(u,NOW,clock[0]);a=MODEL(k)
 u.mem_write(EV,struct.pack('<H10xIh14x',50,k,delta));call(u,L['edit_page_notify'],V,EV)
 value,count=struct.unpack('<ii',u.mem_read(a+12,8));turned[a]=turned.get(a,0)+value-count//2
# the stock model is put back to its middle for every event; model() adds up the steps
turned={}
def MODEL(k):return V+(88 if k==2 else 120 if k==3 else 56)
def model(k):return turned.get(MODEL(k),0)
def pin():return struct.unpack('<q',u.mem_read(IN,8))[0]
def pout():return struct.unpack('<q',u.mem_read(OUT,8))[0]
def steps_of(k,deltas,ms=300):
 out=[]
 for d in deltas:
  m=model(k);knob(k,d,ms);out.append(model(k)-m)
 return out
DELTAS=(400,400,400,400,100,100,-400,-400,-400)
# knob 1: the cursor by SNAP steps from where it is
at(4*BAR+BEAT);moves=[]
for d in DELTAS:
 a=M_();m=model(1);knob(1,d);moves.append((model(1)-m,M_()-a))
check(moves[1]==(2,2*BAR-BEAT) and all(mv==n*BAR for n,mv in moves[2:]) and M_()%BAR==0,'knob 1, slow turn, SNAP Bar: the cursor to the bar line, then a bar per step: '+str(moves))
# fast turns: more SNAP steps per click, the same at every zoom
TLG=V+0x98
def fast_run(span_bars,clicks=6):
 u.mem_write(TLG+0x30c0,struct.pack('<qq',0,span_bars*BAR))
 at(100*BAR);knob(1,400,ms=1000)   # slow first click
 a=M_();m=model(1)
 for _ in range(clicks):knob(1,400,ms=1)
 return (M_()-a)/BAR/(model(1)-m)
wide=fast_run(64);narrow=fast_run(16)
check(1<wide<=8 and wide==narrow,'fast turn: up to 8 bars per step with SNAP Bar, the same zoomed in or out (%.1f on average)'%wide)
at(4*BAR)
knob(1,400,ms=1000);a=M_();m=model(1);knob(1,400,ms=1000)
check(M_()-a==(model(1)-m)*BAR,'after a pause, one bar per step again')
# knob 3: the cursor hops to the next / previous point (start, IN, OUT,
# markers, edges that show on the selected track), one per click
u.mem_write(APP+0x7398,b'\0\0');u.mem_write(IN,struct.pack('<qq',4*BAR+BEAT,6*BAR))
mk=sorted(m_*BEAT for m_ in marks());pts=sorted(set([0,4*BAR+BEAT,6*BAR]+mk))
at(0);seen=[]
for _ in range(4*len(pts)):
 m=model(3);knob(3,100,ms=1000)
 if model(3)-m==1:seen.append(M_())
 elif model(3)!=m:break
check(len(seen)>=3 and seen==[x for x in pts if 0<x<=seen[-1]],'knob 3 forward: start, IN, OUT and markers in order, nothing skipped: '+str([x/BAR for x in seen]))
at(5*BAR);m=model(3)
for _ in range(8):
 if model(3)!=m:break
 knob(3,-100,ms=1000)
check(model(3)-m==-1 and M_()==max(x for x in pts if x<5*BAR),'knob 3 back one click: the point before (%s bars)'%(M_()/BAR))
# knob 2: the track (stock selection), one per step
TSEL=APP+0x7398;u.mem_write(TSEL,struct.pack('<H',0));tr=[]
for d in (400,400,400,-400)+(-400,)*6:m=model(2);knob(2,d);tr.append((model(2)-m,struct.unpack('<H',u.mem_read(TSEL,2))[0]))
check(any(n for n,_ in tr) and all(0<=t<12 for _,t in tr) and tr[-1][1]==0 and max(t for _,t in tr)==sum(n for n,_ in tr[:3]),'knob 2 selects the track, one per step, 1..12: '+str(tr))
# reported on hardware: the knob stopped short of track 1 (and 12) when the
# track had been chosen elsewhere, and the cursor went one way only after a zoom
for a in (56,88,120):
 n=struct.unpack('<i',u.mem_read(V+a+16,4))[0];check(n>=8,'stock knob model +%d has room around its middle (%d steps)'%(a,n))
def reach(d):
 for _ in range(40):knob(2,d)
 return struct.unpack('<H',u.mem_read(TSEL,2))[0]
for start in (0,5,11):
 for end in (0,0x7fffffff):
  u.mem_write(TSEL,struct.pack('<H',start));u.mem_write(V+88,struct.pack('<q',0));u.mem_write(V+88+12,bytes(4))
  r=(reach(-400),reach(400)) if end else (reach(400),reach(-400))
  check(sorted(r)==[0,11],'track chosen elsewhere (%d): the knob reaches track 1 and 12 from there'%(start+1))
u.mem_write(TSEL,b'\0\0')
stub(u,0x81305cc,lambda q:None)
for z in (-400,400):
 for _ in range(12):knob(0,z)
 at(50*BAR);knob(1,-400);knob(1,-400);left=M_();at(50*BAR);knob(1,400);knob(1,400);right=M_()
 check(left<50*BAR<right,'after zooming all the way %s the cursor knob goes both ways'%('out' if z<0 else 'in'))
for _ in range(12):knob(0,-400)
at(5*BAR);u.mem_write(APP+0x73e8,struct.pack('<q',9*BAR));m=model(1);knob(1,400)
check(M_()==5*BAR+(model(1)-m)*BAR and struct.unpack('<q',u.mem_read(APP+0x73e8,8))[0]==9*BAR,'knob 1 moves the cursor by SNAP steps, PLAY FROM untouched')
refresh=[];stub(u,0x81305cc,lambda q:refresh.append(1))
def zoom():return u32(u,ST+68)
def levels(bars):
 at(0);w32(u,ST+68,0);w32(u,ST+108,bars*BAR);out=[0]
 for d in (400,)*12+(-400,)*12:
  knob(0,d)
  if zoom()!=out[-1]:out.append(zoom())
 return out
check(levels(30)==[0,3,4,5,4,3,0] and levels(200)==[0,1,2,3,4,5,4,3,2,1,0] and levels(3)==[0,5,0],'zoom: the whole song, then only narrower views (3 bars: ALL is 8, then 4; 30 bars: ALL, 16, 8, 4 and back; 64 and 32 would show more than the song)')
w32(u,ST+108,200*BAR)
z=[]
for d in (400,)*12+(-400,)*2:knob(0,d);z.append(zoom())
check(z[0]>=1 and max(z)==5 and z==sorted(z[:12])+z[12:] and z[-1]<5 and refresh,'knob 0 zooms: levels 1..5 (64..4 bars), back out; the page is built again: '+str(z))
rng=[];stub(u,0x812fcf4,lambda q:rng.append(struct.unpack('<qq',q.mem_read(q.reg_read(UC_ARM_REG_R1),8)+q.mem_read(q.reg_read(UC_ARM_REG_R2),8))))
u.mem_write(0x24015000,struct.pack('<qq',0,30*BAR))
at(0);w32(u,ST+68,0);call(u,L['edit_timeline_range'],TL0:=V+0x98,0x24015000,0x24015008)
w32(u,ST+68,4);at(21*BAR+BEAT);call(u,L['edit_timeline_range'],TL0,0x24015000,0x24015008)
w32(u,ST+68,5);at(BAR);call(u,L['edit_timeline_range'],TL0,0x24015000,0x24015008)
check(rng==[(0,8*BAR),(19*BAR,8*BAR),(0,4*BAR)],'timeline range: zoom 0 in an empty project 8 bars (stock 30); 8 bars from 2 bars before the cursor (from a bar line); never before the start: '+str([(a//BAR,b//BAR) for a,b in rng]))
w32(u,ST+68,0)
# a project with 6 tracks: the knob stops at track 6
w32(u,V+0x98+0x30d8,6);u.mem_write(TSEL,b'\0\0')
check(reach(400)==5 and reach(-400)==0,'6 tracks: the track knob stays on 1..6')
w32(u,V+0x98+0x30d8,0)
# timeline: touch on a row selects the track; the stock touch still moves the cursor
TL=V+0x98
check(struct.unpack('<II',patched[0x814b950-0x8040000:0x814b954-0x8040000]+patched[0x814b960-0x8040000:0x814b964-0x8040000])==(L['edit_timeline_draw']|1,L['edit_timeline_touch']|1) and struct.unpack('<I',stock[0x814b950-0x8040000:0x814b954-0x8040000])[0]==0x812f721,'timeline draw and touch go through the overlay')
u.mem_write(TL+0x30d8,struct.pack('<i',12))   # the stock refresh sets the track count (no tracks here)
tr=rect(u,TL);rows,rowh=struct.unpack('<ii',u.mem_read(TL+0x30d8,8));top=tr[1]+tr[3]-1
SEL=APP+0x7398;u.mem_write(SEL,struct.pack('<H',0))
check(rowh==4 and rows*(rowh+2)<=tr[3],'stock rows: %d px each, %d px apart (too thin to aim at; selection follows the stock selected track)'%(rowh,rowh+2))
posted=[];stub(u,0x813a414,lambda q:posted.append(struct.unpack('<H10xi',q.mem_read(q.reg_read(UC_ARM_REG_R1),16))))
PT=0x24014000
def touch(x,y):u.mem_write(PT,struct.pack('<ii',x,y));call(u,L['edit_timeline_touch'],TL,PT)
row=min(2,rows-1);y=top-(row+1)*(rowh+2)+rowh//2
u.mem_write(TL+0x30d0,b'\0\0');touch(tr[0]+60,y)
check(struct.unpack('<H',u.mem_read(SEL,2))[0]==row and u.mem_read(TL+0x30d0,2)==b'\1\1' and posted and posted[-1][0]==0x176,'touch on row %d: stock selected track %d (0x08121c90), timeline redrawn, stock cursor event 0x176 still sent'%(row,row+1))
touch(tr[0]+60,top);check(struct.unpack('<H',u.mem_read(SEL,2))[0]==row,'touch above the rows keeps the selection')
u.mem_write(TL+0x30d0,b'\0\0');u.mem_write(EV,struct.pack('<H30x',0x63));call(u,L['edit_page_notify'],V,EV)
check(u.mem_read(TL+0x30d0,2)==b'\1\1','a track selected elsewhere (notification 0x63) redraws the timeline')
check(u32(u,LINE+24)==L['edit_page_flip']|1,'A and B hook left for pc_m4 (LOOP_LINE spare[0])')
def page():return u32(u,ST)
names=[]
for i in range(5):names.append(txt(u,SN+0x34));button(0x17e)
check(names==['BAR','OFF','1/16','1/8','1/4'] and get(0x180)==4,'SNAP (step 60: Off, 1/16, 1/8, 1/4, Bar, shortest first) steps from Bar round to Off, then coarser (project setting 0x180): '+str(names))
def turn(k,d):knob(k,d)
call(u,0x8120264,SET,0x180,1);at(3*BAR)
for d in DELTAS[:6]:turn(1,d)
v=M_()
check(v!=3*BAR and (v-3*BAR)%240==0 and abs(v-3*BAR)<BAR,'SNAP 1/16: the cursor steps sixteenths (%d ticks moved)'%(v-3*BAR))
call(u,0x8120264,SET,0x180,0);at(3*BAR+7);turn(1,800)
v=M_()
check(v>3*BAR+7 and (v-3*BAR-7)%15==0,'SNAP Off: fine steps of 1/64 note, off the grid')
call(u,0x8120264,SET,0x180,2)
call(u,0x8120264,SET,0x17d,1);u.mem_write(IN,struct.pack('<qq',3*BAR+BEAT,5*BAR+3*BEAT))
ui=[];stub(u,0x8123818,lambda q:None);stub(u,0x813c384,lambda q:ui.append(struct.unpack('<H',q.mem_read(q.reg_read(UC_ARM_REG_R1),2))[0]))
CB=L['clip_button'] if 'clip_button' in L else M['symbols']['clip4']['clip_button'];asked=[];stub(u,CB,lambda q:(asked.append(q.reg_read(UC_ARM_REG_R0)),q.reg_write(UC_ARM_REG_R0,1)))
u.mem_write(APP+0x739a,bytes([8]));call(u,M['symbols']['pcm4']['pc_button_a'],APP,0);check(page()==1,'A on another page (MAIN) leaves EDIT alone')
u.mem_write(APP+0x739a,bytes([29]));call(u,M['symbols']['pcm4']['pc_button_a'],APP,0)
check(page()==2 and ui[-1]==0xce and not asked,'A on EDIT (page 29): the editing page, shown again (UI event 0xce)')
call(u,M['symbols']['pcm4']['pc_button_a'],APP,0);check(page()==1,'A again: the recording page')
button(0x182);check(asked==[3] and u32(u,ST+104)==9,'UNDO there too')
check(struct.unpack('<qq',u.mem_read(IN,16))==(3*BAR+BEAT,5*BAR+3*BEAT),'LOOP on: IN / OUT stay exact (no rounding to bars)')
call(u,0x8120264,SET,0x17d,0);u.mem_write(IN,struct.pack('<qq',3*BAR+BEAT,3*BAR+2*BEAT));u.mem_write(APP+0x7401,b'\0\0')
button(0x179);button(0x178)
check(u.mem_read(APP+0x7401,2)==b'\1\1' and get(0x17d)==1 and struct.unpack('<qq',u.mem_read(IN,16))==(3*BAR+BEAT,3*BAR+2*BEAT),'PUNCH and LOOP on: IN / OUT untouched')
button(0x179);button(0x178)
# taps on the values: the play position on the SNAP grid (stock opened a time entry box)
call(u,0x8120264,SET,0x180,3);at(6*BAR+BEAT+300);button(0x171)
at(9*BAR+2*BEAT+500);button(0x172);at(2*BAR+100);button(0x170)
check(struct.unpack('<qq',u.mem_read(IN,16))==(6*BAR+BEAT,9*BAR+3*BEAT) and struct.unpack('<q',u.mem_read(APP+0x73e8,8))[0]==2*BAR,'tap IN / OUT / START: set to the cursor on the 1/4 grid (7:2, 10:4, 3:1)')
check([txt(u,b+0x34) for b in (STARTB,INB,OUTB)]==['S','IN','OUT'] and u32(u,ST+104)==0x80000000|2*BAR,'the buttons keep their words, the timeline says S 3:1')
on=lambda:u.mem_read(APP+0x7400,1)[0];seen=[(on(),lit(STARTB))];button(0x170);seen.append((on(),lit(STARTB)))
for b in (4,5):at(b*BAR);button(0x170);seen.append((on(),lit(STARTB)))
check(seen==[(1,1),(0,0),(1,1),(1,1)],'S: on at the cursor; again there: off; elsewhere: on there, or moved: '+str(seen))
button(0x170)
u.mem_write(APP+0x7408,b'\1');u.mem_write(ENG+0x78b0,struct.pack('<q',12*BAR+10));button(0x171)
check(pin()==12*BAR,'playing: tap IN takes where it plays')
u.mem_write(APP+0x7408,b'\0');call(u,0x8120264,SET,0x180,4)
# SEL: the edges of the take heard at the cursor on the selected track
def asset(i,track,start,end,take,play=1):
 a=APP+0xef8+i*20;call(u,0x8120202,a,patched[0x811e1aa-0x8040000])
 for k,v in ((0x164,track),(0x166,start),(0x167,end),(0x169,take),(0x16d,play),(0x16e,i)):call(u,0x812028e,a,k,v)
 nb=0x24016000+i*16;u.mem_write(nb,b'T%d.WAV\0'%i);w32(u,a+16,nb)   # its file name (a free take has none)
asset(0,0,4*BAR,9*BAR,1);asset(1,0,5*BAR+BEAT,7*BAR,2);asset(2,1,0,20*BAR,3);asset(3,0,6*BAR,8*BAR,4,play=0)
inout=lambda:struct.unpack('<qq',u.mem_read(IN,16));STORE=u32(u,ST+64)
u.mem_write(IN,struct.pack('<qq',BAR,2*BAR));u.mem_write(SEL,struct.pack('<H',0));at(6*BAR+500);button(0x17d)
check(inout()==(5*BAR+BEAT,7*BAR),'<CLP>: IN / OUT on the exact edges of the newest take heard at the cursor (6:2-8:1; a take with Play off is skipped)')
button(0x17d);check(inout()==(0,0),'<CLP> again: no range')
button(0x17d);at(8*BAR);button(0x17d);check(inout()==(4*BAR,9*BAR),'the cursor on another take: that one '+str([x/BAR for x in inout()]))
u.mem_write(SEL,struct.pack('<H',1));button(0x17d);check(inout()==(0,20*BAR),'another track: its take')
u.mem_write(SEL,struct.pack('<H',0));at(12*BAR);button(0x17d);check(u32(u,ST+104)==12 and inout()==(0,20*BAR),'<CLP> in a gap: NOTHING, the range stays')
asset(4,0,-BAR,2*BAR,5);at(BAR);button(0x17d);check(inout()==(0,2*BAR),'a recording with a count-in (starts before bar 1): IN at 1:1')
call(u,0x812028e,APP+0xef8+4*20,0x16d,0);w32(u,APP+0xef8+4*20+16,0);u.mem_write(IN,struct.pack('<qq',4*BAR,9*BAR))
# twice quickly on a time: the stock box, the time as it was
box_=[];stub(u,0x813a414,lambda q:box_.append(struct.unpack('<H',q.mem_read(q.reg_read(UC_ARM_REG_R1),2))[0]))
u.mem_write(IN,struct.pack('<qq',3*BAR,5*BAR));u.mem_write(APP+0x7400,b'\0');u.mem_write(APP+0x73e8,struct.pack('<q',BAR));at(7*BAR)
def two(id):
 global quick
 button(id);first=inout(),u.mem_read(APP+0x7400,1)[0];quick=1;clock[0]+=200;w32(u,NOW,clock[0]);button(id);quick=0
 f=u.mem_read(V+0x4534,3);u.mem_write(V+0x4534,bytes(3));return first,inout(),bytes(f)
check(two(0x171)==(((7*BAR,5*BAR),0),(3*BAR,5*BAR),b'\0\1\0') and box_==[210],'IN twice, quickly: back to what it was, and the stock time box for it (event 210)')
check(two(0x172)==(((3*BAR,7*BAR),0),(3*BAR,5*BAR),b'\0\0\1'),'OUT the same')
check(two(0x170)==(((3*BAR,5*BAR),1),(3*BAR,5*BAR),b'\1\0\0') and struct.unpack('<q',u.mem_read(APP+0x73e8,8))[0]==BAR and u.mem_read(APP+0x7400,1)==b'\1','START the same; it is on then, for the time typed in')
u.mem_write(APP+0x7400,b'\0');u.mem_write(IN,struct.pack('<qq',4*BAR,9*BAR))
# step 124: IN or OUT again with the cursor on it: no range
def gone(id,where,punch=b'\1\1'):
 u.mem_write(IN,struct.pack('<qq',3*BAR,5*BAR+77));u.mem_write(APP+0x7401,punch);at(where);button(id);return inout(),bytes(u.mem_read(APP+0x7401,2))
check([gone(0x171,3*BAR),gone(0x172,5*BAR+77),gone(0x171,3*BAR+9)]==[((0,0),b'\0\0')]*3,'IN or OUT with the cursor on it (also off the grid): no range, punch off')
check(gone(0x171,2*BAR)==((2*BAR,5*BAR+77),b'\1\1') and gone(0x172,3*BAR)==((3*BAR,3*BAR),b'\1\1'),'elsewhere, or on the other edge: set there')
u.mem_write(IN,struct.pack('<qq',3*BAR,5*BAR));u.mem_write(APP+0x7401,b'\1\1');at(3*BAR)
check(two(0x171)==(((0,0),0),(3*BAR,5*BAR),b'\0\1\0') and u.mem_read(APP+0x7401,2)==b'\1\1','twice quickly there: range and punch as they were, and the time box')
u.mem_write(IN,struct.pack('<qq',0,0));u.mem_write(APP+0x7401,b'\0\0');at(0);button(0x171);button(0x172);check(inout()==(0,0) and u32(u,ST+104)==0xa0000000,'without a range IN and OUT at 1:1 are set as always')
u.mem_write(IN,struct.pack('<qq',4*BAR,9*BAR))
# draw
call(u,0x8120264,SET,MARK_IDS[0],(8+1)|((20+1)<<15));u.mem_write(IN,struct.pack('<qq',4*BAR,6*BAR));call(u,0x8120264,SET,0x17d,1)
u.mem_write(TL+0x30c0,struct.pack('<qq',0,16*BAR));u.mem_write(TL+0x30d0,b'\1\1')
for q in range(12):   # the fixture's channel sets are empty: give each Arm and Mute
 e=0x24019000+q*16;u.mem_write(e,struct.pack('<HHiHHi',0x162,0,int(q==1),0x160,0,0))
 c=APP+0xc08+q*0x30;w32(u,c+4,e);u.mem_write(c+10,struct.pack('<HH',2,2))
u.mem_write(TL+0x30e0,bytes(12))
FB=0xc1800000;CTX=0x24012000;SURF=CTX+0x100
def fill(q):
 col=q.reg_read(UC_ARM_REG_R1);r=q.reg_read(UC_ARM_REG_R2)
 w,h,x,y=struct.unpack('<HHHH',q.mem_read(r+4,8));row=struct.pack('<I',col|0xff000000)*w
 for yy in range(240-y-h,240-y):
  if 0<=yy<240:q.mem_write(FB+(yy*320+x)*4,row[:max(0,min(w,320-x))*4])
stub(u,0x8101408,fill)
u.mem_write(CTX,b'\1\1\0\0'+struct.pack('<I',SURF));u.mem_write(SURF,struct.pack('<IHHBBH',FB,320,240,1,1,4))
asset(4,2,10*BAR,14*BAR,5);call(u,0x812028e,APP+0xef8+4*20,0x87,0x40000000|BAR)   # a clip looping 1 bar, 4 laps, track 3
stub(u,0x8122458,lambda q:q.mem_write(q.reg_read(UC_ARM_REG_R1),b'\0'))
fills=[]
def fill2(q):
 fill(q);r=q.reg_read(UC_ARM_REG_R2);fills.append(struct.unpack('<HHHH',q.mem_read(r+4,8)))
stub(u,0x8101408,fill2)
u.mem_write(FB,bytes(320*240*4));call(u,0x813a1f8,V,CTX)
tr=struct.unpack('<4i',u.mem_read(TL+4,16));rh=u32(u,TL+0x30dc);x0=tr[0]+10;wd=tr[2]-15
xs=[x0+int(b*BAR*wd/(16*BAR)) for b in (11,12,13)]
ticks=sorted(x for w,h,x,y in fills if w==1 and h==rh)
check(all(x in ticks for x in xs) and len([x for x in ticks if x0+int(10*BAR*wd/(16*BAR))<x<x0+int(14*BAR*wd/(16*BAR))])==3,'a looping clip (bars 11-15, 1-bar laps) gets a line across its row at each lap: '+str((xs,ticks)))
Image.frombytes('RGBA',(320,240),bytes(u.mem_read(FB,320*240*4)),'raw','BGRA').convert('RGB').resize((960,720),Image.Resampling.NEAREST).save(ROOT/'tests/edit-page-preview.png')
check(u.mem_read(TL+0x30e0,12)==bytes([0,1]+[0]*10),'arm boxes follow the session every frame (stock copied them only when the view was built)')
# arm by MIDI while EDIT shows: the box changes and the timeline draws again
u.mem_write(CTX,b'\0');u.mem_write(TL+0x30d0,b'\0\0');call(u,0x8120264,APP+0xc08+4*0x30,0x162,1);call(u,L['edit_timeline_draw'],TL,CTX)
check(u.mem_read(TL+0x30e4,1)==b'\1' and u.mem_read(TL+0x30d0,2)==b'\1\1','arming track 5 elsewhere (MIDI): its box is set and the timeline is drawn again')
call(u,0x8120264,APP+0xc08+4*0x30,0x162,0)
# mute: the takes of a muted track grey
call(u,0x8120264,APP+0xc08+2*0x30,0x160,1);u.mem_write(CTX,b'\1');fills=[];call(u,L['edit_timeline_draw'],TL,CTX)
check(u32(u,ST+84)==4,'track 3 muted: mask kept in the page state')
call(u,0x8120264,APP+0xc08+2*0x30,0x160,0)
# zoomed in, the view follows the cursor / play position a page at a time
stub(u,0x812fcf4,lambda q:q.mem_write(q.reg_read(UC_ARM_REG_R0)+0x30c0,bytes(q.mem_read(q.reg_read(UC_ARM_REG_R1),8))+bytes(q.mem_read(q.reg_read(UC_ARM_REG_R2),8))))   # stock set range
def view_bars():return tuple(x//BAR for x in struct.unpack('<qq',u.mem_read(TL+0x30c0,16)))
u.mem_write(CTX,b'\0');w32(u,ST+68,4);u.mem_write(TL+0x30c0,struct.pack('<qq',0,8*BAR))
at(6*BAR);call(u,L['edit_timeline_draw'],TL,CTX);a=view_bars()
at(7*BAR+BEAT*2);call(u,L['edit_timeline_draw'],TL,CTX);b=view_bars()
at(3*BAR);call(u,L['edit_timeline_draw'],TL,CTX);c=view_bars()
w32(u,ST+68,0);w32(u,ST+108,20*BAR);u.mem_write(TL+0x30c0,struct.pack('<qq',0,8*BAR));at(20*BAR);call(u,L['edit_timeline_draw'],TL,CTX);d=view_bars()
check(a==(0,8) and b==(6,8) and c==(2,8) and d==(0,32),'8 bars wide: bar 7 stays; past 7/8 (7:3) the view jumps to start at bar 7 (an eighth before, on a bar line); before the view it jumps back; zoom 0 (the song ends at 21) grows to 32 when the position is at 21: '+str((a,b,c,d)))
# recording: the take so far, red on the armed rows (track 2 here), growing
u.mem_write(TL+0x30c0,struct.pack('<qq',0,16*BAR));w32(u,ST+68,0);w32(u,ST+108,16*BAR);u.mem_write(APP+0x7401,b'\0\0')
at(2*BAR);u.mem_write(APP+0x73d7,b'\1');u.mem_write(CTX,b'\0');call(u,L['edit_timeline_draw'],TL,CTX)
at(4*BAR);u.mem_write(TL+0x30d0,b'\0\0');call(u,L['edit_timeline_draw'],TL,CTX);grew=u.mem_read(TL+0x30d0,2)==b'\1\1'
u.mem_write(TL+0x30d0,b'\0\0');call(u,L['edit_timeline_draw'],TL,CTX);still=u.mem_read(TL+0x30d0,2)==b'\0\0'
u.mem_write(CTX,b'\1');fills=[];call(u,L['edit_timeline_draw'],TL,CTX)
y1=top_y=u32(u,TL+8)+u32(u,TL+16)-1-2*(rh+2)
red=[f for f in fills if f[1]==rh and f[3]==y1 and abs(f[0]-int(2*BAR*wd/(16*BAR)))<=1]
check(grew and still and red,'recording from bar 3: a red block on the armed row 2 up to the play position (bar 5); drawn again only when its end moves: '+str(red))
u.mem_write(APP+0x73d7,b'\0');u.mem_write(CTX,b'\0');u.mem_write(TL+0x30d0,b'\0\0');call(u,L['edit_timeline_draw'],TL,CTX)
check(u.mem_read(TL+0x30d0,2)==b'\1\1','record stopped: drawn again (stock adds the take)')
# after a zoom the cursor stands at its bar on the new scale (stock left it
# where it had been until it moved)
u=view(patched,L['edit_page_build']);ST=u32(u,LINE+12)+20*160;w32(u,TL+0x30d8,6)
stub(u,0x8122458,lambda q:q.mem_write(q.reg_read(UC_ARM_REG_R1),b'\0'))
asset(0,0,0,29*BAR,1);u.mem_write(0x24015000,struct.pack('<qq',0,30*BAR));at(9*BAR);u.mem_write(0x24015020,struct.pack('<q',9*BAR));call(u,0x812fe0c,TL,0x24015020)
def cursor_x():return struct.unpack('<i',u.mem_read(TL+0x3078+4,4))[0]
def expect(b):
 a,n=struct.unpack('<qq',u.mem_read(TL+0x30c0,16));r=rect(u,TL);return r[0]+10+(b*BAR-a)*(r[2]-15)/n
got=[]
for z in (0,3,4,5,4,0):
 w32(u,ST+68,z);call(u,L['edit_timeline_range'],TL,0x24015000,0x24015008);got.append((cursor_x(),round(expect(9),1)))
check(all(abs(x-e)<=1 for x,e in got) and len({x for x,_ in got})>1,'the cursor stays on bar 10 through every zoom: '+str(got))
def whole(b,end,play=1):
 asset(0,0,0,end*BAR,1,play);at(b*BAR);w32(u,ST+68,0);call(u,L['edit_timeline_range'],TL,0x24015000,0x24015008);return struct.unpack('<q',u.mem_read(TL+0x30c8,8))[0]//BAR
fit=[whole(0,14),whole(0,16),whole(0,3),whole(0,60),whole(0,60,0)]
check(fit==[16,16,8,60,8],'ALL ends at the last take that plays, up to 4 bars, at least 8 (stock: 30 or more): '+str(fit))
whole(0,14);follow=[]
u.mem_write(CTX,b'\0\0\0\0'+struct.pack('<I',SURF))
for b in (10,17,40,3):at(b*BAR);call(u,L['edit_timeline_draw'],TL,CTX);follow.append(struct.unpack('<q',u.mem_read(TL+0x30c8,8))[0]//BAR)
check(follow==[16,28,64,16],'the cursor after the end widens ALL by half as much again, not at every step; back in the song ALL is the song: '+str(follow))
whole(8,29)
check(bl_target(patched,0x8130096)==L['edit_timeline_cursor'] and bl_target(stock,0x8130096)==0x812fe0c,'the cursor placement goes through the page')
ticks=[]
for i in range(5):at(8*BAR+i*240);u.mem_write(0x24015020,struct.pack('<q',8*BAR));call(u,L['edit_timeline_cursor'],TL,0x24015020);ticks.append(struct.unpack('<q',u.mem_read(TL+0x30b8,8))[0]-8*BAR)
check(ticks==[0,240,480,720,960],'the cursor is drawn at the exact sixteenth (stock: the nearest beat): '+str(ticks))
check(u32(u,TL+0x30dc)==12,'6 tracks: rows 12 px high (stock 4)')
stub(u,0x8101408,fill2);u.mem_write(CTX,b'\1\1\0\0'+struct.pack('<I',SURF));u.mem_write(SURF,struct.pack('<IHHBBH',FB,320,240,1,1,4))
for q in range(12):
 e=0x24019000+q*16;u.mem_write(e,struct.pack('<HHiHHi',0x162,0,0,0x160,0,0));c=APP+0xc08+q*0x30;w32(u,c+4,e);u.mem_write(c+10,struct.pack('<HH',2,2))
def draw():fills.clear();u.mem_write(CTX,b'\1');call(u,L['edit_timeline_draw'],TL,CTX);return list(fills)
before=draw();at(12*BAR);button(0x17b);after=draw();r=rect(u,TL);mx=r[0]+10+int(12*BAR*(r[2]-15)/(32*BAR))
line=lambda f:[x for x in f if x[:2]==(7,9) and x[2]==mx]
check(marks()==[48] and len(line(after))>len(line(before)),'MARK at bar 13: a flag there')
msg=lambda:(u32(u,ST+104),u32(u,ST+100)!=0)
hit=[0];stub(u,CB,lambda q:q.reg_write(UC_ARM_REG_R0,hit[0]))
stub(u,0x81305cc,lambda q:None);seen=[]
for h in (1,0,0xffffffff):
 hit[0]=h
 for b in range(0x17f,0x183):button(b);seen.append(msg()[0])
u.mem_write(APP+0x7408,b'\1');w32(u,0x3000a894,ENG);button(0x180);seen.append(msg()[0]);u.mem_write(APP+0x7408,b'\0')
check(seen==[6,7,8,9]+[12]*4+[13]*4+[11] and msg()[1],'COPY, CUT, PASTE, UNDO say what they did, NOTHING, FULL, or STOP FIRST while playing')
hit[0]=0;CS=u32(u,ST+64);OFF_ALL=4+64+20+12+24
hit[0]=1;button(0x185);check(msg()[0]==14,'REDO says REDONE');hit[0]=0;button(0x185);check(msg()[0]==12,'or NOTHING')
check(CS and u32(u,CS+OFF_ALL)==0,'ALL off at first');button(0x184);a=(u32(u,CS+OFF_ALL),lit(u32(u,LINE+12)+12*160));button(0x184);check(a==(1,1) and (u32(u,CS+OFF_ALL),lit(u32(u,LINE+12)+12*160))==(0,0),'ALL: on and lit, and off again')
button(0x186);a=(u32(u,CS+OFF_ALL+8),u32(u,CS+OFF_ALL),lit(u32(u,LINE+12)+14*160));button(0x186);check(a==(1,0,1) and u32(u,CS+OFF_ALL+8)==0,'RIPL the same, on its own')
# reported on hardware (step 30): one point alone, LOOP with PUNCH, a selected armed track
def paint():
 u.mem_write(FB,bytes(320*240*4));u.mem_write(CTX,b'\1\1');u.mem_write(TL+0x30d0,b'\1\1');call(u,L['edit_timeline_draw'],TL,CTX)
 return bytes(u.mem_read(FB,320*240*4))
def px(f,x,y):return struct.unpack_from('<I',f,((239-y)*320+x)*4)[0]&0xffffff
def picture(f,name):
 import os
 if os.environ.get('PREVIEW'):Image.frombytes('RGBA',(320,240),f,'raw','BGRA').convert('RGB').resize((960,720),Image.Resampling.NEAREST).save(os.environ['PREVIEW']+'/'+name+'.png')
bx=lambda b:r[0]+10+int(b*BAR*(r[2]-15)/(32*BAR))
mid=r[1]+13+2                                          # a row gap, over the ruler
call(u,0x8120264,SET,0x17d,0);u.mem_write(APP+0x7401,b'\0\0');call(u,0x8120264,SET,MARK_IDS[0],0)
at(20*BAR)
def points(a,b):u.mem_write(IN,struct.pack('<qq',a*BAR,b*BAR));return paint()
def cols(f,b):return [px(f,bx(b)+d,r[1]+r[3]//2) for d in (-1,0,1)]
none=points(0,0);f=points(5,0);picture(f,'in');feet=[px(f,bx(5)+d,r[1]+r[3]-1) for d in (-3,4)]
check(cols(none,5)[1]!=0xaaaaaa and cols(f,5)[1]==cols(f,5)[2]==0xaaaaaa and feet[0]!=0xaaaaaa and feet[1]==0xaaaaaa,'IN alone shows at once: a bracket open to the right')
f=points(9,4);picture(f,'both');feet=[px(f,bx(4)+d,r[1]+r[3]-1) for d in (-4,3)]
check(cols(f,9)[1]==0xaaaaaa and cols(f,4)[1]==0xaaaaaa and feet[0]==0xaaaaaa and feet[1]!=0xaaaaaa,'OUT before IN: both points show, OUT open to the left')
ends=lambda f:[[px(f,x,r[1]+r[3]//2) for x in q] for q in ((bx(4),bx(4)+2),(bx(9)-2,bx(9)))]
inner=lambda f:{px(f,x,y) for x in range(bx(4)+6,bx(9)-6) for y in range(r[1]+14,r[1]+r[3]-6)}
seen={};tops={};ground=None
for lo in (0,1):
 for pu in (0,1):
  call(u,0x8120264,SET,0x17d,lo);u.mem_write(APP+0x7401,bytes([pu,pu]));f=points(4,9);seen[lo,pu]=ends(f);tops[lo,pu]=px(f,bx(7)+3,r[1]+r[3]-2);picture(f,'range%d%d'%(lo,pu))
  ground=ground or inner(f);check(inner(f)==ground and not {0xbb2222,0x444444}&ground,'nothing is filled between IN and OUT (LOOP %d, PUNCH %d)'%(lo,pu))
cy,rd,gr=0x09d7f5,0xff0000,0xaaaaaa
check(seen[1,0][0][0]==seen[1,0][1][1]==cy and seen[0,1][0][0]==seen[0,1][1][1]==rd and seen[0,0][0][0]==seen[0,0][1][1]==gr and seen[1,1]==seen[0,1] and tops=={(0,0):gr,(0,1):rd,(1,0):cy,(1,1):cy},'the IN and OUT lines: LOOP cyan, PUNCH red, neither grey; with both (step 98) the lines are red and the band at the top cyan: '+str({k:[[hex(x) for x in q] for q in v] for k,v in seen.items()}))
# step 98/100: recording with PUNCH on while the M7's count to IN is ahead (before IN, or Record pressed in the loop): the red lines blink
call(u,0x8120264,SET,0x17d,1);u.mem_write(APP+0x7401,b'\1\1')
ENG=0x24060000;w32(u,0x3000a894,ENG);u.mem_write(ENG+0x7880+0x17b,b'\1')
def counts(i,o):u.mem_write(ENG+0x7880+0x180,struct.pack('<ii',i,o))
u.mem_write(APP+0x73d7,b'\1')
def blink():
 out=[]
 for ms in (0,300,600):w32(u,0x3001eb3c,ms);f=points(4,9);out.append(px(f,bx(4),r[1]+r[3]//2))
 return out
counts(4800,96000);at(0);before=blink()
counts(0x7fffffff,0x7fffffff);at(6*BAR);inside=blink()
counts(0,9600);rec=blink()
u.mem_write(APP+0x73d7,b'\0');w32(u,0x3001eb3c,300);f=points(4,9);after=px(f,bx(4),r[1]+r[3]//2)
ok=lambda b:b[0]==b[2]==rd and b[1]!=rd
check(ok(before) and ok(inside) and rec==[rd]*3 and after==rd,'step 100: the red lines blink while the take waits for IN (before it, or Record pressed inside the loop: next lap); recording or not recording: they stay: '+str([[hex(x) for x in b] for b in (before,inside,rec)]))
w32(u,0x388000fc,2);counts(0,0);u.mem_write(APP+0x73d7,b'\0');at(6*BAR);lapwait=blink();w32(u,0x388000fc,0)
check(ok(lapwait),'step 103: REC pressed inside the loop (recording off until the next lap, lap state LAP_WAIT): the lines blink too: '+str([hex(x) for x in lapwait]))
counts(0,0);w32(u,0x3000a894,0)
call(u,0x8120264,SET,0x17d,0);u.mem_write(APP+0x7401,b'\0\0')
sel=u32(u,APP+0x7398)&0xffff;box=lambda f,i:{px(f,x,y) for x in range(r[0]+1,r[0]+9) for y in range(r[1]+r[3]-1-(i+1)*(u32(u,TL+0x30dc)+2)+1,r[1]+r[3]-1-(i+1)*(u32(u,TL+0x30dc)+2)+1+u32(u,TL+0x30dc))}
other=(sel+1)%6;got=[]
for arm in (0,1):
 for i in (sel,other):call(u,0x8120264,APP+0xc08+i*0x30,0x162,arm)
 f=paint();got.append((box(f,sel)-{0},box(f,other)-{0}));picture(f,'arm%d'%arm)
check(got==[({0xffffff},{0x666666}),({0xff0000},{0xff0000})],'boxes: selected white, armed red, also when selected (step 80: no white about it): '+str(got))
wide=lambda f,i:sum(px(f,x,r[1]+r[3]-1-(i+1)*(u32(u,TL+0x30dc)+2)+1)!=0 for x in range(r[0]+1,r[0]+10))
check((wide(f,sel),wide(f,other))==(8,4),'the selected one is larger: 8 px wide, the others 4: '+str((wide(f,sel),wide(f,other))))
# step 70: solo cyan (as the mixer), mute hollow (an edge only); arm red before solo
for n,i in enumerate((sel,other)):
 e=0x2401a000+n*32;u.mem_write(e,struct.pack('<HHiHHiHHi',0x162,0,0,0x160,0,0,0x161,0,0));c=APP+0xc08+i*0x30;w32(u,c+4,e);u.mem_write(c+10,struct.pack('<HH',3,3))
def chan(i,k,v):call(u,0x8120264,APP+0xc08+i*0x30,k,v)
got=[]
for solo,mute,arm in ((1,0,0),(0,1,0),(1,1,0),(1,0,1)):
 for i in (sel,other):chan(i,0x161,solo);chan(i,0x160,mute);chan(i,0x162,arm)
 f=paint();got.append((box(f,sel)-{0},box(f,other)-{0}));picture(f,'dots-%d%d%d'%(solo,mute,arm))
for i in (sel,other):chan(i,0x161,0);chan(i,0x160,0);chan(i,0x162,0)
cy=0x09d7f5
check(got[0]==({cy},{cy}) and got[1][0]=={0xffffff} and got[1][1]=={0x666666} and got[2][1]=={cy} and got[3]==({0xff0000},{0xff0000}),
      'step 70, the dots: solo cyan; muted hollow (an edge); solo and muted a cyan edge; armed red before solo: '+str(got))
# step 96: the Main output's dot in the ruler, under the last row, left of bar 1's number
e=0x2401a100;u.mem_write(e,struct.pack('<HHiHHi',0x162,0,0,0x160,0,0));c=APP+0xe78;w32(u,c+4,e);u.mem_write(c+10,struct.pack('<HH',2,2))
mh=min(u32(u,TL+0x30dc),9);mdot=lambda f:{px(f,x,y) for x in range(r[0]+3,r[0]+7) for y in range(r[1]+(13-mh)//2,r[1]+(13-mh)//2+mh)}
got=[]
for arm,mute in ((0,0),(1,0),(0,1),(1,1)):
 call(u,0x8120264,c,0x162,arm);call(u,0x8120264,c,0x160,mute);f=paint();got.append(mdot(f));picture(f,'main%d%d'%(arm,mute))
call(u,0x8120264,c,0x162,0);call(u,0x8120264,c,0x160,0)
check(got[0]=={0xaaaaaa} and got[1]=={0xff0000} and got[2]=={0xaaaaaa,0} and got[3]=={0xff0000,0},'step 96, the Main dot: light grey, red when armed, hollow when muted: '+str([sorted(hex(v) for v in g) for g in got]))
# reported on hardware (steps 29-34): markers work but never show. The screen is
# two layers: the lower drawn with ctx {1,0}, then the upper, cleared, with {0,1}
KN_AT=ST+0xf8   # edit_state.knobs (clip_params.h)
def knobs_linked():
 k=u32(u,KN_AT)
 return [w for w in children(u,V) if k and k<=w<k+8*0x3d0 and not u.mem_read(w+0x30,1)[0]]
def layers():
 out=[];u.mem_write(TL+0x30d0,b'\1\1')
 for flags in (b'\1\0',b'\0\1'):
  u.mem_write(FB,bytes(320*240*4));u.mem_write(CTX,flags);call(u,L['edit_timeline_draw'],TL,CTX)
  for w in knobs_linked():u.mem_write(CTX,flags);call(u,u32(u,u32(u,w)+4),w,CTX)   # the clip view's stock knobs (vtable +4 paints, its text too)
  out.append(bytes(u.mem_read(FB,320*240*4)))
 low,up=out
 return b''.join(up[k:k+4] if up[k+3] else low[k:k+4] for k in range(0,len(low),4)),up
call(u,0x8120264,SET,0x17d,0);u.mem_write(APP+0x7401,b'\0\0');u.mem_write(IN,struct.pack('<qq',5*BAR,0))
for k in MARK_IDS:call(u,0x8120264,SET,k,0)
at(12*BAR);button(0x17b);at(20*BAR);w32(u,ST+100,0)
f,up=layers();picture(f,'layers')
ink=sum(1 for k in range(3,len(up),4) if up[k])
column=[px(f,bx(12),y) for y in range(r[1],r[1]+r[3])]
check(marks()==[48] and 6<=column.count(0xffff00)<=12 and 0xffff00 not in column[:-13] and px(f,bx(5),r[1]+r[3]//2)==0xaaaaaa and ink<r[2]*r[3]//4,'both layers as on the screen: the flag of the marker at bar 13 at the top (%d of %d px yellow) and IN alone show through the upper layer (%d px of it used)'%(column.count(0xffff00),r[3],ink))
button(0x180);f,up=layers();picture(f,'word')
check(sum(px(f,x,y)==0xffffff for x in range(r[0]+10,r[0]+r[2]) for y in range(r[1]+14,r[1]+r[3]))>60,'the word that CUT says shows too')
# takes over each other, the selection, START (step 36)
def take(i,track,a,b,no,loop=0):
 asset(i,track,int(a*BAR),int(b*BAR),no);call(u,0x812028e,APP+0xef8+i*20,0x86,0);call(u,0x812028e,APP+0xef8+i*20,0x87,loop)
for i in range(64):w32(u,APP+0xef8+i*20+16,0)
stub(u,0x8122458,lambda q:q.mem_write(q.reg_read(UC_ARM_REG_R1),b'\0'))
for i in (sel,other):call(u,0x8120264,APP+0xc08+i*0x30,0x162,0)
for k in MARK_IDS:call(u,0x8120264,SET,k,0)
w32(u,ST+100,0);w32(u,ST+68,0);at(0);u.mem_write(IN,bytes(16));u.mem_write(SEL,b'\0\0')
take(0,0,0,20,1);take(1,0,8,12,5);take(2,1,4,28,2,0x40000000|4*BAR);take(3,0,24,26,3);take(4,0,26,28,3)
rh=u32(u,TL+0x30dc);rowy=lambda i:r[1]+r[3]-1-(i+1)*(rh+2)
w32(u,ST+108,28*BAR);u.mem_write(TL+0x30c0,struct.pack('<qq',0,28*BAR));bx=lambda b:r[0]+10+int(b*BAR*(r[2]-15)/(28*BAR))
f,up=layers();picture(f,'takes');mid0=rowy(0)+rh//2;row=lambda f,a,b,i=0:{px(f,x,rowy(i)+rh//2) for x in range(a,b)}
check(row(f,bx(8)+3,bx(12)-1)=={0x56565a} and px(f,bx(8),mid0)==0 and row(f,bx(8)+1,bx(8)+3)=={0x9455fa} and px(f,bx(12)-1,mid0)==0x9455fa,'a newer take covers the one under it: plain fill, only its own frame; it starts with a gap and a thick line')
under={px(f,x,y) for x in range(bx(8)+3,bx(12)-2) for y in range(rowy(0)+1,rowy(0)+rh-1)};check(under=={0x56565a},'nothing of the lower frame shows through')
# step 100: a take being recorded (a stock recording slot) is not drawn as a clip (stock makes it at Record, over the punch range)
shown=row(f,bx(24)+3,bx(26)-3);sl=APP+0x5f00;u.mem_write(sl,b'\1');u.mem_write(sl+8,struct.pack('<H',3));u.mem_write(APP+0x73d7,b'\1')
f2,_=layers();hid=row(f2,bx(24)+3,bx(26)-3);u.mem_write(APP+0x73d7,b'\0');f3,_=layers();back=row(f3,bx(24)+3,bx(26)-3);u.mem_write(sl,b'\0')
check(0 not in shown and hid=={0} and back==shown,'step 100: the take in a recording slot is hidden while recording, drawn again after: '+str((shown,hid,back)))
check(px(f,bx(26)-1,mid0)==px(f,bx(26)+1,mid0)==px(f,bx(26)+2,mid0)==0x9455fa and px(f,bx(26),mid0)==0,'a split shows: the edges of both pieces, a gap between')
check([px(f,bx(b),rowy(1)+rh//2) for b in (8,12,16,20,24)]==[0]*5 and [px(f,bx(b),rowy(1)+rh//2) for b in (6,10,14,18,22,26)]==[0x56565a,0x2b2b2b]*3,'a line at each lap of a looping clip, and every other lap darker')
stub(u,0x813a414,lambda q:None)
def tap(x,y):clock[0]+=2000;w32(u,NOW,clock[0]);u.mem_write(PT,struct.pack('<ii',x,y));call(u,u32(u,u32(u,TL)+16),TL,PT);w32(u,TL+0x30d4,0)
tap(bx(10),rowy(0)+2);f,up=layers();picture(f,'tapped')
check(inout()==(0,0) and 0x09d7f5 in row(f,bx(1),bx(27)),'one tap on a take: the cursor goes there (stock), IN and OUT stay; that take shines, as the one B opens')
u.mem_write(SEL,b'\0\0')
at(16*BAR);button(0x17b);call(u,0x8120264,SET,0x180,4);u.mem_write(APP+0x7400,b'\0');at(22*BAR);button(0x170);w32(u,ST+100,0);f,up=layers();picture(f,'start')
col=lambda b:[px(f,bx(b),y) for y in range(r[1]+14,r[1]+r[3]-1)]
check(0<col(16).count(0xffff00)<=12 and 0xffff00 not in col(16)[:-12],'a marker: only a flag at the top')
check(0<col(22).count(0x22bb22)<=12 and 0x22bb22 not in col(22)[:-12],'START: only a green flag at the top')
at(16*BAR);button(0x170);w32(u,ST+100,0);f2,up=layers();picture(f2,'start-marker');c=[px(f2,bx(16),y) for y in range(r[1]+14,r[1]+r[3]-1)]
check(c.count(0xffff00)>=8 and c.count(0x22bb22)>=8,'START on a marker: its flag under the marker\'s');at(22*BAR);button(0x170)
call(u,0x8120264,APP+0xc08,0x160,1);call(u,L['edit_timeline_draw'],TL,CTX);f,up=layers();picture(f,'mute')
check(row(f,bx(1)+2,bx(7)-2)=={0x444444},'a muted track: its takes are grey')
button(0x183);check(msg()[0] in (10,12),'SPLIT says what it did')
# a resting finger: the cursor stays under it, though each touch moves the
# cursor and each move runs the stock refresh (ran back or away until step 41)
post=[];stub(u,0x813a414,lambda q:post.append(struct.unpack('<HHIHHi',q.mem_read(q.reg_read(UC_ARM_REG_R1),16))))
def rest(z,song,frm,frac):
 asset(5,3,0,song*BAR,9);old=[(i,u32(u,APP+0xef8+i*20+16)) for i in range(5)]
 for i,_ in old:w32(u,APP+0xef8+i*20+16,0)
 w32(u,ST+68,z);clock[0]+=9000;w32(u,NOW,clock[0]);w32(u,TL+0x30d4,0)
 def move(t):at(t);call(u,L['edit_timeline_range'],TL,0x24015000,0x24015008);layers()
 move(frm*BAR);w32(u,TL+0x30d4,1);out=[]
 for n in range(8):
  clock[0]+=20;w32(u,NOW,clock[0]);post.clear();u.mem_write(PT,struct.pack('<ii',r[0]+10+int((r[2]-15)*frac),r[1]+40));call(u,L['edit_timeline_touch'],TL,PT)
  move([e for e in post if e[0]==0x176][-1][5]);out.append(struct.unpack('<q',u.mem_read(CUR,8))[0]//BAR)
 w32(u,TL+0x30d4,0)
 for i,v in old:w32(u,APP+0xef8+i*20+16,v)
 return out
rests={(z,f):rest(z,4 if z==0 else 60,30 if z==0 else 20,f) for z in (0,3,4) for f in (.1,.6,.97)}
check(all(len(set(v))==1 for v in rests.values()),'a resting finger on the timeline: the cursor stays put, past the song end and zoomed in: '+str({k:v[0] for k,v in rests.items()}))
w32(u,APP+0xef8+5*20+16,0);w32(u,ST+68,0)
clock[0]+=9000;w32(u,NOW,clock[0]);at(0);call(u,L['edit_timeline_range'],TL,0x24015000,0x24015008)
# the clip view (page 3): a double tap, the knobs where the real ones sit, A goes back
check(struct.unpack('<I',stock[0x814b95c-0x8040000:0x814b960-0x8040000])[0]==0x812f679 and struct.unpack('<I',patched[0x814b95c-0x8040000:0x814b960-0x8040000])[0]==L['edit_timeline_press']|1,'the timeline press goes through the double tap')
call(u,0x8120264,APP+0xc08,0x160,0);CV=ST+116
shown=[];stub(u,0x813c384,lambda q:shown.append(struct.unpack('<H',q.mem_read(q.reg_read(UC_ARM_REG_R1),2))[0]))
stub(u,0x813a414,lambda q:None)
def press(x,y,ms):
 clock[0]+=ms;w32(u,NOW,clock[0]);u.mem_write(PT,struct.pack('<ii',x,y));call(u,u32(u,u32(u,TL)+16),TL,PT);w32(u,TL+0x30d4,0)
n0=page();press(bx(10),rowy(0)+2,2000);press(bx(10),rowy(0)+2,700);check(page()==n0,'two slow taps: still the timeline')
press(bx(20),rowy(0)+2,200);check(page()==n0,'two taps far apart: still the timeline')
press(bx(10),rowy(0)+2,2000);press(bx(10)+3,rowy(0)+4,200)
check(page()==3 and u32(u,CV)==1 and shown[-1:]==[0xce],'a double tap on the upper take at bar 11: the clip view on it, the screen is drawn again')
kp=children(u,V)
check(sorted(b for b in kp if base<=b<ST)==[base+2*160,base+4*160,base+6*160,base+15*160] and not any(V+c in kp for c in COL),'step 54: knobs in the clip view; step 64: and stock buttons in the third field: < > SNAP MUTE (step 116: no SOLO)')
w32(u,ST+100,0);w32(u,ST+68,0);f,up=layers();picture(f,'clip-view')
kx,ky,kw,kh=struct.unpack('<4i',u.mem_read(CV+60,16))
KW=sorted(w for w in children(u,V) if u32(u,KN_AT)<=w<u32(u,KN_AT)+8*0x3d0)
check(len(KW)==8 and all(u32(u,u32(u,w)+4)!=0x812808d and u32(u,u32(u,w)+8)==u32(u,0x814af64+8) for w in KW),'step 56: stock knob widgets on the knobs for touch and drag (step 64: eight, two groups); their copy of the vtable draws nothing')
vt=struct.unpack('<ii',u.mem_read(CV+16,8));check(vt[0]<=8*BAR and vt[0]+vt[1]>=12*BAR and struct.unpack('<qq',u.mem_read(TL+0x30c0,16))==vt,'the timeline shows all of it: '+str((vt[0]/BAR,vt[1]/BAR)))
X0=kx+(kw-6*48)//2
cell=lambda i,j:sum(px(f,x,y)==0x09d7f5 for x in range(X0+i*48,X0+(i+1)*48) for y in range(ky+j*kh//2,ky+(j+1)*kh//2))
cells=[[cell(i,j) for i in range(6)] for j in (0,1)]
check(all(cells[j][i]>=80 for i in (0,1,3) for j in (0,1)) and cells[0][2]>=80 and cells[1][2]<20 and all(cells[j][i]<20 for i in (4,5) for j in (0,1)),'step 64, two groups: START, REPEAT, END, ZOOM; MOVE (arrows, no knob), SOUND, FADE IN, FADE OUT (knobs); the third field has no knobs (buttons): '+str(cells))
sel=u32(u,APP+0x7398)&0xffff;check(box(f,sel)-{0}=={0xffffff} and box(f,(sel+1)%6)-{0}=={0x666666},'step 64: the track boxes at the left also in the clip view: the selected track white, the others grey: '+str((box(f,sel),box(f,(sel+1)%6))))
check(ky==bottom and kh==116,'the knobs take all of it under the timeline: '+str((ky,kh)))
f0=layers()[0];v0=u32(u,CV+8);call(u,L['edit_page_flip'],0);f1,up=layers();picture(f1,'clip-view-2')
check(page()==3 and u32(u,CV+8)==(v0+1)%2 and f1!=f0,'A: the frame to the other group, the screen changes')
call(u,L['edit_page_flip'],0);f3=layers()[0];picture(f3,'clip-view-3');check(u32(u,CV+8)==v0,'A again (step 64: two groups): back to the first')
ci=u32(u,CV);call(u,0x812028e,APP+0xef8+ci*20,0x89,BAR//15|(BAR//2//15)<<15);w32(u,ST+100,0);w32(u,ST+68,0);fz=layers()[0];picture(fz,'clip-view-fade')
call(u,0x812028e,APP+0xef8+ci*20,0x89,0)
check(sum(a!=b for a,b in zip(fz,f3))>200,'step 59: a fade in of a bar and a fade out of half a bar are drawn over the clip, and show on the knobs')
button(0x17c);check(u32(u,CV)==3 and struct.unpack('<q',u.mem_read(CUR,8))[0]==24*BAR,'>: the next take on the track (bar 25), and the cursor');button(0x17a);check(u32(u,CV)==1,'<: back')
button(0x17a);button(0x17a);check(u32(u,CV)==0 and msg()[0]==12,'<: the take under it; nothing before that')
w32(u,ST+100,0);f,up=layers();picture(f,'clip-view-under');check(all(px(f,x,r[1]+50)==0x046b7a for x in range(r[0]+14,r[0]+r[2]//2,7) if px(f,x,r[1]+50)!=0x9455fa),'the one shown is cyan all over, also where another lies on it');button(0x17c)
t_=struct.unpack('<ii',u.mem_read(CV+16,8));sx_=lambda b:r[0]+10+int((b*BAR-t_[0])*(r[2]-15)/t_[1])
layers();press(sx_(12.6),r[1]+50,2000);check(page()==3 and u32(u,CV)==0,'a tap on another clip there: that one');press(sx_(10),r[1]+50,2000);check(u32(u,CV)==1,'and back')
tick=lambda b:r[0]+10+int((b*BAR-vt[0])*(r[2]-15)/vt[1])+1
u.mem_write(PT,struct.pack('<ii',tick(10.25),r[1]+40));call(u,L['edit_timeline_touch'],TL,PT);call(u,0x8120264,SET,0x180,3)
call(u,L['edit_timeline_touch'],TL,PT);cur=struct.unpack('<q',u.mem_read(CUR,8))[0]
check(cur==10*BAR+BEAT and struct.unpack('<H',u.mem_read(SEL,2))[0]==0,'a touch moves the cursor on the SNAP grid (1/4: 11:2) and keeps the track')
z0=u32(u,CV+12);knob(3,-400);knob(3,-400);z1,s1=u32(u,CV+12),struct.unpack('<i',u.mem_read(CV+20,4))[0]
knob(3,400);knob(3,400);knob(3,400);knob(3,400);z2,s2=u32(u,CV+12),struct.unpack('<i',u.mem_read(CV+20,4))[0]
check(z0<25 and s1<vt[1] and z1>z0 and z2<z1 and s2>s1,'the lower right knob zooms: left in, right out, from where the clip fits (%d, %d, %d)'%(z0,z1,z2))
knob(3,-400);knob(3,-400);knob(3,-400);knob(3,-400)
w32(u,ST+100,0);w32(u,ST+68,0);f,up=layers();picture(f,'clip-view-zoom')
# step 55: a touch on a knob moves the frame to it; a drag turns it; SOUND moves on a take that uses all its file
def kev(typ,q,val=0):u.mem_write(EV,struct.pack('<HHIIII8x',typ,0,0x8148664,0xffff,0xff00+q,val));call(u,L['edit_page_event'],V,EV)
kev(0x16a,4);s1=u32(u,CV+8);kev(0x16a,1);s0=u32(u,CV+8)
check(s1==1 and s0==0,'a touch on MOVE: the frame on the right group; on REPEAT: on the left (%d, %d)'%(s1,s0))
# (SOUND itself: its edit makes a recorded take a clip, which this harness cannot: hardware)
kev(0x16a,3);w3=u32(u,KN_AT)+3*0x3d0;z0=u32(u,CV+12);kev(0x6e,3,u32(u,w3+0x98)-12);z1=u32(u,CV+12);call(u,M['symbols']['clip4']['clip_tick']);kev(0x6e,3,u32(u,w3+0x98)+12);z2=u32(u,CV+12)
check(u32(u,CV+8)==0 and z1==z0+1 and z2==z0,'a drag on ZOOM: one step each way, as the knob turns (%d, %d, %d)'%(z0,z1,z2))
# step 80: the transport line's counter (the stock function around 0x08139810 itself, from its snprintf on)
HT=M['symbols']['edit4']['head_time_text'];HB=0x24062000
SES_=0x300173d0;was=(bytes(u.mem_read(SES_+0x7408,1)),bytes(u.mem_read(SES_+0x73e0,8)))
def counter(t,playing=0,bar=0,beat=0):
 u.mem_write(SES_+0x7408,bytes([playing]));u.mem_write(HB,bytes(16))
 if playing:u.mem_write(u32(u,0x3000a894)+0x78b0,struct.pack('<q',t))
 else:u.mem_write(SES_+0x73e0,struct.pack('<q',t))
 u.reg_write(UC_ARM_REG_SP,0x2407f000);w32(u,0x2407f000,beat)
 call(u,HT,HB,16,0x8146998,bar&0xffffffff);return bytes(u.mem_read(HB,16)).split(b'\0')[0].decode()
check([counter(t) for t in (0,240,960,3839,3840,3840*99+960*3+720)]==['1:1:1','1:1:2','1:2:1','1:4:4','2:1:1','100:4:4'],'step 80: the transport line counter has three numbers, also at the start')
u.mem_write(SES_+0x7408,was[0]);u.mem_write(SES_+0x73e0,was[1])
def bl_(image,a):
 h1,h2=struct.unpack('<HH',image[a-0x8040000:a-0x8040000+4]);s_=(h1>>10)&1;i1=1-(((h2>>13)&1)^s_);i2=1-(((h2>>11)&1)^s_)
 v=(s_<<24)|(i1<<23)|(i2<<22)|((h1&1023)<<12)|((h2&2047)<<1);return a+4+(v-(1<<25) if s_ else v)
check(bl_(stock,0x8139810)==0x8143776 and bl_(patched,0x8139810)==HT,'the stock text call goes to ours')
# step 67: stock's position text (PLAY FROM, IN, OUT, the cursor) is ours: bar:beat:sixteenth, all three always
def ptext(t):
 u.mem_write(EV+0x80,struct.pack('<q',t));u.mem_write(EV+0x90,bytes(16));call(u,0x081302a9,V,EV+0x80,EV+0x90);return bytes(u.mem_read(EV+0x90,16)).split(b'\0')[0].decode()
pt=[ptext(t) for t in (0,240,3*240,BAR-240,BAR,BAR+240,5*BAR+2*960+480,-5)]
check(pt==['1:1:1','1:1:2','1:1:4','1:4:4','2:1:1','2:1:2','6:3:3','1:1:1'],'step 67: EDIT positions with all three numbers, not rounded to a beat: '+str(pt))
# step 66: a real drag, through stock's knob (0x08127e98: touch 0x169, drag 0x167 with how far): both ways
def drag(q,*dys,ms=0,get=lambda:u32(u,CV+12)):   # step 82: as the gesture code (0x0812e8a0) sends it: 0x168 begin, 0x167 the way so far, 0x168 end; 0x169 only for a tap
 w=u32(u,KN_AT)+q*0x3d0;out=[];kn_ev=lambda t,a:(u.mem_write(EV+0x40,struct.pack('<HHIIiI8x',t,0,0,0,a,0)),call(u,u32(u,u32(u,w)+48),w,EV+0x40))
 stub(u,0x813a414,lambda qq:out.append(bytes(qq.mem_read(qq.reg_read(UC_ARM_REG_R1),24))))
 kn_ev(0x168,1);zs=[]
 for dy in dys:
  clock[0]+=ms;w32(u,NOW,clock[0]);out.clear();was=u32(u,w+0x98);kn_ev(0x167,dy)
  now=u32(u,w+0x98);w32(u,w+0x98,was)     # on the box the post reaches the page before the knob keeps its new value (0x08127e80, 0x08127e84)
  for e in out:u.mem_write(EV,e);call(u,L['edit_page_event'],V,EV)
  w32(u,w+0x98,now)
  zs.append(get())
 kn_ev(0x168,0);stub(u,0x813a414,lambda qq:None);return zs
SCALE=400/struct.unpack('<i',u.mem_read(u32(u,KN_AT)+3*0x3d0+0x80,4))[0];print('INFO drag units per pixel',SCALE);PX=lambda n:round(n*12/SCALE+(1 if n>0 else -1))   # the pixels of n steps (step 81: 12 units a step)
z0=u32(u,CV+12);zs=drag(3,PX(.4),PX(1),PX(2),PX(3))
check(zs==[z0,z0-1,z0-2,z0-3],'steps 66, 81: a real drag on ZOOM up (in, like a turn right): a step every 12 units, none for a small move (%d, %s)'%(z0,zs))
zs=drag(3,PX(-1),PX(-2))
check(zs==[z0-2,z0-1],'and down: back out (%d, %s)'%(z0,zs))
# step 82: a double tap on a clip view knob, through the stock widget's own tap; its posts reach the page
def dtap(q):
 w=u32(u,KN_AT)+q*0x3d0;out=[]
 stub(u,0x813a414,lambda qq:out.append(bytes(qq.mem_read(qq.reg_read(UC_ARM_REG_R1),24))))
 for ms in (2000,200):
  clock[0]+=ms;w32(u,NOW,clock[0]);u.mem_write(EV+0x40,struct.pack('<HHIIII8x',0x169,0,0,0,0,0));call(u,0x8127e99,w,EV+0x40)
 stub(u,0x813a414,lambda qq:None)
 for e in out:u.mem_write(EV,e);call(u,L['edit_page_event'],V,EV)
 return [struct.unpack('<i',e[16:20])[0] for e in out]
t0=dtap(3);zf=u32(u,CV+12);drag(3,PX(-1),PX(-2));zo=u32(u,CV+12);dtap(3)
check(t0==[0,1] and u32(u,CV+12)==zf!=zo and u32(u,CV+8)==0,'step 82: a double tap on ZOOM: the whole clip again (%d, %d)'%(zo,zf))
c0=u32(u,CV);f0=bytes(u.mem_read(CV+16,8));dtap(0);dtap(2);dtap(4);check(u32(u,CV)==c0 and bytes(u.mem_read(CV+16,8))==f0 and u32(u,CV+8)==1,'on START, END, MOVE: only the frame moves')
w32(u,ST+100,0);f,up=layers();picture(f,'clip-view-slip');dtap(3)
# step 82: long drags the same way one after the other never run out of knob (500 units from its middle to its end)
z0=u32(u,CV+12);far=[drag(3,400)[-1] for i in range(4)];near=[drag(3,-400)[-1] for i in range(4)]
check(far==[z0-1-i for i in range(4)] and near==[z0-3+i for i in range(4)],'four long drags up, four down: each turns the knob (%s, %s)'%(far,near))
# step 74: the MIDI Controls' EDIT actions: 14 IN here, 15 OUT here (on the grid), 12/13 to IN/OUT, 11 to the start, 5 PUNCH
EA=L['edit_action'];q=lambda a:struct.unpack('<q',u.mem_read(a,8))[0]
i0,o0,c0=q(IN),q(OUT),q(CUR);pu=bytes(u.mem_read(APP+0x7401,2))
at(3*BAR+10);call(u,EA,14,0);at(5*BAR);call(u,EA,15,0);at(9*BAR);call(u,EA,12,0);c1=q(CUR);call(u,EA,13,0);c2=q(CUR);call(u,EA,11,0);c3=q(CUR)
call(u,EA,5,0);p1=bytes(u.mem_read(APP+0x7401,2));call(u,EA,5,0);p2=bytes(u.mem_read(APP+0x7401,2))
check(q(IN)==3*BAR and q(OUT)==5*BAR and (c1,c2,c3)==(3*BAR,5*BAR,0) and p1==b'\1\1' and p2==b'\0\0','step 74: Set IN / Set OUT at the cursor on the grid, To IN, To OUT, To Start, PUNCH on and off: '+str((q(IN),q(OUT),c1,c2,c3,p1,p2)))
u.mem_write(IN,struct.pack('<q',i0));u.mem_write(OUT,struct.pack('<q',o0));at(c0);u.mem_write(APP+0x7401,pu)
# step 69: a drag speeds up as a turn does (an upper knob, START: a quick drag up to 8 SNAP steps a move); slow: one a move
CVOP=M['symbols']['clip4']['clip_view_op'];sent=[]
def cvop(q):
 sent.append(struct.unpack('<i',struct.pack('<I',q.reg_read(UC_ARM_REG_R2)))[0]);q.reg_write(UC_ARM_REG_R0,1)
hk=stub(u,CVOP&~1,cvop)
drag(0,*[-PX(k/4) for k in range(1,13)],ms=60);slow=list(sent);sent.clear();drag(0,*[PX(3*k) for k in range(1,6)],ms=10);fast=list(sent);sent.clear();drag(3,PX(1),PX(2),ms=10);zoom=list(sent)
check(slow==[-1,-1,-1] and fast[0]>0 and max(fast)>=8 and zoom==[1,1],'steps 69, 81: a drag on START: slow one step every 12 units, quick up to 8 times that; ZOOM never faster: '+str((slow,fast,zoom)))
u.hook_del(hk)
kev(0x16a,0)
# step 56: no listening in the clip view any more: a turn, then time, plays nothing
cmds=[];stub(u,0x81087e8,lambda q:cmds.append(q.reg_read(UC_ARM_REG_R1)))
CT=M['symbols']['clip4']['clip_tick'];knob(3,-400)
for _ in range(5):clock[0]+=500;w32(u,NOW,clock[0]);call(u,CT)
check(cmds==[],'a turn in the clip view starts no playback')
knob(3,400)
# step 64: SNAP is a button in the third field (no knobs, no A)
gs=lambda:call(u,0x8120234,SET,0x180)
call(u,0x8120264,SET,0x180,0);g0=u32(u,CV+8);button(0x17e);s1=gs();button(0x17e);s2=gs()
check(page()==3 and (s1,s2)==(1,2) and u32(u,CV+8)==g0,'SNAP button in the clip view: steps as on EDIT (Off, 1/16, 1/8), the knob frame stays: '+str((s1,s2)))
check(u32(u,LINE+12)+20*160==ST,'step 116: no SOLO in the clip view (20 buttons since step 122; the mixer has SOLO): MUTE is the clip\'s alone')
refresh=[];stub(u,0x81305cc,lambda q:refresh.append(1));nr=0
hit[0]=1;button(0x182);check(page()==3 and msg()[0]==9,'UNDO there: it stays open')
u.mem_write(APP+0x739a,bytes([29]));call(u,L['edit_page_flip'],1);kp=children(u,V)
call(u,CT)
check(page()==n0 and all(V+c in kp for c in COL),'B: back to the timeline, with its buttons')
check(len(refresh)>nr,'and the timeline gets the range of the song again (stock refresh)')
u.mem_write(IN,struct.pack('<qq',BAR,2*BAR))
# B: the clip view and back
def b_key():call(u,L['edit_page_flip'],2);return page(),u32(u,CV)
at(10*BAR);check(b_key()==(3,1) and b_key()[0]==n0 and inout()==(BAR,2*BAR),'CLIP: the clip view on the take at the cursor; again: back; IN, OUT as before')
at(24*BAR+BEAT);check(b_key()==(3,3),'the cursor on another take: that one');b_key()
at(300*BAR);check(b_key()[0]==n0,'no take there: stays on the page')
base=u32(u,LINE+12);check(page()==n0 and touches(u,sum(PAGE1,[]))==[],'the page works as before')
w32(u,ST+68,3)
call(u,L['edit_page_flip'],0);at(10*BAR);b_key();was_=page();at(20*BAR);call(u,L['edit_page_flip'],2)
check(was_==3 and page()==2 and struct.unpack('<q',u.mem_read(CUR,8))[0]==8*BAR,'out of the clip view from page 2: page 2 again, the cursor on the clip when it was elsewhere')
u.mem_write(TL+0x30c0,struct.pack('<qq',0,28*BAR));w32(u,ST+100,0);w32(u,ST+68,0);call(u,L['edit_timeline_draw'],TL,CTX);u.mem_write(TL+0x30c0,struct.pack('<qq',0,28*BAR));f,up=layers();picture(f,'glow')
lit_=sum(px(f,x,y)==0x046b7a for x in range(r[0]+10,r[0]+r[2]) for y in range(rowy(0),rowy(0)+rh));clock[0]+=3500;w32(u,NOW,clock[0]);u.mem_write(TL+0x30d0,b'\0\0');call(u,L['edit_timeline_draw'],TL,CTX);again=bytes(u.mem_read(TL+0x30d0,2))
f,up=layers();still=sum(px(f,x,y)==0x046b7a for x in range(r[0]+10,r[0]+r[2]) for y in range(rowy(0),rowy(0)+rh))
at(300*BAR);u.mem_write(TL+0x30d0,b'\1\1');f,up=layers()
check(lit_>100 and still==lit_ and not any(px(f,x,rowy(0)+rh//2)==0x046b7a for x in range(r[0]+10,r[0]+r[2])),'the take at the cursor on the selected track shines (what B opens: %d px), as long as the cursor is on it; elsewhere it is drawn as the others'%lit_)
call(u,L['edit_page_flip'],0);check(page()==1,'and A goes on from there')
print(H.checks,'EDIT page checks passed; the 6 px titles are not drawn by this harness; hardware look and feel untested.')
