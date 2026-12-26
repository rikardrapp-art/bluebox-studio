"""Step 61/62: the FX button goes through the Duck pages after XY:
FX1 -> FX2 -> XY -> FX1 Duck -> FX2 Duck -> FX1 (pc_button_fx in
the stock FX case 0x08123b54). A on the FX pages is stock again (no Duck).
"""
from firmware_harness import *
import firmware_harness as H

PC=M['symbols']['pcm4']
SESSION=0x300173d0;APP=0xc0100000;VIEW=APP+0x54138   # stock's duck view (step 131)
u=machine(patched);w32(u,0x3000d9fc,APP)

# the patch: mov r0,r4; bl pc_button_fx; b to the dispatcher's return
code=bytes(u.mem_read(0x08123b54,8))
def bl_target(at,h):
 a,b=struct.unpack('<HH',h);s=(a>>10)&1;i1=1-(((b>>13)&1)^s);i2=1-(((b>>11)&1)^s)
 off=(s<<24)|(i1<<23)|(i2<<22)|((a&1023)<<12)|((b&2047)<<1)
 if s:off-=1<<25
 return at+4+off
nb=struct.unpack('<H',code[6:8])[0];noff=(nb&0x7ff)<<1
if noff&0x800:noff-=0x1000
check(code[:2]==bytes.fromhex('2046') and bl_target(0x08123b56,code[2:6])==PC['pc_button_fx']&~1 and nb>>11==0x1c and 0x08123b5a+4+noff==0x081239e4,
      'the stock FX case calls pc_button_fx with the session and returns as stock')
check(bytes(stock[0x08123b54-0x08040000:][:8])==bytes.fromhex('00f5e04393f89a33'),'over stock add.w/ldrb.w (the page read)')

# a scene bank (pc_boot makes it on the box): step 66 keeps the Duck page the FX button left in its spare word
BANK=0x24070000
u.mem_write(BANK,struct.pack('<I',0x53434e31)+bytes(64));u.mem_write(0x38800fd0,struct.pack('<II',0x53434e31,BANK))
check(b'FX1 Duck Src:' in bytes(patched) and b'FX2 Duck Src:' in bytes(patched) and b'\0Duck Src:' not in bytes(patched),'step 68: the first row of each Duck page names its FX')
shown=[];posted=[];tail=[]
def show(q):
 p=q.reg_read(UC_ARM_REG_R1);shown.append(p);q.mem_write(SESSION+0x739a,bytes([p]));q.mem_write(APP+0x2b4,struct.pack('<I',0))
stub(u,0x8122508,show)
def post(q):
 e=q.reg_read(UC_ARM_REG_R1);i,sub=struct.unpack('<H',q.mem_read(e,2))[0],struct.unpack("<H",q.mem_read(e+8,2))[0];posted.append((i,sub))
 if i==0x8f:q.mem_write(APP+0x2b4,struct.pack('<I',VIEW));q.mem_write(VIEW+0xbc9c,struct.pack('<H',sub))
stub(u,0x813c384,post)
stub(u,0x8123818,lambda q:tail.append(q.reg_read(UC_ARM_REG_R1)))
def page():return u.mem_read(SESSION+0x739a,1)[0]
def fx():shown.clear();posted.clear();call(u,PC['pc_button_fx'],SESSION);return page(),list(shown),list(posted)

u.mem_write(SESSION+0x739a,bytes([14]))
r=fx();check(r==(16,[16],[]) and tail==[0],'FX on FX1: FX2, as stock, then the stock tail with 0: '+str(r))
r=fx();check(r==(19,[19],[]),'FX again: XY (19), as stock: '+str(r))
r=fx();check(r==(14,[14],[(0x8f,0x1d)]),'FX again (step 62): FX1 Duck (FX1, the duck view with cell 0x1d over it): '+str(r))
r=fx();check(r==(16,[16],[(0x8f,0x1e)]),'FX again: FX2 Duck (FX2, cell 0x1e over it): '+str(r))
r=fx();check(r==(14,[14],[]),'FX again: FX1: '+str(r))
r=fx();r=fx();r=fx();check(r==(14,[14],[(0x8f,0x1d)]),'FX to FX1 Duck again')
u.mem_write(SESSION+0x739a,bytes([3]));u.mem_write(APP+0x2b4,struct.pack('<I',0))
r=fx();check(r==(14,[14],[(0x8f,0x1d)]),'step 66: from another page FX goes back to the Duck page it left: '+str(r))
r=fx();r=fx();check(r==(14,[14],[]),'FX2 Duck, then FX1')
u.mem_write(SESSION+0x739f,bytes([16]));u.mem_write(SESSION+0x739a,bytes([3]))
r=fx();check(r==(16,[16],[]),'FX from another page: the last FX page, as stock: '+str(r))
u.mem_write(SESSION+0x739a,bytes([15]))
r=fx();check(r==(16,[16],[]),'FX on page 15: as stock (the last FX page)')

# A on FX1 is stock: no Duck page
posted.clear();u.mem_write(SESSION+0x739a,bytes([14]));u.mem_write(APP+0x2b4,struct.pack('<I',0))
call(u,PC['pc_button_a'],SESSION,0)
check(not [p for p in posted if p==(0x8f,0x1d)] and page()==14,'A on FX1: stock only (the knob group), no Duck page: '+str(posted))
print(H.checks,'FX button checks passed; the pages on the screen need hardware.')
