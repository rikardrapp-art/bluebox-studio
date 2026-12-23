/* File -> Add's length of a WAV file (wav_m4.c), read on PcmThread
 * (sd_m4.c). Until step 114 wav_m4.c also wrote files: Bounce sel mixed
 * takes into one, Reverse and the clip view's REV turned one round. */
#ifndef BLUEBOX_WAV_TICKS_H
#define BLUEBOX_WAV_TICKS_H
#include <stdint.h>
#define WAV_FIL  1024u                 /* a FatFs FIL */
#define WAV_WORK (WAV_FIL+768u)        /* wav_ticks' work: the FIL, a sector, the path */
int32_t wav_ticks(const char *name,int32_t bpm,uint8_t *work);   /* ticks at bpm; 0: not a WAV file it can read */
#endif
