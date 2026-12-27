/* Auto Disarm (DISARM.md). Own M4 payload (src/disarm4.ld, 0x0809B800).
 *
 * Stock: 0x08126160(session, playing) is the transport's play-state change;
 * when playback stops while recording (session+0x73d7) it calls the record
 * stop 0x08125fe8, which closes the takes and clears the recording flag.
 * That one call is redirected here. After the stock stop, with Auto Disarm
 * On (User Settings, PC_SETTINGS), every armed channel (id 0x162
 * chrecenable) is set to 0 through the stock parameter setter 0x08124b44,
 * the path a tap on a track's arm takes: it stores the value, sends it to
 * the M7 and refreshes the screens. It refuses arm changes while recording,
 * which is why this runs after the stop.
 *
 * Channels: 0..11 tracks (sets at session+0xc08+ch*48), 12..14 the inputs
 * (session+0xe78+(ch-12)*16). The other record stop, 0x08122cf8 (an abort,
 * e.g. on a load or an SD error), is left alone. */
#include "shared.h"
#include "disarm_params.h"
#include "loop_params.h"
#define D2 __attribute__((section(".cave2"),noinline))   /* step 103: the second area (0x0808D000) */
#define SESSION     ((uint8_t *)0x300173d0u)
#define SETTINGS    (SESSION+0x737cu)
#define ARM_ID      0x162u
#define REC_STOP    ((void (*)(uint8_t *))0x08125fe9u)
#define SET_GET     ((int (*)(void *,unsigned))0x08120235u)
#define PARAM_SET   ((void (*)(uint8_t *,uint16_t *,unsigned,int,int))0x08124b45u)

static void *channel_set(unsigned ch) {
    return ch<12u ? SESSION+0xc08u+ch*48u : SESSION+0xe78u+(ch-12u)*16u;
}

static unsigned main_takes(uint16_t *out);
static void main_takes_move(uint8_t *session,const uint16_t *takes,unsigned n);
static void disarm_reload(void);
static void lap_end_fix(uint8_t *session,const uint32_t *took,unsigned c);
static volatile uint32_t *disarm_save(void);
/* Step 102: REC pressed inside the loop with punch on: the M7 loop turns
 * recording off at once and on again at the next lap, so that the take
 * starts at PUNCH IN (loop_m7.c, lap state LAP_WAIT in backup SRAM). That
 * first stop is not the end of a take: the take stock made at REC (nothing
 * written) is dropped, and the tracks stay armed for the lap. */
#define LAP_STATE   (*(volatile uint32_t *)0x388000fcu)
#define LAP_WAIT    2u
#define TAKE_DROP   ((void (*)(uint8_t *,const uint32_t *))0x08126195u)
#define TRACK_BUILD ((void (*)(uint8_t *,const uint16_t *))0x08124031u)
#define ASSET(i)    (SESSION+0xef8u+(i)*20u)
D2 static void diag(unsigned shift,unsigned v) {   /* step 104: v<16 sets, else counts */
    volatile uint32_t *d=disarm_save();
    uint32_t f=(d[1]>>shift)&15u;
    d[1]=(d[1]&~(15u<<shift))|((v<16u ? v : (f+1u)&15u)<<shift);
}
void disarm_rec_stop(uint8_t *session) {
    uint16_t m[3];
    unsigned n=main_takes(m);
    diag(LAP_STATE==LAP_WAIT ? 24u : disarm_save()[1]&DISARM_DEFER ? 20u : 16u,16u);
    uint32_t took[19];
    unsigned c=0;
    for(unsigned k=0;k<19u;k++) {
        uint8_t *sl=session+0x5f00u+k*276u;
        if(sl[0])took[c++]=*(uint16_t *)(sl+8);
    }
    if(LAP_STATE==LAP_WAIT) {
        REC_STOP(session);
        for(unsigned k=0;k<c;k++) {
            if(took[k]>=1024u)continue;
            uint16_t t=(uint16_t)SET_GET(ASSET(took[k]),0x164);
            TAKE_DROP(session,&took[k]);
            if(t<12u)TRACK_BUILD(session,&t);
        }
        return;
    }
    REC_STOP(session);
    lap_end_fix(session,took,c);
    main_takes_move(session,m,n);
    disarm_save()[1]|=DISARM_RELOAD;             /* step 105: sent from disarm_tick once it plays */
    disarm_reload();
    if(!SET_GET(SETTINGS,DISARM_ID))return;
    for(unsigned ch=0;ch<15u;ch++) {
        if(!SET_GET(channel_set(ch),ARM_ID))continue;
        uint16_t c=(uint16_t)ch;
        PARAM_SET(session,&c,ARM_ID,0,0);
    }
}

/* A punch take done while playing (DISARM.md, LOOP.md): the transport
 * switches from recording to playing. From the M4 main loop (pc_m4.c).
 *
 * The M7 transport (T = engine + 0x7880, the engine at *0x3000a894; the
 * play tick T+0x30 is the position the M4 already reads) counts samples to
 * PUNCH IN (T+0x180) and PUNCH OUT (T+0x184) when punch is on (T+0x17b);
 * its gate records only between them, and the loop ends a take at the jump
 * by setting the PUNCH OUT count to 0, or parks a take for the next lap with
 * both counts far ahead. Both counts at or below 0 while recording: the take
 * is done, nothing more is written. Then the stock record stop runs, as on a
 * transport stop but with the transport still playing (it closes the takes,
 * clears the recording flags and tells the M7), and Auto Disarm after it.
 * The stock stop ends each take at the play position: past PUNCH OUT, or
 * after the loop's jump just past PUNCH IN. A done take always ended at
 * PUNCH OUT (the gate closed there, or the loop ended it at the jump, the
 * lap's end), so its end is set there and its track built again. */
#define ENGINE      (*(uint8_t *volatile *)0x3000a894u)
#define T_OF_ENGINE 0x7880u
#define PLAYING     (SESSION[0x7408])
#define RECORDING   (SESSION[0x73d7])
#define REC_SLOT(k) (SESSION+0x5f00u+(k)*276u)   /* [0] recording, +8 its take */
#define REC_SLOTS   19u
#define SET_PUT     ((void (*)(void *,unsigned,int))0x08120265u)
#define ASSETS_SAVE ((void (*)(uint8_t *))0x08123455u)
#define PLAY_STATE  ((void (*)(uint8_t *,int))0x08126161u)

/* Step 93: the take list is written to the card when the transport stops,
 * not during playback (it reads every track from the card then; two saves
 * there gave short digital beeps just after a take). */
static volatile uint32_t *disarm_save(void){backup_enable();PWR_CR1|=1u<<8;return DISARM_SAVE;}
static void disarm_flush(uint8_t *session) {
    volatile uint32_t *d=disarm_save();
    if(d[0]!=DISARM_SAVE_MAGIC)return;
    d[0]=0;
    ASSETS_SAVE(session);
}
/* The stock record stop's save (0x0812614c): put off while disarm_tick runs it. */
void disarm_assets_save(uint8_t *session) {
    volatile uint32_t *d=disarm_save();
    if(d[1]&DISARM_DEFER){d[0]=DISARM_SAVE_MAGIC;return;}
    ASSETS_SAVE(session);
}
/* Step 95: a recording of the Main output (channel 12; files 13-Main-...)
 * is a take with Track ID 12, which no track's take list shows. When the
 * recording stops it goes to the track that was selected when it started
 * (session+0x7398), with the start and end stock gave it and Play off: in
 * that track's list at the right place, not heard until chosen. */
#define SELECTED    (*(volatile uint16_t *)(SESSION+0x7398u))
#define A_TRACK     0x164u
#define A_PLAY      0x16du
#define MAIN_CH     12
D2 static unsigned main_takes(uint16_t *out) {
    unsigned n=0;
    for(unsigned k=0;k<REC_SLOTS && n<3u;k++) {
        if(!REC_SLOT(k)[0])continue;
        uint16_t i=*(uint16_t *)(REC_SLOT(k)+8);
        if(i<1024u && SET_GET(ASSET(i),A_TRACK)==MAIN_CH)out[n++]=i;
    }
    return n;
}
D2 static void main_takes_move(uint8_t *session,const uint16_t *takes,unsigned n) {
    volatile uint32_t *d=disarm_save();
    unsigned t=DISARM_START(d)-1u;
    d[1]&=DISARM_KEEP;                           /* the start track is used up */
    if(!n || t>=12u)return;
    for(unsigned k=0;k<n;k++) {
        SET_PUT(ASSET(takes[k]),A_TRACK,(int)t);
        SET_PUT(ASSET(takes[k]),A_PLAY,0);
    }
    if(d[1]&DISARM_DEFER)d[0]=DISARM_SAVE_MAGIC;   /* playing on: saved at Stop */
    else ASSETS_SAVE(session);
}
/* The transport's play-state change (0x08126b0e): after a stop, the save owed. */
void disarm_play_state(uint8_t *session,int playing) {
    PLAY_STATE(session,playing);
    if(!playing)disarm_flush(session);
}
void disarm_tick(void) {
    volatile uint32_t *d=disarm_save();
    if(RECORDING) {                              /* step 95: the track selected at the start */
        uint16_t s=SELECTED;
        if(!DISARM_START(d) && s<12u)d[1]=(d[1]&(DISARM_KEEP|DISARM_SEEN))|(uint32_t)(s+1u)<<8;
    }
    else if(d[1]&~DISARM_KEEP)d[1]&=DISARM_KEEP;   /* stopped another way (a load, an SD error) */
    if(!PLAYING){disarm_flush(SESSION);return;}   /* stopped some other way */
    disarm_reload();                             /* step 105: an owed reload */
    if(!RECORDING)return;
    uint8_t *e=ENGINE;
    if(!e)return;
    volatile uint8_t *T=e+T_OF_ENGINE;
    if(!T[0x17b])return;
    /* Record pressed while playing sets the recording flag before the M7
     * has set the counts: both at 0 for a moment, also after they were ahead
     * (step 99 was not enough, reported on the box). Step 101: done only
     * after this recording was seen writing (PUNCH IN passed, OUT ahead). */
    int32_t to_in=*(volatile int32_t *)(T+0x180),to_out=*(volatile int32_t *)(T+0x184);
    if(to_in<=0 && to_out>0){d[1]|=DISARM_SEEN;return;}
    if(to_in>0 || to_out>0 || !(d[1]&DISARM_SEEN))return;
    d[1]&=~DISARM_SEEN;
    int64_t out=*(volatile int64_t *)(T+0x170);
    uint16_t took[REC_SLOTS];
    for(unsigned k=0;k<REC_SLOTS;k++)
        took[k]=REC_SLOT(k)[0] ? *(uint16_t *)(REC_SLOT(k)+8) : 0xffffu;
    disarm_save()[1]|=DISARM_DEFER;
    disarm_rec_stop(SESSION);
    disarm_save()[1]&=~DISARM_DEFER;
    int fixed=0;
    for(unsigned k=0;k<REC_SLOTS;k++) {
        unsigned i=took[k];
        if(i>=1024u || out<0 || out>0x3fffffff)continue;
        int32_t s=SET_GET(ASSET(i),0x166),x=SET_GET(ASSET(i),0x167);
        if((int32_t)out<=s || x==(int32_t)out)continue;
        SET_PUT(ASSET(i),0x167,(int32_t)out);
        uint16_t t=(uint16_t)SET_GET(ASSET(i),0x164);
        if(t<12u)TRACK_BUILD(SESSION,&t);
        fixed=1;
    }
    if(fixed)disarm_save()[0]=DISARM_SAVE_MAGIC;   /* saved at Stop */
}
/* Step 103: a take that ends while playing (the loop's lap, PUNCH OUT) is
 * built after the loop already jumped back, and the M7 reads the takes only
 * at a jump: the old one (or the input) played one more lap. A jump to the
 * place it would be at anyway, at the next bar (the marker jump, MARKERS.md),
 * makes the new take heard from there. */
/* Step 105 (the diagnosis on the box, 3101: "not playing"): the loop's own
 * record stop comes as a play-state change, the M7 not playing for that
 * moment. So it is owed (DISARM_RELOAD) and sent from disarm_tick as soon as
 * both the M4 and the M7 play again; a transport that stays stopped clears
 * it at the next play's start, harmless (a jump to where it is). */
D2 static void disarm_reload(void) {
    volatile uint32_t *d=disarm_save();
    if(!(d[1]&DISARM_RELOAD))return;
    uint8_t *e=ENGINE;
    if(!e){diag(28u,2u);return;}
    volatile uint8_t *T=e+T_OF_ENGINE;
    /* step 106 (the box still showed 3101 after step 105): which one says
     * stopped. The M4's playing flag decides (the loop line's marker jump is
     * cleared by the M4 when it is off); the M7's T+0x38 only shows as 3. */
    if(!PLAYING){diag(28u,T[0x38] ? 6u : 7u);return;}
    if(!T[0x38])diag(28u,3u);
    int64_t tick=*(volatile int64_t *)(T+0x30);
    if(tick<0 || tick>0x3fffffff){d[1]&=~DISARM_RELOAD;diag(28u,4u);return;}
    volatile struct loop_line *l=LOOP_LINE;
    if(l->magic!=LOOP_MAGIC || l->jump_to){diag(28u,5u);return;}
    d[1]&=~DISARM_RELOAD;
    if(T[0x38])diag(28u,1u);
    uint32_t bar=(uint32_t)tick/LOOP_BAR;
    l->jump_from=bar;
    l->jump_to=bar+2u;                           /* the next bar, + 1 */
}
/* Step 107: the loop's lap take stops through the play-state change (the
 * diagnosis: 3101), not disarm_tick, so its end was not set to PUNCH OUT:
 * stock ends it at the play position, just past PUNCH IN after the jump. The
 * take was a few ms long until a later rebuild: the old one played a lap
 * more. With Loop and both punch points on and the position within a
 * sixteenth... a quarter bar past IN, the takes end at PUNCH OUT. */
D2 static void lap_end_fix(uint8_t *session,const uint32_t *took,unsigned c) {
    volatile struct loop_line *l=LOOP_LINE;
    uint8_t *e=ENGINE;
    if(!e || l->magic!=LOOP_MAGIC || !(l->on&LINE_LOOP) || !session[0x7401] || !session[0x7402])return;
    int64_t in=*(const int64_t *)(session+0x73f0u),out=*(const int64_t *)(session+0x73f8u);
    int64_t pos=*(volatile int64_t *)(e+T_OF_ENGINE+0x30u);
    if(out<=in || out>0x3fffffff || pos<in || pos>=in+LOOP_BAR/4)return;
    for(unsigned k=0;k<c;k++) {
        if(took[k]>=1024u)continue;
        int32_t s=SET_GET(ASSET(took[k]),0x166),x=SET_GET(ASSET(took[k]),0x167);
        if(s>=(int32_t)out || x>=(int32_t)out)continue;
        SET_PUT(ASSET(took[k]),0x167,(int32_t)out);
        uint16_t t=(uint16_t)SET_GET(ASSET(took[k]),0x164);
        if(t<12u)TRACK_BUILD(session,&t);
    }
}
