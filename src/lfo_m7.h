#ifndef BLUEBOX_LFO_M7_H
#define BLUEBOX_LFO_M7_H
#include <stdint.h>
#include "lfo_params.h"
/* In the external insert's DTCM block (ext_insert_m7.c), cleared at boot. */
struct lfo {
    uint8_t want,cur,rate,shape;   /* want: the setting; cur: the track it runs on */
    int32_t depth;
    float g0,g1;                   /* this block's gain, start and end */
    float acc,tps;                 /* ticks into the cycle; ticks per sample */
    uint32_t cycle,ref,samples,playing;
};
struct lfo *lfo_state(void);       /* 0 without a block */
void lfo_event(unsigned id,int32_t value);
void lfo_block(void *ctx);         /* once per block, before the strips */
/* The LFO, when track ch needs it this block. */
static inline struct lfo *lfo_on(unsigned ch) {
    struct lfo *f=lfo_state();
    return f && f->cur==ch+1u && !(f->g0==1.f && f->g1==1.f) ? f : 0;
}
#endif
