#ifndef BLUEBOX_REC_BYPASS_M7_H
#define BLUEBOX_REC_BYPASS_M7_H
/* Rec Source Post Bypass (REC_BYPASS.md), the audio-core part: in the duck7
 * payload with the external insert. */
#include <stdint.h>
#define RB_REC_SOURCE 0x18bu   /* trackrec: 0 Pre Fader, 1 Post Fader, 2 Post Bypass (Cobalt) */
#define RB_POST_BYPASS 2
void rb_allocate(void);
void rb_mode(int32_t value);
void rb_mix(void *ctx);         /* cue_m7.c, before the mixer node */
float *rb_post_mono(void *bus); /* ext_post_mono: the take's bus */
#endif
