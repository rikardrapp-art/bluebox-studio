/* Gate Learn (step 136; step 140: a row in User Settings, was MIXER's Gate
 * button): a tap listens for three seconds and sets each track's threshold
 * just above what it heard: the hum and hiss of gear that is not playing.
 * The row says what a tap does (Start, a countdown, Undo). The audio core
 * measures every track's gate input while the phase is GL_LISTEN (LINE_LISTEN,
 * loop_m4.h, gate_m7.c) and publishes the peak of each 50 ms (GD_AUDIO). The
 * page and the tap are the PC map's (pc_m4.c); the rest is here. */
#define GL_MS 3000u        /* the countdown */
#define GL_SKIP 300u       /* its start does not count: the finger on the box */
#define GL_MARGIN 9000     /* over the peak heard. The gate closes 6 dB under its threshold (noise_gate.h), so less than 6 would not close it */
#define GL_QUIET (-80000)  /* no hum worth a gate: the track is left as it is */
#define GL_LOUD (-36000)   /* something is playing: the same */
#define GL_WORD_MS 1500u
#include "hear_params.h"   /* GL_LINK, GL_MAGIC, the phases */
struct gate_learn {uint32_t phase /* first: loop_sync reads it */,since,set,shown /* the row as last asked for */;int32_t peak[12],was[12];uint32_t seq[12];};   /* seq: each track's report at the start; one that never moves on is old */
_Static_assert(0x1c0+sizeof(struct gate_accel)<=0x1d0,"Gate Learn's link after the accel record");
static void gl_construct(void) {
    backup_enable();PWR_CR1|=1u<<8;
    GL_LINK[0]=0;
    struct gate_learn *g=((struct gate_learn *(*)(unsigned,unsigned))0x08103129u)(sizeof *g,1);
    if(!g)return;
    g->phase=GL_IDLE;g->since=0;g->set=0;g->shown=0;
    GL_LINK[1]=(uint32_t)g;GL_LINK[0]=GL_MAGIC;
}
static struct gate_learn *gl_state(void) {
    backup_enable();
    return GL_LINK[0]==GL_MAGIC && ram_span(GL_LINK[1],sizeof(struct gate_learn)) ? (struct gate_learn *)GL_LINK[1] : 0;
}
static int gl_playing(void) {return ((const volatile uint8_t *)0x300173d0u)[0x7408]!=0;}
/* The row (def_enum's values) and the value it shows now. */
enum {GL_W_START,GL_W_3,GL_W_2,GL_W_1,GL_W_UNDO,GL_W_STOP,GL_W_NONE,GL_WORDS};
void gate_learn_def(void *table) {
    static const char *const words[GL_WORDS]={"Start","3","2","1","Undo","Stop Song","No Hum"};
    ((void (*)(void *,unsigned,const char *,const char *const *,unsigned,const char *))0x08134c39u)(table,GL_ROW,"Gate Learn:",words,GL_WORDS,"gatelearn");
}
static unsigned gl_word(const struct gate_learn *g) {
    static const uint8_t word[]={GL_W_START,GL_W_3,GL_W_UNDO,GL_W_STOP,GL_W_NONE};
    unsigned gone=(uint32_t)(UI_NOW-g->since)/1000u;
    return word[g->phase]+(g->phase==GL_LISTEN ? (gone>2u ? 2u : gone) : 0u);
}
int gate_learn_value(void) {
    struct gate_learn *g=gl_state();
    return g ? (int)gl_word(g) : GL_W_START;
}
static void gl_finish(struct gate_learn *g) {
    g->set=0;
    for(unsigned ch=0;ch<12;ch++) {
        int db=g->peak[ch];
        if(db<GL_QUIET || db>GL_LOUD)continue;
        int was=fw_get((uint8_t *)0x300173d0u+0xc08+ch*0x30,NG_ID4);
        g->was[ch]=was;g->set|=1u<<ch;
        gate_commit((uint16_t)ch,-(-(db+GL_MARGIN)/100*100));   /* tenths of a dB, up */
    }
    g->phase=g->set?GL_UNDO:GL_NONE;g->since=UI_NOW;
}
/* A tap on the row (tap 1), or a turn on it (0): that changes nothing, but
 * the row has turned its own value and is built again. */
void gate_learn_press(unsigned tap) {
    struct gate_learn *g=gl_state();if(!g)return;
    g->shown=GL_WORDS;
    if(!tap)return;
    if(g->phase==GL_LISTEN){g->phase=GL_IDLE;return;}
    if(g->phase==GL_UNDO) {
        g->phase=GL_IDLE;
        for(unsigned ch=0;ch<12;ch++)if(g->set>>ch&1u)gate_commit((uint16_t)ch,g->was[ch]);
        return;
    }
    g->since=UI_NOW;
    if(gl_playing()){g->phase=GL_STOP;return;}
    for(unsigned ch=0;ch<12;ch++){g->peak[ch]=-999000;g->seq[ch]=GD_AUDIO[ch].seq;}
    g->phase=GL_LISTEN;
}
static void gate_learn_tick(uint8_t *pages) {
    struct gate_learn *g=gl_state();if(!g)return;
    uint32_t app=APP_POINTER;if(!ram_span(app,0x28d60u))return;
    uint8_t *edit=(uint8_t *)app+0x1e978u;   /* stock's edit page: +0xa3e0 its cell, +0xa3e2 build the rows again */
    if(*(volatile uint32_t *)(app+0x2b4u)!=(uint32_t)edit || *(volatile uint16_t *)(edit+0xa3e0u)!=GL_CELL) {
        g->phase=GL_IDLE;return;   /* left the page: nothing listens, and no old Undo waits there */
    }
    uint32_t gone=UI_NOW-g->since;
    if(g->phase==GL_LISTEN) {
        if(gl_playing()){g->phase=GL_STOP;g->since=UI_NOW;}
        else {
            struct gate_audio_diag a;
            if(gone>=GL_SKIP)for(unsigned ch=0;ch<12;ch++)if(gd_snapshot((int)ch,&a) && a.seq!=g->seq[ch] && a.left>=0.f) {
                int db=gate_diag_db(a.left>a.right?a.left:a.right);
                if(db>g->peak[ch])g->peak[ch]=db;
            }
            if(gone>=GL_MS)gl_finish(g);
        }
    } else if((g->phase==GL_STOP || g->phase==GL_NONE) && gone>=GL_WORD_MS)g->phase=GL_IDLE;
    unsigned w=gl_word(g);
    if(w!=g->shown){g->shown=w;edit[0xa3e2u]=1;pages[0x38]=pages[0x39]=1;}
}
