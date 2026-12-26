#ifndef BLUEBOX_LFO_M7_H
#define BLUEBOX_LFO_M7_H
#include "lfo_params.h"
/* In the external insert's DTCM block (ext_insert_m7.c), cleared at boot:
 * what the strips need, and the song's position between its whole ticks. */
struct lfo {
    uint16_t mask;uint8_t n,laid;          /* mask: tracks with an LFO on the Level */
    uint8_t track[LFO_COUNT];              /* of g0, g1 */
    float g0[LFO_COUNT],g1[LFO_COUNT];     /* this block's gain, start and end */
    float acc,tps;                         /* ticks past at; ticks per sample */
    int32_t at;uint32_t ref,samples,playing:1,from:31,turn;   /* from: where Play was last pressed, ticks */
};
struct lfo *lfo_state(void);               /* 0 without a block */
struct auto_m7;
void lfo_run(void *ctx,struct lfo *f,struct auto_m7 *a);   /* own payload (auto7.ld); once per block, after auto_events */
/* The gain of track ch this block. 0: none. */
static inline int lfo_gain(const struct lfo *f,unsigned ch,float *g0,float *g1) {
    if(!f || !(f->mask>>ch&1u))return 0;
    float a=1.f,b=1.f;
    for(unsigned i=0;i<f->n;i++)if(f->track[i]==ch){a*=f->g0[i];b*=f->g1[i];}
    *g0=a;*g1=b;
    return a!=1.f || b!=1.f;
}
#endif
