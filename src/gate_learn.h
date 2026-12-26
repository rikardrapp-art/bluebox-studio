/* Gate Learn (step 136): MIXER's Gate button, pressed again while its page is
 * up, listens for three seconds and sets each track's threshold just above
 * what it heard: the hum and hiss of gear that is not playing. The button
 * says what a press does (SET, a countdown, UNDO). UI only: the audio core
 * already measures every track's gate input while this page is shown
 * (gate_m7.c, metering) and publishes the peak of each 50 ms (GD_AUDIO). */
#define GL_MS 3000u        /* the countdown */
#define GL_SKIP 300u       /* its start does not count: the finger on the box */
#define GL_MARGIN 9000     /* over the peak heard. The gate closes 6 dB under its threshold (noise_gate.h), so less than 6 would not close it */
#define GL_QUIET (-80000)  /* no hum worth a gate: the track is left as it is */
#define GL_LOUD (-36000)   /* something is playing: the same */
#define GL_WORD_MS 1500u
enum {GL_IDLE,GL_LISTEN,GL_UNDO,GL_STOP,GL_NONE};
struct gate_learn {uint32_t phase,since,set;int32_t peak[12],was[12];uint32_t seq[12];};   /* seq: each track's report at the start; one that never moves on is old */
#define GL_LINK ((volatile uint32_t *)0x388001d0u)   /* magic, address: M4 only, after gate_accel */
#define GL_MAGIC 0x474c524eu
_Static_assert(0x1c0+sizeof(struct gate_accel)<=0x1d0,"Gate Learn's link after the accel record");
static void gl_construct(void) {
    backup_enable();PWR_CR1|=1u<<8;
    GL_LINK[0]=0;
    struct gate_learn *g=((struct gate_learn *(*)(unsigned,unsigned))0x08103129u)(sizeof *g,1);
    if(!g)return;
    g->phase=GL_IDLE;g->since=0;g->set=0;
    GL_LINK[1]=(uint32_t)g;GL_LINK[0]=GL_MAGIC;
}
static struct gate_learn *gl_state(void) {
    backup_enable();
    return GL_LINK[0]==GL_MAGIC && ram_span(GL_LINK[1],sizeof(struct gate_learn)) ? (struct gate_learn *)GL_LINK[1] : 0;
}
static int gl_page(const uint8_t *p) {   /* MIXER's sends page with Gate chosen */
    return *(const uint32_t *)(p+0xd26c)==1u && *(const uint16_t *)(p+0xbca0)==NG_ID4;
}
static int gl_playing(void) {return ((const volatile uint8_t *)0x300173d0u)[0x7408]!=0;}
/* The Gate button's word. Returns whether it changed. */
static int gl_label(uint8_t *p,const struct gate_learn *g) {
    static const char words[][2][5]={{"SET","SET"},{"3","3"},{"UNDO","UND"},{"STOP","STP"},{"NONE","NO"},{"Gate","NG"}};
    unsigned narrow=gate_quad(),k=gl_page(p)?g->phase:5u;
    uint8_t *b=p+(narrow?0xbfe4:0xc3a4);
    char w[5];
    for(unsigned i=0;i<5;i++)w[i]=words[k][narrow][i];
    if(k==GL_LISTEN) {
        uint32_t gone=(uint32_t)(UI_NOW-g->since)/1000u;
        w[0]=(char)('3'-(gone>2u?2u:gone));
    }
    const char *t=(const char *)b+0x65;
    for(unsigned i=0;i<5;i++) {
        if(t[i]!=w[i]){((void (*)(void *,const char *))0x0813820du)(b,w);return 1;}
        if(!w[i])break;
    }
    return 0;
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
static void gl_press(void) {
    struct gate_learn *g=gl_state();if(!g)return;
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
/* A threshold changed by hand: UNDO would take that away too. */
static void gl_edited(void) {
    struct gate_learn *g=gl_state();if(g && g->phase==GL_UNDO)g->phase=GL_IDLE;
}
/* The touch on a button of the sends page (0x0812e4d8); the page's own
 * rebuild calls gate_mix_select. */
void gate_mix_press(uint8_t *p,unsigned index) {
    int again=gl_page(p) && index==(gate_quad()?6u:5u);
    gate_mix_select(p,index);
    if(again)gl_press();
}
static void gate_learn_tick(uint8_t *pages) {
    if(GD_UI->magic!=GD_UI_MAGIC)return;
    struct gate_learn *g=gl_state();if(!g)return;
    uint32_t app=APP_POINTER;if(!ram_span(app,0x2b8))return;
    uint8_t *p=(uint8_t *)GD_UI->mix_panel;
    if(!p || *(volatile uint32_t *)(app+0x2b4)!=(uint32_t)p || !gl_page(p)) {
        g->phase=GL_IDLE;   /* left the page: nothing listens, and no old UNDO waits there */
        if(!p || *(volatile uint32_t *)(app+0x2b4)!=(uint32_t)p)return;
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
    if(gl_label(p,g))pages[0x38]=pages[0x39]=1;
}
