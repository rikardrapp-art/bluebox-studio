"""Pictures of the modded screens for the website, drawn by the firmware itself
in the emulator with a made-up song. Usage:
python3 tools/site_screens.py <official BLUEBOX.BIN> <folder>"""
import sys,os
HERE=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','tests')
sys.path.insert(0,HERE)
FOLDER=sys.argv[2]
src=open(os.path.join(HERE,'test_automation_view.py')).read()
src=src[:src.index("u.mem_write(TL+0x30c0,struct.pack('<qq',0,8*BAR));w32(u,ST+108,8*BAR)")]   # its machine, its buttons, its paint()
exec(compile(src,'setup','exec'))
from PIL import Image
def shot(name):
    w32(u,TL+0x30d8,8);w32(u,TL+0x30dc,8)   # 8 tracks
    wait(3000);call(u,L['edit_timeline_cursor'],TL,TL+0x30b8);u.mem_write(ST+108,struct.pack('<I',SPAN));f=paint()
    Image.frombytes('RGBA',(320,240),f,'raw','BGRA').convert('RGB').crop((0,0,290,220)).save(os.path.join(FOLDER,name+'.png'),optimize=True)
def put_take(i,track,a,b,loop=0,fade=0,no=None):
    p=APP+0xef8+i*20;call(u,0x8120202,p,patched[0x811e1aa-0x8040000])
    for k,v in ((0x164,track),(0x166,int(a*BAR)),(0x167,int(b*BAR)),(0x169,no or i+1),(0x16d,1),(0x16e,i),(0x86,0),(0x87,(0x40000000|int(loop*BAR)) if loop else 0),(0x88,0),(0x89,fade),(0x8a,0)):call(u,0x812028e,p,k,v)
    nb=0x24016000+i*16;u.mem_write(nb,b'T%d.WAV\0'%i);w32(u,p+16,nb)
SPAN=32*BAR
F=lambda i,o:int(i*BAR)//15|int(o*BAR)//15<<15
song=[(0,0,32,4),(1,4,16,2),(1,20,32,2),(2,8,12,0),(2,12,16,0),(2,24,32,0),(3,0,8,0,F(4,0)),(3,16,24,0,F(0,3)),(4,4,20,1),(4,24,32,1),(5,8,16,0),(5,20,28,0),(6,16,32,4),(7,0,4,0),(7,12,16,0),(7,28,32,0)]
for i,c in enumerate(song):put_take(i,*c)
def view(start,span,cursor,i=0,o=0):
    global SPAN
    SPAN=span;u.mem_write(TL+0x30c0,struct.pack('<qq',start*BAR,span));u.mem_write(APP+0x73e0,struct.pack('<qqqq',int(cursor*BAR),0,i*BAR,o*BAR))
while page()!=1:B() if page()>2 else A()
u.mem_write(SEL,b'\3\0');view(0,32*BAR,18);B();B();print('clip',page());shot('clip')
while page()!=1:B() if page()>2 else A()
u.mem_write(SEL,b'\2\0');view(0,32*BAR,10,8,16)
button(1);button(0);print('page',page());shot('edit-1')
button(1);button(0);A();view(0,32*BAR,16,8,16);shot('edit-2');A()
u.mem_write(SEL,b'\2\0');l=2
pts=[(int(t*BAR),int(v)) for t,v in ((0,-40000),(4,-9000),(8,-4000),(12,-4000),(12,-22000),(14,-22000),(16,-3000),(24,-3000),(32,-46000))]
def lane(l,pts,id):
    u.mem_write(BOX+192+2*l,struct.pack('<H',id));u.mem_write(BOX+288+l*16384,b''.join(struct.pack('<ii',*p) for p in pts));u.mem_write(BOX+96+2*l,struct.pack('<H',len(pts)));u.mem_write(BOX+20+l,b'\4')
lane(2,pts,4)
lane(14,[(int(b*BAR/2),int(700*math.sin(b*.55))) for b in range(65)],0x63)
lane(26,[(0,0),(16*BAR,900),(32*BAR,100)],0xda)
put(2,4,-4000);put(2,0x63,250);put(2,0xda,300)
B();view(0,32*BAR,10);print('auto',page());shot('auto-level');box(1);shot('auto-pan')
u.mem_write(SEL,b'\2\0')
A4L=u32(u,BOX+68);assert u32(u,A4L+448)==0x4c464f34
def lfo(k,on,sync,retrig,shape,track,id,depth,phase,rate):u.mem_write(A4L+480+16*k,struct.pack('<6B5H',on,sync,retrig,shape,track,0,id,depth,phase,rate,566))
lfo(0,1,1,1,0,4,0x63,800,0,9);lfo(1,1,1,1,5,7,0x11f,600,0,6);lfo(2,1,1,0,1,2,4,500,0,8)
u.mem_write(A4L+128,struct.pack('<ffffIIII',.3,.4,.62,.1,0,3,5,0));call(u,A4['auto_main'],0)
call(u,L['edit_page_flip'],3);print('lfo',page());shot('lfo');box(1);u.mem_write(A4L+128,struct.pack('<ffffIIII',.3,.4,.62,.1,0,3,5,0));shot('lfo-random')
# PASTE pressed three times: eight bars of a song become 32
call(u,L['edit_page_flip'],1)
while page()!=2:B() if page()>2 else A()
for i in range(len(song)):call(u,0x8120202,APP+0xef8+i*20,patched[0x811e1aa-0x8040000]);w32(u,APP+0xef8+i*20+16,0x24017f00)
u.mem_write(0x24017f00,b'\0')
part=[(0,0,8,4),(1,0,8,2),(2,4,8,0),(3,0,4,0),(4,0,8,1),(5,2,6,0),(6,0,2,0),(6,4,8,0),(7,6,8,0)]
if not lit(12):button(12)                                    # ALL
u.mem_write(SEL,b'\2\0')
for n in range(4):
    for i,c in enumerate(part):put_take(n*len(part)+i,c[0],c[1]+8*n,c[2]+8*n,c[3])
    view(0,32*BAR,min(8*(n+1),31.99),0,8)      # PASTE leaves the cursor at the end of the copy
    if n:w32(u,ST+104,8 if n==1 else 0x40000000|n);w32(u,ST+100,clock[0]+60000)
    shot('paste-%d'%n)
