/* Our card work on PcmThread (sd_m4.h). Own M4 payload (src/sd4.ld,
 * 0x080CB800). clip_m4.c calls sd_wav_ticks under the name wav_ticks
 * (build.sh links it so); the real one (wav_m4.c) runs here, on PcmThread.
 * (Until step 114 file jobs ran here too, a part every idle pass.) */
#include "sd_m4.h"
int32_t wav_ticks(const char *name,int32_t bpm,uint8_t *work);    /* wav4, --defsym */
#define MS_NOW (*(volatile uint32_t *)0x3001eb3cu)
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
        b->result=wav_ticks(b->name,b->bpm,b->a);
        BARRIER();
        b->state=SD_DONE;
    }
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
int32_t sd_wav_ticks(const char *name,int32_t bpm,uint8_t *work) {return sd_call(SD_TICKS,work,name,bpm);}

/* Step 128: the file a project save is about to replace is kept beside it,
 * project.xml as project.bak and assets.xml as assets.bak (a pair: the clips
 * point into the list in assets.xml). Stock opens the file emptied and writes
 * it again, so a write that failed left nothing. These run in stock's save,
 * on PcmThread, in place of its calls of the two writers. */
#define F_RENAME ((int (*)(const char *,const char *))0x0811b2c3u)
#define F_UNLINK ((int (*)(const char *))0x0811b087u)
#define FR_EXIST 8
#define PATH_MAX_ 256u
/* path with the last three letters ext instead; 0: not an .xml path. */
static int beside(char *d,const char *path,const char *ext) {
    unsigned n=0;
    while(n<PATH_MAX_ && path[n]){d[n]=path[n];n++;}
    if(n<5u || n>=PATH_MAX_ || path[n-4u]!='.')return 0;
    d[n]=0;
    for(unsigned i=0;i<3u;i++)d[n-3u+i]=ext[i];
    return 1;
}
/* 1: the old file is the .bak now. Through .old, so that the .bak that is
 * there goes only when there is a file to take its place. */
static __attribute__((noinline)) int keep(const char *path) {
    char old[PATH_MAX_],bak[PATH_MAX_];
    if(!beside(old,path,"old") || !beside(bak,path,"bak"))return 0;
    int r=F_RENAME(path,old);
    if(r==FR_EXIST){F_UNLINK(old);r=F_RENAME(path,old);}
    if(r)return 0;
    F_UNLINK(bak);
    if(!F_RENAME(old,bak))return 1;
    F_RENAME(old,path);
    return 0;
}
static __attribute__((noinline)) void put_back(const char *path) {
    char bak[PATH_MAX_];
    if(!beside(bak,path,"bak"))return;
    F_UNLINK(path);
    F_RENAME(bak,path);
}
/* Step 139: Save on the template DEFAULT renamed its folder to the song's name
 * (pc_rename, pc_m4.c) and then saves the song in it. What that save replaced,
 * the .bak, is the template as it was: it goes back into a folder of its own.
 * The recordings and their list stay with the song. */
#define F_MKDIR ((int (*)(const char *))0x0811b153u)
static __attribute__((noinline)) void template_back(const char *path,const char *name) {
    char bak[PATH_MAX_],to[PATH_MAX_];
    if(!beside(bak,path,"bak"))return;
    unsigned n=0,file=0,dir=0,i=0;
    for(;path[n];n++)if(path[n]=='/' || path[n]=='\\'){dir=file;file=n+1u;}
    if(!dir)return;
    for(;i<dir;i++)to[i]=path[i];
    while(*name && i<PATH_MAX_-16u)to[i++]=*name++;
    to[i]=0;
    F_MKDIR(to);
    for(n=file-1u;path[n] && i<PATH_MAX_-1u;)to[i++]=path[n++];
    to[i]=0;
    F_RENAME(bak,to);
}
int sd_write_project(const char *path,void *a,void *b,void *c,int d) {
    struct sd_box *x=box();
    const char *name=x ? x->keep : 0;
    if(x)x->keep=0;
    int kept=keep(path),r=((int (*)(const char *,void *,void *,void *,int))0x08120df1u)(path,a,b,c,d);
    if(!r && kept)put_back(path);
    if(r && kept && name)template_back(path,name);
    return r;
}
int sd_write_assets(const char *path,void *a,void *b,void *c) {
    int kept=keep(path),r=((int (*)(const char *,void *,void *,void *))0x08121139u)(path,a,b,c);
    if(!r && kept)put_back(path);
    return r;
}
