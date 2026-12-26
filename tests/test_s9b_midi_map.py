"""S9b: MIDI-mapped CCs for Cobalt's track parameters, on the M7. Real code:
the stock definition build (0x0805342c) plus learn_defs_build, the map add
for an M4 0x7c message (0x0804f364) and the CC resolver (0x0804f0c8, through
the patched post at 0x0804f1ca). Only the M7 allocator and the event-queue
push (0x0804e1e8) are substituted."""
from firmware_harness import *
import firmware_harness as H
G=M['symbols']['gate7']
THIS=0xc0100000;CTX=0x24040000;MSG=0x24030000;MIDI=0x24030100;DEFS=0x24008e50
u=machine();heap=[0xc0400000]
def alloc(q):
 a=heap[0];heap[0]=(a+q.reg_read(UC_ARM_REG_R0)+15)&~15;q.reg_write(UC_ARM_REG_R0,a)
stub(u,0x80413d4,alloc)
posts=[]
def push(q):
 a=q.reg_read(UC_ARM_REG_R0);e=bytes(q.mem_read(q.reg_read(UC_ARM_REG_R1),24))
 queue=(a-CTX-4)//0x604 if CTX<=a<CTX+4+0x38*0x604 and (a-CTX-4)%0x604==0 else None
 posts.append((queue,e[0],struct.unpack_from('<I',e,8)[0],struct.unpack_from('<H',e,12)[0],struct.unpack_from('<i',e,16)[0]))
stub(u,0x804e1e8,push)
# Stock table alone, for comparison.
s=machine(stock);sheap=[0xc0400000]
def salloc(q):
 a=sheap[0];sheap[0]=(a+q.reg_read(UC_ARM_REG_R0)+15)&~15;q.reg_write(UC_ARM_REG_R0,a)
stub(s,0x80413d4,salloc);call(s,0x805342c,0)
stock_defs=bytes(s.mem_read(u32(s,DEFS),0x3934))
check(call(u,G['learn_defs_build'],0) is not None and u32(u,DEFS)!=0,'learn_defs_build runs the stock build')
defs=bytes(u.mem_read(u32(u,DEFS),0x3934))
OURS=[0x1ae,*range(0x1ba,0x1bf),0x1d5,0x1de] # Gate, insert, On, F6: Chord
DUCK=[0x1e1,0x1e2,0x1e3,0x1e4,0x1e5,0x1f5,0x1f6,0x151,0x152,0x153,0x154,0x156,0x15b]  # FX duck ids, duck_params.h
COBALT=[0x43,0x3a,0x3d,0x4a,0x4b,0x155,*range(0x1a0,0x1ba),*range(0x19c,0x1a0),0x1e6,0x1e7,0x1eb,0x1ec,0x1ed,0x1ee,0x1ef,0x1df,0x1e0] # Cobalt FX ids (incl. Freeze), checked in test_midi_map.py
check(all(defs[i*28:i*28+28]==stock_defs[i*28:i*28+28] for i in range(0x20b) if i not in OURS+COBALT+DUCK),'every stock M7 definition is unchanged')
check(all(struct.unpack_from('<H',stock_defs,i*28)[0]==0 for i in OURS),'the stock M7 table has no Gate / insert entries (why CCs gave 0)')
def m7_range(i):
 d=defs[i*28:i*28+28];lo=struct.unpack_from('<i',d,16)[0]
 return lo,struct.unpack_from('<i',d,12)[0]-1 if d[2] in (5,6) else struct.unpack_from('<i',d,20)[0]
# Same ranges as the M4 table (sat_defs / gate_default).
m4=machine();m4heap=[0xc0010000]
def m4alloc(q):
 a=m4heap[0];m4heap[0]=(a+q.reg_read(UC_ARM_REG_R0)+15)&~15;q.reg_write(UC_ARM_REG_R0,a)
stub(m4,0x8103128,m4alloc);call(m4,0x8134cb8,0);T4=u32(m4,0x3001eb30)
def m4_range(i):
 d=bytes(m4.mem_read(T4+i*28,28));lo=struct.unpack_from('<i',d,16)[0]
 return lo,struct.unpack_from('<i',d,12)[0]-1 if d[2] in (5,6) else struct.unpack_from('<i',d,20)[0]
bad=[hex(i) for i in OURS if m7_range(i)!=m4_range(i) or defs[i*28+2]!=bytes(m4.mem_read(T4+i*28+2,1))[0]]
check(not bad,'M7 ranges and types equal the M4 definitions for all 8 ids '+str(bad))
# Map items as the M4 sends them after Learn or on project load (0x7c).
def add_map(chan,ctrl,param,cell):
 u.mem_write(MSG,struct.pack('<BxHII',0x7c,cell,0,0x19)+struct.pack('<IIHH',chan,0xb0,ctrl,param))
 call(u,0x804f364,THIS,MSG)
def cc(chan,ctrl,value):
 posts.clear();u.mem_write(MIDI,bytes([0xb0|chan,ctrl,value,0,3]));call(u,0x804f0c8,THIS,MIDI,CTX,0)
 return posts[:]
u.mem_write(THIS,bytes(0x14000))
for chan,ctrl,param,cell in [(2,20,0x1bc,7),(0,30,0x1bb,3),(0,31,0x1be,3),(0,34,0x1d5,3),(0,35,0x1ae,3),(1,7,0x4,5),(0,40,0x1de,7)]:add_map(chan,ctrl,param,cell)
def track(p,q,t):return [x for x in p if x[0]==q and x[2]==t]
p=cc(2,20,127)
check(track(p,0xc,7)==[(0xc,0x39,7,0x1bc,1000)] and track(p,7,7)==[(7,0x39,7,0x1bc,1000)],'CC 127 sets Tone of track 8 to 1000, on queue 0x0c and on the track\'s own queue '+str(p))
p=cc(2,20,64);check(track(p,7,7)==[(7,0x39,7,0x1bc,504)],'CC 64 -> Tone 504 (round(1000*64/127))')
p=cc(0,30,0);q=cc(0,30,127)
check(track(p,3,3)[0][4]==0 and track(q,3,3)[0][4]==1000,'Drive follows CC 0..127 as 0..1000 on track 4')
p=cc(0,31,0);q=cc(0,31,127)
check(track(p,3,3)[0][4]==-18000 and track(q,3,3)[0][4]==6000,'Output follows CC as -18.0..+6.0 dB')
p=cc(0,34,10);q=cc(0,34,100)
check(track(p,3,3)[0][4]==0 and track(q,3,3)[0][4]==1,'INSRT is Off below CC 64 and On above')
p=cc(0,35,127);check(track(p,3,3)[0][4]==-12000,'Gate threshold maps over -96..-12 dB')
p=cc(0,40,0);q=cc(0,40,127);check(track(p,7,7)[0][4]==0 and track(q,7,7)[0][4]==7,'CHRD chord maps over its eight chords on the track queue')
p=cc(1,7,127)
check([x for x in p if x[0]==5]==[] and any(x[0]==0xc and x[3]==4 for x in p),'a stock parameter (track Level) still goes to queue 0x0c only, as before')
check(all(any(x[0] is None for x in cc(*a)) for a in [(2,20,90),(0,30,90)]),'the value is still echoed to the M4 as before')
print(H.checks,'S9b M7 MIDI map checks passed; controller response needs hardware.')
