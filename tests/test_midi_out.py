"""USB MIDI out probe (m1) under Unicorn (../../EXPLORATION.md).
Runs the stock MIDI-out flush (0x08103dc8: USB-out ring -> TX slot), the
patched converter, and the stock USB-host MIDI SOF handler (0x0810596c) up to
Transmit, with the probe driven through pc_main. No USB hardware: the class
pData/endpoint are set by hand and the RTOS message post is stubbed.
"""
from firmware_harness import *
import firmware_harness as H

PC=M['symbols']['pcm4']
PORT=0x30002c50;RING=PORT+0x5070;RING_R=PORT+0x5570;RING_W=PORT+0x5574
SLOT=PORT+0x6180;SLOT_R=PORT+0x6d88;SLOT_W=PORT+0x6d8c
CLASS_DATA=0x300000b4;HANDLE=0x3000a854;PHOST=0x30009fe8
SESSION=0x300173d0;NOW=0x3001eb3c;LOADNAME=0x3001734c;LOADBUF=0x24012000

def push(u,msgs,cable=0):
 w=u32(u,RING_W)
 for i,m in enumerate(msgs):u.mem_write(RING+((w+i)&0xff)*5,bytes(m[:3]+[0]*(3-len(m)))+bytes([cable,len(m)]))
 w32(u,RING_W,w+len(msgs))
def flush(u):
 call(u,0x8103dc8,PORT)
 w=u32(u,SLOT_W)
 if w==0:return b''
 s=(w-1)&3;n=struct.unpack('<H',u.mem_read(SLOT+s*0x302+0x300,2))[0]
 return bytes(u.mem_read(SLOT+s*0x302,n))
def packets(b):return [tuple(b[i:i+4]) for i in range(0,len(b),4)]

# 1. Converter: stock drops CC/PC/pitch bend, patched passes every channel message.
msgs=[[0x90,60,100],[0xbe,1,64],[0xce,5],[0xe0,0,64],[0x80,60,0],[0xf8],[0xf0],[0xfa]]
want_patched=[(9,0x90,60,100),(0xb,0xbe,1,64),(0xc,0xce,5,0),(0xe,0xe0,0,64),(8,0x80,60,0),(0xf,0xf8,0,0),(0xf,0xfa,0,0)]
want_stock=[(9,0x90,60,100),(8,0x80,60,0),(0xf,0xf8,0,0),(0xf,0xfa,0,0)]
for image,want,label in ((stock,want_stock,'stock'),(patched,want_patched,'patched')):
 u=machine(image);push(u,msgs);got=packets(flush(u))
 check(got==want,label+' converter: '+' '.join('%x:%02x'%(p[0],p[1]) for p in got))
 check(u32(u,RING_R)==u32(u,RING_W),label+' flush drains the USB-out ring')
u=machine(patched);push(u,[[0xbe,1,64],[0xf8]],cable=2);got=packets(flush(u))
check(got==[(0x2b,0xbe,1,64),(0x2f,0xf8,0,0)],'patched converter: MidiMsg byte 3 = USB cable (cable 2: 2b/2f)')
check(len(M['patches'])==len({p['offset'] for p in M['patches']}),'patch offsets unique')
p=[x for x in M['patches'] if x['address']==0x08103c3e]
check(len(p)==1,'one patch at the converter type check 0x08103c3e')

u=machine(patched);push(u,[[0xf0,0,0x20],[0x29,2,0xe],[0x10,1,0xf7]],cable=0x82)
w=u32(u,RING_W);u.mem_write(RING+((w-1)&0xff)*5+3,bytes([0xb2]))  # last packet: CIN 7
check(packets(flush(u))==[(0x24,0xf0,0,0x20),(0x24,0x29,2,0xe),(0x27,0x10,1,0xf7)],'patched converter: raw SysEx packets (byte 3 = 0x80 | CIN-4 << 4 | cable)')

# 2. m2 through pc_main: a real MIDI map in the session, values in the stock
#    tag tables, ranges from the stock parameter definitions; USB transfers
#    are completed by hand after the stock SOF handler hands them to Transmit.
MAP=0x3001d2c8;ITEMS=0xc0300000;DEFS=0x3001eb30;VIDPID=0x3000a316
def table_init(u,addr,kind):
 u.mem_write(0x24010000,bytes([kind]));call(u,0x81202b8,addr,0x24010000);w32(u,addr,0x814ae3c)
def taddr(cell):return SESSION+(0xc08+cell*0x30 if cell<12 else 0xe78+(cell-0x0c)*0x10 if cell<=0x12 else 0xe48+(cell-0x14)*0x10)
def m2_machine():
 u=machine();heap=[0xc0100000]
 def alloc(u):
  a=heap[0];heap[0]=(a+u.reg_read(UC_ARM_REG_R0)+15)&~15;u.reg_write(UC_ARM_REG_R0,a)
 stub(u,0x8103128,alloc)
 u.mem_write(0x30000000,bytes(u.mem_read(0x0814d230,0xec)))  # M4 .data (startup copy)
 call(u,0x8134cb8,0)
 for c in range(12):table_init(u,taddr(c),1)
 table_init(u,taddr(0x0c),2)
 for c in range(0x0d,0x13):table_init(u,taddr(c),3)
 table_init(u,taddr(0x14),4);table_init(u,taddr(0x15),5);table_init(u,taddr(0x16),8)
 stub(u,0x8100730,lambda u:None)
 stub(u,0x811b78a,lambda u:None)  # RTOS message post from Transmit
 w32(u,LOADNAME,LOADBUF);u.mem_write(LOADBUF,b'\0')
 w32(u,PHOST+0x540,0x30000098)
 return u
u=m2_machine()
check(u32(u,0x30000098)==0x08145d38 and u32(u,0x300000b4)==0,'USBH MIDI class in RAM at 0x30000098 ("MIDI"), no device: pData 0')
TOAST=u32(u,0x38800fd4)+0x20+768*4+16*768*4+64*8+64*2+8*4
SETTINGS=SESSION+0x737c;call(u,0x8120a52,SETTINGS)
check(call(u,0x8120234,SETTINGS,0x293)==1,'Map CC Sync defaults to USB')
def tset(cell,id,v):call(u,0x8120264,taddr(cell),id,v&0xffffffff)
def defrange(id):
 d=bytes(u.mem_read(u32(u,DEFS)+id*28,28));t=d[2]
 lo=struct.unpack('<i',d[16:20])[0];hi=struct.unpack('<i',d[12:16])[0]-1 if t in(5,6) else struct.unpack('<i',d[20:24])[0]
 return lo,hi
def setmap(items):
 for i,(chan,msg,ctrl,param,cell) in enumerate(items):u.mem_write(ITEMS+20*i,struct.pack('<6H2i',chan,msg,ctrl,param,cell,0,0,0))
 w32(u,MAP,ITEMS);w32(u,MAP+4,len(items))
clock=[10000];sent=[]
def main(dt=20):
 clock[0]+=dt;w32(u,NOW,clock[0]);call(u,PC['pc_main'],0x30000180)
def usb():
 """TIM4 flush + SOF handler (stock) + transfer complete; returns packets sent."""
 call(u,0x8103dc8,PORT)
 if u32(u,SLOT_W)==u32(u,SLOT_R):return []
 call(u,0x810596c,PHOST)
 buf=u32(u,HANDLE+0xc);n=struct.unpack('<H',u.mem_read(HANDLE+0x14,2))[0]
 out=packets(bytes(u.mem_read(buf,n)));u.mem_write(HANDLE+0x18,b'\x00');sent.extend(out);return out
def run(passes=40,dt=20):
 sent.clear()
 for _ in range(passes):main(dt);usb()
 return list(sent)
def attach(vid=0x1ab1,pid=0x0001,ep=1):
 u.mem_write(VIDPID,struct.pack('<HH',vid,pid));u.mem_write(HANDLE,bytes(0x1c));u.mem_write(HANDLE+3,bytes([ep]));w32(u,CLASS_DATA,HANDLE)
def detach():w32(u,CLASS_DATA,0)

# values and ranges
lvl_lo,lvl_hi=defrange(0x4);mode_lo,mode_hi=defrange(0x1a0);mute_lo,mute_hi=defrange(0x160)
check((mode_lo,mode_hi)==(0,8) and (mute_lo,mute_hi)==(0,1) and lvl_hi>lvl_lo,'definition ranges: FX1 mode enum 0..8 (6 Stasis, 7 Flux, 8 Spiral), mute 0..1, level %d..%d'%(lvl_lo,lvl_hi))
tset(0,0x4,lvl_lo+(lvl_hi-lvl_lo)//2);tset(0x0c,0x160,1);tset(0x14,0x1a0,2);tset(3,0x4,lvl_hi)
want_lvl=round((lvl_hi-lvl_lo)//2*127/(lvl_hi-lvl_lo))
MAPPED=[(14,0xb0,1,0x4,0),(14,0xb0,2,0x160,0x0c),(14,0xb0,3,0x1a0,0x14),(4,0xb0,8,0x4,3),
        (14,0x90,36,0x4,0),(14,0xb0,9,0x4,0x13)]  # note item and unknown cell are skipped
setmap(MAPPED)
GEN=[(0xb,0xbe,1,want_lvl),(0xb,0xbe,2,127),(0xb,0xbe,3,round(2*127/mode_hi)),(0xb,0xb4,8,127)]  # FX1 mode 2 of 0..mode_hi

run(40)
check(sent==[] and u32(u,RING_W)==u32(u,RING_R),'no device: nothing queued')
u.mem_write(LOADBUF,b'Song\0');main();u.mem_write(LOADBUF,b'\0')
check(run(40)==[],'load complete with no device: nothing sent')
attach()
got=run(40)
check(got==GEN,'attach (generic device) + 500 ms: the 4 mapped CCs with current values on cable 0: '+' '.join('%02x/%d=%d'%(p[1],p[2],p[3]) for p in got))
# S9b: the load diagnostic band (T_DIAG, 10) may show; no MIDI-out band.
def nomo():return u32(u,TOAST)>>8!=8
check(nomo(),'no band when the dump completes')
tset(0,0x4,lvl_lo);u.mem_write(LOADBUF,b'Song\0');main()
check(run(10,20)==[],'nothing sent while a load runs')
u.mem_write(LOADBUF,b'\0')
got=run(40)
check(got[0]==(0xb,0xbe,1,0) and got[1:]==GEN[1:],'load complete + 500 ms: dump again with the new track 1 level (0)')
# round trip: the stock M7 formula on the sent CC gives the value back
lv=lvl_lo+(lvl_hi-lvl_lo)*37//100;tset(0,0x4,lv);detach();main();attach();got=run(40)
cc=got[0][3];back=round(lvl_lo+(lvl_hi-lvl_lo)*cc/127)
check(abs(back-lv)<=(lvl_hi-lvl_lo)/254+1,'round trip: CC %d maps back to %d (value %d)'%(cc,back,lv))

# step 71: live Map CC Sync: between dumps a changed value is sent on its own (nanoKONTROL2 Mute/Rec LEDs)
check(call(u,0x8120234,SETTINGS,0x1dd)==0,'step 72: CC Echo defaults to Off')
run(40);tset(0x0c,0x160,0);got=run(5);tset(0x0c,0x160,1);run(5)
check(got==[],'CC Echo Off: a change is not sent (only the dumps, as before): '+str(got))
call(u,0x8120264,SETTINGS,0x1dd,1)
run(40);tset(0x0c,0x160,0);got=run(5)
check(got==[(0xb,0xbe,2,0)],'step 71, CC Echo On: mute off on the box: that CC alone, at once: '+str(got))
tset(0x0c,0x160,1);got=run(5);check(got==[(0xb,0xbe,2,127)],'mute on: 127 (the LED lights): '+str(got))
check(run(20)==[],'nothing changes: nothing sent')
tset(0x0c,0x160,0);tset(3,0x4,lvl_lo);got=run(5)
check(sorted(got)==sorted([(0xb,0xbe,2,0),(0xb,0xb4,8,0)]),'two changes: both, nothing else: '+str(got))
call(u,0x8120264,SETTINGS,0x293,0);tset(0x0c,0x160,1);got=run(5);call(u,0x8120264,SETTINGS,0x293,1)
check(got==[],'Map CC Sync Off: nothing live either')
detach();main();tset(0x0c,0x160,0);got=run(5);attach();run(40)
check(got==[],'no device: nothing live (the dump on plug-in sends it)')
tset(0x0c,0x160,1);tset(3,0x4,lvl_hi);run(40);call(u,0x8120264,SETTINGS,0x1dd,0)   # back as the tests below expect
# batching: 100 mapped CCs -> batches of 48, one TX slot each, all delivered in order
big=[(14,0xb0,i%128,0x4,i%12) for i in range(100)];setmap(big)
for c in range(12):tset(c,0x4,lvl_lo+(lvl_hi-lvl_lo)*c//11)
detach();main();attach()
slots=[];sent.clear()
for _ in range(60):
 main();out=usb()
 if out:slots.append(len(out))
check(slots==[48,48,4] and [p[2] for p in sent]==[i%128 for i in range(100)],'100 CCs: batches %s, one TX slot each, in map order'%slots)
check(all(p[3]==round((c*(lvl_hi-lvl_lo)//11)*127/(lvl_hi-lvl_lo)) for p,c in zip(sent,[i%12 for i in range(100)])),'each CC carries its own track level')

# stuck transfer: no completion for 1 s -> toast, dump abandoned
setmap(big);detach();main();attach()
for _ in range(45):main(50);call(u,0x8103dc8,PORT);call(u,0x810596c,PHOST)  # never completes
check(u32(u,TOAST)==(8<<8|3),'100-CC dump whose first transfer never completes: toast MAP CC SYNC: USB OUT STUCK after 1 s')
w32(u,TOAST,0)
u.mem_write(HANDLE+0x18,b'\x00');setmap(MAPPED)

# m9: no Launchpad profile: a Launchpad Pro MK3 (1235:0128) gets the generic dump, no SysEx, no cable 2
tset(0,0x4,lvl_lo+(lvl_hi-lvl_lo)//2);tset(3,0x4,lvl_hi)
detach();main();attach(0x1235,0x0128);got=run(40)
check(got==GEN,'Launchpad attach: the same 4 CCs on cable 0 as any device, no setup SysEx, nothing on cable 2')
# device without OUT endpoint
detach();main();attach(ep=0);run(40)
check(sent==[] and nomo(),'device without OUT endpoint: nothing sent, no band')
# empty map
setmap([]);detach();main();attach();got=run(40)
check(got==[] and nomo(),'empty map: nothing sent, no band')

# 3. m3: DIN Out thru (mo_next replaces the stock input merger 0x08103c62 at
#    both TIM4 poll calls) and DIN Sync (the feedback dump on the two serial
#    outputs, sent by the stock flush through the UART send 0x08104158, stubbed).
def bl_target(image,a):
 h1,h2=struct.unpack_from('<HH',image,a-0x08040000);s=(h1>>10)&1;i1=1-(((h2>>13)&1)^s);i2=1-(((h2>>11)&1)^s)
 value=(s<<24)|(i1<<23)|(i2<<22)|((h1&1023)<<12)|((h2&2047)<<1)
 return a+4+(value-(1<<25) if s else value)
for at in (0x081033c0,0x0810343a):
 check(bl_target(patched,at)==PC['mo_next'] and bl_target(stock,at)==0x8103c62,'poll call %x goes to mo_next (stock: the merger 0x08103c62)'%at)
MSGB=0x24020000;SRCB=0x24020010
def fill(m):
 """One message in every merger source: serial parsers A/B (raw bytes), USB host ring, M7 ring."""
 for par,b in ((PORT,[0x9f,0x3c,0x64]),(PORT+0x210,[0xb1,7,100])):
  w=u32(m,par+0x204)
  for i,x in enumerate(b):m.mem_write(par+((w+i)&0x1ff),bytes([x]))
  w32(m,par+0x204,w+len(b))
 r=u32(m,PORT+0x4b64);m.mem_write(PORT+0x4660+(r&0xff)*5,bytes([0xb2,1,2,0,3]));w32(m,PORT+0x4b64,r+1)
 r=u32(m,PORT+0x506c);m.mem_write(PORT+0x4b68+(r&0xff)*5,bytes([0xf8,0,0,0,1]));w32(m,PORT+0x506c,r+1)
def drain(m,fn):
 out=[]
 for _ in range(8):
  r=call(m,fn,PORT,MSGB,SRCB)
  if not r:break
  out.append((bytes(m.mem_read(MSGB,5)),m.mem_read(SRCB,1)[0]))
 return out
ref=machine(stock);fill(ref);want=drain(ref,0x8103c62)
mine=machine(patched);fill(mine);got=drain(mine,PC['mo_next'])
check(len(want)==4 and got==want,'mo_next returns the stock merger\'s messages, order and src bytes: '+' '.join(m.hex()+'/%d'%s for m,s in got))
SER=[PORT+0x630,PORT+0x630+0x2018]
def q_open(q):
 base=q+(u32(u,q+0x2010)&3)*0x804;return [bytes(u.mem_read(base+i*5,5)) for i in range(u32(u,base+0x500))]
uart=[[],[]];uart_ok=[1]
def uart_send(m):
 i=m.reg_read(UC_ARM_REG_R0)
 if uart_ok[0]:uart[i].extend(m.mem_read(m.reg_read(UC_ARM_REG_R1),m.reg_read(UC_ARM_REG_R2)))
 m.reg_write(UC_ARM_REG_R0,uart_ok[0])
stub(u,0x8104158,uart_send)
def setting(tag,v):call(u,0x8120264,SETTINGS,tag,v);main()
def thru(mode):
 setting(0x292,mode);uart[0].clear();uart[1].clear();fill(u);n=len(drain(u,PC['mo_next']));usb()
 return n,bytes(uart[0]),bytes(uart[1])
detach();main()
check(thru(0)==(4,b'',b''),'DIN Out Default: inputs handled as stock, nothing added to the DIN outputs')
check(thru(1)==(4,bytes([0xb2,1,2]),bytes([0xb2,1,2])),'DIN Out USB Thru: USB host and computer messages on both serial outputs, DIN input not, clock not')
n,a,b=thru(2)
check(n==4 and a==b==bytes([0x9f,0x3c,0x64,0xb1,7,100,0xb2,1,2]),'DIN Out All Thru: every input except clock on both serial outputs, in arrival order, channels kept (ch 16 note stays 9f)')
def rt(bs):
 r=u32(u,PORT+0x506c)
 for x in bs:u.mem_write(PORT+0x4b68+(r&0xff)*5,bytes(x));r+=1
 w32(u,PORT+0x506c,r);uart[0].clear();n=len(drain(u,PC['mo_next']));usb();return n,bytes(uart[0])
check(rt([[0xfa,0,0,0,1],[0xf8,0,0,0,1],[0xfb,0,0,0,1],[0xfc,0,0,0,1],[0xf2,4,0,0,3],[0xfe,0,0,0,1]])==(6,bytes([0xfe])),'thru drops clock, start, continue, stop and song position (still delivered to the bluebox); active sensing passes')
# flow control: 3 closed slots still waiting on output A -> thru skips it, B still gets the message
q=SER[0];w32(u,q+0x2010,u32(u,q+0x2014)+3);before=q_open(SER[0])
fill(u);drain(u,PC['mo_next'])
check(q_open(SER[0])==before and len(q_open(SER[1]))==3,'thru never writes a serial queue with 3 slots waiting (stock indices have no full check)')
w32(u,q+0x2010,u32(u,q+0x2014));u.mem_write(q+(u32(u,q+0x2010)&3)*0x804+0x500,bytes(4))
w=u32(u,SER[1]+0x2010);u.mem_write(SER[1]+(w&3)*0x804+0x500,bytes(4))
setting(0x292,0)
# m5: one input owns clock/transport (MIDI in > computer > USB host); 300 ms of silence hands it over
NOW=0x3001eb3c
def din_in(b):
 w=u32(u,PORT+0x204)
 for i,x in enumerate(b):u.mem_write(PORT+((w+i)&0x1ff),bytes([x]))
 w32(u,PORT+0x204,w+len(b))
def ring_in(ring,widx,m):
 r=u32(u,widx);u.mem_write(ring+(r&0xff)*5,bytes(m));w32(u,widx,r+1)
def host_in(m):ring_in(PORT+0x4660,PORT+0x4b64,m)
def pc_in(m):ring_in(PORT+0x4b68,PORT+0x506c,m)
def got():return [(m[0],s) for m,s in drain(u,PC['mo_next'])]
F8=[0xf8,0,0,0,1]
w32(u,NOW,1000000);host_in(F8)
check(got()==[(0xf8,1)],'clock from the USB host alone is followed (stock)')
din_in([0xf8]);host_in(F8);host_in([0xb0,1,2,0,3]);pc_in(F8);pc_in([0xfa,0,0,0,1])
check(got()==[(0xf8,0),(0xb0,1)],'MIDI in clock takes over at once; USB host and computer clock/start dropped, their CC still delivered')
w32(u,NOW,1000200);host_in(F8)
check(got()==[],'USB host clock still dropped 200 ms after the last MIDI in tick')
w32(u,NOW,1000301);host_in(F8)
check(got()==[(0xf8,1)],'after 300 ms without MIDI in clock the USB host clock is followed')
pc_in(F8)
check(got()==[(0xf8,1)],'computer clock takes over from the USB host at once')
host_in(F8)
check(got()==[],'then the USB host clock is dropped (the computer outranks it)')
din_in([0xfc,0xf8])
check(got()==[(0xfc,0),(0xf8,0)],'MIDI in stop + clock take over from the computer at once')
# m6: Clock Src USB: the computer, then the USB host port, then MIDI in
w32(u,TOAST,0);setting(0x294,1);w32(u,NOW,1002000)
check(u32(u,TOAST)==(9<<8|1),'Clock Src changed to USB: band shows the USB order (T_CLOCK, 1)')
w32(u,TOAST,0);main()
check(nomo(),'no band again while Clock Src stays the same')
din_in([0xf8]);host_in(F8)
check(got()==[(0xf8,0),(0xf8,1)],'Clock Src USB: USB host clock takes over from MIDI in at once')
din_in([0xf8,0xfa])
check(got()==[],'Clock Src USB: MIDI in clock and start dropped while the USB host clocks')
pc_in(F8)
check(got()==[(0xf8,1)],'Clock Src USB: the computer outranks the USB host')
w32(u,NOW,1002400);din_in([0xf8])
check(got()==[(0xf8,0)],'Clock Src USB: MIDI in followed once USB has been silent for 300 ms')
setting(0x294,0)
check(u32(u,TOAST)==(9<<8|0),'Clock Src back to MIDI In: band shows the MIDI In order (T_CLOCK, 0)')

# DIN Sync: load dump on the serial outputs
def cc_bytes(pk):return b''.join(bytes(p[1:]) for p in pk)
def din_run(passes=40,dt=20):
 uart[0].clear();uart[1].clear();run(passes,dt);return bytes(uart[0]),bytes(uart[1])
setmap(MAPPED);tset(0,0x4,lvl_lo+(lvl_hi-lvl_lo)//2);tset(3,0x4,lvl_hi)
u.mem_write(LOADBUF,b'Song\0');main();u.mem_write(LOADBUF,b'\0')
check(din_run()==(b'',b''),'Map CC Sync USB: load complete sends nothing on MIDI out')
setting(0x293,3);w32(u,TOAST,0)
u.mem_write(LOADBUF,b'Song\0');main();u.mem_write(LOADBUF,b'\0');a,b=din_run()
check(a==b==cc_bytes(GEN) and sent==[] and nomo(),'Map CC Sync MIDI Out, no USB device: load complete + 500 ms sends the 4 CCs on both serial outputs, no band')
attach();a,b=din_run()
check(a==b==b'' and sent==[],'Map CC Sync MIDI Out: USB attach sends nothing (attach dump is USB only)')
u.mem_write(LOADBUF,b'Song\0');main();u.mem_write(LOADBUF,b'\0');a,b=din_run()
check(a==b==cc_bytes(GEN) and sent==[],'Map CC Sync MIDI Out + USB device: load complete dumps on MIDI out only')
setting(0x293,2);detach();main();attach();a,b=din_run()
check(a==b==b'' and sent==GEN,'Map CC Sync USB+MIDI Out: USB attach dumps on USB only')
u.mem_write(LOADBUF,b'Song\0');main();u.mem_write(LOADBUF,b'\0');a,b=din_run()
check(a==b==cc_bytes(GEN) and sent==GEN,'Map CC Sync USB+MIDI Out: load complete dumps on USB and MIDI out')
setting(0x293,0);detach();main();attach(0x1235,0x0128);a,b=din_run()
u.mem_write(LOADBUF,b'Song\0');main();u.mem_write(LOADBUF,b'\0');c,d=din_run()
check(a==b==c==d==b'' and sent==[],'Map CC Sync Off: attach and load send nothing')
detach();main();setting(0x293,2)
# 100 CCs: DIN batches of 16 (48 bytes), each once both serial queues are idle
setmap(big);detach();main()
uart[0].clear();uart[1].clear();sizes=[]
u.mem_write(LOADBUF,b'Song\0');main();u.mem_write(LOADBUF,b'\0')
for _ in range(60):
 k=len(uart[0]);main();usb()
 if len(uart[0])>k:sizes.append(len(uart[0])-k)
check(sizes==[48]*6+[12] and bytes(uart[0])==bytes(uart[1]) and list(uart[0][1::3])==[i%128 for i in range(100)],'100 CCs on DIN: sends %s bytes, in map order'%sizes)
# UART never accepts: DIN dump abandoned after 1 s
uart_ok[0]=0;u.mem_write(LOADBUF,b'Song\0');main();u.mem_write(LOADBUF,b'\0')
for _ in range(45):main(50);usb()
check(u32(u,TOAST)==(8<<8|5),'MIDI output that never sends: toast MAP CC SYNC: MIDI OUT STUCK after 1 s')
uart_ok[0]=1
for _ in range(10):usb()
setmap(MAPPED);setting(0x293,1)
# USB Clock: the stock TIM4 M7-event pump (0x081034ac) run with the events the
# transport posts: 0x57 Start, 0x56 Clock, 0x58 Stop.
EVQ=0x24030000;PUMP=0x24034000;w32(u,u32(u,0x8103794),EVQ);u.mem_write(PUMP,b'\1\1')
def pump(types):
 uart[0].clear();uart[1].clear();w=u32(u,EVQ+0x3194)
 for i,t in enumerate(types):u.mem_write(EVQ+0x3010+((w+i)&15)*24,bytes([t])+bytes(23))
 w32(u,EVQ+0x3194,w+len(types));call(u,0x81034ac,PUMP)
def sof():
 if u32(u,SLOT_W)==u32(u,SLOT_R):return []
 call(u,0x810596c,PHOST);n=struct.unpack('<H',u.mem_read(HANDLE+0x14,2))[0]
 out=packets(bytes(u.mem_read(u32(u,HANDLE+0xc),n)));u.mem_write(HANDLE+0x18,b'\0');return out
def bl_all(image):return [bl_target(image,a) for a in (0x81035ce,0x81035ea,0x8103606)]
check(bl_all(stock)==[0x8103d08]*3 and bl_all(patched)==[PC['mo_clock_out']]*3,'the Start, Stop and Clock senders go to mo_clock_out')
check(call(u,0x8120234,SETTINGS,0x2a1)==0,'USB Clock defaults to Off')
detach();main();attach();run(60);EV=[0x57,0x56,0x56,0x58];DIN=bytes([0xfa,0xf8,0xf8,0xfc])
pump(EV);check(bytes(uart[0])==bytes(uart[1])==DIN and sof()==[],'USB Clock Off: Start, Clock, Stop on MIDI OUT only (stock)')
for v,c in ((1,0),(2,1)):
 setting(0x2a1,v);run(5);pump(EV);got_=sof()
 check(got_==[(c<<4|15,s,0,0) for s in DIN] and bytes(uart[0])==bytes(uart[1])==DIN,'USB Clock Port %d: the same four messages on USB cable %d, MIDI OUT unchanged: %s'%(v,c,got_))
for _ in range(40):pump([0x56])
check(u32(u,SLOT_W)-u32(u,SLOT_R)<=3 and len(uart[0])==1,'a device that stops reading: at most 3 slots wait, MIDI OUT goes on')
while sof():pass
pump([0x56]);check(sof()==[(0x1f,0xf8,0,0)],'it reads again: the clock goes on')
def inn(ring,w,m):
 i=u32(u,PORT+w);u.mem_write(PORT+ring+(i&0xff)*5,bytes(m));w32(u,PORT+w,i+1)
main(1000);inn(0x4660,0x4b64,[0xf8,0,0,0,1]);inn(0x4660,0x4b64,[0xfa,0,0,0,1]);inn(0x4660,0x4b64,[0xb0,1,2,0,3])
check([m[0] for m,_ in drain(u,PC['mo_next'])]==[0xb0],'USB Clock on: clock and Start from the USB-A device are ignored, its CC is not')
setting(0x2a1,0);main(1000);inn(0x4660,0x4b64,[0xf8,0,0,0,1])
check([m[0] for m,_ in drain(u,PC['mo_next'])]==[0xf8],'USB Clock Off: the USB-A device clock is followed again')
setting(0x2a1,2);detach();main();a=(u32(u,RING_W),u32(u,SLOT_W));pump(EV)
check((u32(u,RING_W),u32(u,SLOT_W))==a and bytes(uart[0])==DIN,'no USB device: nothing queued for USB')
attach();setmap(MAPPED);b_=run(60);check(b_==GEN,'Map CC Sync still sends on attach with USB Clock on')
setting(0x2a1,0)
# The stock key handler itself: which engine command each event sends (step 78:
# Play had sent REC's release, 0x7a 0, and did nothing on the box).
sent=[];hk=stub(u,0x81087e8,lambda q:sent.append((q.reg_read(UC_ARM_REG_R1),u32(q,q.reg_read(UC_ARM_REG_SP)) or q.reg_read(UC_ARM_REG_R3))));h2=stub(u,0x8123818,lambda q:None)
for k in (0xf7,0xf6,0xf5):u.mem_write(0x24061800,struct.pack('<H22x',k));call(u,0x8123c04,SESSION,0x24061800)
check([c for c,_ in sent]==[0x79,0x7b,0x7a] and sent[2][1]==0,'stock key events: 0xf7 sends 0x79 (PLAY), 0xf6 0x7b (STOP, as LoadBank stops), 0xf5 0x7a 0 (REC let go): '+str(sent))
check(b'\x7b\x21' in stock[0x8125b38-0x8040000:0x8125b3a-0x8040000] and stock[0x8051b68-0x8040000]==0x57 and stock[0x805174c-0x8040000]==0x58,'the M7 sends MIDI Start (0x57) on 0x79 and Stop (0x58) on 0x7b')
u.hook_del(hk);u.hook_del(h2)
# step 119: CC Buttons Toggle: a press of a mapped Mute / Solo / Arm flips what the box has, the release goes nowhere
raw=lambda:[bytes(m[:3]) for m,s in drain(u,PC['mo_next'])]
def btn(c,v,chan=0):host_in([0xb0|chan,c,v,0,3]);return raw()
BT=[(0,0xb0,48+t,0x160,t) for t in range(12)]+[(0,0xb0,64+t,0x162,t) for t in range(12)]+[(0,0xb0,32+t,0x161,t) for t in range(12)]+[(0,0xb0,60,0x160,0x0c),(0,0xb0,7,0x4,0)]
setmap(BT);tset(0,0x160,1);tset(1,0x160,0);tset(2,0x162,0);tset(11,0x161,0);tset(0x0c,0x160,0);main(50)
check(call(u,0x8120234,SETTINGS,0x2a7)==0 and btn(48,127)==[b'\xb0\x30\x7f'] and btn(48,0)==[b'\xb0\x30\x00'],'CC Buttons Value (default): press and release as they come (stock)')
setting(0x2a7,1);main(50)
check(btn(48,127)==[b'\xb0\x30\x00'] and btn(48,0)==[],'Toggle, track 1 muted: a press gives 0 (off), its release nothing')
tset(0,0x160,0);main(50)
check(btn(48,127)==[b'\xb0\x30\x7f'] and btn(48,0)==[],'unmuted on the box in between: the next press mutes (127), one press')
tset(0,0x160,1);main(50);check(btn(48,127)==[b'\xb0\x30\x00'],'and the next one unmutes')
check((btn(66,127),btn(43,127),btn(60,127))==([b'\xb0\x42\x7f'],[b'\xb0\x2b\x7f'],[b'\xb0\x3c\x7f']),'Arm of track 3, Solo of track 12 and the main Mute too')
tset(2,0x162,1);main(50);check(btn(66,127)==[b'\xb0\x42\x00'],'an armed track: off')
check(btn(7,64)==[b'\xb0\x07\x40'] and btn(7,0)==[b'\xb0\x07\x00'] and btn(48,0,1)==[b'\xb1\x30\x00'] and btn(90,0)==[b'\xb0\x5a\x00'],'a mapped level, another channel and an unmapped CC are untouched')
din_in([0xb0,48,127,48,0]);check(raw()==[b'\xb0\x30\x00'],'the same from the MIDI in, with running status')
u.mem_write(SESSION+0x73b3,b'\1');main(50);check(btn(48,127)==[b'\xb0\x30\x7f'] and btn(48,0)==[b'\xb0\x30\x00'],'while MIDI Learn is on: as they come (the M7 learns from the two values)')
u.mem_write(SESSION+0x73b3,b'\0');main(50);check(btn(48,0)==[],'Learn off: a button again')
setting(0x2a7,0);main(50);check(btn(48,0)==[b'\xb0\x30\x00'],'back to Value: stock again')
tset(0,0x160,0);tset(2,0x162,0);tset(0x0c,0x160,1);setmap(MAPPED)   # back as the tests below expect
# MIDI Controls (MIDI_CONTROLS.md): CC / notes on Ctrl Ch trigger the keys, the
# track selection and the EDIT actions; the MIDI page learns a press.
EA=M['symbols']['edit4']['edit_action']
keys=[];stub(u,0x8123c04,lambda q:keys.append(struct.unpack('<H',q.mem_read(q.reg_read(UC_ARM_REG_R1),2))[0]))
acts=[];stub(u,EA,lambda q:acts.append((q.reg_read(UC_ARM_REG_R0),struct.unpack('<i',struct.pack('<I',q.reg_read(UC_ARM_REG_R1)))[0])))
sels=[];stub(u,0x8121c90,lambda q:sels.append(struct.unpack('<H',q.mem_read(q.reg_read(UC_ARM_REG_R1),2))[0]))
check(all(call(u,0x8120234,SETTINGS,t)==0 for t in range(0x295,0x2a1)),'MIDI Controls in settings.tml, all Off and Ctrl Ch All by default')
check(call(u,0x8136134,0x2a7)!=0 and call(u,0x8136134,0x2ac)!=0 and call(u,0x8136134,0x2ad)==0,'the definition table holds 0x2ad records (Auto 0x2ac, step 121; CC Buttons 0x2a7, step 119; LFO 0x2a8..0x2ab, step 120): the controls 0x295..0x2a0 USB Clock 0x2a1 and Select 1-12 0x2a2..0x2a6 have names, nothing past them')
for tag,v in ((0x295,2),(0x296,1+41),(0x297,1+42),(0x298,129+36),(0x29a,1+59),(0x29b,1+46),(0x2a0,1+44)):call(u,0x8120264,SETTINGS,tag,v)
main(300)
def press(m):host_in(m+[0,3]);got();main()
press([0xb0,41,127]);press([0xb0,41,0])
check(keys==[0xf7],'Play on CC 41 (ch 1): the PLAY key once (stock 0x08123c04, event 0xf7); its release does nothing: '+str(keys))
keys.clear();press([0x90,36,100]);press([0x80,36,0]);press([0x90,36,0])
check(keys==[0xf4,0xf5],'Rec on Note 36: REC pressed and let go (0xf4, 0xf5) on Note On, nothing on Note Off or velocity 0: '+str(keys))
keys.clear();press([0xb1,41,127]);press([0xb0,43,127])
check(keys==[],'another channel (ch 2), or an unbound CC: nothing')
u.mem_write(SESSION+0x7398,b'\0\0');press([0xb0,59,127])
check(sels==[1],'Track + : the stock selection (0x08121c90) goes to track 2: '+str(sels))
press([0xb0,46,127])
check(acts==[(0,0)],'Loop: the EDIT LOOP action: '+str(acts))
acts.clear();host_in([0xb0,44,127,0,3]);got();main(20)
for _ in range(8):main(50)
host_in([0xb0,44,0,0,3]);got();main(50);n=len(acts)
for _ in range(4):main(50)
check(acts and acts[0]==(4,1) and all(a==(4,1) for a in acts) and 3<=n<=6 and len(acts)==n,'Forward: a bar at once, then repeating while held (after 300 ms), stops at release: %d steps'%n)
# the release never comes (a cable pulled out, the row set to Off while held)
def spool(n):
 acts.clear()
 for _ in range(n):main(100)
 return len(acts)
call(u,0x8120264,SETTINGS,0x29f,1+45);main(300);host_in([0xb0,45,127,0,3]);got();main(20)
a_=spool(90);b_=spool(30),spool(20)
check(a_>60 and all(x==(4,-4) or x==(4,-1) for x in acts) and b_[1]==0,'Rewind whose release is lost: ends by itself after 10 s: %d steps, then %s'%(a_,b_))
host_in([0xb0,45,127,0,3]);got();main(20);a_=spool(6);call(u,0x8120264,SETTINGS,0x29f,0);spool(4);b_=spool(10)
check(a_>0 and b_==0,'Rewind set to Off while held: stops')
call(u,0x8120264,SETTINGS,0x29f,1+45);main(300);check(spool(6)==0,'and on again: not held')
call(u,0x8120264,SETTINGS,0x29f,0)
# step 73: learning on the MIDI Controls page (cell 0x1f): only after Learn, the selected control row takes the press and its channel
APPV=0xc0400000;w32(u,0x3000d9fc,APPV)
EDV=APPV+0x1e978;LIST=EDV+0x9c8
w32(u,APPV+0x2b4,EDV);u.mem_write(EDV+0xa3e0,struct.pack('<H',0x1f))
w32(u,LIST+0x99e8,2);w32(u,LIST+0x99ec,1);u.mem_write(LIST+0xe8+0x330+0x32c,struct.pack('<H',0x29e))
stub(u,0x811e920,lambda q:None)   # settings.tml save
knobs=[];stub(u,0x8124b44,lambda q:knobs.append((struct.unpack('<H',q.mem_read(q.reg_read(UC_ARM_REG_R1),2))[0],q.reg_read(UC_ARM_REG_R2),q.reg_read(UC_ARM_REG_R3))))
keys.clear();acts.clear();press([0x93,60,90])
check(knobs==[] and keys==[] and acts==[],'step 73: without Learn a press on the page is not learnt and does nothing: '+str(knobs))
EVL=0x24061000;u.mem_write(EVL,struct.pack('<HHIHHI',2,0,0,0,0,0x2b0)+bytes(12));stub(u,0x813cfb8,lambda q:None)
call(u,M['symbols']['pcm4']['pc_edit_event'],EDV,EVL)
press([0x93,60,90])
for _,t,v in knobs:call(u,0x8120264,SETTINGS,t,v)
check(knobs==[(0x18,0x29e,129+60),(0x18,0x295,2+3)],'Learn, Set Marker selected: Note 60 on ch 4 is learnt (value 189), Ctrl Ch becomes 4')
knobs.clear();press([0x93,61,90])
check(knobs==[],'one press per Learn: the next press is not learnt')
press([0xb0,41,127])
check(keys==[] and acts==[],'on the MIDI page the controls do nothing (learning only)')
w32(u,APPV+0x2b4,0);main(300)
press([0x93,60,90])
check(acts==[(1,0)],'back from the page: Note 60 on ch 4 sets a marker (EDIT MARK action): '+str(acts))
# step 74: the new controls (Ctrl Ch is 4 now, learnt above)
for tag,cc in ((0x18d,70),(0x18e,71),(0x19a,72),(0x1c2,73),(0x193,74),(0x1cb,75),(0x1c8,76),(0x1c4,77),(0x196,78)):call(u,0x8120264,SETTINGS,tag,1+cc)
main(300);acts.clear();knobs.clear()
for cc in (70,71,72,73,78):press([0xb3,cc,127]);press([0xb3,cc,0])
check(acts==[(5,0),(6,0),(15,0),(17,0),(11,0)],'step 74: Punch, Undo, Set OUT, Zoom +, To Start: the EDIT actions 5, 6, 15, 17, 11: '+str(acts))
press([0xb3,74,127])
check(len(knobs)==1 and knobs[0][1:]==(0x160,1),'Mute Sel: the selected track muted (0x160 on), as its button: '+str(knobs))
knobs.clear();press([0xb3,75,127])
check(knobs==[(0x16,0xce,1)],'Metronome: the project Metronome (0xce, cell 0x16) one on, Off -> Rec: '+str(knobs))
fronts=[];hk=stub(u,0x8123862,lambda q:fronts.append(struct.unpack('<HHIHHI',q.mem_read(q.reg_read(UC_ARM_REG_R1),16))[5]))
press([0xb3,76,127]);u.hook_del(hk)
check(fronts==[4],'FX: the front FX key (0xf9, key 4) as pressed: '+str(fronts))
w32(u,TOAST,0);press([0xb3,77,127])
check(u32(u,TOAST)>>8==2,'Scene + with no scenes saved: SCENE .. IS EMPTY on the band')
# step 79: Select 1-12 and the lights; step 83: a button of its own for each track (here CC 32..43, then any)
w32(u,0x3000d9fc,0);detach();setmap([])
for tag,v in ((0x295,2),(0x2a2,1+32),(0x296,1+41),(0x297,1+42),(0x298,1+45),(0x29b,1+46),(0x18d,0),(0x193,0),(0x1cb,0)):call(u,0x8120264,SETTINGS,tag,v)
for i in range(4):call(u,0x8120264,SETTINGS,0x2a3+i,sum((1+33+3*i+k)<<(9*k) for k in range(3) if 3*i+k<11))
main(300);main();sels.clear();keys.clear()
for cc in (32,39,40):press([0xb0,cc,127]);press([0xb0,cc,0])
check(sels==[7,8] or sels==[0,7,8],'S buttons CC 32..: tracks 1, 8 and 9 selected (stock selection 0x08121c90), releases nothing: '+str(sels))
sels.clear();press([0xb0,41,127]);press([0xb0,44,127]);press([0xb0,31,127]);press([0x90,33,127])
check(keys==[0xf7] and sels==[],'CC 41 is Play here, not track 10; CC 44 is past track 12, CC 31 and Note 33 are not in the row: '+str((keys,sels)))
call(u,0x8120264,SETTINGS,0x1dd,1);call(u,0x8120264,SETTINGS,0x293,1)
for o in (0x7408,0x73d6,0x73d7):u.mem_write(SESSION+o,b'\0')
press([0xb0,44,0]);u.mem_write(SESSION+0x7398,b'\2\0');attach();sent_=run(60)
S_=lambda l:{p[2]:p[3] for p in l}
check(all(p[:2]==((9,0x90) if p[2]==60 else (0xb,0xb0)) for p in sent_) and S_(sent_)=={**{c:127 if c==34 else 0 for c in (32,33,34,35,36,37,38,39,40,43)},**{c:0 for c in (41,42,45,46,44,59,60,71,72,73,76,77,78)}} and len(sent_)==23,'plugged in: every light once: S3 on, the other S and all the other learnt buttons off: '+str(S_(sent_)))
check(run(20)==[],'nothing changes: nothing sent')
u.mem_write(SESSION+0x7398,b'\5\0');check(S_(run(5))=={34:0,37:127},'track 6 selected on the box: S3 off, S6 on')
u.mem_write(SESSION+0x7408,b'\1');u.mem_write(SESSION+0x73d7,b'\1');check(S_(run(5))=={41:127,45:127},'playing and recording: Play and Rec light')
u.mem_write(SESSION+0x7408,b'\0');u.mem_write(SESSION+0x73d7,b'\0');check(S_(run(5))=={41:0,45:0},'stopped: both off')
call(u,0x8120264,SETTINGS,0x1dd,0);u.mem_write(SESSION+0x7398,b'\0\0');check(run(10)==[],'CC Echo Off: no lights')
call(u,0x8120264,SETTINGS,0x1dd,1);check(len(run(20))==23,'and on again: all of them')
for t_,c_ in ((0x299,58),(0x29a,59),(0x29c,61),(0x29d,62),(0x29e,60),(0x29f,43),(0x2a0,44)):call(u,0x8120264,SETTINGS,t_,1+c_)
for i in range(4):call(u,0x8120264,SETTINGS,0x2a3+i,0)
main(300);run(40);held_=[]
for c_ in (58,59,61,62,60,43,44,42):
 host_in([0xb0,c_,127,0,3]);got();a_=S_(run(5)).get(c_);n_=S_(run(5)).get(c_);host_in([0xb0,c_,0,0,3]);got();held_.append((c_,a_,n_,S_(run(5)).get(c_)))
check(all(x[1:]==(127,None,0) for x in held_),'step 84: Track, Marker, Set, Rewind, Forward and Stop light while held, once on and once off: '+str(held_))
for t_ in (0x299,0x29a,0x29c,0x29d,0x29e,0x29f,0x2a0):call(u,0x8120264,SETTINGS,t_,0)
call(u,0x8120264,SETTINGS,0x295,1);main(300);sent.clear();check(run(20)==[],'Ctrl Ch None: no lights')
# step 83: learnt one after the other, whatever the numbers
w32(u,0x3000d9fc,APPV);w32(u,APPV+0x2b4,EDV);u.mem_write(LIST+0xe8+0x330+0x32c,struct.pack('<H',0x2a2));saves=[];stub(u,0x811e920,lambda q:saves.append(1))
hk=stub(u,0x8124b44,lambda q:None);u.hook_del(hk)
def knobset(q):
 c,t,v=struct.unpack('<H',q.mem_read(q.reg_read(UC_ARM_REG_R1),2))[0],q.reg_read(UC_ARM_REG_R2),q.reg_read(UC_ARM_REG_R3);knobs.append((c,t,v))
 a=u32(q,SETTINGS+4)
 for i in range(struct.unpack('<H',q.mem_read(SETTINGS+10,2))[0]):
  if struct.unpack('<H',q.mem_read(a+8*i,2))[0]==t:q.mem_write(a+8*i+4,struct.pack('<I',v))
stub(u,0x8124b44,knobset)
learn=lambda:call(u,M['symbols']['pcm4']['pc_edit_event'],EDV,EVL)
def codes():r=[call(u,0x8120234,SETTINGS,0x2a3+i) for i in range(4)];return [call(u,0x8120234,SETTINGS,0x2a2)]+[r[i//3]>>(i%3*9)&0x1ff for i in range(11)]
before=codes();learn();learn();check(codes()==before and not saves,'Learn twice without a press: nothing is forgotten, nothing saved')
tap=lambda m:(press(m),press(m[:2]+[0]))
learn();main();check(u32(u,TOAST)&0xff==1,'Learn on Select: asks for track 1');odd=[32,40,48,21,99,7,60,61]
for i,c in enumerate(odd):
 tap([0xb0,c,127]);main()
 if i==2:tap([0xb0,40,127]);check(u32(u,TOAST)&0xff==4,'a button already taken is passed over: still asks for track 4')
check(not saves and u32(u,TOAST)&0xff==9,'eight buttons: asks for track 9, nothing saved yet')
sels.clear();learn();check(codes()==[1+c for c in odd]+[0]*4 and saves==[1] and u32(u,TOAST)&0xff==8,'Learn again: done, saved once: '+str(codes()))
check(call(u,0x8120234,SETTINGS,0x295)==2,'Ctrl Ch is the channel of the buttons')
w32(u,APPV+0x2b4,0);main(300);main();sels.clear()
for c in odd+[33,41,12]:tap([0xb0,c,127])
check(sels==list(range(8)) or sels==list(range(1,8)),'each of them selects its track; CC 33, 41 and 12 select nothing: '+str(sels))
attach();sent_=run(60);u.mem_write(SESSION+0x7398,b'\3\0');l=S_(run(5));check(l.get(21)==127 and all(v==0 for k,v in l.items() if k!=21),'the light of track 4 is CC 21: '+str(l))
w32(u,APPV+0x2b4,EDV);saves.clear();learn()
for i in range(12):tap([0x90+(i==5),36+2*i,100]);main()
check(codes()==[129+36+2*i for i in range(12)] and saves==[1] and call(u,0x8120234,SETTINGS,0x295)==0,'twelve notes: done by itself; one on another channel: Ctrl Ch All: '+str(codes()))
saves.clear();learn();tap([0xb2,10,127]);w32(u,APPV+0x2b4,0);main(300);check(codes()==[11]+[0]*11 and saves==[1],'the page left after one: kept and saved, the others are Off')
w32(u,0x3000d9fc,0)
print(H.checks,"checks passed")
