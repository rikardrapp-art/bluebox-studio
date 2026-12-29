/* Gate beside OUT2 in the native Track controls. Step 140: not on MIXER any
 * more, its sends page is stock again; Gate Learn is in User Settings. */
#define NG_ID4 0x1aeu
#include "gate_diag_ui.h"
void gate_default(void *set,unsigned id,int value) {
    STOCK_ADD(set,id,value);STOCK_ADD(set,NG_ID4,-96000);
    STOCK_ADD(set,INS_MODE,0);STOCK_ADD(set,INS_DRIVE,350);
    STOCK_ADD(set,INS_TONE,650);STOCK_ADD(set,INS_MIX,1000);STOCK_ADD(set,INS_OUTPUT,0);STOCK_ADD(set,INS_ON,1);STOCK_ADD(set,INS_CHORD,0);
}
/* Match the native sends-group visibility in 0x0812e706: setting 0
 * displays the six-output group; nonzero displays the five-output group.
 * Reversing this selects OUT3 when the visible sixth Gate button is pressed. */
static unsigned gate_quad(void) {return fw_get((uint8_t *)0x300173d0u+0xe78,0x18c)==0;}
/* S24: Tools "Track Knob 8" (settings tag 0x1e8, pc_m4.c) = OUT3 gives
 * TRACK's eighth knob back to OUT3 while OUT2 Mode is Mono (the only mode
 * with OUT3); Gate is then on the third TRACK page. */
#define TRACK_KNOB8 0x1e8u
static unsigned gate_track_out3(void) {
    return gate_quad() && fw_get((uint8_t *)0x300173d0u+0x737c,TRACK_KNOB8)==1;
}
static void gate_knob_bind(uint8_t *w,unsigned ch,int value) {
    ((void (*)(void *,unsigned,int,unsigned))0x08127b85u)(w,NG_ID4,value,1);
    *(uint16_t *)(w+0x32)=(uint16_t)ch;
    /* Native type-7 knobs reserve ten positions below the minimum. Gate has
     * a single Off position; start at its last equivalent native position so
     * the next 0.1 dB step enables the gate, rather than traversing that pad. */
    if(value<=-96000) {
        ((void (*)(void *,int))0x0813b295u)(w+0x78,10);
        *(int *)(w+0x90)=10;
    }
}
/* Called only at the native numeric-knob dB formatting call. The shim passes
 * its existing r4 widget as the fifth argument without changing native args. */
void gate_db_format(int value,unsigned decimal,unsigned sign,char *text,uint8_t *w) {
    if(*(uint16_t *)(w+0x94)==NG_ID4 && value<=-96000) {
        text[0]='O';text[1]='f';text[2]='f';text[3]=0;return;
    }
    ((void (*)(int,unsigned,unsigned,char *))0x081403c5u)(value,decimal,sign,text);
}
__attribute__((naked)) void gate_db_shim(void) {
    __asm volatile("push {r4,lr}\nbl gate_db_format\npop {r4,pc}");
}

static void gate_commit(uint16_t ch,int value);
#include "gate_ux.h"

static void gate_commit(uint16_t ch,int value) {
    if(ch>=12)return;
    if(value<-96000)value=-96000;
    if(value>-12000)value=-12000;
    ((void (*)(void *,uint16_t *,unsigned,int,unsigned))0x08124b45u)
        ((void *)0x300173d0u,&ch,NG_ID4,value,0);
}
#include "gate_learn.h"
/* Child edits arrive at vtable +0x30, not +0x34 (global notifications).
 * Commit Gate through the native model setter. It sends
 * the audio command, updates project storage and broadcasts native 0x66.
 * Consume the child event so parent routing cannot drop or apply it twice.
 * Other parameters keep their original event path. */
static unsigned gate_edit(uint32_t *ev) {
    unsigned type=(uint16_t)ev[0];
    if(type!=0x6e && type!=0x3c && type!=0x3d)return 0;
    unsigned id=type==0x6e?ev[3]:ev[4];
    if(id!=NG_ID4)return 0;
    uint16_t ch=(uint16_t)ev[2];
    gate_commit(ch,(int)(type==0x6e?ev[4]:ev[3]));
    return 1;
}
unsigned gate_track_local(uint8_t *p,uint32_t *ev) {
    if(gate_edit(ev))return 0;
    return ((unsigned (*)(void *,void *))0x08132e39u)(p,ev);
}
/* Reuse the Track page's eighth native knob (OUT3), beside OUT2. OUT3
 * remains available on the MIXER sends page in Quad output mode. */
/* S25: the eighth knob carries Gate on page 1 unless Track Knob 8 is OUT3;
 * the third TRACK page (extra, Mono only) carries the other one. */
/* S26: OUT3 is live only in Mono and while Clk Out R (PROJ B, kind-8
 * project set +0xe68, id 0x111) does not use Out 2 right as a clock; else
 * TRACK treats it as absent, as in Stereo: Gate on knob 8, no third page.
 * The same while OUT3 carries an external insert (ext_insert_m4.h). */
static unsigned gate_out3_live(void) {
    return gate_quad() && fw_get((uint8_t *)0x300173d0u+0xe68,0x111)==0 && fw_get(EI_MAIN_SET,EI_TRACK3)==0;
}
static unsigned gate_knob8_gate(unsigned extra) {return !gate_out3_live() || gate_track_out3()==(extra!=0);}
static void gate_track_bind_page(uint8_t *p,uint8_t *info,unsigned extra) {
    /* Step 115: a turn or drag of the knob rebinds the page, which set its
     * position (w+0x84) again, and a screen drag adds all it has gone since
     * the touch to it: the knob ran on after the finger turned. Touched
     * (w+0x2d4) with its value unchanged, it keeps position and touch. */
    uint8_t *w=p+0xde48;
    int64_t at=*(int64_t *)(w+0x78);int32_t pos=*(int32_t *)(w+0x84),was=*(int *)(w+0x98);
    unsigned id=*(uint16_t *)(w+0x94),wch=*(uint16_t *)(w+0x32),touched=w[0x2d4] && !w[0x30];
    ((void (*)(void *,void *))0x081328f9u)(p,info);
    unsigned ch=*(uint16_t *)(info+4);if(ch>=12)return;
    if(!gate_knob8_gate(extra)){gd_ui()->track_knob=0;return;} /* native OUT3 stays */
    int value=fw_get((uint8_t *)0x300173d0u+0xc08+ch*0x30,NG_ID4);
    gate_knob_bind(w,ch,value);
    int same=touched && id==NG_ID4 && wch==ch && was==value && value>-96000;
    if(same){*(int64_t *)(w+0x78)=at;*(int32_t *)(w+0x84)=pos;}
    w[0x2d4]=(uint8_t)same;w[0x30]=0;
    gd_track_bind(w);
}
void gate_track_bind(uint8_t *p,uint8_t *info) {gate_track_bind_page(p,info,0);}
