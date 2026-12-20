#ifndef BLUEBOX_SD_M4_H
#define BLUEBOX_SD_M4_H
/* Card work of ours on the thread that owns the card (sd_m4.c).
 *
 * The M4 runs FreeRTOS with two threads: the screen (the main loop, all our
 * edit code) and "PcmThread" (higher priority), which does every file access
 * of the stock firmware. FatFs and the SD driver have no lock: a file call on
 * the screen thread while PcmThread uses the card takes the other's answer,
 * waits 5 s at a time, and after 8 s the stock watchdog restarts the box
 * (Bounce, step 77 on the box). So no f_* call on the screen thread. */
#include <stdint.h>
typedef int32_t (*sd_fn)(void *,uint32_t,uint32_t);
void sd_post(sd_fn fn,void *a,uint32_t b,uint32_t c);  /* starts a job; waits for the one before it */
int sd_done(int32_t *result);                          /* 0 while the posted job runs or waits */
int32_t sd_call(sd_fn fn,void *a,uint32_t b,uint32_t c); /* a short job, waits for its result */
void sd_boot(void);                                    /* once per boot, before the threads */
#endif
