/* File -> Add (POINTER_CLIPS.md): how long a WAV file plays. Own M4 payload
 * (src/wav4.ld, 0x0809C800); PcmThread runs it (sd_m4.c). Until step 114
 * it also wrote files (Bounce sel, Reverse, the clip view's REV).
 *
 * Stock FatFs on the M4 (f_open 0x0811a190, f_read 0x0811a4ac, f_write
 * 0x0811a64c, f_lseek 0x0811a9dc with a 64-bit offset, f_close 0x0811a86e).
 * FatFs has no lock and stock's PcmThread uses the card: everything here that
 * touches files runs on that thread too, through sd_m4.c (step 78; before, on
 * the screen thread, it brought the box down). Take file names are
 * relative to the project folder (".\01-DRUMS-00003.wav"). Ticks (960 a beat)
 * are sample frames at the project tempo as playback has them:
 * rate / (bpm * 16). */
#include <stdint.h>
#include "wav_ticks.h"
#define F_OPEN  ((int (*)(void *,const char *,unsigned))0x0811a191u)
#define F_READ  ((int (*)(void *,void *,unsigned,unsigned *))0x0811a4adu)
#define F_CLOSE ((int (*)(void *))0x0811a86fu)
#define FA_READ 0x01u
#define NAME_MAX  128u
#define PROJ_NAME ((void (*)(void *,char *))0x08122459u)            /* the loaded project's name */
#define PROJ_DIR  ((char *(*)(char *,void *,const char *))0x0811f0e1u) /* "Projects\\<name>", as stock opens it */
/* Where a take's file is on the card, as stock's path builder (0x0811f0fc)
 * finds it: ".\\01-1-00003.wav" is in the project folder, from the card's
 * root "Projects\\<project>\\01-1-00003.wav" (the relative name failed on
 * the box, step 49: "No file"); any other name is a path from the card's
 * root as it is (File -> Add of a file outside the project; step 117: it
 * was put in the project folder, not found, and the take stayed at 0). */
static const char *card_path(char *out,const char *name) {
    unsigned k=0;
    if(name[0]=='.' && (name[1]=='\\' || name[1]=='/')) {
        char proj[256];
        proj[0]=0;
        PROJ_NAME((void *)0x300173d0u,proj);
        PROJ_DIR(out,0,proj);
        while(out[k] && k<200u)k++;
        if(k && out[k-1]!='\\')out[k++]='\\';
        name+=2;
    }
    while(*name && k<255u)out[k++]=*name++;
    out[k]=0;
    return out;
}
static uint32_t u32le(const uint8_t *p) {return p[0]|p[1]<<8|p[2]<<16|(uint32_t)p[3]<<24;}
static int tag(const uint8_t *p,const char *t) {return p[0]==t[0] && p[1]==t[1] && p[2]==t[2] && p[3]==t[3];}


struct wav_src {uint32_t data,size,rate,block;uint8_t fmt[16];};
static int wav_head(uint8_t *f,uint8_t *buf,struct wav_src *w) {
    unsigned got=0;
    w->data=0;w->rate=0;
    if(F_READ(f,buf,512u,&got) || got<44u || !tag(buf,"RIFF") || !tag(buf+8,"WAVE"))return 0;
    uint32_t fmt=0;
    for(uint32_t p=12;p+8u<=got;) {
        uint32_t n=u32le(buf+p+4);
        if(tag(buf+p,"fmt "))fmt=p+8u;
        if(tag(buf+p,"data")){w->data=p+8u;w->size=n;break;}
        p+=8u+n+(n&1u);
    }
    if(!fmt || !w->data || fmt+16u>got)return 0;
    for(unsigned n=0;n<16u;n++)w->fmt[n]=buf[fmt+n];
    if(w->fmt[0]==0xfe && w->fmt[1]==0xff && fmt+26u<=got){w->fmt[0]=buf[fmt+24];w->fmt[1]=0;}
    w->rate=u32le(buf+fmt+4);w->block=(uint32_t)(buf[fmt+12]|buf[fmt+13]<<8);
    return w->rate && w->block;
}

/* File -> Add: how long the file at name plays, in ticks at bpm; 0: not a
 * WAV file it can read. work: WAV_WORK bytes. */
int32_t wav_ticks(const char *name,int32_t bpm,uint8_t *work) {
    struct wav_src w;
    uint8_t *f=work;
    for(unsigned n=0;n<WAV_FIL;n++)f[n]=0;
    if(bpm<=0 || F_OPEN(f,card_path((char *)work+WAV_FIL+512u,name),FA_READ))return 0;
    int ok=wav_head(f,work+WAV_FIL,&w);
    F_CLOSE(f);
    if(!ok)return 0;
    uint32_t n=w.size/w.block,k=(uint32_t)bpm*16u;  /* 16 * bpm ticks a second */
    uint32_t t=(n/w.rate)*k+(n%w.rate)*k/w.rate;
    return t>0x3f000000u ? 0 : (int32_t)t;
}
