"""Step 88: every FX1/FX2 Duck row is stored when it is turned. The stock
knob path 0x08124b44 sends ids 501 and 502 on as special cases without
storing them, so FX2 Duck Src (0x1f6) and FX1 Duck Release (0x1f5) read back
Off/old and were not saved. Real definitions, FX set defaults and knob path;
the M7 mailbox and the UI broadcast are recorded."""
from firmware_harness import *
import firmware_harness as H
PC=M['symbols']['pcm4'];SES=0x300173d0;CELL=0x24011800
u=machine(patched);heap=[0xc0010000]
def alloc(u):a=heap[0];heap[0]=(a+u.reg_read(UC_ARM_REG_R0)+15)&~15;u.reg_write(UC_ARM_REG_R0,a)
stub(u,0x8103128,alloc);call(u,0x8134cb8,0)
for off,kind in ((0xe48,4),(0xe58,5)):u.mem_write(0x24010000+off,bytes([kind]));call(u,0x81202b8,SES+off,0x24010000+off)
VT=0x24012000;w32(u,VT,0x80dfd01);stub(u,0x80dfd00,lambda q:q.reg_write(UC_ARM_REG_R0,4))   # set type: not 8
for off in (0xe48,0xe58):w32(u,SES+off,VT)
sent=[];stub(u,0x8108784,lambda q:sent.append(tuple((lambda x:x-(1<<32) if x>>31 else x)(q.reg_read(r)) for r in (UC_ARM_REG_R1,UC_ARM_REG_R2,UC_ARM_REG_R3))))
posted=[];stub(u,0x813c384,lambda q:posted.append(struct.unpack('<HxxIH',q.mem_read(q.reg_read(UC_ARM_REG_R1),10))))
get=lambda off,i:(lambda r:r-(1<<32) if r>>31 else r)(call(u,0x8120234,SES+off,i))
def knob(cell,i,v):del sent[:];del posted[:];u.mem_write(CELL,struct.pack('<H',cell));call(u,PC['pc_knob'],SES,CELL,i,v)
IDS={0:(0x1e1,0x1e2,0x1e3,0x1e4,0x1e5,0x1f5),1:(0x1f6,0x151,0x152,0x153,0x154,0x156)}
VALS=(3,-30000,700,20,100,500)
for fx,cell,off,slot in ((0,0x1d,0xe48,20),(1,0x1e,0xe58,21)):
 for i,v in zip(IDS[fx],VALS):
  knob(cell,i,v)
  if not(get(off,i)==v and sent==[(slot,i,v)] and posted and posted[-1]==(0x66,0x8148664,slot)):raise AssertionError('FX%d id %#x: %r %r %r'%(fx+1,i,get(off,i),sent,posted))
 knob(cell,IDS[fx][2],300)
 check(get(off,IDS[fx][0])==3 and get(off,IDS[fx][5])==500,'FX%d Duck: all six rows stored, sent once and redrawn; Src stays after Depth changes'%(fx+1))
print('Duck row checks:',H.checks)
