"""Scenes experiment under Unicorn (bluebox-scenes/SCENES.md).
PC-map machinery (now Bank Select -> project): name table extension, settings
defaults and save/load loops, Bank # keyboard/keypad, rename/delete, MIDI
capture stubs, bank load sequence, page/Tools hooks. Scenes: template, save,
recall through the knob path (stubbed to apply values), batching, deferral,
and a real <scenes> project-XML round trip on the firmware's own XML library
and tag-table writer/reader. No MIDI hardware, SD filesystem or screen.
"""
from firmware_harness import *
import os
import firmware_harness as H

PC=M['symbols']['pcm4']
TAG0=0x20b;SLOTS=128
SESSION=0x300173d0;SETTINGS=SESSION+0x737c;STATE=0x38800fe0
def string(u,p):return bytes(u.mem_read(p,64)).split(b'\0')[0]
def fnv(name):
 h=2166136261
 for c in name.lower().encode():h=((h^c)*16777619)&0xffffffff
 return h or 1
def heap_machine(image=patched):
 u=machine(image);heap=[0xc0010000]
 def allocate(u):
  a=heap[0];heap[0]=(a+u.reg_read(UC_ARM_REG_R0)+15)&~15;u.reg_write(UC_ARM_REG_R0,a)
 stub(u,0x8103128,allocate);return u

# Name table: 0x28b records, stock ids unchanged, slots named pcmap0..127.
def definitions(image,size):
 u=heap_machine(image);call(u,0x8134cb8,0)
 return u,bytes(u.mem_read(0xc0010000,size))
a,old=definitions(stock,0x3934);u,new=definitions(patched,0x4aec)
check(patched[0x08134cce-0x08040000:][:4]==bytes.fromhex('44f6ec20') and patched[0x08134ce0-0x08040000:][:4]==bytes.fromhex('44f6ec22'),'definition table: allocation (r0) 0x4aec = 0x2ad records, clear length (r2) the same (it was 2 bytes past the table until step 121)')
cobalt={0x43,0x3a,0x3d,0x4a,0x4b,0x155,*range(0x1a0,0x1ba)}
# S9: the insert parameters (0x1ba-0x1be, 0x1d5, F6 chord 0x1de) are Cobalt
# definitions too; the name table still ends at 0x294 for the PC map.
cobalt|={*range(0x1ba,0x1bf),0x1d5,0x1de}
cobalt|={0x178} # v1.2.0: Phones Src AUTO list
cobalt|={0x18b} # step 89: Rec Source Post Bypass (test_rec_bypass.py)
cobalt|={0x1e1,0x1e2,0x1e3,0x1e4,0x1e5,0x1f5,0x1f6,0x151,0x152,0x153,0x154,0x156,0x15b} # FX duck ids (duck_params.h)
cobalt|={0x110,0x111} # Out 2 clock: Clk Out L/R
cobalt|={0x17d} # transport Loop (loop_params.h)
cobalt|={0x157} # Auto Disarm (disarm_params.h)
cobalt|={0x158} # step 137: Hear Inputs (hear_params.h)
cobalt|={0x16c} # step 140: Gate Learn's row (hear_params.h)
cobalt|={0x17e,0x17f,0x181,0x189} # markers (markers_params.h)
cobalt|={0x180,0x18a} # EDIT page 2 Snap, B page Sort (loop_params.h)
cobalt|={0x86,0x87,0x88,0x89,0x8a} # take clip fields (clip_params.h; 0x89 the fades, step 59; 0x8a SLIP, step 97)
cobalt|={0x1e8,0x1e9,0x1ea} # S24: Track Knob 8; S25: User Settings row; S27: Hide _DEFAULT
cobalt|={0x1d1,0x1d2,0x1d3,0x1bf,0x1da,0x1db} # steps 76, 77: OUT2/OUT3 Insert, Return and Ins Pos (ext_insert_params.h)
cobalt|={0x1dd} # step 72: MIDI page CC Echo
cobalt|={0x1dc,0x1d7,0x1d8,0x1d9} # step 73: MIDI Controls row, headings
cobalt|={*range(0x18d,0x19b),*range(0x1c1,0x1cc),0x1cd,0x1ce,0x1cf} # step 74: 25 more controls, 3 headings
cobalt|={0x19c,0x19d,0x19e,0x19f,0x1e6,0x1e7,0x1eb,0x1ec,0x1ed,0x1ee,0x1ef,0x1df,0x1e0} # FX1 Freeze, Blur; G30 Spiral
check(new[0x178*28:0x179*28]==old[0x178*28:0x178*28+8]+struct.pack('<II',M['symbols']['cue7']['cue_phones_names'],3)+old[0x178*28+16:0x179*28],'Phones Src definition: only the AUTO list and count 3 change')
C7=M['symbols']['cue7']
for i,label,key in [(0x110,'clk_label_l','clk_key_l'),(0x111,'clk_label_r','clk_key_r')]:
 o=old[i*28:(i+1)*28];n=new[i*28:(i+1)*28]
 check(n==o[:4]+struct.pack('<III',C7[label],C7['clk_rate_names'],7)+o[16:24]+struct.pack('<I',C7[key]),'Clk Out definition %#x: only label, list, count 7 and key change'%i)
check(all(old[i*28:(i+1)*28]==new[i*28:(i+1)*28] for i in range(0x20b) if i not in cobalt),'stock parameter definitions 0..0x20a are preserved')
recs=[struct.unpack('<HB',new[i*28:i*28+3]) for i in range(TAG0,TAG0+SLOTS)]
check(all(r==(TAG0+i,1) for i,r in enumerate(recs)),'128 PC slot records registered at 0x20b..0x28a')
check([string(u,u32(u,0xc0010000+(TAG0+i)*28+24)) for i in (0,5,127)]==[b'pcmap0',b'pcmap5',b'pcmap127'],'slot keys pcmap0/pcmap5/pcmap127')
check(string(u,call(u,0x8136134,TAG0))==b'pcmap0' and string(u,call(u,0x8136134,0x28a))==b'pcmap127','tag->name resolves the first and last slot')
check(string(u,call(u,0x8136134,0x28b))==b'bankcc' and struct.unpack('<H',new[0x28b*28:0x28b*28+2])[0]==0x28b,'Bank CC setting registered at 0x28b (bankcc)')
keys={0x28b:b'bankcc',0x28c:b'scenesel',0x28d:b'scenesave',0x28e:b'bankassign',0x28f:b'scenech',0x290:b'dimnoinput',0x291:b'midimenu',0x292:b'dinout',0x293:b'ccsync',0x294:b'clksrc'}
check(all(string(u,call(u,0x8136134,i))==k for i,k in keys.items()),'scene/MIDI tags registered at 0x28b..0x294')
mc={0x295:b'mcch',0x296:b'mcplay',0x297:b'mcstop',0x298:b'mcrec',0x299:b'mctrkdn',0x29a:b'mctrkup',0x29b:b'mcloop',0x29c:b'mcmrkdn',0x29d:b'mcmrkup',0x29e:b'mcmark',0x29f:b'mcrew',0x2a0:b'mcff',0x2a1:b'usbclk',0x2a2:b'mcselect',0x2a3:b'mcselb',0x2a4:b'mcselc',0x2a5:b'mcseld',0x2a6:b'mcsele',0x2a7:b'ccbuttons'}
check(all(string(u,call(u,0x8136134,i))==k for i,k in mc.items()),'MIDI Controls tags and USB Clock registered at 0x295..0x2a6, CC Buttons at 0x2a7')
check([string(u,call(u,0x8136134,i)) for i in range(0x2a8,0x2ac)]==[b'lfotrk',b'lfodepth',b'lforate',b'lfoshape'],'the track volume LFO at 0x2a8..0x2ab')
check(string(u,call(u,0x8136134,0x2ac))==b'mcauto' and call(u,0x8136134,0x2ad)==0,'tag->name still refuses ids past the table')
u.mem_write(0x24010000,b'bankcc\0');check(call(u,0x8136164,0x24010000)==0x28b,'name->tag finds bankcc')
check(string(u,call(u,0x8136134,0x43))==b'mstdrive','tag->name keeps Cobalt/stock names')
u.mem_write(0x24010000,b'pcmap5\0');check(call(u,0x8136164,0x24010000)==TAG0+5,'name->tag finds pcmap5 in the extended table')
def lookup(m,name):m.mem_write(0x24010000,name+b'\0');return call(m,0x8136164,0x24010000)
keys=[b'gaindb',b'vertmode',b'xparam']
check([lookup(u,k) for k in keys]==[lookup(a,k) for k in keys],'name->tag results for stock keys match stock')

# settings.tml defaults: 7 stock tags then 128 zero slots, capacity 144.
def defaults(image):
 u=heap_machine(image);call(u,0x8120a52,SETTINGS)
 n,cap=struct.unpack('<HH',u.mem_read(SETTINGS+10,4))
 return u,[struct.unpack('<H2xi',u.mem_read(u32(u,SETTINGS+4)+8*i,8)) for i in range(n)],cap
_,sold,scap=defaults(stock);u,snew,cap=defaults(patched)
check(scap==0x44 and cap==0xc8,'settings capacity 68 -> 200 (160 in S27; 159 used with USB Clock)')
check(snew[:7]==sold and len(sold)==7,'stock settings defaults unchanged and first')
check(snew[7:]==[(TAG0+i,0) for i in range(SLOTS)]+[(0x28b,0),(0x28f,0),(0x290,0),(0x291,0),(0x292,0),(0x293,1),(0x1dd,0),(0x294,0),(0x1e8,0),(0x1e9,0),(0x1ea,0),(0x157,0),(0x158,0),(0x1dc,0)]+[(t,0) for t in range(0x295,0x2a1)]+[(t,0) for t in range(0x18d,0x19b)]+[(t,0) for t in range(0x1c1,0x1cc)]+[(0x2ac,0),(0x2a2,0)]+[(t,0) for t in range(0x2a3,0x2a7)]+[(0x2a1,0),(0x2a7,0)] and len(snew)<=cap,'Bank # slots, Bank CC (MSB), Scene/Bank channels (All), the MIDI row, MIDI Out (Default), Map CC Sync (USB), CC Echo (Off, step 72), Clock Src (MIDI In) and Track Knob 8 (Gate, S24), Hide DEFAULT, Auto Disarm (Off) and the MIDI Controls (Ctrl Ch All, all Off) appended within capacity (%d of %d)'%(len(snew),cap))

# settings.tml writer/reader loops with the XML object boundary stubbed.
u=heap_machine();call(u,0x8134cb8,0);call(u,0x8120a52,SETTINGS)
XML=0x24050000;VXML=0x24051000
w32(u,XML,VXML);w32(u,VXML,0x80dfe11);stub(u,0x80dfe10,lambda u:u.reg_write(UC_ARM_REG_R0,XML))
for f in (0x81078c0,0x8107e24,0x8106c92,0x8107b16,0x8106ae8):stub(u,f,lambda u:u.reg_write(UC_ARM_REG_R0,XML))
saved={};last=['']
def key(u):last[0]=string(u,u.reg_read(UC_ARM_REG_R1)).decode();u.reg_write(UC_ARM_REG_R0,XML)
stub(u,0x81074dc,key);stub(u,0x8106dc6,lambda u:saved.update({last[0]:u.reg_read(UC_ARM_REG_R1)}))
call(u,0x8120264,SETTINGS,TAG0+4,0xdeadbeef);call(u,0x8120264,SETTINGS,TAG0+127,0x1234)
call(u,0x8137698,0x24010000,0,0,SETTINGS,end=0x813774e)
check(saved.get('pcmap4')==0xdeadbeef and saved.get('pcmap127')==0x1234 and saved.get('pcmap0')==0,'settings writer emits every PC slot attribute')
check(len([k for k in saved if k.startswith('pcmap')])==SLOTS and len(saved)==7+SLOTS+12+14+25+1+4+1+1+1 and saved.get('hearinputs')==0 and saved.get('mcauto')==0 and saved.get('ccbuttons')==0 and saved.get('mcselb')==0 and saved.get('mcsele')==0 and saved.get('mcselect')==0 and saved.get('mcmetro')==0 and saved.get('mcpunch')==0 and saved.get('mctrlmenu')==0 and saved.get('ccecho')==0 and saved.get('usbclk')==0 and saved.get('mcch')==0 and saved.get('mcplay')==0 and saved.get('mcff')==0 and saved.get('autodisarm')==0 and saved.get('hidedefault')==0 and saved.get('usermenu')==0 and saved.get('trkknob8')==0 and saved.get('dimnoinput')==0 and saved.get('bankcc')==0 and saved.get('scenech')==0 and saved.get('midimenu')==0 and saved.get('dinout')==0 and saved.get('ccsync')==1 and saved.get('clksrc')==0,'writer emits 7 stock + 128 slot + 8 MIDI attributes (CC Echo, step 72) + Track Knob 8 (S24) + Hide DEFAULT + Auto Disarm + 12 MIDI Controls + USB Clock')
stub(u,0x8137be8,lambda u:u.reg_write(UC_ARM_REG_R0,1))
def find(u):last[0]=string(u,u.reg_read(UC_ARM_REG_R1)).decode();u.reg_write(UC_ARM_REG_R0,XML if last[0] in saved else 0)
stub(u,0x810747c,find)
def read(u):w32(u,u.reg_read(UC_ARM_REG_R1),saved[last[0]]);u.reg_write(UC_ARM_REG_R0,0)
stub(u,0x8106d9e,read)
OTHER=0x24030000
call(u,0x81377f4,0x24010000,0,0,OTHER,end=0x81378ae)
check(call(u,0x8120234,OTHER,TAG0+4)==0xdeadbeef and call(u,0x8120234,OTHER,TAG0+127)==0x1234,'settings reader restores PC slots')
saved.pop('pcmap4');call(u,0x81377f4,0x24010000,0,0,OTHER,end=0x81378ae)
check(call(u,0x8120234,OTHER,TAG0+4)==0,'older settings.tml without a slot loads it as empty')

# pc_* entry points on a live settings blob.
def session():
 u=heap_machine();call(u,0x8120a52,SETTINGS);saves=[]
 stub(u,0x811e920,lambda u:saves.append((u.reg_read(UC_ARM_REG_R0),string(u,u.reg_read(UC_ARM_REG_R1)),u.reg_read(UC_ARM_REG_R2))))
 return u,saves
def slot(u,i):return call(u,0x8120234,SETTINGS,TAG0+i)
def slots(u):return {i:v for i in range(SLOTS) if (v:=slot(u,i))}
u,_=session();u.mem_write(0x24010000,b'My Song\0')
check(call(u,PC['pc_hash'],0x24010000)==fnv('my song'),'pc_hash is FNV-1a of the lower-cased name')

VIEW=0x24040000;KB=0x24060000
# Rename and delete follow the name.
u,saves=session();renames=[];deletes=[]
stub(u,0x8122468,lambda u:renames.append((string(u,u.reg_read(UC_ARM_REG_R1)),string(u,u.reg_read(UC_ARM_REG_R2)))))
stub(u,0x8122f50,lambda u:deletes.append(string(u,u.reg_read(UC_ARM_REG_R1))))
call(u,0x8120264,SETTINGS,TAG0+9,fnv('Old'));u.mem_write(0x24010000,b'Old\0');u.mem_write(0x24010100,b'New Name\0')
call(u,PC['pc_rename'],SESSION,0x24010000,0x24010100)
check(renames==[(b'Old',b'New Name')] and slots(u)=={9:fnv('new name')} and len(saves)==1,'rename runs natively and moves Bank 10 to the new name')
u.mem_write(0x24010000,b'Unassigned\0');call(u,PC['pc_rename'],SESSION,0x24010000,0x24010100)
check(len(renames)==2 and len(saves)==1,'renaming an unassigned project does not save settings')
u.mem_write(0x24010100,b'NEW NAME\0');call(u,PC['pc_delete'],SESSION,0x24010100)
check(deletes==[b'NEW NAME'] and slots(u)=={} and len(saves)==2,'delete clears the slot (case-insensitive) then deletes natively')

# MIDI capture stub (TIM4 IRQ context, r0=status, r4=message).
MSG=0x24010000
def isr(status,data1):
 u=machine();w32(u,STATE+4,0);u.mem_write(MSG,bytes([status,data1,0,0,2]))
 u.reg_write(UC_ARM_REG_R4,MSG);u.reg_write(UC_ARM_REG_R0,status&0xf0 if status<0xf0 else status);u.reg_write(UC_ARM_REG_SP,0x2407f000)
 hit=[]
 def resume(u,a,n,_):
  if a in (0x8103386,0x81033ba):hit.append(a);u.emu_stop()
 u.hook_add(UC_HOOK_CODE,resume,begin=0x8103380,end=0x81033c0)
 u.emu_start(PC['pc_midi_isr']|1,0,count=20)
 if not hit:raise AssertionError('ISR stub did not resume stock code')
 return hit[0],u32(u,STATE+4)
check(isr(0xc0,0x05)==(0x8103386,0x1005),'Program Change 5 (channel 1) stored as 0x1000|ch<<8|program, stock forwarding resumes')
check(isr(0xcf,0x7f)==(0x8103386,0x1f7f),'Program Change channel 16 keeps its channel')
check(isr(0xd0,0x05)==(0x81033ba,0),'non-PC status takes the stock ignore path without touching pending')


# Bank Select stub at 0x08103378: CC 0 stores its value, everything else
# resumes the stock dispatch with the original compare flags.
TR=0x38800fa0
def cc(status,d1,d2):
 u=machine();w32(u,TR+0x18,0);w32(u,TR+0x1c,0);u.mem_write(MSG,bytes([status,d1,d2,0,3]))
 u.reg_write(UC_ARM_REG_R4,MSG);u.reg_write(UC_ARM_REG_R0,status&0xf0 if status<0xf0 else status);u.reg_write(UC_ARM_REG_SP,0x2407f000)
 hit=[]
 def resume(u,a,n,_):
  if a in (0x8103386,0x810337c):hit.append(a);u.emu_stop()
 u.hook_add(UC_HOOK_CODE,resume,begin=0x8103370,end=0x8103390)
 u.emu_start(PC['pc_midi_cc']|1,0,count=20)
 if not hit:raise AssertionError('CC stub did not resume stock code')
 cc.lsb=u32(u,TR+0x1c)
 return hit[0],u32(u,TR+0x18),(u.reg_read(UC_ARM_REG_CPSR)>>29)&3
check(cc(0xb0,0,5)==(0x8103386,0x1005,3) and cc.lsb==0,'Bank Select MSB (CC 0 = 5) stored, stock CC forwarding resumes')
check(cc(0xb0,32,9)==(0x8103386,0,3) and cc.lsb==0x1009,'Bank Select LSB (CC 32 = 9) stored separately')
check(cc(0xb4,0,1)[1]==0x1401,'Bank Select keeps its channel (5)')
check(cc(0xb0,7,100)[:2]==(0x8103386,0),'other controllers (CC 7) forwarded untouched')
r=cc(0x90,60,100);check(r[:2]==(0x810337c,0) and r[2]==0,'non-CC status resumes at the stock bhi with the compare flags (lower)')
r=cc(0xe0,0,64);check(r[:2]==(0x810337c,0) and r[2]==1,'higher status resumes with carry set (stock bhi taken)')

# Main loop, banks: Bank Select -> 300 ms settle -> event 0x18 (LoadBank) for
# the project with that Bank #; dropped while recording, while a load runs or
# during a bank load sequence. Program Change -> scene request (see below).
u,_=session();names=['Alpha','Beta','My Song','Delta']
stub(u,0x8100730,lambda u:None)
def listname(u):
 i=u.reg_read(UC_ARM_REG_R1)
 if i<len(names):u.mem_write(u.reg_read(UC_ARM_REG_R2),names[i].encode()+b'\0');u.reg_write(UC_ARM_REG_R0,1)
 else:u.reg_write(UC_ARM_REG_R0,0)
stub(u,0x810204e,listname)
curname=['']
stub(u,0x8122458,lambda u:u.mem_write(u.reg_read(UC_ARM_REG_R1),curname[0].encode()+b'\0'))  # current project name
RING=0x30000180;NOW=0x3001eb3c;LOADNAME=0x3001734c;LOADBUF=0x24012000;clock=[1000]
ENGINE=0x30040000;plays=[]
w32(u,0x3000a894,ENGINE)
stub(u,0x81087e8,lambda u:plays.append((u.reg_read(UC_ARM_REG_R0),u.reg_read(UC_ARM_REG_R1),u.reg_read(UC_ARM_REG_R2),u.reg_read(UC_ARM_REG_R3))))
w32(u,LOADNAME,LOADBUF);u.mem_write(LOADBUF,b'\0')
w32(u,STATE,0x50434d31)
def main(bank=0,dt=0,moving=False,program=0):
 clock[0]+=dt;w32(u,NOW,clock[0]);w32(u,TR+0x18,bank);w32(u,STATE+4,program);before=u32(u,RING+0x1488)
 if moving:w32(u,ENGINE+0x78b0,u32(u,ENGINE+0x78b0)+32)
 call(u,PC['pc_main'],RING);after=u32(u,RING+0x1488)
 e=bytes(u.mem_read(RING+0xe84+(before&63)*24,24))
 return after-before,struct.unpack('<H',e[:2])[0],struct.unpack('<I',e[12:16])[0],u32(u,TR+0x18)
def phase():return u32(u,TR+4)
def complete(moving=False):
 u.mem_write(LOADBUF,b'Busy\0');main(dt=20,moving=moving);u.mem_write(LOADBUF,b'\0');main(dt=20,moving=moving);main(dt=320,moving=moving)
call(u,0x8120264,SETTINGS,TAG0+2,fnv('my song'));call(u,0x8120264,SETTINGS,TAG0+1,fnv('beta'))
u.mem_write(SESSION+0x739a,b'\x07')
check(main(0x1002)[0]==0 and main(dt=250)[0]==0,'Bank Select waits for the 300 ms settle')
check(main(dt=60)==(1,0x18,2,0) and phase()==2,'then Bank 3 (CC 0 = 2) posts Load event 0x18 for list index 2')
check(u32(u,STATE+24)==0x107,'current page (7) remembered for after the load')
check(main(0x1001,dt=10)[0]==0 and main(dt=400)[0]==0,'Bank Select during the bank load sequence is ignored')
complete();check(phase()==0,'sequence ends 300 ms after the load completes')
check(main(0x1001,dt=10)[0]==0 and main(0x1002,dt=222)[0]==0 and main(dt=310)==(1,0x18,2,0),'Bank Selects 222 ms apart collapse: only the last one loads')
complete()
u.mem_write(LOADBUF,b'Alpha\0')
check(main(0x1001,dt=10)[0]==0 and main(dt=500)[0]==0,'Bank Select during a running (manual) load is ignored')
u.mem_write(LOADBUF,b'\0');check(main(dt=500)[0]==0,'and does not fire afterwards')
for flag in (0x73d6,0x73d7):
 u.mem_write(SESSION+flag,b'\x01')
 check(main(0x1002,dt=10)[0]==0 and main(dt=400)[0]==0,'Bank Select ignored while recording (flag +0x%x)'%flag)
 u.mem_write(SESSION+flag,b'\x00')
check(main(0x1003,dt=500)[0]==0 and main(dt=400)[0]==0,'unassigned Bank #: nothing')
def main_lsb(lsb,dt=0):
 w32(u,TR+0x1c,lsb);return main(dt=dt)
check(main_lsb(0x1001,dt=500)[0]==0 and main(dt=400)[0]==0,'Bank CC = MSB (default): CC 32 is ignored')
call(u,0x8120264,SETTINGS,0x28b,1)
check(main(0x1002,dt=500)[0]==0 and main(dt=400)[0]==0,'Bank CC = LSB: CC 0 is ignored')
check(main_lsb(0x1002,dt=500)[0]==0 and main(dt=400)==(1,0x18,2,0),'Bank CC = LSB: CC 32 = 2 loads Bank 3')
complete();call(u,0x8120264,SETTINGS,0x28b,0)
# MIDI channels (Tools > MIDI): 0 All, 1 None, 2..17 = channel 1..16.
call(u,0x8120264,SETTINGS,0x28f,1+5)
check(main(0x1302,dt=500)[0]==0 and main(dt=400)[0]==0,'PC Ch = 5: Bank Select on channel 4 ignored')
check(main(0x1402,dt=500)[0]==0 and main(dt=400)==(1,0x18,2,0),'PC Ch = 5: Bank Select on channel 5 loads')
complete()
call(u,0x8120264,SETTINGS,0x28f,1)
check(main(0x1402,dt=500)[0]==0 and main(dt=400)[0]==0,'PC Ch = None: every Bank Select ignored')
call(u,0x8120264,SETTINGS,0x28f,0)
call(u,0x8120264,SETTINGS,0x290,1)
check(main(0x1402,dt=500)[0]==0 and main(dt=400)==(1,0x18,2,0),'old Bank Ch setting (None) no longer filters')
complete();call(u,0x8120264,SETTINGS,0x290,0)
# Bank Select for the project already loaded: ignored (no reload, no delay).
curname[0]='My Song'
check(main(0x1002,dt=500)[0]==0 and u32(u,STATE+16)==0 and main(dt=400)[0]==0,'Bank Select for the loaded project (My Song) is dropped at once')
curname[0]='Alpha'
check(main(0x1002,dt=500)[0]==0 and main(dt=400)==(1,0x18,2,0),'from another project it loads')
complete();curname[0]=''

# Restart after a bank load: internal transport playing -> Play once the load is done.
def run_load(moving,ext=None):
 del plays[:]
 for _ in range(3):main(dt=20,moving=moving)
 w32(u,TR,clock[0]-ext if ext is not None else 0)
 main(0x1001,dt=10,moving=moving);r=main(dt=310,moving=moving)
 u.mem_write(LOADBUF,b'Beta\0');main(dt=20);main(dt=2000)
 before=len(plays);u.mem_write(LOADBUF,b'\0');main(dt=100);mid=len(plays);main(dt=250)
 return r[0],before,mid,list(plays)
r=run_load(True)
check(r[0]==1 and r[1]==0 and r[2]==0 and r[3]==[(ENGINE,0x79,0x18,0)],'playing (internal clock): Play sent 300 ms after the bank load completes')
check(run_load(False)[3]==[],'stopped before: no Play')
check(run_load(True,ext=100)[3]==[],'external MIDI clock running: no Play (waits for the master Start)')
# MIDI realtime stub: replays the two stock instructions, stamps the UI clock.
v=machine();w32(v,NOW,0x1234);v.reg_write(UC_ARM_REG_SP,0x2407f000);v.reg_write(UC_ARM_REG_R3,0x55)
v.mem_write(0x2407f000,b'\xaa'*0x20)
hit=[]
def resume(v,a,n,_):
 if a==0x81033e6:hit.append(a);v.emu_stop()
v.hook_add(UC_HOOK_CODE,resume,begin=0x81033e6,end=0x81033e6)
v.emu_start(PC['pc_midi_realtime']|1,0,count=20)
check(hit and v.reg_read(UC_ARM_REG_R3)==0 and bytes(v.mem_read(0x2407f011,4))==bytes(4) and u32(v,TR)==0x1234,'realtime stub replays stock code, stamps the clock, resumes at 0x081033e6')

# After the Load event: return to the remembered page instead of MIXER.
pages=[];stub(u,0x8122508,lambda u:pages.append(u.reg_read(UC_ARM_REG_R1)))
def after(saved):w32(u,STATE+24,saved);call(u,PC['pc_after_load'],SESSION,2,0,0);return pages[-1],u32(u,STATE+24)
check(after(0x107)==(7,0),'after a PC load the previous page (7) is shown')
check(after(0)==(2,0),'a normal Load still shows MIXER')
check(after(0x10a)[0]==2 and after(0x11e)[0]==2,'keyboard/keypad overlay pages fall back to MIXER')

# Tools panel: PC slots never become rows.
rows=[];stub(u,0x8138546,lambda u:rows.append(u.reg_read(UC_ARM_REG_R1)))
for tag in (0x80,0x81,0x117,TAG0,TAG0+127,0x28b,0x28f,0x290,0x291,0x292,0x293,0x294,0x1e8,0x1e9,0x157,0x158,0x204,0x18d,0x19a,0x1c1,0x1cb,0x1cd,0x1d7,0x1d9,0x2a2,0x2a5,0x2a7,0x2ac):call(u,PC['pc_tools_append'],0x24070000,tag,0)
check(rows==[0x80,0x81,0x291,0x1e9,0x204],'Tools rows: Bank # slots, MIDI and User settings and MIDIStopRcv hidden (Auto Disarm too), the MIDI Controls rows and headings too (step 118: they showed on Tools); the MIDI and User Settings rows shown (S25)')


# ---------------------------------------------------------------- Scenes
APP=0xc0f00000;EDIT=APP+0x1e978;ROW=EDIT+0x9c8+0x99ec
# A booted machine (bank allocated by the parameter-definitions hook) with
# native tag tables for every cell, the M4 .data image, heap and C locale.
def scene_machine():
 u=machine();heap=[0xc0100000]
 def alloc(u):
  a=heap[0];heap[0]=(a+u.reg_read(UC_ARM_REG_R0)+15)&~15;u.reg_write(UC_ARM_REG_R0,a)
 stub(u,0x8103128,alloc)
 u.mem_write(0x30000000,bytes(u.mem_read(0x0814d230,0x400)))  # M4 .data image (startup copy)
 w32(u,0x30000088,0xc0800000);w32(u,0x3000008c,0xc0400000)    # main heap (XML library)
 call(u,0x8134cb8,0)
 for c in range(12):table_init(u,SESSION+0xc08+c*0x30,1)
 table_init(u,SESSION+0xe78,2)
 for i in range(1,7):table_init(u,SESSION+0xe78+i*0x10,3)
 table_init(u,SESSION+0xe48,4);table_init(u,SESSION+0xe58,5);table_init(u,SESSION+0xe68,8)
 w32(u,0x3000d9fc,APP);w32(u,EDIT,0x814ca10)
 stub(u,0x8122508,lambda u:u.mem_write(SESSION+0x739a,bytes([u.reg_read(UC_ARM_REG_R1)])))  # page switch
 stub(u,0x8123818,lambda u:None)
 stub(u,0x81224d4,lambda u:projsaves.append(u.reg_read(UC_ARM_REG_R0)))  # SessionMgr::Save
 # the edit page's bottom button (view+0x888): label and rect calls recorded
 w32(u,EDIT+0x888,BVT);w32(u,BVT+0x20,0x8137d04|1)
 stub(u,0x813820c,lambda u:button.append(('label',string(u,u.reg_read(UC_ARM_REG_R1)).decode())))
 stub(u,0x8137d04,lambda u:button.append(('rect',struct.unpack('<4i',u.mem_read(u.reg_read(UC_ARM_REG_R1),16)))))
 return u
projsaves=[];button=[];BVT=0x24017000
def table_init(u,addr,kind):
 u.mem_write(0x24010000,bytes([kind]));call(u,0x81202b8,addr,0x24010000);w32(u,addr,0x814ae3c)
def taddr(cell):
 return SESSION+(0xc08+cell*0x30 if cell<12 else 0xe78+(cell-0x0c)*0x10 if cell<=0x12 else 0xe48+(cell-0x14)*0x10)
SB=lambda u:u32(u,0x38800fd4)
def items(u):
 b=SB(u);n=u32(u,b+4)
 return [(u.mem_read(b+0x20+4*j,1)[0],struct.unpack('<H',u.mem_read(b+0x22+4*j,2))[0]) for j in range(n)]
def tget(u,cell,id):return call(u,0x8120234,taddr(cell),id)&0xffffffff
def tset(u,cell,id,v):call(u,0x8120264,taddr(cell),id,v&0xffffffff)
u=scene_machine()
check(u32(u,0x38800fd0)==0x53434e31 and SB(u)>=0xc0100000,'scene bank allocated once at boot (parameter-definitions hook)')
TRACK={0x4,0x3,0x63,0xda,0xdb,0x15d,0x15e,0x15f,0x160,0x161,0x163,0x1ae}|set(range(0x119,0x130))
INSERT={0x1ba,0x1bb,0x1bc,0x1bd,0x1be,0x1d5,0x1de} # F6: insert type, knobs, On, chord
TRACK|=INSERT
MASTER={0x4,0x160,0xb5,0x43,0x1b6,0x1b7,0x1b8}|set(range(0x130,0x13c))|set(range(0x119,0x130))

# Scene page actions: A on PROJ opens it; A on the page acts on the selected row.
B0=SB(u)
FIELDS=0x20+768*4+16*768*4+64*8+64*2
def field(i):return SB(u)+FIELDS+4*i
def used(u):return u32(u,SB(u)+8)
def current(u):return u32(u,SB(u)+12)
def val(u,k,j):return u32(u,SB(u)+0x20+768*4+(k*768+j)*4)
def page(p):u.mem_write(SESSION+0x739a,bytes([p]))
def press_a():call(u,PC['pc_button_a'],SESSION,0)
def select(id=0x2b0):u.mem_write(0x24011400,struct.pack('<HHIHHIII',2,0,0x8148664,0,0,id,0,0));return call(u,PC['pc_edit_event'],EDIT,0x24011400)
def act(row,value=None):
 page(0x19);w32(u,field(4),1);w32(u,ROW,row)
 if value is not None:w32(u,field(row),value)
 select()
def save(n):act(1,n)
tset(u,0,0x4,-6000);tset(u,3,0x160,1);tset(u,0x0c,0x132,-18000);tset(u,0x14,0x33,250)
tset(u,5,0x1ba,13);tset(u,5,0x1bb,264);tset(u,5,0x1bc,900);tset(u,5,0x1de,3)
save(1)
it=items(u)
check(used(u)==1 and current(u)==1 and len(it)>400,'Save Scene 1 builds the template (%d values) and snapshots it'%len(it))
check(all(id in TRACK for c,id in it if c<12),'tracks: only level/pregain/pan/sends/mute/solo/comp/EQ/gate/insert')
check(all((c,id) in it for c in range(12) for id in INSERT),'F6: every track captures its insert (type, Drive/Tone/Mix/Output, On, chord)')
print('INFO scene values',len(it),'of 768')
check(not any(id in (0x112,0x162,0x16d,0x16e) or 0x1f<=id<=0x2b for c,id in it if c<12),'tracks: no source, rec-enable, play, asset or ducking')
check(all(id in MASTER for c,id in it if c==0x0c),'master: compressor/EQ/level/mute/saturation only (no routing/USB)')
check(all(id in (0x4,0x160) for c,id in it if 0x0d<=c<=0x12),'aux buses: level and mute only')
fx1=[id for c,id in it if c==0x14]
check(fx1 and fx1[0]==0x1a0 and 0x33 in fx1,'FX1: every delay parameter, mode (0x1a0) first')
fx2=[id for c,id in it if c==0x15]
check(fx2 and fx2[0]==0x155,'FX2: reverb style (0x155) first')
check([id for c,id in it if c==0x16]==[0x85],'project settings (cell 0x16): BPM only, no metronome/transport/clock')
check(not any(c==0x13 or c>0x16 for c,_ in it),'no other cells')
j=it.index((0,0x4));check(val(u,0,j)==(-6000)&0xffffffff,'snapshot holds the live track 1 level')
tset(u,0,0x4,-1000);tset(u,3,0x160,0);tset(u,5,0x1ba,9);tset(u,5,0x1bb,750);tset(u,5,0x1de,0);tset(u,0x0c,0x132,-6000);tset(u,0x14,0x33,500);tset(u,0x14,0x1a0,2);tset(u,0x16,0x85,90)
save(2)
check(used(u)==3 and current(u)==2,'Save Scene 2 (scene page row 2 + Select)')

# Recall: changed values only, through the knob path, at most 24 per pass, FX mode first.
knob=[]
def knobpath(u):
 cell=struct.unpack('<H',u.mem_read(u.reg_read(UC_ARM_REG_R1),2))[0];id=u.reg_read(UC_ARM_REG_R2);v=u.reg_read(UC_ARM_REG_R3)
 knob.append((u.reg_read(UC_ARM_REG_R0),cell,id,v))
 # apply like the native handler would (table set)
 base=u32(u,taddr(cell)+4);n=struct.unpack('<H',u.mem_read(taddr(cell)+10,2))[0]
 for i in range(n):
  if struct.unpack('<H',u.mem_read(base+8*i,2))[0]==id:w32(u,base+8*i+4,v)
stub(u,0x8124b44,knobpath)
stub(u,0x8100730,lambda u:None)
LOADNAME=0x3001734c;LOADBUF=0x24012000;w32(u,LOADNAME,LOADBUF);u.mem_write(LOADBUF,b'\0')
clock=[5000]
curname=['Mine'];stub(u,0x8122458,lambda u:u.mem_write(u.reg_read(UC_ARM_REG_R1),curname[0].encode()+b'\0'))
def mainpass(program=0,bank=0,dt=5):
 clock[0]+=dt;w32(u,0x3001eb3c,clock[0]);w32(u,STATE+4,program);w32(u,TR+0x18,bank)
 n=len(knob);call(u,PC['pc_main'],0x30000180);return len(knob)-n
for _ in range(3):
 for c in range(12):tset(u,c,0x63,77)  # extra differences: pan on all tracks
act(0,1)
passes=[]
while True:
 k=mainpass()
 passes.append(k)
 if k==0 or len(passes)>20:break
calls=knob[:]
check(sum(passes)==len(calls) and max(passes)<=24 and len(passes)>1,'Scene 1 recall replays %d changed values over %d passes (<=24 each)'%(len(calls),len(passes)-1))
check(set((c,id) for _,c,id,_ in calls)>={(0,0x4),(3,0x160),(0x0c,0x132),(0x14,0x33),(0x14,0x1a0)} and all(s==SESSION for s,_,_,_ in calls),'recall sends only differing values, via SessionMgr')
fxcalls=[id for _,c,id,_ in calls if c==0x14]
check(fxcalls.index(0x1a0)<fxcalls.index(0x33),'FX1 mode replayed before its parameters')
check(set((c,id) for _,c,id,_ in calls)>={(5,0x1ba),(5,0x1bb),(5,0x1de)} and tget(u,5,0x1ba)==13 and tget(u,5,0x1bb)==264 and tget(u,5,0x1bc)==900 and tget(u,5,0x1de)==3,'F6: recall restores the insert (CHRD, Pitch, Decay, chord) through the knob path')
check(tget(u,0,0x4)==(-6000)&0xffffffff and tget(u,3,0x160)==1 and tget(u,0x0c,0x132)==(-18000)&0xffffffff and tget(u,0x14,0x33)==250 and tget(u,0x16,0x85)==120,'live state equals scene 1 after recall (BPM back to 120)')
check(current(u)==1 and all(tget(u,c,0x63)==val(u,0,items(u).index((c,0x63))) for c in range(12)),'current scene = 1; every captured value restored')
del knob[:];check(mainpass()==0 and mainpass()==0,'nothing left to replay')

# Program Change recalls scene n+1, immediately; empty scenes and n>16 ignored.
del knob[:];mainpass(program=0x1001)
while mainpass():pass
check(current(u)==2 and tget(u,0x14,0x1a0)==2 and tget(u,0,0x4)==(-1000)&0xffffffff,'Program Change 1 recalls scene 2')
del knob[:];mainpass(program=0x1005);mainpass();check(knob==[] and current(u)==2,'Program Change for an empty scene does nothing')
mainpass(program=0x1010);mainpass();check(knob==[] and current(u)==2,'Program Change 16+ (scene 17+) is ignored')
u.mem_write(SESSION+0x73d7,b'\x01');del knob[:]
mainpass(program=0x1000)
while mainpass():pass
check(current(u)==1 and knob,'scenes recall while recording (no load involved)')
u.mem_write(SESSION+0x73d7,b'\x00')

# Deferral: a scene request waits while a load runs or a Bank Select settles.
del knob[:];u.mem_write(LOADBUF,b'Busy\0')
mainpass(program=0x1001);mainpass();check(knob==[],'Program Change during a load waits')
u.mem_write(LOADBUF,b'\0')
while mainpass():pass
check(current(u)==2 and knob,'and recalls once the load is done')
# Bank Select + Program Change: the scene waits for the project load.
call(u,0x8120a52,SETTINGS)
call(u,0x8120264,SETTINGS,TAG0+5,fnv('Other'))
names=['Mine','Other'];stub(u,0x810204e,listname)
curname[0]='Mine'
del knob[:];mainpass(bank=0x1005,program=0x1000);mainpass(dt=100)
check(knob==[],'Bank Select (another project) + Program Change: scene waits while the bank settles')
for _ in range(8):mainpass(dt=50)
u.mem_write(LOADBUF,b'Other\0');mainpass(dt=20);check(knob==[],'and while the project loads')
u.mem_write(LOADBUF,b'\0');curname[0]='Other';mainpass(dt=50);check(knob==[],'and for 300 ms after it')
for _ in range(10):mainpass(dt=50)
check(current(u)==1,'then the scene is recalled in the loaded project')
del knob[:];mainpass(bank=0x1005,program=0x1001)
while mainpass():pass
check(current(u)==2,'Bank Select for the loaded project + Program Change: scene recalled at once')
call(u,0x8120264,SETTINGS,0x28f,1+3)
del knob[:];mainpass(program=0x1100);mainpass()
check(current(u)==2 and knob==[],'PC Ch = 3: Program Change on channel 2 ignored')
mainpass(program=0x1200)
while mainpass():pass
check(current(u)==1,'PC Ch = 3: Program Change on channel 3 recalls')
call(u,0x8120264,SETTINGS,0x28f,0)

# Project XML: <scenes> written by the project-writer hook, read back by the reader hook.
DOC=0x24060000;STR=[0x24070000]
def s(txt):
 a=STR[0];u.mem_write(a,txt+b'\0');STR[0]+=0x40;return a
def el(n):return call(u,u32(u,u32(u,n)),n) if n else 0
call(u,0x81078c0,DOC,1,0)
docel=el(call(u,0x8106c92,DOC,call(u,0x8107b16,DOC,s(b'document'))))
sess=el(call(u,0x8106c92,docel,call(u,0x8107b16,DOC,s(b'session'))))
saved1=[val(u,0,j) for j in range(len(items(u)))];saved2=[val(u,1,j) for j in range(len(items(u)))]
cv=call(u,0x8107b16,DOC,s(b'cvmap'))
r=call(u,PC['sc_write'],sess,cv,DOC)
check(r==cv,'writer hook still inserts <cvmap> and returns it')
scenes=call(u,0x8106ae8,sess,s(b'scenes'))
check(scenes!=0 and call(u,0x8106ae8,scenes,s(b'scene'))!=0,'<scenes><scene> written under <session>')
freed=[]
stub(u,0x81079c0,lambda u:freed.append(u.reg_read(UC_ARM_REG_R0)))
for k in (0,1):
 for j in range(len(saved1)):w32(u,SB(u)+0x20+768*4+(k*768+j)*4,0)
w32(u,SB(u)+8,0);w32(u,SB(u)+12,0);w32(u,SB(u)+24,0x103)
call(u,PC['sc_read'],DOC,count=30000000) # 664 values x 22 cells per scene (project load only)
check(freed==[DOC],'reader hook frees the document (stock behaviour)')
check(used(u)==3 and current(u)==1,'scenes 1-2 and the current scene restored from the project XML')
check([val(u,0,j) for j in range(len(saved1))]==saved1 and [val(u,1,j) for j in range(len(saved2))]==saved2,'all %d values of both scenes round-trip exactly'%len(saved1))
check(u32(u,SB(u)+24)==0x103,'a pending scene request survives a project load')
# A project without <scenes> clears them.
DOC2=0x24064000;call(u,0x81078c0,DOC2,1,0)
d2=el(call(u,0x8106c92,DOC2,call(u,0x8107b16,DOC2,s(b'document'))));el(call(u,0x8106c92,d2,call(u,0x8107b16,DOC2,s(b'session'))))
call(u,PC['sc_read'],DOC2)
check(used(u)==0 and current(u)==0,'loading a project without scenes clears them')
s3=el(call(u,0x8106ae8,DOC2,s(b'document')));s3=call(u,0x8106ae8,s3,s(b'session'))
cv2=call(u,0x8107b16,DOC2,s(b'cvmap'));call(u,PC['sc_write'],s3,cv2,DOC2)
check(call(u,0x8106ae8,s3,s(b'scenes'))==0 and call(u,0x8106ae8,s3,s(b'cvmap'))!=0,'writer with no scenes adds no <scenes> (cvmap still written)')

# ---------------------------------------------------------------- s3 pages
# Scene page: A on PROJ -> page 0x19 shown with cell 0x17; rows, edits, actions.
BROWSER=APP+0x28d60;w32(u,BROWSER,0x814cb14);w32(u,BROWSER+0x614,0)
names=['Mine','Other'];curname[0]='Mine'
save(1);save(2)  # the XML test above cleared the scenes (project without <scenes>)
page(0x18);w32(u,field(4),0)
press_a()
check(u.mem_read(SESSION+0x739a,1)[0]==0x19 and u32(u,field(4))==1,'A on PROJ opens the scene page (page 0x19, scene flag set)')
check([u32(u,field(i)) for i in range(3)]==[current(u),3,0],'rows start at: current scene, next free slot (3), Bank # of the selected project (none)')
posted=[]
stub(u,0x813c384,lambda u:posted.append(struct.unpack('<HHIHHIII',u.mem_read(u.reg_read(UC_ARM_REG_R1),24))))
u.mem_write(0x24011000,struct.pack('<HHIHHIII',0xab,0,0x8148664,0x16,0,0,0,0))
call(u,PC['pc_projset_post'],SESSION,0x24011000)
check(posted[-1][0]==0xab and posted[-1][3]==0x17,'page 0x19 shows cell 0x17 while the scene page is open')
w32(u,field(4),0);u.mem_write(0x24011000,struct.pack('<HHIHHIII',0xab,0,0x8148664,0x16,0,0,0,0));call(u,PC['pc_projset_post'],SESSION,0x24011000)
check(posted[-1][3]==0x16,'B on PROJ (no flag): project settings (cell 0x16) as stock')
LIST=0x24020000;rowsl=[]
stub(u,0x8138546,lambda u:rowsl.append((u.reg_read(UC_ARM_REG_R1),u.reg_read(UC_ARM_REG_R2))))
def page_rows(cell):
 del rowsl[:];u.mem_write(0x24011800,struct.pack('<H',cell));w32(u,LIST,99);r=call(u,PC['pc_page_rows'],SESSION,0x24011800,LIST);return r,u32(u,LIST),list(rowsl)
w32(u,field(0),2);w32(u,field(1),3);w32(u,field(2),6)
del button[:]
check(page_rows(0x17)==(1,0,[(0x28c,2),(0x28d,3),(0x28e,6)]),'scene page rows: Scene 2, Save to 3, Bank # 6')
check(button==[('label','Select'),('rect',(226,182,93,38))] and u32(u,EDIT+0x888+0x14)==0x2b0,'scene page: bottom button labelled "Select" at the right (id 0x2b0, past the definition table)')
call(u,0x8120264,SETTINGS,0x28b,1);call(u,0x8120264,SETTINGS,0x28f,3)
check(page_rows(0x1b)[2]==[(0x28b,1),(0x28f,3),(0x117,1),(0x292,0),(0x293,1),(0x1dd,0),(0x2a7,0),(0x294,0),(0x2a1,0),(0x1dc,0)],'MIDI page rows: Bank CC, PC Ch, MIDIStopRcv (stock default on), MIDI Out, Map CC Sync (USB), CC Echo, CC Buttons (Value, step 119), Clock Src, USB Clock, then Ctrl Ch and the eleven MIDI Controls')
check([r for r,_ in page_rows(0x1f)[2]]==[0x295,0x1d7,0x296,0x297,0x298,0x29f,0x2a0,0x29b,0x18d,0x1cb,0x2ac,0x1d8,0x299,0x29a,0x2a2,0x193,0x194,0x195,0x1cd,0x18e,0x18f,0x190,0x191,0x192,0x1d9,0x196,0x29c,0x29d,0x29e,0x197,0x198,0x199,0x19a,0x1c1,0x1c2,0x1ce,0x1c3,0x1c4,0x1c5,0x1cf,0x1c6,0x1c7,0x1c8,0x1c9,0x1ca],'steps 73-74: MIDI Controls page: Ctrl Ch, then Transport, Track, Edit, Move, Scenes, Pages under headings')
call(u,0x8120264,SETTINGS,0x28b,0);call(u,0x8120264,SETTINGS,0x28f,0)
call(u,0x8120264,SETTINGS,0x1e8,1)
check(page_rows(0x1c)[2]==[(0x290,0),(0x1e8,1),(0x1ea,0),(0x157,0),(0x158,0),(0x16c,0)],'User Settings page rows: Dim No Input, Track Knob 8, Hide _DEFAULT (S27), Auto Disarm, Hear Inputs, Gate Learn')
call(u,0x8120264,SETTINGS,0x1e8,0)
built=[];stub(u,0x8121cf4,lambda u:(built.append(struct.unpack('<H',u.mem_read(u.reg_read(UC_ARM_REG_R1),2))[0]),u.reg_write(UC_ARM_REG_R0,7)))
del button[:]
check(page_rows(0x16)[0]==7 and built==[0x16],'other cells use the stock builder')
check(button==[('label',''),('rect',(0,182,320,38))] and u32(u,EDIT+0x888+0x14)==0,'other edit pages: the button is reset to stock (empty, full width, id 0)')
knobs=[];saves=[]
stub(u,0x8124b44,lambda u:knobs.append((struct.unpack('<H',u.mem_read(u.reg_read(UC_ARM_REG_R1),2))[0],u.reg_read(UC_ARM_REG_R2),u.reg_read(UC_ARM_REG_R3))))
stub(u,0x811e920,lambda u:saves.append(1))
def edit(cell,id,v):u.mem_write(0x24011800,struct.pack('<H',cell));call(u,PC['pc_knob'],SESSION,0x24011800,id,v&0xffffffff,0)
edit(0x17,0x28c,5);edit(0x17,0x28d,40);edit(0x17,0x28e,-3)
check([u32(u,field(i)) for i in range(3)]==[5,16,0] and knobs==[],'scene page edits only change the selections (clamped 1-16 / 0-128), nothing reaches the engine')
edit(0x1b,0x28f,4)
check(knobs==[(0x18,0x28f,4)] and saves,'MIDI page edits go to the settings (cell 0x18) and save settings.tml')
del knobs[:],saves[:];edit(0x1c,0x1e8,1)
check(knobs==[(0x18,0x1e8,1)] and saves,'User Settings page edits go to the settings (cell 0x18) and save settings.tml')
del knobs[:];edit(3,0x4,-100)
check(knobs==[(3,0x4,(-100)&0xffffffff)],'other edits pass through to the knob path')
toolsev=[];stub(u,0x8131210,lambda u:(toolsev.append(1),u.reg_write(UC_ARM_REG_R0,5)))
def tools(ev,id):u.mem_write(0x24011000,struct.pack('<HHIHHIII',ev,0,0x8148664,0,0,1,id,0));return call(u,PC['pc_tools_event'],0x24030000,0x24011000)
del posted[:]
check(tools(0x3d,0x291)==0 and not posted and not toolsev,'turning the Tools "MIDI:" row does nothing (no value, no page)')
check(tools(0x3c,0x1e9)==0 and not posted and not toolsev,'turning the Tools "User Settings" row does nothing')
# A tap on a row: list widget event 0x145 with the row index.
LW=0xc1100000;taps=[]
stub(u,0x813d89c,lambda u:(taps.append(u.reg_read(UC_ARM_REG_R0)),u.reg_write(UC_ARM_REG_R0,0)))
w32(u,LW+0x99e8,4)
for i,id in enumerate((0x80,0x81,0x291,0x1e9)):u.mem_write(LW+0xe8+i*0x330+0x32c,struct.pack('<H',id))
def tap(ev,row):u.mem_write(0x24011000,struct.pack('<HHIHHIII',ev,0,0x8148664,0,0,row,0,0));return call(u,PC['pc_list_event'],LW,0x24011000)
del posted[:]
check(tap(0x145,2)==0 and taps==[LW] and posted and posted[-1][0]==0xab and posted[-1][3]==0x1b,'tapping the MIDI row: stock selection, then the MIDI page (cell 0x1b) opens')
del posted[:]
del posted[:];check(tap(0x145,3)==0 and posted and posted[-1][0]==0xab and posted[-1][3]==0x1c,'tapping the User Settings row: the User Settings page (cell 0x1c) opens')
del posted[:]
check(tap(0x145,0)==0 and not posted,'tapping another row (Brightness) only selects it')
check(tap(0x145,5)==0 and not posted and tap(0x144,2)==0 and not posted,'out-of-range rows and other list events: stock only')
check(tools(0x3c,0x80)==5 and toolsev,'other Tools rows behave as stock')
# Bank # row: assign the number to the project selected in PROJ.
w32(u,BROWSER+0x614,1);page(0x18);press_a()
check(u32(u,field(2))==6 and u32(u,field(3))==fnv('Other'),'Bank # row starts at the selected project\'s number (Other = 6)')
act(2,9)
check(call(u,0x8120234,SETTINGS,TAG0+8)==fnv('Other') and call(u,0x8120234,SETTINGS,TAG0+5)==0,'A on the Bank # row moves Other to Bank 9')
act(2,0)
check(all(call(u,0x8120234,SETTINGS,TAG0+i)!=fnv('Other') for i in range(SLOTS)),'Bank # 0 clears it')
TOAST=lambda:u32(u,field(8))
call(u,0x8120264,SETTINGS,TAG0+3,fnv('Third'))
act(2,4)
check(call(u,0x8120234,SETTINGS,TAG0+3)==fnv('Third') and all(call(u,0x8120234,SETTINGS,TAG0+i)!=fnv('Other') for i in range(SLOTS)) and TOAST()==(7<<8)|4,'Select on a Bank # another project has: refused, "BANK 4 IN USE"')
w32(u,0x3001eb3c,50000);w32(u,field(9),0);w32(u,field(8),0)
edit(0x17,0x28e,4)
check(TOAST()==(7<<8)|4 and u32(u,field(2))==4,'turning onto a used number: "BANK 4 IN USE" shows at once')
edit(0x17,0x28e,5)
check(u32(u,field(9))==50000,'turning on to a free number: the warning is cleared')
call(u,0x8120264,SETTINGS,TAG0+3,0)
act(0,9);check(TOAST()==(2<<8)|9,'recalling an empty scene shows "SCENE 9 IS EMPTY"')
act(0,1);check(TOAST()==(1<<8)|1,'recall shows "SCENE 1"')
page(0x02);w32(u,field(4),1);n=current(u);press_a()
check(current(u)==n and u32(u,field(4))==1,'A on other pages does nothing new')
page(0x19);w32(u,field(4),1);w32(u,ROW,1);w32(u,field(1),5);used1=used(u);press_a()
check(u.mem_read(SESSION+0x739a,1)[0]==0x18 and u32(u,field(4))==0 and used(u)==used1,'A on the scene page leaves it (back to PROJ), no action')
stockev=[];stub(u,0x813cfb8,lambda u:(stockev.append(1),u.reg_write(UC_ARM_REG_R0,1)))
page(0x19);w32(u,field(4),0);w32(u,ROW,1)
check(select()==0 and used(u)==used1 and not stockev,'Select on project settings (not the scene page): no action')
check(select(3)==1 and stockev,'other edit page events go to the stock handler')
# Scene saves request a project save (SessionMgr::Save) in the main loop.
del projsaves[:];w32(u,field(10),0);act(1,5)
check(u32(u,field(10))==1 and not projsaves,'Select on Save to: project save requested')
u.mem_write(SESSION+0x73d7,b'\x01');mainpass()
check(not projsaves and u32(u,field(10))==1,'deferred while recording')
u.mem_write(SESSION+0x73d7,b'\x00');mainpass()
check(projsaves==[SESSION] and u32(u,field(10))==0,'then SessionMgr::Save runs once')
mainpass();check(len(projsaves)==1,'only once')
# PROJ Save assigns the chosen Bank # to the loaded project; None keeps it.
def proj_save():del projsaves[:];call(u,PC['pc_project_save'],SESSION);return list(projsaves)
curname[0]='Mine';w32(u,field(3),fnv('Mine'));w32(u,field(2),12)
check(proj_save()==[SESSION] and call(u,0x8120234,SETTINGS,TAG0+11)==fnv('Mine') and TOAST()==(5<<8)|12,'PROJ Save with Bank # 12 chosen: Mine gets Bank 12 ("BANK 12"), then the stock save')
w32(u,field(2),0)
check(proj_save()==[SESSION] and call(u,0x8120234,SETTINGS,TAG0+11)==fnv('Mine'),'Bank # None: Mine keeps Bank 12')
w32(u,field(3),fnv('Other'));w32(u,field(2),3)
check(proj_save()==[SESSION] and call(u,0x8120234,SETTINGS,TAG0+2)!=fnv('Other'),'Bank # chosen for another project (not loaded): not applied')
call(u,0x8120264,SETTINGS,TAG0+0,fnv('Other'));w32(u,field(3),fnv('Mine'));w32(u,field(2),1)
check(proj_save()==[SESSION] and call(u,0x8120234,SETTINGS,TAG0+0)==fnv('Other') and call(u,0x8120234,SETTINGS,TAG0+11)==fnv('Mine') and TOAST()==(7<<8)|1,'Bank 1 already used by Other: not taken on save, Mine keeps 12, "BANK 1 IN USE"')
call(u,0x8120264,SETTINGS,TAG0+0,0)
w32(u,field(3),0);w32(u,field(2),0)
# Step 139: DEFAULT, the template for new projects: its Save asks for a name (test_default_save.py).
at=u32(u,0x3001eb3c);curname[0]='DEFAULT';w32(u,field(8),0)
asked=[];PV=0x24060000;w32(u,PV+0x1bd8,PV+0x4000);stub(u,0x81405ac,lambda u:None);stub(u,0x813a414,lambda u:asked.append(struct.unpack('<H',u.mem_read(u.reg_read(UC_ARM_REG_R1),2))[0]))
def press_save():del projsaves[:],asked[:];call(u,PC['pc_project_save'],SESSION,PV);return list(projsaves),list(asked)
check(press_save()==([],[0xd0]),'PROJ Save on DEFAULT: the keyboard, nothing saved')
curname[0]='_default';check(press_save()==([],[0xd0]),'_default is the template too');curname[0]='DEFAULT 2';check(press_save()==([SESSION],[]),'DEFAULT 2 is not')
curname[0]='DEFAULT';u.mem_write(SESSION+0x73a1,b'\0');del projsaves[:];w32(u,field(10),1);mainpass()
check(not projsaves and u32(u,field(10))==0 and TOAST()==16<<8 and u.mem_read(SESSION+0x73a1,1)==b'\1','a scene saved in DEFAULT does not write the project; the Save button is there for it')
curname[0]='Mine';w32(u,0x3001eb3c,at);w32(u,field(8),0)
# B on Tools opens the MIDI page; B elsewhere is stock.
bcalls=[];stub(u,0x8123818,lambda u:bcalls.append(u.reg_read(UC_ARM_REG_R1)))
TL=APP+0x119a88+0x590;w32(u,TL+0x99e8,4)
for i,id in enumerate((0x80,0x81,0x291,0x1e9)):u.mem_write(TL+0xe8+i*0x330+0x32c,struct.pack('<H',id))
def press_b():del posted[:];call(u,PC['pc_button_b'],SESSION,0);return list(posted)
w32(u,APP+0x2b4,APP+0x119a88);w32(u,TL+0x99ec,0)
check(press_b()==[] and bcalls==[0],'B on Tools with Brightness selected: stock only')
w32(u,TL+0x99ec,2);p=press_b()
check(len(bcalls)==2 and p and p[-1][0]==0xab and p[-1][3]==0x1b,'B on Tools with "MIDI Settings" selected: the MIDI page (cell 0x1b) opens')
w32(u,APP+0x2b4,EDIT);u.mem_write(EDIT+0xa3e0,struct.pack('<H',0x1b));p=press_b()
check(len(bcalls)==3 and p and p[-1][0]==0xcb,'B on the MIDI page: back to Tools (UI event 0xcb)')
w32(u,APP+0x2b4,APP+0x119a88);w32(u,TL+0x99ec,3);p=press_b()
check(len(bcalls)==4 and p and p[-1][0]==0xab and p[-1][3]==0x1c,'B on Tools with "User Settings" selected: the User Settings page (cell 0x1c) opens')
w32(u,APP+0x2b4,EDIT);u.mem_write(EDIT+0xa3e0,struct.pack('<H',0x1c));p=press_b()
check(len(bcalls)==5 and p and p[-1][0]==0xcb,'B on the User Settings page: back to Tools')
u.mem_write(EDIT+0xa3e0,struct.pack('<H',0x16))
check(press_b()==[] and len(bcalls)==6,'B on other edit pages: stock only')
# EDIT: B is the clip view; on the take list (page 26) it goes back.
pages=[];stub(u,0x8122508,lambda u:pages.append(u.reg_read(UC_ARM_REG_R1)))
old=u.mem_read(SESSION+0x739a,1);n=len(bcalls)
u.mem_write(SESSION+0x739a,bytes([26]));press_b()
check(pages==[29] and len(bcalls)==n+1,'B on the take list: back to EDIT (page 29)')
u.mem_write(SESSION+0x739a,bytes([29]));del pages[:];call(u,PC['pc_button_b_edit'],SESSION,26,0,0)
check(pages==[26] and len(bcalls)==n+2,'B on EDIT without its hook: the take list, as stock')
hook=0x0809a900;old0=u.mem_read(0x38800ee0+24,4);code=u.mem_read(hook,2);flips=[];w32(u,0x38800ee0+24,hook|1);stub(u,hook,lambda q:(flips.append(q.reg_read(UC_ARM_REG_R0)),q.reg_write(UC_ARM_REG_R0,0)))
u.mem_write(SESSION+0x739a,bytes([29]));del pages[:],posted[:];call(u,PC['pc_button_b_edit'],SESSION,26,0,0)
check(flips==[1] and pages==[] and posted[-1][0]==0xce and len(bcalls)==n+3,'B on EDIT: the clip view (the hook with 1), drawn again, the default work done once')
call(u,PC['pc_button_a'],SESSION,0);check(flips==[1,0],'A there: the hook with 0')
u.mem_write(hook,bytes(code));w32(u,0x38800ee0+24,struct.unpack('<I',old0)[0])
u.mem_write(SESSION+0x739a,bytes(old))
# PROJ list: the loaded project's row gets "* ".
LB=0x24013000
def row(i):u.mem_write(LB,bytes(64));r=call(u,PC['pc_list_row'],0x300172fc,i,LB);return r,string(u,LB)
curname[0]='Other'
check(row(1)==(1,b'* Other') and row(0)==(1,b'Mine') and row(5)==(0,b''),'PROJ list: "* " marks the loaded project only')
curname[0]='Mine'

# Quick save: hold A for 2 s on MAIN (page 8) saves to the next empty scene.
# Button table as the stock init (0x081047a0) sets it up: A is entry 12.
BT=0x30009d80
call(u,0x81047a0)
check([struct.unpack('<H',u.mem_read(BT+24*k+8,2))[0] for k in range(13)]==[0xf9]*8+[0xf4,0xf6,0xf7,7,0x0c],'stock button table: track keys, REC, STOP, PLAY, B, A (entry 12)')
for k in range(13):u.mem_write(BT+24*k+0xe,b'\x01')  # idle = high
w32(u,field(5),0)
def hold(level):u.mem_write(BT+24*12+0xe,bytes([0 if level else 1]))
page(8);mainpass(dt=10);used0=used(u);nxt=[k for k in range(16) if not used0>>k&1][0]
hold(1);mainpass(dt=10);mainpass(dt=1000);mainpass(dt=900)
check(used(u)==used0,'held 1.9 s: nothing saved yet')
mainpass(dt=200)
check(used(u)==used0|1<<nxt and current(u)==nxt+1 and TOAST()==(3<<8)|(nxt+1),'held 2 s on MAIN: saved to the next empty scene (%d), "SCENE %d SAVED"'%(nxt+1,nxt+1))
DIRTY=APP+0x280+0x39
u.mem_write(DIRTY,b'\x00');mainpass(dt=50)
check(u.mem_read(DIRTY,1)[0]==1,'while the band shows, the UI layer is marked dirty so the flip draws it')
u.mem_write(DIRTY,b'\x00');mainpass(dt=10)
check(u.mem_read(DIRTY,1)[0]==0,'at most every 40 ms')
mainpass(dt=4000);check(used(u)==used0|1<<nxt,'keeping it held saves only once')
check(u.mem_read(DIRTY,1)[0]==1,'once the message has expired: one more redraw clears the band')
u.mem_write(DIRTY,b'\x00');mainpass(dt=100);check(u.mem_read(DIRTY,1)[0]==0,'then no more redraws')
hold(0);mainpass(dt=10);page(2);hold(1);mainpass(dt=10);mainpass(dt=4000)
check(used(u)==used0|1<<nxt,'holding A on another page (MIXER) saves nothing')
hold(0);mainpass(dt=10);page(8);mainpass(dt=10)
w32(u,SB(u)+8,0xffff);hold(1);mainpass(dt=10);mainpass(dt=2100)
check(TOAST()==(4<<8),'all 16 slots used: "NO SCENE SLOTS", nothing saved')
hold(0);mainpass(dt=10);w32(u,SB(u)+8,used0|1<<nxt)
# Step 130: a short press of A on MAIN: the LFO page, one of the EDIT view's.
fh=0x0809a980;fold=u.mem_read(0x38800ee0+24,4);w32(u,0x38800ee0+24,fh|1);opened=[];fs=stub(u,fh,lambda q:(opened.append(q.reg_read(UC_ARM_REG_R0)),q.reg_write(UC_ARM_REG_R0,0)))
to=[];ps=stub(u,0x8122508,lambda q:to.append(q.reg_read(UC_ARM_REG_R1)))
mainpass(dt=10);hold(1);mainpass(dt=10);mainpass(dt=150);a=list(to);hold(0);mainpass(dt=10);check(a==[] and opened==[3] and to==[29],'A pressed on MAIN and let go: the LFO page')
opened.clear();hold(1);mainpass(dt=10);mainpass(dt=900);hold(0);mainpass(dt=10);check(opened==[],'held a second, then not: nothing')
page(9);mainpass(dt=10);hold(1);page(8);mainpass(dt=10);mainpass(dt=100);hold(0);mainpass(dt=10);check(opened==[],'the A that brought MAIN up does not go on to the LFOs')
page(8);mainpass(dt=10);u.hook_del(fs);u.hook_del(ps);u.mem_write(0x38800ee0+24,bytes(fold))

# New project (PROJ File > New, or the first one on an empty card): the
# scenes are cleared, so Save Scene and quick save start at scene 1.
newp=[];stub(u,0x8122e3c,lambda u:newp.append(string(u,u.reg_read(UC_ARM_REG_R1))))
keep=used(u);u.mem_write(0x24011c00,b'New Project\0');call(u,PC['pc_new_project'],SESSION,0x24011c00)
check(newp==[b'New Project'] and used(u)==0 and current(u)==0,'New project: the stock create runs and the scenes are cleared')
page(0x18);w32(u,field(4),0);press_a()
check(u32(u,field(0))==1 and u32(u,field(1))==1,'scene page on the new project: Load Scene 1, Save Scene 1')
w32(u,field(4),0);page(8);hold(1);mainpass(dt=10);mainpass(dt=3100);hold(0);mainpass(dt=10)
check(used(u)==1 and current(u)==1 and TOAST()==(3<<8)|1,'quick save on the new project: scene 1')
w32(u,SB(u)+8,keep)

# On-screen band, drawn before Cobalt's flip hook (cpu_present).
FB=0xc1000000;DESC=0x24016000
u.mem_write(DESC,struct.pack('<IHHBBH',FB,320,240,4,0,2))
stub(u,0x810139a,lambda u:u.reg_write(UC_ARM_REG_R0,DESC))
flips=[];stub(u,M['symbols']['4']['cpu_present'],lambda u:flips.append(u.reg_read(UC_ARM_REG_R1)))
def present(layer):u.mem_write(FB,bytes(320*14*2));call(u,PC['pc_present'],0x30001d80,layer,0,0);return bytes(u.mem_read(FB,320*12*2))
w32(u,field(9),clock[0]+1000);w32(u,0x3001eb3c,clock[0])
img=present(1)
check(flips==[1] and img.count(b'\xff\xff')>20 and img[:2]!=b'\x00\x00','message band and text drawn on layer 1, then Cobalt/stock flip')
check(present(0)==bytes(320*12*2) and flips[-1]==0,'other layers untouched')
# Steps 129, 139: what a Save on DEFAULT did is a box in the middle, two lines at 2x.
w32(u,field(8),15<<8);u.mem_write(FB,bytes(320*240*2));call(u,PC['pc_present'],0x30001d80,1,0,0);img=bytes(u.mem_read(FB,320*240*2))
at=lambda x,y:struct.unpack_from('<H',img,(y*320+x)*2)[0];on={(x,y) for y in range(240) for x in range(320) if at(x,y)}
check(img[:320*80*2]==bytes(320*80*2) and (min(on),max(on))==((50,88),(269,151)),'the message: a box in the middle of the screen, nothing at the top')
ink={p for p in on if 52<=p[0]<268 and 90<=p[1]<150 and at(*p)!=at(55,95)};xs=[x for x,y in ink]
check(len(ink)>500 and 60<=min(xs) and max(xs)<=262,'its two lines fit inside (x %d-%d)'%(min(xs),max(xs)))
if os.environ.get('PREVIEW'):
 from PIL import Image
 im=Image.new('RGB',(320,240));im.putdata([((v>>11)*8,(v>>5&63)*4,(v&31)*8) for v in struct.unpack('<76800H',img)]);im.resize((960,720),0).save(os.environ['PREVIEW']+'/question.png')
w32(u,field(8),16<<8);u.mem_write(FB,bytes(320*240*2));call(u,PC['pc_present'],0x30001d80,1,0,0);img=bytes(u.mem_read(FB,320*240*2));xs=[x for y in range(90,150) for x in range(52,268) if at(x,y)!=at(55,95)];check(max(xs)<=262,'the word about the scene fits too (to %d)'%max(xs))
# Scene page shown: project name in the strip at the top left.
def strip():u.mem_write(FB,bytes(320*70*2));call(u,PC['pc_present'],0x30001d80,0,0,0);return bytes(u.mem_read(FB+320*24*2,320*38*2))
page(0x19);w32(u,field(4),1);w32(u,APP+0x2b4,EDIT);u.mem_write(SB(u)+FIELDS+13*4,b'My Song\0')
img=strip();lit=[i//2%320 for i in range(0,len(img),2) if img[i:i+2]!=b'\0\0']
check(lit and min(lit)>=8 and max(lit)<226,'scene page: project name drawn at 2x in the strip, left of Select (x %d-%d)'%(min(lit),max(lit)))
up=strip();u.mem_write(SB(u)+FIELDS+13*4,b'my song\0');low=strip()
check(low!=up and low.count(b'\xff\xff')>40,'lower case drawn as lower case (not upper case)')
u.mem_write(SB(u)+FIELDS+13*4,b'gy\0');img=strip();rows=[i//2//320 for i in range(0,len(img),2) if img[i:i+2]!=b'\0\0']
check(rows and max(rows)>=26 and max(rows)<38,'g and y descend below the line, inside the strip (rows to %d)'%max(rows))
u.mem_write(SB(u)+FIELDS+13*4,b'A Very Long Project Nam\0');img=strip();lit=[i//2%320 for i in range(0,len(img),2) if img[i:i+2]!=b'\0\0']
check(lit and max(lit)<226,'23 characters: drawn at 1x, still left of Select')
w32(u,APP+0x2b4,APP+0x119a88);check(strip()==bytes(320*38*2),'other views: no name')
page(0x19);w32(u,field(4),0);w32(u,APP+0x2b4,EDIT);cell_=bytes(u.mem_read(EDIT+0xa3e0,2));tt=[]
for c_ in (0x1d,0x1e,0x1c):u.mem_write(EDIT+0xa3e0,struct.pack('<H',c_));tt.append(strip())
check(tt==[bytes(320*38*2)]*3,'no name in the strip of the other edit pages (the FX ducks: test_duck_view.py)')
u.mem_write(EDIT+0xa3e0,struct.pack('<H',0x1d));strip();u.mem_write(EDIT+0xa3e0,struct.pack('<H',0x1e));call(u,PC['pc_present'],0x30001d80,0,0,0)
check(bytes(u.mem_read(FB+320*24*2,320*38*2))==tt[1],'from FX1 to FX2 on the same screen: no 1 left under the 2')
u.mem_write(EDIT+0xa3e0,cell_);w32(u,APP+0x2b4,APP+0x119a88);w32(u,field(4),1)
w32(u,field(4),0)
w32(u,0x3001eb3c,clock[0]+2000)
n=len(flips);check(present(1)==bytes(320*12*2) and len(flips)==n+1,'message expires after its time; the flip still runs')
hold(1);w32(u,field(6),clock[0]+1000);w32(u,field(7),0);w32(u,0x3001eb3c,clock[0]+2000)
img=present(1);bar=img[320*2*10:320*2*11]
filled=sum(1 for i in range(0,len(bar),2) if bar[i:i+2]!=struct.pack('<H',0x1082))
check(150<=filled<=170,'holding A for 1 s: progress bar half full (%d px)'%filled)
hold(0)

# PROJ list: a selected name longer than 23 characters scrolls in the middle row.
rowtext=[];MID=BROWSER+0x3ac+3*0x58
stub(u,0x813fe4a,lambda u:rowtext.append((u.reg_read(UC_ARM_REG_R0),string(u,u.reg_read(UC_ARM_REG_R1)).decode())))
LONG='Scenes Live Set October 28b';names=['Short',LONG];curname[0]='Short'
def scroll(dt):u.mem_write(BROWSER+0x6e5,b'\0');del rowtext[:];mainpass(dt=dt);return list(rowtext),u.mem_read(BROWSER+0x6e5,1)[0]
page(0x18);w32(u,APP+0x2b4,BROWSER);w32(u,BROWSER+0x614,1);scroll(10)
check(scroll(1000)==([],0),'long name: held at the start')
check(scroll(600)==([(MID,LONG[1:])],1),'after 1.5 s it moves one character (middle row, browser marked dirty)')
steps=[scroll(260)[0] for _ in range(len(LONG)-24)]
check(steps==[[(MID,LONG[i:])] for i in range(2,len(LONG)-22)],'then one character every 250 ms up to the end (%d steps)'%(len(LONG)-23))
check(scroll(260)==([],0) and scroll(1000)==([],0),'held at the end')
check(scroll(300)==([(MID,LONG)],1),'then back to the start')
scroll(1600);w32(u,BROWSER+0x614,0)
check(scroll(10)==([(MID,'* Short')],1),'another selection: the start of the row text is put back')
check(scroll(5000)==([],0),'a name that fits never scrolls')
w32(u,BROWSER+0x614,1);scroll(10);scroll(1600);page(8)
check(scroll(10)==([(MID,LONG)],1),'leaving the list puts the start back')
check(scroll(5000)==([],0),'and nothing more off the list')

# S9b diagnostic band: each Bank Select's outcome and every load's duration.
D=lambda:(u32(u,STATE+8)&0xff,(u32(u,STATE+8)>>8)&0xff,u32(u,STATE+12))
names[:]=['Mine','Other'];curname[0]='';u.mem_write(LOADBUF,b'\0')
for i in range(SLOTS):call(u,0x8120264,SETTINGS,TAG0+i,0)
call(u,0x8120264,SETTINGS,TAG0+1,fnv('Mine'));call(u,0x8120264,SETTINGS,TAG0+2,fnv('Other'))
main(dt=1000);main(dt=1000)
main(0x1002,dt=10);main(dt=400)
check(D()[:2]==(1,3) and TOAST()>>8!=10,'diag: "BANK 3: LOADING" recorded when the load is posted, no band toast (removed in 1.3 dev)')
u.mem_write(LOADBUF,b'Busy\0');main(dt=20);main(0x1001,dt=10);main(dt=2480);main(0x1001,dt=10)
check(D()==(3,2,25),'diag: "BANK 2: BUSY 2.5 S" while a load runs '+str(D()))
u.mem_write(LOADBUF,b'\0');main(dt=500)
check(D()==(9,0,30),'diag: "LOAD DONE 3.0 S" when the load ends '+str(D()))
main(dt=400);main(0x1001,dt=10);main(dt=310);main(0x1002,dt=1000)
check(D()==(4,3,10),'diag: "BANK 3: WAIT 1.0 S" after a post, before the load shows '+str(D()))
complete();main(dt=400)
curname[0]='Other';main(0x1002,dt=10)
check(D()[:2]==(5,3),'diag: "BANK 3: CURRENT"')
curname[0]='';main(0x1003,dt=500)
check(D()[:2]==(6,4),'diag: "BANK 4: NO PROJECT" for an unassigned Bank #')
u.mem_write(SESSION+0x73d7,b'\x01');main(0x1002,dt=500);u.mem_write(SESSION+0x73d7,b'\x00')
check(D()[:2]==(2,3),'diag: "BANK 3: RECORDING"')
main(0x1001,dt=10);u.mem_write(LOADBUF,b'Manual\0');main(dt=400)
check(D()[:2]==(7,2),'diag: "BANK 2: DROPPED" when a load starts during the settle')
u.mem_write(LOADBUF,b'\0');main(dt=500);main(dt=400)
call(u,0x8120264,SETTINGS,TAG0+5,fnv('ghost'));main(0x1005,dt=10);main(dt=400)
check(D()[:2]==(8,6),'diag: "BANK 6: NOT FOUND" when the Bank # names a project not on the card')
call(u,0x8120264,SETTINGS,TAG0+5,0)
w32(u,STATE+28,clock[0]+50000);u.mem_write(LOADBUF,b'Boot\0');main(dt=20);u.mem_write(LOADBUF,b'\0');main(dt=1200)
check(D()==(9,0,12),'diag: a stale load start from before a reset is not used '+str(D()))


# S9c: every load is seen at its request (0x0811e86c) and at its done result
# (0x0812670a, after GetResult 0x0811e3e4 cleared the pending name), so a load
# that finished between two main-loop passes no longer leaves the Bank Select
# sequence waiting for its 15 s timeout. Real stock request and GetResult.
def bl_target(at):
 o=at-0x08040000;h1,h2=struct.unpack_from('<HH',patched,o);S=(h1>>10)&1;J1=(h2>>13)&1;J2=(h2>>11)&1
 off=(S<<24)|((1-(J1^S))<<23)|((1-(J2^S))<<22)|((h1&0x3ff)<<12)|((h2&0x7ff)<<1)
 return at+4+(off-(1<<25) if S else off)
SITES=(0x08122e4e,0x08122f3e,0x0812305a,0x08125b96)
check(all(bl_target(a)==PC['pc_load_request'] for a in SITES) and bl_target(0x08126710)==PC['pc_load_result'],'the four load-request calls and the load-done result call reach the PC map')
PM=0x30016fd0;CUR=0x24012400
# PresetMgr as constructed: its Strings own 256-byte buffers; rings empty.
u.mem_write(PM,bytes(0x390));w32(u,PM+0x37c,LOADBUF);w32(u,PM+0x380,CUR);u.mem_write(CUR,bytes(256))
SBUF=0x2407a000;u.mem_write(SBUF,bytes(0x100*34))
for i,o in enumerate([8,12]+[0x28+j*16+k for j in range(16) for k in (0,4)]):w32(u,PM+o,SBUF+i*0x100)
stub(u,0x810a458,lambda u:None);stub(u,0x810311c,lambda u:None)
applied=[];stub(u,0x811e910,lambda u:applied.append(u.reg_read(UC_ARM_REG_R1)))
NAMEARG=0x24012600
def request(name):u.mem_write(NAMEARG,name.encode()+b'\0');call(u,PC['pc_load_request'],PM,NAMEARG)
def finish(hook=True):
 # PresetMgr's load-done result 3 (success), drained by the stock GetResult.
 wi=u32(u,PM+0x2ac);e=PM+0x128+(wi&15)*24;u.mem_write(e,bytes(24));u.mem_write(e,b'\x03');w32(u,e+0x10,1);w32(u,PM+0x2ac,wi+1)
 out=0x24012700;r=call(u,0x811e3e4,PM,out)
 if hook:call(u,PC['pc_load_result'],PM,SESSION+0xc08)
 return r
main(dt=16000);main(dt=400)
names[:]=['Mine','Other'];curname[0]=''
main(0x1002,dt=10);main(dt=400);t0=clock[0]
check(D()[:2]==(1,3) and phase()==2,'Bank 3 posted')
request('Other')
check(string(u,LOADBUF)==b'Other' and u32(u,STATE+28)==t0+1,'stock load request sets the pending name; its start is recorded at the request')
clock[0]+=300;w32(u,NOW,clock[0]);finish(hook=False)
check(string(u,LOADBUF)==b'' and string(u,CUR)==b'Other','GetResult clears the pending name and sets the current project, before pc_main runs')
main(dt=10);curname[0]='Other';main(0x1001,dt=1000)
check(D()==(4,2,13) and phase()==2,'without the done hook (S9b): the next Bank Select is "BANK 2: WAIT 1.3 S", as on hardware '+str(D()))
main(dt=14000);check(phase()==0,'S9b: only the 15 s timeout ended that wait')
w32(u,STATE+28,0);curname[0]=''
main(0x1002,dt=10);main(dt=400);t0=clock[0];request('Other')
clock[0]+=300;w32(u,NOW,clock[0]);finish();
check(applied[-1]==SESSION+0xc08 and phase()==3,'S9c: the done result still applies the project, then the sequence is in its 300 ms after-load step')
check(D()==(9,0,3),'S9c: "LOAD DONE 0.3 S" from the request to the result '+str(D()))
curname[0]='Other';main(dt=10);main(dt=310)
check(phase()==0,'sequence ends 300 ms after the done result, though pc_main never saw the load running')
main(0x1001,dt=10);main(dt=400)
check(D()[:2]==(1,2) and phase()==2,'S9c: the next Bank Select loads (BANK 2: LOADING), no wait')
request('Mine');clock[0]+=900;w32(u,NOW,clock[0]);finish();main(dt=400)
check(D()==(9,0,9) and phase()==0,'Bank load: LOAD DONE 0.9 S and the sequence ends')
request('Other');clock[0]+=1200;w32(u,NOW,clock[0]);finish();main(dt=10)
check(D()==(9,0,12) and phase()==0,'PROJ Load (no Bank Select): LOAD DONE 1.2 S, no sequence started')
u.mem_write(LOADBUF,b'Busy\0');request('Other')
check(string(u,LOADBUF)==b'Busy','a request while a load is pending is dropped by stock, as before')
u.mem_write(LOADBUF,b'\0')
print(H.checks,'scenes checks passed')
