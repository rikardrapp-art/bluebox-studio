/* Transport loop, audio-core part (LOOP.md). Own M7 payload (src/loop7.ld,
 * 0x0809A000).
 *
 * Loop On: playback loops between PUNCH IN and PUNCH OUT (T+0x168 and
 * T+0x170, ticks, 960 per quarter), whether the punch enables are on or not.
 *
 * Jump. Stock per-block transport step 0x08058230(T, frames) is called once
 * per block by the engine (0x08051ec4), before any node runs: it advances
 * the sample count T+0 and sets T+0x30, the tick at this block. The call is
 * redirected here. After the stock step, when the loop is on and this block
 * crossed PUNCH OUT, the transport moves with the stock seek
 * 0x08058718(T, &tick), the same move a touch on the EDIT timeline makes.
 * The ticks past the end are carried over, so laps keep time; the jump is
 * on a block boundary. The seek ignores a target equal to its last one
 * (T+0x158) while playing; each lap usually lands on the same tick, so the
 * last target is cleared first.
 *
 * Recording with punch on (T+0x17b: punch in or out enabled) and the loop
 * on (step 56). Stock counts samples to PUNCH IN and OUT down only while
 * recording, from counts set when playback starts, so REC pressed while it
 * already played the laps recorded at once and again a lap later (reported
 * on the box). Here the position decides, when recording comes on:
 * - before PUNCH IN: the take starts at PUNCH IN (inside the block);
 * - inside the window: recording goes off at once and on again as the
 *   next lap starts (stock's REC command both times, so the screen shows it);
 * then it records one lap and ends at the jump, exactly the lap played (the
 * lap is whole blocks), and recording goes off as the REC key does (step
 * 56: the screen shows it); playback goes on. The gate uses both points even if only one enable is on.
 * Loop off: stock. Punch off: stock (records from the start, laps written
 * one after another; the overwrite-per-lap mode is a later step). */
#include "shared.h"
#include "loop_params.h"
#define SCB_DCIMVAC (*(volatile uint32_t *)0xe000ef5cu)
#define TR_STEP   ((void (*)(uint8_t *,int))0x08058231u)
#define TR_SEEK   ((void (*)(uint8_t *,const int64_t *))0x08058719u)
#define TR_GATE   ((int (*)(uint8_t *,int32_t *,int32_t *))0x08058869u)
#define TR_RECORD ((void (*)(uint8_t *,unsigned))0x080519adu)   /* engine command 0x7a (the REC key): while recording, recording stops, playback goes on */
#define TR_SAMPLE ((void (*)(int64_t *,const uint8_t *,const int64_t *))0x0804cba9u)
#define T_SAMPLES   0x000u   /* int64, advanced by the step */
#define T_TIMEBASE  0x008u
#define T_TICK      0x030u   /* int64 */
#define T_PLAYING   0x038u
#define T_LAST_SEEK 0x158u   /* int64 */
#define T_PUNCH_IN  0x168u   /* int64 ticks */
#define T_PUNCH_OUT 0x170u
#define T_PUNCH_ON  0x17bu   /* punch in or out enabled */
#define T_RECORD_A  0x143u   /* recording (either: the step counts punch then) */
#define T_RECORD_B  0x144u
/* Only an end crossed in this block loops (a block is at most ~3 ticks at
 * 250 BPM): playing on from a cursor already past the end does not jump. */
#define LOOP_CATCH 16
/* The take of a loop with punch on: none (not recording), from PUNCH IN
 * this lap, waiting for the next lap, this lap, recorded. */
enum {LAP_NONE,LAP_ARMED,LAP_WAIT,LAP_REC,LAP_DONE};   /* LAP_WAIT: recording off until the next lap */
/* M7 only: the free word after the clock state (clock_m7.h, 0xe8..0xfb),
 * in its cache line. Set to LAP_NONE every block that does not record, so
 * what it held at boot does not matter. */
#define lap_take (*(volatile uint32_t *)0x388000fcu)
#define I64(o) (*(volatile int64_t *)(T+(o)))
#define I32(o) (*(volatile int32_t *)(T+(o)))

static volatile struct loop_line *loop_line(void) {
    backup_enable();
    SCB_DCIMVAC=(uint32_t)LOOP_LINE;          /* the M4 writes this line */
    __asm volatile("dsb\nisb":::"memory");
    volatile struct loop_line *l=LOOP_LINE;
    return l->magic==LOOP_MAGIC ? l : 0;
}
static int loop_on(void) {
    volatile struct loop_line *l=loop_line();
    return l && (l->on&LINE_LOOP);
}
/* Playing, Loop On and a window PUNCH IN < PUNCH OUT. */
static int loop_active(uint8_t *T) {
    return T[T_PLAYING] && loop_on() && I64(T_PUNCH_IN)>=0 && I64(T_PUNCH_OUT)>I64(T_PUNCH_IN);
}
static int32_t samples_to(uint8_t *T,unsigned field) {
    int64_t s=0;
    TR_SAMPLE(&s,T+T_TIMEBASE,(const int64_t *)(T+field));
    return (int32_t)(s-I64(T_SAMPLES));
}

/* A marker jump asked while playing (MARKERS.md): when the position leaves
 * the bar it was asked in, it moves to the target bar, keeping its place in
 * the bar, so the beat and the clock run on. Ticks fit 32 bits. */
static int marker_jump(uint8_t *T,int64_t before) {
    volatile struct loop_line *l=loop_line();
    if(!l || !l->jump_to || !T[T_PLAYING])return 0;
    int32_t now=(int32_t)I64(T_TICK),was=(int32_t)before;
    if(was<0 || now<0 || (uint32_t)(was/LOOP_BAR)!=l->jump_from || now/LOOP_BAR==was/LOOP_BAR)return 0;
    int64_t to=(int64_t)(l->jump_to-1u)*LOOP_BAR+now%LOOP_BAR;
    I64(T_LAST_SEEK)=INT64_MIN;
    TR_SEEK(T,&to);
    return 1;
}

void loop_step(uint8_t *T,int frames) {
    int64_t before=I64(T_TICK);
    TR_STEP(T,frames);
    if(marker_jump(T,before))return;
    int act=loop_active(T),rec=T[T_RECORD_A] || T[T_RECORD_B],punch=act && T[T_PUNCH_ON] && rec;
    if(lap_take==LAP_WAIT && act && T[T_PUNCH_ON]) {
        if(rec){TR_RECORD(T,1u);lap_take=LAP_NONE;rec=punch=0;}   /* REC pressed again while waiting: it stays off */
    } else if(!punch)lap_take=LAP_NONE;
    if(!act)return;
    int64_t start=I64(T_PUNCH_IN),end=I64(T_PUNCH_OUT);
    int64_t tick=I64(T_TICK);
    if(punch && lap_take==LAP_NONE) {               /* recording came on */
        if(tick<start)lap_take=LAP_ARMED;
        else{TR_RECORD(T,1u);lap_take=LAP_WAIT;}    /* inside the lap: off now, on at the next lap (the screen shows it) */
    }
    if(tick<end || tick-end>=LOOP_CATCH)return;
    int64_t to=start+(tick-end);
    I64(T_LAST_SEEK)=INT64_MIN;
    TR_SEEK(T,&to);
    if(lap_take==LAP_WAIT){TR_RECORD(T,1u);lap_take=LAP_REC;}     /* the waiting take starts: recording on, as REC pressed */
    else if(lap_take==LAP_ARMED || lap_take==LAP_REC) {
        lap_take=LAP_DONE;                        /* ends at the jump: the lap played */
        TR_RECORD(T,1u);                          /* and recording goes off, as REC pressed: the screen shows it */
    }
}

/* The recorders' punch gate: with the loop on and punch on, both points
 * bound the take, whichever enables are on. Otherwise stock. */
int loop_gate(uint8_t *T,int32_t *offset,int32_t *length) {
    if(!T[T_PUNCH_ON] || !loop_active(T))return TR_GATE(T,offset,length);
    if(lap_take==LAP_REC)return 1;
    if(lap_take!=LAP_ARMED)return 0;
    int32_t to_in=samples_to(T,T_PUNCH_IN);       /* PUNCH IN in this block or later */
    if(to_in<=0)return 1;
    if(to_in>=*length)return 0;
    *offset=to_in;*length-=to_in;
    return 1;
}

/* Hear Inputs (HEAR_INPUTS.md, step 137). The track player (stock
 * 0x08057208) leaves the input on the track's bus whenever it has no take to
 * play (P+0x94 is 0): stopped, after the last take, or a track without
 * takes. With LINE_ARMED an unarmed track (P+0x96, as the player itself
 * reads it) is silent there instead. The recorder comes before the player
 * and records only armed tracks; the effects, sends, cue and Main come after
 * it. Called in place of the player's own read of P+0x94 (0x08057334). The
 * input fades out and in over one block. P+0x97 is a byte stock does not use
 * (the constructor clears 0x94..0x96): what it holds at boot costs one fade
 * at most. The line was read fresh by this block's transport step. */
#define P_PLAYING 0x94u
#define P_ARMED   0x96u
#define P_SHUT    0x97u
#define SHUT 0xa5u
struct hear_bus {uint32_t cap,n;float *l,*r;uint8_t silent,stereo;};
static void hear_fade(struct hear_bus *b,unsigned n,float g,float d) {
    if(b->silent)return;
    for(unsigned i=0;i<n;i++) {
        g+=d;
        if(b->l)b->l[i]*=g;
        if(b->stereo && b->r)b->r[i]*=g;
    }
}
unsigned hear_input(uint8_t *P,struct hear_bus *bus) {
    unsigned playing=P[P_PLAYING],was=P[P_SHUT]==SHUT;
    volatile struct loop_line *l=LOOP_LINE;
    unsigned shut=!P[P_ARMED] && l->magic==LOOP_MAGIC && (l->on&LINE_ARMED);
    P[P_SHUT]=shut ? SHUT : 0u;
    if(playing || !bus || !(shut || was))return playing;
    unsigned n=((unsigned (*)(struct hear_bus *))0x0804cd41u)(bus);
    if(!n)return playing;
    if(!shut)hear_fade(bus,n,0.f,1.f/(float)n);
    else if(!was)hear_fade(bus,n,1.f,-1.f/(float)n);
    else {
        ((void (*)(struct hear_bus *))0x0804cd35u)(bus);          /* as the player clears it before a take */
        ((void (*)(struct hear_bus *,unsigned))0x0804cd29u)(bus,n);
    }
    return playing;
}
__attribute__((naked)) void hear_hook(void) {   /* r4: the player, r6: the track's bus; the result in r3 */
    __asm volatile("push {r4,lr}\n\tmov r0,r4\n\tmov r1,r6\n\tbl hear_input\n\tmov r3,r0\n\tpop {r4,pc}");
}
