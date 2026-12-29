#ifndef BLUEBOX_SD_M4_H
#define BLUEBOX_SD_M4_H
/* Card work of ours on the thread that owns the card (sd_m4.c).
 *
 * The M4 runs FreeRTOS with two threads: the screen (the main loop, all our
 * edit code) and "PcmThread" (higher priority), which does every file access
 * of the stock firmware. FatFs and the SD driver have no lock: a file call on
 * the screen thread while PcmThread uses the card takes the other's answer,
 * waits 5 s at a time, and after 8 s the stock watchdog restarts the box
 * (Bounce, step 77 on the box). So no f_* call on the screen thread.
 * Since step 114 the only one is File -> Add's wav_ticks.
 *
 * The mailbox is in the scene bank (heap, made once per boot by sc_boot in
 * pc_m4.c, before the threads run), SD_BOX_AT bytes in. */
#include <stdint.h>
enum {SD_IDLE,SD_POSTED,SD_RUNNING,SD_DONE};
enum {SD_TICKS=2};                       /* the job (0, 1: file job parts until step 114) */
struct sd_box {
    volatile uint32_t state;             /* a short job: SD_* */
    uint32_t job;
    void *a;const char *name;int32_t bpm;
    int32_t result;
    const char *volatile keep;           /* step 139: the next project save makes this project again from the file it replaces */
    uint32_t spare;                      /* (the scene bank keeps its layout) */
};
#define SD_BANK_MAGIC 0x53434e31u   /* SC_MAGIC, pc_m4.c */
#define SD_BOX_AT 53488u   /* its last part; pc_m4.c checks it */
#define SD_PTR ((volatile uint32_t *)0x38800fd0u)   /* struct sc_ptr: magic, bank */
#endif
