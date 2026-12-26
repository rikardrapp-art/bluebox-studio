#ifndef BLUEBOX_LFO_PARAMS_H
#define BLUEBOX_LFO_PARAMS_H
/* The four LFOs (LFO.md, step 130). Each moves one parameter of one track
 * around what the knob says. The settings are made on the interface core
 * (lfo_m4.c), which writes one line per LFO in SDRAM; the audio core
 * (lfo_m7.c) reads it, moves the wave on every block and tells where it is. */
#include <stdint.h>
#define LFO_COUNT 4u
#define LFO_MAGIC 0x4c464f34u
/* Step 120's one volume LFO: settings of the main channel's set. No longer
 * used; a project that has them gets them as LFO 1 (lfo_m4.c). */
#define LFO_TRACK 0x2a8u   /* 0 Off, 1..12 */
#define LFO_DEPTH 0x2a9u   /* 0..1000 */
#define LFO_RATE  0x2aau   /* 1/16, 1/8, 1/4, 1/2, 1, 2, 4, 8 bars */
#define LFO_SHAPE 0x2abu
#define LFO_IS(id) ((unsigned)(id)-LFO_TRACK<4u)
#define LFO_OLD_RATES 8u
#define LFO_SHAPES 6u
enum {LFO_SINE,LFO_TRI,LFO_FALL,LFO_RISE,LFO_SQUARE,LFO_RANDOM};
#define LFO_DEPTH_DEFAULT 500
#define LFO_RATE_DEFAULT 4   /* 1 Bar */
/* What the audio core reads: 32 bytes, a line of its own. seq is odd while it
 * is being written, and seq2 is the same when it is whole. */
enum {LFO_ON=1,LFO_RETRIG=2};
struct lfo_line {
    uint8_t seq,flags,shape,track;     /* track 0..11 */
    uint16_t id,depth;                 /* the parameter, 0: none; 0..1000 */
    uint16_t phase;uint8_t seq2,pad;   /* 0..999: where in the wave a cycle starts */
    int32_t period;                    /* ticks (960 per quarter) with the song, 0: free */
    float inc;                         /* free: cycles per sample */
    int32_t base,min,max;              /* what the knob says, the parameter's limits */
};
_Static_assert(sizeof(struct lfo_line)==32u,"a line of the audio core's cache");
struct lfo_own {                       /* the audio core's, per LFO */
    struct lfo_line in;                /* the last whole line */
    float ph,x;                        /* free: 0..1; x: how far from the knob, -1..1 */
    uint32_t cycle;
    int32_t sent,base,min,max;         /* what the parameter was sent, its middle and limits */
    uint16_t id;uint8_t track,live;    /* what it moves now; live: 2 when the middle just moved */
    uint32_t age;                      /* blocks since it was sent */
};
struct lfo_box {
    struct lfo_line line[LFO_COUNT];
    float shown[8];                    /* written by the audio core: the cycle's place, 0..1; [4+i]: which cycle */
    struct lfo_own own[LFO_COUNT] __attribute__((aligned(32)));   /* never touched by the interface core after boot */
    uint32_t magic __attribute__((aligned(32)));
};
_Static_assert(sizeof(uint32_t)==sizeof(float),"shown");
/* 1 at the top of the cycle, 0 at the bottom. p: 0..1. */
static inline float lfo_wave(unsigned shape,float p,uint32_t cycle) {
    if(shape==LFO_FALL)return 1.f-p;
    if(shape==LFO_RISE)return p;
    if(shape==LFO_SQUARE)return p<.5f ? 1.f : 0.f;
    if(shape==LFO_RANDOM) {        /* a level per cycle, the same each time the song passes */
        uint32_t h=(cycle+1u)*2654435761u;
        h^=h>>15;h*=2246822519u;h^=h>>13;
        return (float)(h&0xffffu)*(1.f/65535.f);
    }
    float t=p<.5f ? 1.f-2.f*p : 2.f*p-1.f;     /* triangle, 1 at the start */
    if(shape==LFO_TRI)return t;
    float x=2.f*t-1.f,a=x<0.f ? -x : x;        /* cosine: sin(pi/2*x), within 0.0002 */
    float s=x*(1.5706268f-a*a*(.6432292f-a*a*.0726024f));
    return .5f+.5f*s;
}
#endif
