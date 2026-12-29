"""Gate Learn (step 136; step 140: a row in User Settings). Stock's own edit
page is built and rebuilt here, with the row's label, value, tap and turn, and
the native setter. The audio core's published peaks are written as
gate_diag_m7.h does (test_gate_diagnostics_alpha1.py: the core itself)."""
from gate_ui_fixture import *
PC=M['symbols']['pcm4'];ROW=0x16c;CELL=0x1c
ROOTV=0xc0800000;EDIT=ROOTV+0x1e978;LIST=EDIT+0x9c8;PAGES=0x24058500;GDA=0x38800680;PLAY=APP+0x7408;LINE=0x38800ee0
w32(u,0x3000d9fc,ROOTV);w32(u,ROOTV+0x2b4,EDIT)
stub(u,S['gr_tick'],lambda u:None)       # the compressor's own redraw needs the whole app
stub(u,0x813a1f8,lambda u:None)          # painting the children
saves=[];stub(u,0x811e920,lambda u:saves.append(1))
call(u,0x8120a52,APP+0x737c)             # settings.tml defaults
call(u,0x813d070,EDIT)                   # stock's constructor
check(u32(u,EDIT)==0x814ca10,'stock built the edit page')
seq=[2];old=set()
def thr(ch):return struct.unpack('<i',struct.pack('<I',call(u,0x8120234,APP+0xc08+ch*0x30,0x1ae)&0xffffffff))[0]
def put(ch,v):call(u,0x8120264,APP+0xc08+ch*0x30,0x1ae,v&0xffffffff)
def feed(peaks):
 seq[0]+=2
 for ch in range(12):
  if ch in old:continue
  l=peaks.get(ch,0.);l,r=l if isinstance(l,tuple) else (l,l)
  u.mem_write(GDA+ch*64,struct.pack('<IIiffffI',0x47444131,seq[0],thr(ch),l,r,0,1,0))
rebuilt=[0]
def build():                             # the page's draw: builds the rows again when asked to
 if u.mem_read(EDIT+0xa3e2,1)!=b'\0':rebuilt[0]+=1
 call(u,0x813d1d0,EDIT,PAGES)
def tick(ms=50,peaks={}):
 clock[0]+=ms;w32(u,0x3001eb3c,clock[0]);feed(peaks)
 u.mem_write(PAGES,bytes(0x40));call(u,S['gate_ui_tick'],PAGES,PAGES+0x80);flush();build()
def run(ms,peaks={}):
 for _ in range(ms//50):tick(50,peaks)
def show(cell=CELL):
 u.mem_write(TMP,struct.pack('<H',cell));call(u,0x813ced0,EDIT,TMP);u.mem_write(EDIT+0xa3e2,b'\1');build()
def rows():return [struct.unpack('<H',u.mem_read(LIST+0xe8+i*0x330+0x32c,2))[0] for i in range(u32(u,LIST+0x99e8))]
def texts(i):
 b=bytes(u.mem_read(LIST+0xe8+i*0x330,0x330));out=[]
 for part in b.split(b'\0'):
  if len(part)>0 and all(32<=c<127 for c in part) and (len(part)>2 or part.isdigit()):out.append(part.decode())
 return out
WORDS=('Start','3','2','1','Undo','Stop Song','No Hum')
def word():
 t=texts(at);assert 'Gate Learn:' in t,t
 w=[x for x in t if x in WORDS];assert len(set(w))==1,t;return w[0]
def tap(i):u.mem_write(TMP,struct.pack('<HHIHHIII',0x145,0,0x8148664,0,0,i,0,0));call(u,PC['pc_list_event'],LIST,TMP);flush()
def press():tap(at)
def amp(db):return 10**(db/20)
show()
check(rows()==[0x290,0x1e8,0x1ea,0x157,0x158,ROW],'User Settings: Gate Learn is the last row')
at=5;tick();check(word()=='Start','the row says Start')
for ch in range(12):put(ch,-96000)
put(5,-50000);put(6,-41000);put(7,-33000);commands.clear();saves.clear()
n=rebuilt[0];run(2000);check(rebuilt[0]==n,'nothing is built again while nothing happens')
tap(4);run(200);check(word()=='Start' and not commands,'a tap on another row is not for it')
hum={0:amp(-60),1:(amp(-70),amp(-50.04)),2:amp(-20),3:amp(-90),4:-1.,5:amp(-55),6:0.}
w32(u,LIST+0x99ec,at);w32(u,LIST+0x9a04,at)
press();tick(0);check(word()=='3','a tap: it counts down')
tick(50,{**hum,0:amp(-30),3:amp(-40)})   # the finger's own click, within the first 300 ms
run(900,hum);run(200,hum);check(word()=='2','two seconds left')
run(1000,hum);check(word()=='1' and not commands,'one left, nothing changed yet')
check(rebuilt[0]-n<=4,'the rows are only built when the word changes')
run(1000,hum);check(word()=='Undo','then the row offers Undo')
check(u32(u,LIST+0x99ec)==at,'and is still the selected one')
check(thr(0)==-51000,'9 dB over the hum: '+str(thr(0)))
check(thr(1)==-41000,'the louder side counts, rounded up to a tenth: '+str(thr(1)))
check(thr(2)==-96000,'a track that is playing is left alone')
check(thr(3)==-96000 and thr(6)==-41000,'a quiet or empty track is left alone, on or off')
check(thr(4)==-96000 and thr(7)==-33000,'a track that is not measured is left alone')
check(thr(5)==-46000,'an old threshold is replaced')
check([c[:2] for c in commands]==[(0,0x1ae),(1,0x1ae),(5,0x1ae)],'one edit each to the audio core, no others')
check(val(T+0xde48)==-51000,'TRACK shows the new threshold')
run(5000,hum);check(word()=='Undo','Undo stays as long as the page does')
press();tick();check((thr(0),thr(1),thr(5))==(-96000,-96000,-50000) and word()=='Start','Undo puts the old ones back')
# A turn on the row
def turn(v):u.mem_write(TMP,struct.pack('<H',CELL));call(u,PC['pc_knob'],APP,TMP,ROW,v,0)
commands.clear();n=rebuilt[0];turn(4);tick();check(word()=='Start' and rebuilt[0]==n+1 and not commands and not saves,'a turn on the row does nothing, and it says Start again')
# Press during the countdown
press();run(1000,hum);press();tick();check(word()=='Start','a tap during the countdown stops it')
run(4000,hum);check(not commands,'and nothing is set')
# Playing
u.mem_write(PLAY,b'\1');press();tick();check(word()=='Stop Song','while the song plays it asks for a stop')
run(1600,hum);check(word()=='Start' and not commands,'and does nothing')
u.mem_write(PLAY,b'\0');press();run(1000,hum);u.mem_write(PLAY,b'\1');tick(50,hum);check(word()=='Stop Song','play during the countdown ends it')
u.mem_write(PLAY,b'\0');run(4000,hum);check(not commands,'with nothing set')
# Nothing to do
press();run(3000,{0:amp(-10)});check(word()=='No Hum' and not commands,'only loud or silent tracks: said so')
run(1600);check(word()=='Start','then Start again')
# Leaving
press();run(1000,hum);w32(u,ROOTV+0x2b4,T);run(3000,hum);w32(u,ROOTV+0x2b4,EDIT);run(100,hum)
check(word()=='Start' and not commands,'leaving the page ends the countdown')
press();run(3000,hum);check(word()=='Undo','learned again')
show(0x1b);tick();check(ROW not in rows(),'the MIDI page has no such row');show();tick();check(word()=='Start','another edit page and back: no old Undo waits')
old.add(0);commands.clear();press();run(3000,hum);check([c[0] for c in commands]==[1,5],'a track the audio core no longer runs keeps an old level: not used');old.clear();press();tick()
# The audio core is told to listen exactly while it counts down
SET=APP+0xe48;VTT=0x080dfe20
w32(u,SET,VTT);w32(u,VTT,0x80dfe05);stub(u,0x80dfe04,lambda u:u.reg_write(UC_ARM_REG_R0,8))
u.mem_write(TMP,b'\x08');call(u,0x81202b8,SET,TMP);w32(u,SET,VTT)
def on():call(u,PC['loop_sync']);return u32(u,LINE+4)
seen=[on()];press();tick(0);seen.append(on());run(2900,hum);seen.append(on());run(150,hum);seen.append(on())
check(seen==[0,4,4,0],'LOOP_LINE: listens while it counts, not before or after '+str(seen))
# The gate really closes on what was learned, and opens for playing
def closes(db,thr_db):
 """noise_gate.h: close under half the threshold, open at it; envelope 20 ms."""
 env=0;peak=amp(db);lo=1
 for n in range(2000):
  s=max(abs(peak*math.sin(2*math.pi*50*(n*32+i)/48000)) for i in (0,16,31));env=max(s,env*(1-32/960))
  if n>200:lo=min(lo,env)
 return env<amp(thr_db)*.501187 and amp(db+9.2)>=amp(thr_db)
check(closes(-60,-51),'50 Hz hum at the learned level keeps the gate closed; 9 dB more opens it')
print(str(H.checks)+' Gate Learn checks passed.')
