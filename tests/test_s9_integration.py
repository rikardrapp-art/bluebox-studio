"""S9: the insert UI on Cobalt v1.1.0 (scenes and MIDI).
Checks the places where the two lines meet: code layout, the chained flip and
parameter-definition hooks, and one image carrying both sets of definitions. Real native code under Unicorn;
only allocation, the stock flip, the IPC send and the display are stubbed."""
from firmware_harness import *
import firmware_harness as H
S=M['symbols']['4'];PC=M['symbols']['pcm4']
BASE=0x08040000
def at(image,addr,n):return image[addr-BASE:addr-BASE+n]
# Layout: the PC map payload has its own cave, Cobalt's cm4 keeps 32 KB.
pc_code=(ROOT/'build/pcm4.bin').read_bytes();cm4=(ROOT/'build/cm4.bin').read_bytes()
check(at(patched,0x08090000,len(pc_code))==pc_code and at(stock,0x08090000,0x8000)==bytes(0x8000),'PC map code at 0x08090000, in flash that is zero in the stock image')
check(len(cm4)<=0x8000 and at(patched,0x080b8000,len(cm4))==cm4,'Cobalt cm4 (with the insert UI, %d bytes) fits its 0x8000 cave'%len(cm4))
check(len(cm4)>0x4000,'cm4 is larger than the 16 KB v1.1.0 left it before 0x080BC000 (why the PC map moved)')
code=[v for k,v in PC.items() if k not in ('cpu_present','sat_defs','clip_defs','clip_tick','disarm_tick','edit_action','ext_rows','ext_knob','dly_choose_action','dly_param_from_m7') and not k.startswith(('auto_','lfo_','gate_learn_')) and not k.startswith('*ABS*')]
pc_code2=(ROOT/'build/pcm4b.bin').read_bytes()
check(all(0x08090000<=v<0x08098000 or 0x080ca000<=v<0x080ca000+len(pc_code2) for v in code),'every PC map symbol is inside its two caves')
check(len(pc_code2)<=0x1800 and at(patched,0x080ca000,len(pc_code2))==pc_code2 and at(stock,0x080ca000,0x1800)==bytes(0x1800),'MIDI Controls code at 0x080CA000 (step 79), in flash that is zero in the stock image, below the card work at 0x080CB800')
check(all(PC[k]==S[k] for k in ('ext_rows','ext_knob')),'the external insert rows and knob path are cm4 functions (step 76)')
# Both chained hooks reach Cobalt's cm4 functions, where S8 added its work.
check(PC['cpu_present']==S['cpu_present'] and PC['sat_defs']==S['sat_defs'],'PC map chains to the cm4 cpu_present (CPU number) and sat_defs (insert definitions)')
names={}
for p in M['patches']:names.setdefault(p['offset'],[]).append(p['name'])
check(names[0x08137496-BASE]==['Cue icons and Scenes feedback before Cobalt flip'] and names[0x08135fec-BASE]==['parameter definitions final call'],'one patch each on the flip call and the definitions call')
check(len(set(p['offset'] for p in M['patches']))==len(M['patches']),'no two patches share an address')
# Executed: the flip hook's PC map entry runs Cobalt's cpu_present, which
# draws and calls the stock flip; it sends nothing to the audio core.
APP=0x300173d0;TMP=0x24008000;IPC=0x3000a894;UI_NOW=0x3001eb3c
u=machine();heap=[0xc0010000]
def allocate(q):
 a=heap[0];heap[0]=(a+q.reg_read(UC_ARM_REG_R0)+15)&~15;q.reg_write(UC_ARM_REG_R0,a)
stub(u,0x8103128,allocate);call(u,0x8134cb8,0);call(u,0x8120abc)
for ch in range(12):
 u.mem_write(TMP,b'\1');call(u,0x81202b8,APP+0xc08+ch*0x30,TMP)
commands=[];stub(u,0x8108784,lambda q:commands.append(tuple(q.reg_read(r) for r in (UC_ARM_REG_R1,UC_ARM_REG_R2,UC_ARM_REG_R3))))
flips=[];stub(u,0x810134c,lambda q:flips.append(q.reg_read(UC_ARM_REG_R1)))
FB=0xc1000000;DESC=0x24016000
u.mem_write(DESC,struct.pack('<IHHBBH',FB,320,240,4,0,2));stub(u,0x810139a,lambda q:q.reg_write(UC_ARM_REG_R0,DESC))
w32(u,IPC,0x30040000);w32(u,UI_NOW,6000)
for frame in range(30):call(u,PC['pc_present'],0x30001d80,1,0,0)
check(len(flips)==30 and not commands,'flip hook: PC map band, then Cobalt cpu_present, then the stock flip; nothing sent to the audio core')
# One definitions table holds Cobalt, insert and PC map entries.
check(call(u,0x8120234,APP+0xc08,0x1d5)==1 and call(u,0x8120234,APP+0xc08,0x1ba)==0,'track tables carry the insert settings with their defaults (Insert On 1, type 0)')
print(H.checks,'S9 integration checks passed; device behaviour of the combination needs hardware.')
