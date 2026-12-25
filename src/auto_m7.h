#ifndef BLUEBOX_AUTO_M7_H
#define BLUEBOX_AUTO_M7_H
#include "auto_params.h"
/* In the external insert's DTCM block (ext_insert_m7.c), cleared at boot. */
struct auto_m7 {struct auto_box *box;struct auto_seg seg[AUTO_TRACKS];uint32_t turn;struct auto_box *laid;};   /* laid: the box whose play[] is cleared */
struct auto_m7 *auto_state(void);  /* 0 without a block */
void auto_events(void *ctx,struct auto_m7 *a);   /* the other knobs' lanes, at the start of the block */
void auto_block(void *ctx,struct auto_m7 *a,uint8_t *mixer);   /* own payload (auto7.ld) */
static inline void auto_event(int32_t value) {
    struct auto_m7 *a=auto_state();
    uint32_t p=(uint32_t)value;
    if(a)a->box=p>=0xc0000000u && p<0xc4000000u-sizeof(struct auto_box) && !(p&31u) ? (struct auto_box *)p : 0;
}
#endif
