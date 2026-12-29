"""Actual M7 telemetry and cross-core snapshot decoding.
The readback is created by actual native-queue Gate processing, then only that
published cache line is transported into a separate M4 emulator.
"""
from gate_ui_fixture import *
D=0x38800680;OUT=0x24064000
ch=2;setup(0,ch,-90000)
amp=10**(-56/20);right=10**(-61/20)
a,_,_=gsetup(ch=ch)
gblock(a,[amp]*32,[right]*32,[(0x1ae,-90000)],ch=ch)
e=D+64*ch;words=struct.unpack('<IIi4fI',a.mem_read(e,32))
check(words[0]==0x47444131 and words[1]==2 and words[2]==-90000 and words[7]==1,'M7 publishes accepted native-queue threshold, sequence and received-event count')
check(abs(words[3]-amp)<1e-9 and abs(words[4]-right)<1e-9 and abs(words[5]-amp)<1e-9 and words[6]==1.,'M7 publishes actual pre-gate stereo peaks, detector envelope and applied gain')
check(u32(a,0xe000ef68)==e,'M7 cleans the aligned published cache line for M4 visibility')
for i in range(74):gblock(a,[amp]*32,[right]*32,ch=ch)
check(u32(a,e+4)==2,'no periodic publish before 75 callbacks')
gblock(a,[amp]*32,[right]*32,ch=ch)
check(u32(a,e+4)==4,'periodic snapshot refreshes without another UI edit')
u.mem_write(e,bytes(a.mem_read(e,32)))
def snap():return struct.unpack('<IIi4fI',u.mem_read(OUT,32)) if call(u,S['gate_ux_state'],ch,0,OUT) else None
r=snap();check(r and r[2]==-90000 and r[7]==1 and abs(r[3]-amp)<1e-9 and abs(r[4]-right)<1e-9,'the UI decodes the audio core\'s own threshold, count and stereo peaks')
seq=u32(u,e+4);w32(u,e+4,seq|1);check(snap() is None,'in-progress odd snapshot is rejected')
w32(u,e+4,seq);w32(u,e,0);check(snap() is None,'absent/wrong audio report is not taken for a valid threshold')
u.mem_write(e,bytes(a.mem_read(e,32)))
# Report confirms the actual gain reaches zero at a higher threshold.
gblock(a,[amp]*32,[right]*32,[(0x1ae,-48000)],ch=ch)
for i in range(4100):gblock(a,[amp]*32,[right]*32,ch=ch)
r=struct.unpack('<IIi4fI',a.mem_read(e,32))
check(r[2]==-48000 and r[6]==0. and r[7]==2,'M7 reports actual closure at -48dB after receiving -56dB noise')
# On Off, do not invent a detector measurement that the bypass never scanned.
gblock(a,[amp]*32,[right]*32,[(0x1ae,-96000)],ch=ch)
for i in range(150):gblock(a,[amp]*32,[right]*32,ch=ch)
r=struct.unpack('<IIi4fI',a.mem_read(e,32))
check(r[2]==-96000 and r[3]==r[4]==-1.,'Off reports no input level: the bypass never scanned it')
# Gate Learn listens (LOOP_LINE->on bit 2, written by the M4): measured with the gate Off, and untouched
LINE=0x38800ee0
w32(a,LINE+4,4);pcm=[gblock(a,[amp]*32,[right]*32,ch=ch)[0] for i in range(150)][-1]
r=struct.unpack('<IIi4fI',a.mem_read(e,32))
check(abs(r[3]-amp)<1e-9 and abs(r[4]-right)<1e-9 and r[2]==-96000,'while Gate Learn listens a track with its gate Off is measured')
check(struct.unpack('<64f',pcm)==struct.unpack('<64f',struct.pack('<64f',*[amp]*32,*[right]*32)),'and its sound is not touched')
w32(a,LINE+4,3)
for i in range(150):gblock(a,[amp]*32,[right]*32,ch=ch)
check(struct.unpack('<IIi4fI',a.mem_read(e,32))[3]==-1.,'done listening: not measured (Loop and Hear Inputs are other bits)')
for db in (-100,-80,-61,-56,-48,-20,0,6):
 u.reg_write(UC_ARM_REG_S0,struct.unpack('<I',struct.pack('<f',10**(db/20)))[0]);raw=call(u,S['gate_diag_db']);v=struct.unpack('<i',struct.pack('<I',raw))[0]
 check(abs(v-db*1000)<10,'diagnostic-only dB formatting error under 0.01dB at '+str(db))
print(str(H.checks)+' gate readback checks passed; physical trace is still needed.')
