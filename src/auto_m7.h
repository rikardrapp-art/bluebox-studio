#ifndef BLUEBOX_AUTO_M7_H
#define BLUEBOX_AUTO_M7_H
#include "auto_params.h"
/* In the external insert's DTCM block (ext_insert_m7.c), cleared at boot. */
struct auto_seg {int32_t t0,t1,v0,v1;int32_t sent;uint8_t seq,ok,set,pad;};   /* the piece of the lane being played */
struct auto_m7 {const struct auto_box *box;struct auto_seg seg[AUTO_TRACKS];};
struct auto_m7 *auto_state(void);  /* 0 without a block */
void auto_block(void *ctx,struct auto_m7 *a,uint8_t *mixer);   /* own payload (auto7.ld) */
static inline void auto_event(int32_t value) {
    struct auto_m7 *a=auto_state();
    uint32_t p=(uint32_t)value;
    if(a)a->box=p>=0xc0000000u && p<0xc4000000u-sizeof(struct auto_box) && !(p&31u) ? (const struct auto_box *)p : 0;
}
#endif
