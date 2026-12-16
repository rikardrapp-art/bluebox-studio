"""EDIT pages 1 and 2 (EDIT_PAGE.md, MARKERS.md): IN / OUT, SEL, PUNCH, LOOP,
the markers, the knobs (zoom, cursor, IN, OUT) and SNAP. The stock EDIT view is built, laid out, refreshed and drawn by
firmware code, and the stock transport writer 0x08125440 runs; substituted:
arena allocation, clip-name lookup (no SD), the M7 mailbox, UI notifications,
the hardware fill (DMA2D) and the transport set's type method. Writes
tests/edit-page-preview.png and tests/edit-page2-preview.png.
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
SELB=base+5*160;ST=base+14*160                            # SEL; struct edit_state
kids=[];c=u32(u,V+28)
while c:kids.append(c);c=u32(u,c+36)
check(base and all(b in kids for b in B) and [txt(u,b+0x34) for b in B]==['LOOP','PUNCH','<','MARK','>'] and [u32(u,b+0x14) for b in B]==[0x178,0x179,0x17a,0x17b,0x17c],'five buttons: children of the EDIT view, events 0x178..0x17c')
# titles: 6 px label text
lab=lambda q,o:bytes(q.mem_read(V+o+0x34+0x31,32)).split(b'\0')[0]
check(lab(u,COL[0])==b'SNAP' and lab(u,COL[1])==b'IN' and lab(u,COL[2])==b'OUT','titles SNAP, IN, OUT: '+str([lab(u,o) for o in COL]))
check(all(rect(u,V+o+0x34)[1::2]==rect(s,V+o+0x34)[1::2] for o in COL),'titles keep their height')
t0=rect(s,V+COL[0]+0x34);bottom=rect(s,V+COL[0]+0x164)[1]
vals=[rect(u,V+o+0xc4) for o in COL];STARTB=V+COL[0]+0xc4;pe=rect(u,B[1])
rows=sorted({r[1] for r in vals+[rect(u,b) for b in B]})
check(len(rows)==3 and rows[0]==bottom and vals[1][1]+vals[1][3]==t0[1] and all(r[3]>=40 and r[2]>=40 for r in vals+[rect(u,b) for b in B+[SELB,base+6*160,base+13*160]]),'three rows, every button at least 40 x 40 px (9 mm), between the bottom and the titles: '+str(rows))
tiles=lambda q,r_:all(a[0]+a[2]+1==b[0] for a,b in zip(r_,r_[1:])) and r_[0][0]==0 and r_[-1][0]+r_[-1][2]==290 and len({x[1] for x in r_})==1
sr=rect(u,SELB);RNG=base+13*160;sn1,rg1=rect(u,base+6*160),rect(u,RNG)
check(tiles(u,[sn1,vals[1],sr,vals[2]]) and tiles(u,[rect(u,B[2]),rect(u,B[3]),rect(u,B[4]),rg1,vals[0]]) and tiles(u,[rect(u,B[1]),rect(u,B[0])]),'row 1: SNAP IN SEL OUT; row 2: < MARK > <-> START; row 3: PUNCH LOOP')
check(txt(u,RNG+0x34)=='<->' and u32(u,RNG+0x14)==0x185 and rg1[0::2]==sr[0::2] and rg1[1]+rg1[3]+1==sr[1],'<-> right under SEL, between IN and OUT: '+str((sr,rg1)))
check([rect(u,V+o+0x34)[0::2] for o in COL]==[(v[0],v[2]) for v in (sn1,vals[1],vals[2])],'the titles stand over SNAP, IN and OUT')
check(txt(u,SELB+0x34)=='SEL' and u32(u,SELB+0x14)==0x17d and SELB in kids and sr[1]==vals[1][1] and sr[1]+sr[3]==t0[1]+t0[3],'SEL (event 0x17d) over the value row and the titles (%d x %d px)'%(sr[2],sr[3]))
def children(q,g):
 out=[];c=u32(q,g+28)
 while c:out.append(c);c=u32(q,c+36)
 return out
check(V+COL[1]+0x164 in children(s,V+COL[1]) and V+COL[1]+0x164 not in children(u,V+COL[1]) and V+COL[2]+0x164 not in children(u,V+COL[2]) and V+COL[0]+0x164 not in children(u,V+COL[0]),'stock Enable buttons unlinked: not drawn, not touched (PUNCH sets both)')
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
PAGE1=B+[SELB,RNG,base+6*160]+[V+o+0xc4 for o in COL]
PAGE2=[base+i*160 for i in range(2,12)]+[RNG]+[V+o+0xc4 for o in COL]
t1=touches(u,PAGE1);call(u,L['edit_page_flip'],0);t2=touches(u,PAGE2);call(u,L['edit_page_flip'],0);t3=touches(u,PAGE1)
check(not t1 and not t2 and not t3,'a touch anywhere on a button reaches that button, page 1, page 2 and page 1 again: '+str((t1,t2,t3)))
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
# markers, edges of active takes on the selected track), one per click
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
# page 2 (A on EDIT): SNAP, IN / OUT on the snap grid; LOOP / PUNCH stay on bars
check(u32(u,LINE+24)==L['edit_page_flip']|1 and base+6*160 in children(u,V),'A hook left for pc_m4 (LOOP_LINE spare[0]); SNAP on page 1 too')
SN=base+6*160;iv=rect(u,V+COL[1]+0xc4);sv=rect(u,STARTB);play_val=sn1
def page():return u32(u,ST)
nav=[rect(u,b) for b in B[2:]]
E=[base+i*160 for i in range(7,12)]   # COPY CUT PASTE UNDO SPLIT
call(u,L['edit_page_flip'],0)
kp=children(u,V);kc=children(u,V+COL[0])
check(all(e in kp for e in E) and [txt(u,e+0x34) for e in E]==['COPY','CUT','PASTE','UNDO','SPLIT'] and [u32(u,e+0x14) for e in E]==[0x17f,0x180,0x181,0x182,0x183],'page 2: COPY CUT PASTE UNDO SPLIT (events 0x17f..0x183)')
re=[rect(u,e) for e in E];pv=rect(u,V+COL[1]+0xc4);ov=rect(u,V+COL[2]+0xc4)
o_=[re[4]]+re[:4];check(o_[0][0]==play_val[0] and all(a[0]+a[2]+1==b[0] for a,b in zip(o_,o_[1:])) and o_[4][0]+o_[4][2]==ov[0]+ov[2] and len({x[1] for x in o_})==1 and all(x[2]>=12*len(t)+2 for x,t in zip(o_,('SPLIT','COPY','CUT','PASTE','UNDO'))) and min(x[3] for x in o_)>=40,'SPLIT COPY CUT PASTE UNDO in one row over the whole width, each wider than its word: '+str(o_))
check(page()==2 and SN in kp and B[0] not in kp and B[1] not in kp and V+COL[0]+0xc4 in kc and V+COL[0]+0x164 not in kc and lab(u,COL[0])==b'SNAP' and rect(u,SN)==sn1 and rect(u,RNG)==rg1 and [rect(u,V+o+0xc4) for o in COL]==vals and all(b in kp for b in B[2:]+[SELB,RNG]) and rect(u,SELB)==sr and [rect(u,b) for b in B[2:]]==nav,'page 2: rows 1 and 2 exactly as on page 1, PUNCH and LOOP hidden')
names=[]
for i in range(5):names.append(txt(u,SN+0x34));button(0x17e)
check(names==['BAR','1/4','1/8','1/16','OFF'] and get(0x180)==0,'SNAP steps Bar, 1/4, 1/8, 1/16, Off (project setting 0x180): '+str(names))
def turn(k,d):knob(k,d)
call(u,0x8120264,SET,0x180,3);at(3*BAR)
for d in DELTAS[:6]:turn(1,d)
v=M_()
check(v!=3*BAR and (v-3*BAR)%240==0 and abs(v-3*BAR)<BAR,'SNAP 1/16: the cursor steps sixteenths (%d ticks moved)'%(v-3*BAR))
call(u,0x8120264,SET,0x180,4);at(3*BAR+7);turn(1,800)
v=M_()
check(v>3*BAR+7 and (v-3*BAR-7)%15==0,'SNAP Off: fine steps of 1/64 note, off the grid')
call(u,0x8120264,SET,0x180,2)
call(u,0x8120264,SET,0x17d,1);u.mem_write(IN,struct.pack('<qq',3*BAR+BEAT,5*BAR+3*BEAT))
ui=[];stub(u,0x8123818,lambda q:None);stub(u,0x813c384,lambda q:ui.append(struct.unpack('<H',q.mem_read(q.reg_read(UC_ARM_REG_R1),2))[0]))
u.mem_write(APP+0x739a,bytes([8]));call(u,M['symbols']['pcm4']['pc_button_a'],APP,0)
check(page()==2,'A on another page (MAIN) leaves EDIT alone')
u.mem_write(APP+0x739a,bytes([29]));call(u,M['symbols']['pcm4']['pc_button_a'],APP,0)
check(page()==1 and ui[-1]==0xce,'A on EDIT (page 29): pc_button_a flips the page and shows the view again (UI event 0xce)')
kp=children(u,V)
check(not any(e in kp for e in E),'page 1: no edit buttons')
check(page()==1 and SN in kp and B[0] in kp and B[1] in kp and V+COL[0]+0xc4 in children(u,V+COL[0]) and lab(u,COL[0])==b'SNAP','A again: page 1 as before')
check(struct.unpack('<qq',u.mem_read(IN,16))==(3*BAR+BEAT,5*BAR+3*BEAT),'back on page 1 with LOOP on: IN / OUT stay exact (no rounding to bars)')
call(u,0x8120264,SET,0x17d,0);u.mem_write(IN,struct.pack('<qq',3*BAR+BEAT,3*BAR+2*BEAT));u.mem_write(APP+0x7401,b'\0\0')
button(0x179);button(0x178)
check(u.mem_read(APP+0x7401,2)==b'\1\1' and get(0x17d)==1 and struct.unpack('<qq',u.mem_read(IN,16))==(3*BAR+BEAT,3*BAR+2*BEAT),'PUNCH and LOOP on: IN / OUT untouched')
button(0x179);button(0x178)
# taps on the values: the play position on the SNAP grid (stock opened a time entry box)
call(u,0x8120264,SET,0x180,1);at(6*BAR+BEAT+300);button(0x171)
at(9*BAR+2*BEAT+500);button(0x172);at(2*BAR+100);button(0x170)
check(struct.unpack('<qq',u.mem_read(IN,16))==(6*BAR+BEAT,9*BAR+3*BEAT) and struct.unpack('<q',u.mem_read(APP+0x73e8,8))[0]==2*BAR,'tap IN / OUT / START: set to the cursor on the 1/4 grid (7:2, 10:4, 3:1)')
on=lambda:u.mem_read(APP+0x7400,1)[0];seen=[(on(),txt(u,STARTB+0x34),lit(STARTB))];button(0x170);seen.append((on(),txt(u,STARTB+0x34),lit(STARTB)));at(4*BAR);button(0x170);seen.append((on(),txt(u,STARTB+0x34),lit(STARTB)));at(5*BAR);button(0x170);seen.append((on(),txt(u,STARTB+0x34),lit(STARTB)))
check(seen==[(1,'3:1',1),(0,'START',0),(1,'5:1',1),(1,'6:1',1)],'START: on at the cursor; again there: off, it says START; elsewhere: on there, or moved: '+str(seen))
button(0x170)
u.mem_write(APP+0x7408,b'\1');u.mem_write(ENG+0x78b0,struct.pack('<q',12*BAR+10));button(0x171)
check(pin()==12*BAR,'playing: tap IN takes where it plays')
u.mem_write(APP+0x7408,b'\0');call(u,0x8120264,SET,0x180,0)
# SEL: the edges of the take heard at the cursor on the selected track
def asset(i,track,start,end,take,play=1):
 a=APP+0xef8+i*20;call(u,0x8120202,a,8)
 for k,v in ((0x164,track),(0x166,start),(0x167,end),(0x169,take),(0x16d,play),(0x16e,i)):call(u,0x812028e,a,k,v)
 nb=0x24016000+i*16;u.mem_write(nb,b'T%d.WAV\0'%i);w32(u,a+16,nb)   # its file name (a free take has none)
asset(0,0,4*BAR,9*BAR,1);asset(1,0,5*BAR+BEAT,7*BAR,2);asset(2,1,0,20*BAR,3);asset(3,0,6*BAR,8*BAR,4,play=0)
inout=lambda:struct.unpack('<qq',u.mem_read(IN,16));STORE=u32(u,ST+64);chosen=lambda:u32(u,STORE+SELOFS)-1
SELOFS=4+64+5*4+3*4+24
u.mem_write(IN,struct.pack('<qq',BAR,2*BAR));u.mem_write(SEL,struct.pack('<H',0));at(6*BAR+500);button(0x17d)
check(chosen()==1 and inout()==(BAR,2*BAR),'SEL: the newest take heard at the cursor is selected (take 2; a take with Play off is skipped); IN, OUT stay')
button(0x185);check(chosen()==1 and inout()==(5*BAR+BEAT,7*BAR),'<->: IN / OUT on its exact edges (6:2-8:1), it stays selected')
button(0x185);check(chosen()==1 and inout()==(0,0),'<-> again: no range');button(0x185)
button(0x17d);check(chosen()==-1 and inout()==(5*BAR+BEAT,7*BAR),'SEL on the selected take: none selected, IN, OUT stay')
button(0x185);check(u32(u,ST+104)==12 and inout()==(5*BAR+BEAT,7*BAR),'<-> with none selected: NOTHING')
button(0x17d);at(8*BAR);button(0x17d);check(chosen()==0,'the cursor on another take: SEL selects that one');button(0x185)
u.mem_write(SEL,struct.pack('<H',1));button(0x17d);check(chosen()==2 and inout()==(4*BAR,9*BAR),'another track: the range stays for a CUT there, SEL selects its take')
u.mem_write(SEL,struct.pack('<H',0));w32(u,STORE+SELOFS,0);at(12*BAR);button(0x17d);check(chosen()==-1 and u32(u,ST+104)==12 and inout()==(4*BAR,9*BAR),'SEL in a gap: NOTHING')
at(8*BAR);button(0x17d);check(chosen()==0,'(selected)');button(0x171);check(chosen()==-1 and inout()[0]==8*BAR,'a tap on IN: the range is what CUT takes now, no take selected')
asset(4,0,-BAR,2*BAR,5);at(BAR);button(0x17d);button(0x185);check(inout()==(0,2*BAR),'a recording with a count-in (starts before bar 1): IN at 1:1')
w32(u,STORE+SELOFS,0)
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
# draw
call(u,0x8120264,SET,MARK_IDS[0],(8+1)|((20+1)<<15));u.mem_write(IN,struct.pack('<qq',4*BAR,6*BAR));call(u,0x8120264,SET,0x17d,1)
u.mem_write(TL+0x30c0,struct.pack('<qq',0,16*BAR));u.mem_write(TL+0x30d0,b'\1\1')
for q in range(12):   # the fixture's channel sets are empty: give each Arm and Mute
 e=0x24019000+q*16;u.mem_write(e,struct.pack('<HHiHHi',0x162,0,int(q==1),0x160,0,0))
 c=APP+0xc08+q*0x30;w32(u,c+4,e);u.mem_write(c+10,struct.pack('<HH',2,2))
u.mem_write(TL+0x30e0,bytes(12))
FB=0xc0180000;CTX=0x24012000;SURF=CTX+0x100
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
call(u,0x8120264,SET,0x180,3);call(u,L['edit_page_flip'],0);u.mem_write(TL+0x30d0,b'\1\1')
u.mem_write(FB,bytes(320*240*4));call(u,0x813a1f8,V,CTX)
Image.frombytes('RGBA',(320,240),bytes(u.mem_read(FB,320*240*4)),'raw','BGRA').convert('RGB').resize((960,720),Image.Resampling.NEAREST).save(ROOT/'tests/edit-page2-preview.png')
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
check(a==(0,8) and b==(6,8) and c==(2,8) and d==(0,24),'8 bars wide: bar 7 stays; past 7/8 (7:3) the view jumps to start at bar 7 (an eighth before, on a bar line); before the view it jumps back; zoom 0 (the song ends at 21) grows to 24 when the position is at 21: '+str((a,b,c,d)))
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
u=view(patched,L['edit_page_build']);ST=u32(u,LINE+12)+14*160;w32(u,TL+0x30d8,6)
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
check(follow==[16,20,44,16],'the cursor after the end widens ALL just enough, and back with it: '+str(follow))
whole(8,29)
check(bl_target(patched,0x8130096)==L['edit_timeline_cursor'] and bl_target(stock,0x8130096)==0x812fe0c,'the cursor placement goes through the page')
ticks=[]
for i in range(5):at(8*BAR+i*240);u.mem_write(0x24015020,struct.pack('<q',8*BAR));call(u,L['edit_timeline_cursor'],TL,0x24015020);ticks.append(struct.unpack('<q',u.mem_read(TL+0x30b8,8))[0]-8*BAR)
check(ticks==[0,240,480,720,960],'the cursor is drawn at the exact sixteenth (stock: the nearest beat): '+str(ticks))
check(u32(u,TL+0x30dc)==9,'6 tracks: rows 9 px high (stock 4)')
stub(u,0x8101408,fill2);u.mem_write(CTX,b'\1\1\0\0'+struct.pack('<I',SURF));u.mem_write(SURF,struct.pack('<IHHBBH',FB,320,240,1,1,4))
for q in range(12):
 e=0x24019000+q*16;u.mem_write(e,struct.pack('<HHiHHi',0x162,0,0,0x160,0,0));c=APP+0xc08+q*0x30;w32(u,c+4,e);u.mem_write(c+10,struct.pack('<HH',2,2))
def draw():fills.clear();u.mem_write(CTX,b'\1');call(u,L['edit_timeline_draw'],TL,CTX);return list(fills)
before=draw();at(12*BAR);button(0x17b);after=draw();r=rect(u,TL);mx=r[0]+10+int(12*BAR*(r[2]-15)/(32*BAR))
line=lambda f:[x for x in f if x[0]==1 and x[1]==r[3] and x[2]==mx]
check(marks()==[48] and len(line(after))>len(line(before)),'MARK at bar 13: a line over the whole height there')
msg=lambda:(u32(u,ST+104),u32(u,ST+100)!=0)
hit=[0];stub(u,L['clip_button'] if 'clip_button' in L else M['symbols']['clip4']['clip_button'],lambda q:q.reg_write(UC_ARM_REG_R0,hit[0]))
stub(u,0x81305cc,lambda q:None);seen=[]
for h in (1,0):
 hit[0]=h
 for b in range(0x17f,0x183):button(b);seen.append(msg()[0])
u.mem_write(APP+0x7408,b'\1');w32(u,0x3000a894,ENG);button(0x180);seen.append(msg()[0]);u.mem_write(APP+0x7408,b'\0')
check(seen==[6,7,8,9,12,12,12,12,11] and msg()[1],'COPY, CUT, PASTE, UNDO say what they did, NOTHING, or STOP FIRST while playing')
# reported on hardware (step 30): one point alone, LOOP with PUNCH, a selected armed track
def paint():
 u.mem_write(FB,bytes(320*240*4));u.mem_write(CTX,b'\1\1');u.mem_write(TL+0x30d0,b'\1\1');call(u,L['edit_timeline_draw'],TL,CTX)
 return bytes(u.mem_read(FB,320*240*4))
def px(f,x,y):return struct.unpack_from('<I',f,((239-y)*320+x)*4)[0]&0xffffff
def picture(f,name):
 import os
 if os.environ.get('PREVIEW'):Image.frombytes('RGBA',(320,240),f,'raw','BGRA').convert('RGB').resize((960,720),Image.Resampling.NEAREST).save(os.environ['PREVIEW']+'/'+name+'.png')
bx=lambda b:r[0]+10+int(b*BAR*(r[2]-15)/(32*BAR))
mid=r[1]+8+2                                          # a row gap, over the ruler
call(u,0x8120264,SET,0x17d,0);u.mem_write(APP+0x7401,b'\0\0');call(u,0x8120264,SET,MARK_IDS[0],0)
at(20*BAR)
def points(a,b):u.mem_write(IN,struct.pack('<qq',a*BAR,b*BAR));return paint()
def cols(f,b):return [px(f,bx(b)+d,r[1]+r[3]//2) for d in (-1,0,1)]
none=points(0,0);f=points(5,0);picture(f,'in');feet=[px(f,bx(5)+d,r[1]+r[3]-1) for d in (-3,4)]
check(cols(none,5)[1]!=0xaaaaaa and cols(f,5)[1]==cols(f,5)[2]==0xaaaaaa and feet[0]!=0xaaaaaa and feet[1]==0xaaaaaa,'IN alone shows at once: a bracket open to the right')
f=points(9,4);picture(f,'both');feet=[px(f,bx(4)+d,r[1]+r[3]-1) for d in (-4,3)]
check(cols(f,9)[1]==0xaaaaaa and cols(f,4)[1]==0xaaaaaa and feet[0]==0xaaaaaa and feet[1]!=0xaaaaaa,'OUT before IN: both points show, OUT open to the left')
area=lambda f:{px(f,bx(6)+3,y) for y in range(r[1]+9,r[1]+r[3]-6)}
seen={}
for lo in (0,1):
 for pu in (0,1):
  call(u,0x8120264,SET,0x17d,lo);u.mem_write(APP+0x7401,bytes([pu,pu]));f=points(4,9);seen[lo,pu]=area(f);picture(f,'range%d%d'%(lo,pu))
cy,rd=0x046b7a,0xbb2222
check(cy in seen[1,0] and rd not in seen[1,0] and rd in seen[0,1] and cy not in seen[0,1] and {cy,rd}<=seen[1,1] and not {cy,rd}&seen[0,0],'LOOP cyan, PUNCH red, both: cyan and red together, neither: grey')
sel=u32(u,APP+0x7398)&0xffff;box=lambda f,i:{px(f,x,y) for x in range(r[0]+1,r[0]+9) for y in range(r[1]+r[3]-1-(i+1)*(u32(u,TL+0x30dc)+2)+1,r[1]+r[3]-1-(i+1)*(u32(u,TL+0x30dc)+2)+1+u32(u,TL+0x30dc))}
other=(sel+1)%6;got=[]
for arm in (0,1):
 for i in (sel,other):call(u,0x8120264,APP+0xc08+i*0x30,0x162,arm)
 f=paint();got.append((box(f,sel)-{0},box(f,other)-{0}));picture(f,'arm%d'%arm)
check(got==[({0xffffff},{0x666666}),({0xffffff,0xff0000},{0xff0000})],'boxes: selected white, selected and armed white with a red core, only armed red: '+str(got))
# reported on hardware (steps 29-34): markers work but never show. The screen is
# two layers: the lower drawn with ctx {1,0}, then the upper, cleared, with {0,1}
def layers():
 out=[];u.mem_write(TL+0x30d0,b'\1\1')
 for flags in (b'\1\0',b'\0\1'):
  u.mem_write(FB,bytes(320*240*4));u.mem_write(CTX,flags);call(u,L['edit_timeline_draw'],TL,CTX);out.append(bytes(u.mem_read(FB,320*240*4)))
 low,up=out
 return b''.join(up[k:k+4] if up[k+3] else low[k:k+4] for k in range(0,len(low),4)),up
call(u,0x8120264,SET,0x17d,0);u.mem_write(APP+0x7401,b'\0\0');u.mem_write(IN,struct.pack('<qq',5*BAR,0))
for k in MARK_IDS:call(u,0x8120264,SET,k,0)
at(12*BAR);button(0x17b);at(20*BAR);w32(u,ST+100,0)
f,up=layers();picture(f,'layers')
ink=sum(1 for k in range(3,len(up),4) if up[k])
column=[px(f,bx(12),y) for y in range(r[1],r[1]+r[3])]
check(marks()==[48] and column.count(0xffff00)>r[3]*3//4 and px(f,bx(5),r[1]+r[3]//2)==0xaaaaaa and ink<r[2]*r[3]//4,'both layers as on the screen: the marker at bar 13 (%d of %d px yellow) and IN alone show through the upper layer (%d px of it used)'%(column.count(0xffff00),r[3],ink))
button(0x180);f,up=layers();picture(f,'word')
check(sum(px(f,x,y)==0xffffff for x in range(r[0]+10,r[0]+r[2]) for y in range(r[1]+10,r[1]+r[3]))>60,'the word that CUT says shows too')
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
check(row(f,bx(8)+1,bx(12)-1)=={0x56565a} and px(f,bx(8),mid0)==0x9455fa and px(f,bx(12)-1,mid0)==0x9455fa,'a newer take covers the one under it: plain fill, only its own frame')
under={px(f,x,y) for x in range(bx(8)+2,bx(12)-2) for y in range(rowy(0)+1,rowy(0)+rh-1)};check(under=={0x56565a},'nothing of the lower frame shows through')
check(px(f,bx(26)-1,mid0)==px(f,bx(26),mid0)==0x9455fa,'a split shows: the edges of both pieces')
check([px(f,bx(b),rowy(1)+rh//2) for b in (8,12,16,20,24)]==[0]*5,'a line at each lap of a looping clip')
stub(u,0x813a414,lambda q:None)
def tap(x,y):clock[0]+=2000;w32(u,NOW,clock[0]);u.mem_write(PT,struct.pack('<ii',x,y));call(u,u32(u,u32(u,TL)+16),TL,PT);w32(u,TL+0x30d4,0)
tap(bx(10),rowy(0)+2);check(chosen()==1 and inout()==(0,0),'one tap on a take selects it, IN and OUT stay')
f,up=layers();picture(f,'selected')
check(row(f,bx(8)+2,bx(12)-2)=={0x09d7f5} and 0x09d7f5 not in row(f,bx(1),bx(7)),'the selected take is cyan, the one under it is not')
tap(bx(25),rowy(0)+2);f,up=layers();line=[px(f,x,mid0) for x in range(bx(24),bx(28))]
check(chosen()==3 and line.count(0x09d7f5)>=bx(26)-bx(24)-4 and line[bx(26)-bx(24)+2]==0x56565a,'one of two takes side by side: only that one is cyan')
tap(bx(10),r[1]+2);check(chosen()==3,'a tap on the ruler: only the cursor');tap(bx(2),rowy(1)+2);check(chosen()==-1,'a tap where no take is: none selected')
u.mem_write(SEL,b'\0\0')
at(16*BAR);button(0x17b);call(u,0x8120264,SET,0x180,0);u.mem_write(APP+0x7400,b'\0');at(22*BAR);button(0x170);f,up=layers();picture(f,'start')
col=lambda b:[px(f,bx(b),y) for y in range(r[1]+9,r[1]+r[3]-1)]
check(col(16).count(0xffff00)>=len(col(16))-1,'the marker line runs over the takes, unbroken: %d of %d'%(col(16).count(0xffff00),len(col(16))))
check(col(22).count(0x22bb22)>=len(col(22))-1,'START: a green line at bar 23')
call(u,0x8120264,APP+0xc08,0x160,1);call(u,L['edit_timeline_draw'],TL,CTX);f,up=layers();picture(f,'mute')
check(row(f,bx(1)+2,bx(7)-2)=={0x444444},'a muted track: its takes are grey')
button(0x183);check(msg()[0] in (10,12),'SPLIT says what it did')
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
five=[base+i*160 for i in (2,6,10,12,4)];kp=children(u,V);fr=[rect(u,b) for b in five]
check([b for b in kp if base<=b<ST]!=[] and set(b for b in kp if base<=b<ST)==set(five) and not any(V+c in kp for c in COL),'only < SNAP UNDO SET > are left')
check(all(a[0]+a[2]+1==b[0] for a,b in zip(fr,fr[1:])) and all(x[3]>=40 and x[2]>=12*len(txt(u,b+0x34))+2 for x,b in zip(fr,five)),'five buttons in a row, wider than their words: '+str(fr))
check(touches(u,five)==[],'every one takes its touches over all of it')
w32(u,ST+100,0);w32(u,ST+68,0);f,up=layers();picture(f,'clip-view')
kx,ky,kw,kh=struct.unpack('<4i',u.mem_read(CV+60,16))
vt=struct.unpack('<ii',u.mem_read(CV+16,8));check(vt[0]<=8*BAR and vt[0]+vt[1]>=12*BAR and struct.unpack('<qq',u.mem_read(TL+0x30c0,16))==vt,'the timeline shows all of it: '+str((vt[0]/BAR,vt[1]/BAR)))
quad=lambda i,j:sum(px(f,x,y)==0x09d7f5 for x in range(kx+i*kw//2,kx+kw//4+i*kw//2) for y in range(ky+j*kh//2,ky+(j+1)*kh//2))
check(all(quad(i,j)>=9 for i in (0,1) for j in (0,1)),'four knobs, two to the left and two to the right: '+str([quad(i,j) for i in (0,1) for j in (0,1)]))
check(all(px(f,x,r[1]-1)==0 for x in range(kx,kx+kw)),'nothing hangs down under the timeline')
check(max(y for x in range(kx,kx+kw) for y in range(ky,ky+kh) if px(f,x,y))<r[1] and ky>fr[0][1]+fr[0][3]-1,'the knobs stand between the timeline and the buttons')
button(0x184);w32(u,ST+100,0);f,up=layers();picture(f,'clip-view-2');check(u32(u,CV+8)==1 and lit(five[3]),'SET: the other four values, lit')
button(0x184)
button(0x17c);check(u32(u,CV)==3,'>: the next take on the track (bar 25)');button(0x17a);check(u32(u,CV)==1,'<: back')
button(0x17a);button(0x17a);check(u32(u,CV)==0 and msg()[0]==12,'<: the take under it; nothing before that');button(0x17c)
tick=lambda b:r[0]+10+int((b*BAR-vt[0])*(r[2]-15)/vt[1])+1
u.mem_write(PT,struct.pack('<ii',tick(10.25),r[1]+40));call(u,L['edit_timeline_touch'],TL,PT);call(u,0x8120264,SET,0x180,1)
call(u,L['edit_timeline_touch'],TL,PT);cur=struct.unpack('<q',u.mem_read(CUR,8))[0]
check(cur==10*BAR+BEAT and struct.unpack('<H',u.mem_read(SEL,2))[0]==0,'a touch moves the cursor on the SNAP grid (1/4: 11:2) and keeps the track')
knob(3,400);knob(3,400);check(u32(u,CV+12)==1 and struct.unpack('<i',u.mem_read(CV+20,4))[0]<vt[1],'the lower right knob zooms in')
w32(u,ST+100,0);w32(u,ST+68,0);f,up=layers();picture(f,'clip-view-zoom')
refresh=[];stub(u,0x81305cc,lambda q:refresh.append(1));nr=0
u.mem_write(APP+0x739a,bytes([29]));call(u,L['edit_page_flip'],0);kp=children(u,V)
check(page()==n0 and all(V+c in kp for c in COL) and five[3] not in kp and rect(u,five[1])[2]!=fr[1][2],'A: back to the page it came from, with its buttons')
check(len(refresh)>nr,'and the timeline gets the range of the song again (stock refresh)')
w32(u,STORE+SELOFS,0);clock[0]+=2000;w32(u,NOW,clock[0]);at(10*BAR);u.mem_write(IN,struct.pack('<qq',BAR,2*BAR));n1=page()
def quick_sel():
 button(0x17d);clock[0]+=250;w32(u,NOW,clock[0]);button(0x17d);return page(),chosen(),inout()
check(n1==n0 and quick_sel()==(n0,-1,(BAR,2*BAR)),'SEL twice, quickly: selected and not again, no clip view')
u.mem_write(TL+0x30c0,struct.pack('<qq',0,28*BAR))          # (the stock refresh that does it is stubbed)
clock[0]+=2000;w32(u,NOW,clock[0]);tap(bx(25),rowy(0)+2);at(22*BAR)
# B: the clip view and back
def b_key():call(u,L['edit_page_flip'],1);return page(),u32(u,CV)
check(b_key()==(3,3) and b_key()[0]==n0 and chosen()==3,'B: the clip view on the selected take; B again: back, still selected')
w32(u,STORE+SELOFS,0);at(10*BAR);check(b_key()==(3,1) and chosen()==1 and inout()==(BAR,2*BAR),'nothing selected: the take at the cursor, selected then; IN, OUT as before')
call(u,L['edit_page_flip'],0);check(page()==n0,'A leaves it too')
w32(u,STORE+SELOFS,0);at(300*BAR);check(b_key()[0]==n0 and chosen()==-1,'no take there: stays on the page')
call(u,L['edit_page_flip'],0);call(u,L['edit_page_flip'],0)
check(page()==n0 and touches(u,PAGE2 if n0==2 else PAGE1)==[],'the pages work as before')
print(H.checks,'EDIT page checks passed; the 6 px titles are not drawn by this harness; hardware look and feel untested.')
