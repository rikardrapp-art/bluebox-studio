/* Our card work on PcmThread (sd_m4.h). Own M4 payload (src/sd4.ld,
 * 0x080CB800). clip_m4.c calls sd_mix_step, sd_mix_stop and sd_wav_ticks
 * under the names mix_step, mix_stop and wav_ticks (build.sh links them so);
 * the real ones (wav_m4.c) run here, on PcmThread. */
#include "sd_m4.h"
struct wav_mix;
int mix_step(struct wav_mix *m);                                  /* wav4, --defsym */
void mix_stop(struct wav_mix *m);
int32_t wav_ticks(const char *name,int32_t bpm,uint8_t *work);
#define MS_NOW (*(volatile uint32_t *)0x3001eb3cu)
#define PART_MS 20u      /* bounce per idle pass; then PcmThread waits up to 10 ms for a message, and the screen runs */
#define WAIT_MS 4000u    /* for PcmThread to take a short job (it finishes stock's work first) */
#define ALIVE ((void (*)(void *))0x08105b81u)   /* the main loop's mark for the stock watchdog (8 s) */
#define BARRIER() __asm volatile("dmb":::"memory")
static struct sd_box *box(void) {
    uint32_t b=SD_PTR[1];
    if(SD_PTR[0]!=SD_BANK_MAGIC || b<0x24000000u || b>=0xc4000000u || *(uint32_t *)b!=SD_BANK_MAGIC)return 0;
    return (struct sd_box *)(b+SD_BOX_AT);
}
/* PcmThread's idle pass (its call at 0x0810bd06, made when no file request
 * and no M7 message waits): stock's work, then ours. */
void sd_idle(void *files) {
    ((void (*)(void *))0x0811fc2du)(files);
    struct sd_box *b=box();
    if(!b)return;
    if(b->state==SD_POSTED) {
        b->state=SD_RUNNING;
        BARRIER();
        if(b->job==SD_STOP)mix_stop(b->a);
        else b->result=wav_ticks(b->name,b->bpm,b->a);
        BARRIER();
        b->state=SD_DONE;
        return;
    }
    struct wav_mix *m=b->mix;
    if(!m || b->mixed<=0)return;
    uint32_t from=MS_NOW;
    int r;
    do r=mix_step(m);while(r>0 && MS_NOW-from<PART_MS && b->state!=SD_POSTED);
    BARRIER();
    b->mixed=r;
}
/* A short job, from the screen thread: posted, then waited for. PcmThread
 * has the higher priority, so it runs while we loop. The result is 0 if it
 * never took the job. */
static int32_t sd_call(unsigned job,void *a,const char *name,int32_t bpm) {
    struct sd_box *b=box();
    if(!b)return 0;
    b->job=job;b->a=a;b->name=name;b->bpm=bpm;b->result=0;
    BARRIER();
    uint32_t from=MS_NOW;
    b->state=SD_POSTED;
    while(b->state!=SD_DONE) {
        ALIVE((void *)0x3000a870u);
        if(MS_NOW-from<WAIT_MS)continue;
        uint32_t primask,taken;
        __asm volatile("mrs %0,primask\ncpsid i":"=r"(primask)::"memory");
        taken=b->state!=SD_POSTED;
        if(!taken)b->state=SD_IDLE;              /* taken back */
        __asm volatile("msr primask,%0"::"r"(primask):"memory");
        if(!taken)return 0;
    }
    b->state=SD_IDLE;
    BARRIER();
    return b->result;
}
/* 1: going on (PcmThread makes it), 0 done, -1 failed; never waits. */
int sd_mix_step(struct wav_mix *m) {
    struct sd_box *b=box();
    if(!b)return -1;
    if(b->mix!=m){b->mixed=1;BARRIER();b->mix=m;return 1;}
    int r=b->mixed;
    if(r<=0)b->mix=0;
    return r;
}
void sd_mix_stop(struct wav_mix *m) {
    struct sd_box *b=box();
    if(b)b->mix=0;                               /* no more parts; one that runs ends before the job below */
    sd_call(SD_STOP,m,0,0);
}
int32_t sd_wav_ticks(const char *name,int32_t bpm,uint8_t *work) {return sd_call(SD_TICKS,work,name,bpm);}
