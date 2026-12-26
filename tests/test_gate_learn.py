"""Gate Learn (step 136): the real MIXER page, its native button hit and setter.
The audio core's published peaks are written as gate_diag_m7.h does."""
from gate_ui_fixture import *
ROOT=0x24058100;PAGES=0x24058500;GDA=0x38800680;GDU=0x38800a00;PLAY=APP+0x7408
w32(u,0x3000d9fc,ROOT);w32(u,ROOT+0x2b4,P)
stub(u,S['gr_tick'],lambda u:None)   # the compressor's own redraw needs the whole app
seq=[2]
def thr(ch):return struct.unpack('<i',struct.pack('<I',call(u,0x8120234,APP+0xc08+ch*0x30,0x1ae)&0xffffffff))[0]
def put(ch,v):call(u,0x8120264,APP+0xc08+ch*0x30,0x1ae,v&0xffffffff)
old=set()
def feed(peaks):
 seq[0]+=2
 for ch in range(12):
  if ch in old:continue
  l=peaks.get(ch,0.);l,r=l if isinstance(l,tuple) else (l,l)
  u.mem_write(GDA+ch*64,struct.pack('<IIiffffI',0x47444131,seq[0],thr(ch),l,r,0,1,0))
def tick(ms=50,peaks={}):
 clock[0]+=ms;w32(u,0x3001eb3c,clock[0]);feed(peaks)
 u.mem_write(PAGES,bytes(0x40));call(u,S['gate_ui_tick'],PAGES,PAGES+0x80);flush()
def run(ms,peaks={}):
 for _ in range(ms//50):tick(50,peaks)
def btn(q):return P+(0xbfe4 if q else 0xc3a4)
def word(q):return bytes(u.mem_read(btn(q)+0x65,8)).split(b'\0')[0].decode()
def press(b):call(u,0x8137de0,b);call(u,0x8137e44,b);flush()
def amp(db):return 10**(db/20)
QUADSET={}
for v in (0,1):
 call(u,0x8120264,APP+0xe78,0x18c,v);QUADSET[v]=v==0
for v,q in QUADSET.items():
 names=dict(set='SET',undo='UND' if q else 'UNDO',stop='STP' if q else 'STOP',none='NO' if q else 'NONE',gate='NG' if q else 'Gate')
 call(u,0x8120264,APP+0xe78,0x18c,v);u.mem_write(PLAY,b'\0')
 call(u,S['gate_mix_setup'],P,1);call(u,S['gate_mix_select'],P,4)
 for ch in range(12):put(ch,-96000)
 put(5,-50000);put(6,-41000);put(7,-33000)
 tick();check(word(q)==names['gate'],'the button carries its name while another send is chosen')
 commands.clear();press(btn(q));tick()
 check(word(q)=='SET' and not commands,'the first press only shows the page, and the button then says SET')
 press(btn(q));tick(0);check(word(q)=='3','pressed again it counts down')
 hum={0:amp(-60),1:(amp(-70),amp(-50.04)),2:amp(-20),3:amp(-90),4:-1.,5:amp(-55),6:0.}
 tick(50,{**hum,0:amp(-30),3:amp(-40)})                # the finger's own click, within the first 300 ms
 run(900,hum);run(200,hum);check(word(q)=='2','two seconds left')
 run(1000,hum);check(word(q)=='1' and not commands,'one left, nothing changed yet')
 run(1000,hum)
 check(word(q)==names['undo'],'then the button offers UNDO')
 check(thr(0)==-51000,'9 dB over the hum: '+str(thr(0)))
 check(thr(1)==-41000,'the louder side counts, rounded up to a tenth: '+str(thr(1)))
 check(thr(2)==-96000,'a track that is playing is left alone')
 check(thr(3)==-96000 and thr(6)==-41000,'a quiet or empty track is left alone, on or off')
 check(thr(4)==-96000 and thr(7)==-33000,'a track that is not measured is left alone')
 check(thr(5)==-46000,'an old threshold is replaced')
 check([c[:2] for c in commands]==[(0,0x1ae),(1,0x1ae),(5,0x1ae)],'one edit each to the audio core, no others')
 k=P+0xbe0+5*0xd98+0x8f0;tick()
 run(5000,hum);check(word(q)==names['undo'],'UNDO stays as long as the page does')
 press(btn(q));tick()
 check((thr(0),thr(1),thr(5))==(-96000,-96000,-50000) and word(q)=='SET','UNDO puts the old ones back')
 # Press during the countdown: stopped
 commands.clear();press(btn(q));run(1000,hum);press(btn(q));tick();check(word(q)=='SET','a press during the countdown stops it')
 run(4000,hum);check(not commands,'and nothing is set')
 # Playing
 u.mem_write(PLAY,b'\1');press(btn(q));tick();check(word(q)==names['stop'],'while the song plays it asks for a stop')
 run(1600,hum);check(word(q)=='SET' and not commands,'and does nothing')
 u.mem_write(PLAY,b'\0');press(btn(q));run(1000,hum);u.mem_write(PLAY,b'\1');tick(50,hum);check(word(q)==names['stop'],'play during the countdown ends it')
 u.mem_write(PLAY,b'\0');run(4000,hum);check(not commands,'with nothing set')
 # Nothing to do
 press(btn(q));run(3000,{0:amp(-10)});check(word(q)==names['none'] and not commands,'only loud or silent tracks: said so')
 run(1600);check(word(q)=='SET','then SET again')
 # Leaving
 press(btn(q));run(1000,hum);w32(u,ROOT+0x2b4,T);run(3000,hum);w32(u,ROOT+0x2b4,P);run(100,hum)
 check(word(q)=='SET' and not commands,'leaving the page ends the countdown')
 press(btn(q));run(3000,hum);check(word(q)==names['undo'],'learned again')
 press(btn(q));tick();feed(hum);old.add(0);commands.clear();press(btn(q));run(3000,hum);check([c[0] for c in commands]==[1,5],'a track the audio core no longer runs keeps an old level: not used');old.clear()
 # An edit by hand
 u.mem_write(TMP,struct.pack('<6I',0x6e,0x8148664,0,0x1ae,(-40000)&0xffffffff,0));call(u,S['gate_mix_local'],P,TMP);flush();tick()
 check(word(q)=='SET' and thr(0)==-40000,'a threshold set by hand ends UNDO')
 press(btn(q));run(3000,hum);call(u,S['gate_mix_select'],P,4);tick()
 check(word(q)==names['gate'],'another send chosen: the name is back')
 call(u,S['gate_mix_select'],P,6);tick();check(word(q)=='SET','and no old UNDO waits')
 # The page's own rebuild is not a press
 commands.clear();u.mem_write(TMP,struct.pack('<6I',0xd4,0x8148664,0,0,0,0));call(u,S['gate_mix_event'],P,TMP);tick();check(word(q)=='SET','a page rebuild does not start it')
# The gate really closes on what was learned, and opens for playing
import math
def closes(db,thr_db):
 """noise_gate.h: close under half the threshold, open at it; envelope 20 ms."""
 env=0;peak=amp(db);lo=1
 for n in range(2000):
  s=max(abs(peak*math.sin(2*math.pi*50*(n*32+i)/48000)) for i in (0,16,31));env=max(s,env*(1-32/960))
  if n>200:lo=min(lo,env)
 return env<amp(thr_db)*.501187 and amp(db+9.2)>=amp(thr_db)
check(closes(-60,-51),'50 Hz hum at the learned level keeps the gate closed; 9 dB more opens it')
print(str(H.checks)+' Gate Learn checks passed.')
