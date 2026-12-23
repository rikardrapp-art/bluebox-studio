"""Step 116: a screen drag on TRACK's insert and Gate knobs. Each change
rebinds the page; that set the knob's position again, and stock's drag adds
all it has gone since the touch to that position, so the knob ran on after
the finger turned (reported on the box). Stock's drag code runs; the page
is the native TRACK page of the released Gate fixture."""
import sys
exec(open(__file__.replace('test_knob_drag.py','test_insert_ui.py')).read().split("# Touch focus goes through")[0])
def drag(w,ds):
 def ev(k,d):u.mem_write(EV,struct.pack('<HHIIiII',k,0,0,0,d,0,0));call(u,0x8127e98,w,EV)
 out=[];ev(0x168,1)
 for d in ds:ev(0x167,d);flush();out.append(struct.unpack('<i',u.mem_read(w+0x98,4))[0])
 ev(0x168,0);return out
w=T+OFFSETS[2]
check(binding(2)==(0x1bc,650),'insert Tone bound: '+str(binding(2)))
got=drag(w,[2,6,10,6,2,-4])
check(got==[670,710,750,710,670,610],'a drag on Tone moves as stock (10 a step of the drag) and turns back with the finger, the page rebound after every change: '+str(got))
check(drag(w,[2])==[630],'the next drag goes on from where the last one ended: '+str(binding(2)))
w32(u,IU+4,0);setup(0,7,-60000);g=T+OFFSETS[7]   # the native bank: Gate on knob 8
got=drag(g,[4,12,4,0])
check(binding(7)[0]==0x1ae and got==[-58000,-54000,-58000,-60000],'the Gate knob the same: '+str(got))
print(H.checks,'knob drag checks passed; the feel of the touch needs the box.')
