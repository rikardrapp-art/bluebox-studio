"""Step 87: TRACK B's input picker and a running external insert. The inputs
an insert returns on read INS and can't be chosen (one already chosen can be
let go); the others keep the stock "%dL"/"%dR". Runs the real picker
constructor and event method, with the stock tap (0x08131f80) recorded."""
from gate_ui_fixture import *
C4=M['symbols']['4'];W=0x24040000;EV=TMP+0x300;NAME=0xc0100000
MAINS,PROJS=0x24058000,0x24059000
def build(image=patched):
    u=machine(image);heap=[0xc0010000]
    def alloc(u):
        a=heap[0];heap[0]=(a+u.reg_read(UC_ARM_REG_R0)+15)&~15;u.reg_write(UC_ARM_REG_R0,a)
    stub(u,0x8103128,alloc);call(u,0x8134cb8,0);call(u,0x8120abc)
    for ch in range(12):
        u.mem_write(TMP,b'\1');call(u,0x81202b8,APP+0xc08+ch*0x30,TMP)
    u.mem_write(NAME,b'\0')
    for i in range(0x400):w32(u,APP+0xf08+i*0x14,NAME)
    call(u,0x81320ec,W)
    u.taps=[];stub(u,0x8131f80,lambda q:u.taps.append(q.reg_read(UC_ARM_REG_R1)))
    return u
def setup(u,mode=1,tr2=0,ret2=20,tr3=0,ret3=22,clk=(0,0)):
    rows=[(0x18c,mode),(0x1d1,tr2),(0x1d2,ret2),(0x1d3,tr3),(0x1bf,ret3)]
    w32(u,APP+0xe78+4,MAINS);u.mem_write(APP+0xe78+10,struct.pack('<HH',len(rows),len(rows)))
    u.mem_write(MAINS,b''.join(struct.pack('<H2xi',i,v) for i,v in rows))
    w32(u,APP+0xe68+4,PROJS);u.mem_write(APP+0xe68+10,struct.pack('<HH',2,2))
    u.mem_write(PROJS,struct.pack('<H2xiH2xi',0x110,clk[0],0x111,clk[1]))
def event(u,ch=0):
    u.mem_write(EV,struct.pack('<6I',0x63,0x8148664,ch,0,0,0));call(u,C4['ext_input_event'],W,EV)
def labels(u):return [bytes(u.mem_read(W+0xbd64+i*0xa0+0x65,4)).split(b'\0')[0].decode() for i in range(12)]
def tap(u,i):del u.taps[:];call(u,C4['ext_input_tap'],W,i);return list(u.taps)
STOCK=['%d%s'%(i//2+1,'LR'[i%2]) for i in range(12)]
check(u32(machine(patched),0x814bb30)==C4['ext_input_event']|1,'the picker\'s event method is ours')
u=build();setup(u);event(u)
check(labels(u)==STOCK,'no insert: 1L .. 6R as stock')
check(all(tap(u,i)==[i] for i in range(12)),'no insert: every button reaches the stock tap')
setup(u,tr2=3,ret2=20);event(u)
check(labels(u)==STOCK[:10]+['INS','INS'],'OUT2 Insert, return In6: 6L and 6R say INS')
check(tap(u,10)==[] and tap(u,11)==[] and tap(u,9)==[9],'they can\'t be chosen; the others can')
u.mem_write(W+0xbd64+10*0xa0+0x96,b'\1')
check(tap(u,10)==[10],'a return already chosen can be let go')
u.mem_write(W+0xbd64+10*0xa0+0x96,b'\0')
setup(u,tr2=3,ret2=21);event(u)
check(labels(u)==STOCK[:10]+['INS','6R'] and tap(u,11)==[11],'return In6L: only 6L; 6R is free again')
setup(u,tr2=3,ret2=19);event(u)
check(labels(u)==STOCK[:8]+['INS','INS','6L','6R'],'return In5 L+R: both sides of In5')
setup(u,mode=0,tr2=3,ret2=21,tr3=4,ret3=22);event(u)
check(labels(u)==STOCK[:10]+['INS','INS'],'Mono, OUT2 on In6L and OUT3 on In6R')
setup(u,mode=1,tr2=0,ret2=20,tr3=4,ret3=22);event(u)
check(labels(u)==STOCK,'Stereo: an OUT3 Insert left from Mono holds nothing')
setup(u,tr2=3,ret2=20,clk=(2,0));event(u)
check(labels(u)==STOCK and tap(u,10)==[10],'a Clk Out has the output: the insert is off, In6 free')
setup(u,mode=0,tr2=3,ret2=21,clk=(0,2));event(u)
check(labels(u)==STOCK[:10]+['INS','6R'],'Mono, Clk Out R: the OUT2 insert on In6L still holds it')
print('Input picker INS checks:',H.checks)
