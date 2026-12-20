/* Bounce sel (POINTER_CLIPS.md, B page File menu): what is heard between IN
 * and OUT, on one track or all, into one new file. Own M4 payload
 * (src/wav4.ld, 0x0809C800); clip_m4.c starts it, PcmThread makes it (sd_m4.c).
 *
 * Stock FatFs on the M4 (f_open 0x0811a190, f_read 0x0811a4ac, f_write
 * 0x0811a64c, f_lseek 0x0811a9dc with a 64-bit offset, f_close 0x0811a86e).
 * FatFs has no lock and stock's PcmThread uses the card: everything here that
 * touches files runs on that thread too, through sd_m4.c (step 78; before, on
 * the screen thread, it brought the box down). Take file names are
 * relative to the project folder (".\01-DRUMS-00003.wav"); a bounce is
 * named by the first file in it up to its second dash, then -BNC<n>
 * (".\01-DRUMS-BNC1.wav"), the first n not on the card.
 *
 * The new file has the stock recorder's 512-byte header (0x0810c7d4): RIFF,
 * WAVE, fmt (PCM, 24 bit), JUNK to 504, data at 512. Ticks (960 a beat)
 * become sample frames at the project tempo as playback does:
 * rate / (bpm * 16). */
#include <stdint.h>
#include "wav_mix.h"
#define F_OPEN  ((int (*)(void *,const char *,unsigned))0x0811a191u)
#define F_READ  ((int (*)(void *,void *,unsigned,unsigned *))0x0811a4adu)
#define F_WRITE ((int (*)(void *,const void *,unsigned,unsigned *))0x0811a64du)
#define F_LSEEK ((int (*)(void *,uint64_t))0x0811a9ddu)
#define F_CLOSE ((int (*)(void *))0x0811a86fu)
#define FA_READ 0x01u
#define FA_NEW  0x06u                  /* FA_WRITE | FA_CREATE_NEW */
#define NAME_MAX  128u
#define PROJ_NAME ((void (*)(void *,char *))0x08122459u)            /* the loaded project's name */
#define PROJ_DIR  ((char *(*)(char *,void *,const char *))0x0811f0e1u) /* "Projects\\<name>", as stock opens it */
/* Where a file the takes call ".\\01-1-00003.wav" is on the card: stock
 * opens files from the card's root, "Projects\\<project>\\01-1-00003.wav"
 * (the relative name failed on the box, step 49: "No file"). out: 256. */
static const char *card_path(char *out,const char *name) {
    char proj[256];
    proj[0]=0;
    PROJ_NAME((void *)0x300173d0u,proj);
    PROJ_DIR(out,0,proj);
    unsigned k=0;
    while(out[k] && k<200u)k++;
    if(k && out[k-1]!='\\')out[k++]='\\';
    if(name[0]=='.' && (name[1]=='\\' || name[1]=='/'))name+=2;
    while(*name=='\\' || *name=='/')name++;
    while(*name && k<255u)out[k++]=*name++;
    out[k]=0;
    return out;
}
static uint32_t u32le(const uint8_t *p) {return p[0]|p[1]<<8|p[2]<<16|(uint32_t)p[3]<<24;}
static void put32(uint8_t *p,uint32_t v) {p[0]=(uint8_t)v;p[1]=(uint8_t)(v>>8);p[2]=(uint8_t)(v>>16);p[3]=(uint8_t)(v>>24);}
static int tag(const uint8_t *p,const char *t) {return p[0]==t[0] && p[1]==t[1] && p[2]==t[2] && p[3]==t[3];}
/* ticks * rate / div without a 64-bit division (r * rate < 2^32 for
 * rates up to 192 kHz at 250 bpm) */
static uint64_t frames(uint32_t ticks,uint32_t rate,uint32_t div) {
    return (uint64_t)(ticks/div)*rate+(ticks%div)*rate/div;
}
static void put4(uint8_t *p,const char *t) {for(unsigned n=0;n<4u;n++)p[n]=(uint8_t)t[n];}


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

/* ---- Bounce ----
 * Each block: silence, then every lap of every piece that sounds in it is
 * read and added with its track's gain. A lap fades in over 256 frames and
 * on past its end over 256, as the player crossfades where it changes from
 * one to the next. Reads start on a sector of the file, so the card writes
 * to the start of the buffer. Louder than full scale: the file is written
 * once more, turned down to fit (level says how much). */
#define FADE 256
/* File -> Add: how long the file at name plays, in ticks at bpm; 0: not a
 * WAV file it can read. work: MIX_FIL + 768 bytes. */
int32_t wav_ticks(const char *name,int32_t bpm,uint8_t *work) {
    struct wav_src w;
    uint8_t *f=work;
    for(unsigned n=0;n<MIX_FIL;n++)f[n]=0;
    if(bpm<=0 || F_OPEN(f,card_path((char *)work+MIX_FIL+512u,name),FA_READ))return 0;
    int ok=wav_head(f,work+MIX_FIL,&w);
    F_CLOSE(f);
    if(!ok)return 0;
    uint32_t n=w.size/w.block,k=(uint32_t)bpm*16u;  /* 16 * bpm ticks a second */
    uint32_t t=(n/w.rate)*k+(n%w.rate)*k/w.rate;
    return t>0x3f000000u ? 0 : (int32_t)t;
}
float mix_gain(int32_t level) {
    if(level<=-60000)return 0.f;
    float x=(float)level*.000166096405f;          /* 10^(dB/20) = 2^x */
    int n=(int)x;
    if((float)n>x)n--;
    x=(x-(float)n)*.69314718f;
    union {uint32_t u;float f;} e;
    e.u=(uint32_t)(n+127)<<23;
    return e.f*(1.f+x*(1.f+x*(.5f+x*(.16666667f+x*(.041666667f+x*(.0083333333f+x*.0013888889f))))));
}
static int mix_open(struct wav_mix *m,unsigned t,unsigned name) {
    struct mix_track *k=&m->track[t];
    if(k->open==name+1u)return 1;
    uint8_t *f=m->in[t];
    if(k->open)F_CLOSE(f);
    k->open=0;
    for(unsigned n=0;n<MIX_FIL;n++)f[n]=0;
    m->err=MIX_ERR_OPEN;
    if(F_OPEN(f,card_path(m->path,m->names[name]),FA_READ))return 0;
    k->open=(uint16_t)(name+1u);
    struct wav_src w;
    m->err=MIX_ERR_WAV;
    if(!wav_head(f,(uint8_t *)m->raw,&w))return 0;
    k->data=w.data;k->size=w.size;k->block=w.block;
    k->chans=(uint16_t)(w.fmt[2]|w.fmt[3]<<8);k->bits=(uint16_t)(w.fmt[14]|w.fmt[15]<<8);k->real=w.fmt[0]==3u;
    if(!m->rate)m->rate=w.rate;
    int ok=w.rate==m->rate && (k->chans==1u || k->chans==2u) && k->block==(uint32_t)k->chans*k->bits/8u &&
        (k->real ? k->bits==32u : w.fmt[0]==1u && (k->bits==16u || k->bits==24u || k->bits==32u));
    m->err=ok ? MIX_ERR_NONE : MIX_ERR_FORMAT;
    return ok;
}
static float sample(const uint8_t *p,const struct mix_track *k) {
    if(k->real){union {uint32_t u;float f;} e;e.u=u32le(p);return e.f;}
    if(k->bits==16u)return (float)(int16_t)(p[0]|p[1]<<8)*(1.f/32768.f);
    if(k->bits==24u)return (float)(int32_t)((uint32_t)p[0]<<8|(uint32_t)p[1]<<16|(uint32_t)p[2]<<24)*(1.f/2147483648.f);
    return (float)(int32_t)u32le(p)*(1.f/2147483648.f);
}
/* The lap a..b (frames of the output) of track t, which starts at frame src
 * of its file, into the block at m->pos. */
/* Step 65: the clip fades of a piece, in frames: gain rises over fi from
 * li before the piece's start p0, and falls over fo to lo after its end p1
 * (as fade_m7.c plays them: straight lines, over all its laps). */
struct mix_fade {uint32_t p0,p1,fi,fo,li,lo;};
static float mix_fade_gain(const struct mix_fade *c,uint32_t i) {
    float g=1.f;
    if(c->fi){float v=((float)c->li+(float)i-(float)c->p0)/(float)c->fi;g=v<0.f ? 0.f : v<1.f ? v : 1.f;}
    if(c->fo){float v=((float)c->lo+(float)c->p1-(float)i)/(float)c->fo;g*=v<0.f ? 0.f : v<1.f ? v : 1.f;}
    return g;
}
static int mix_lap(struct wav_mix *m,unsigned t,uint32_t a,uint32_t b,uint32_t src,uint32_t count,const struct mix_fade *c) {
    const struct mix_track *k=&m->track[t];
    uint32_t from=a>m->pos ? a : m->pos,to=b+FADE<m->pos+count ? b+FADE : m->pos+count;
    uint64_t have=k->size/k->block,at=(uint64_t)src+(from-a);
    if(from>=to || at>=have)return 1;
    if(to-from>have-at)to=from+(uint32_t)(have-at);
    uint64_t byte=k->data+at*k->block;
    unsigned skip=(unsigned)byte&511u,n=(to-from)*k->block,got=0;
    uint8_t *f=m->in[t];
    if(F_LSEEK(f,byte-skip) || F_READ(f,m->raw,skip+n,&got) || got!=skip+n){m->err=MIX_ERR_READ;return 0;}
    const uint8_t *p=(const uint8_t *)m->raw+skip;
    for(uint32_t i=from;i<to;i++,p+=k->block) {
        float g=1.f;
        if(i-a<FADE)g=(float)(i-a)*(1.f/FADE);
        if(i>=b)g*=(float)(b+FADE-i)*(1.f/FADE);
        if(c->fi || c->fo)g*=mix_fade_gain(c,i);
        float l=sample(p,k)*g,r=k->chans==2u ? sample(p+k->bits/8u,k)*g : l;
        float *o=&m->mix[(i-m->pos)*m->chans];
        if(m->chans==1u)o[0]+=l*k->left;
        else {o[0]+=l*k->left;o[1]+=r*k->right;}
    }
    return 1;
}
static int mix_begin(struct wav_mix *m) {
    unsigned first=CLIP_BOARD;
    m->chans=m->stereo ? 2u : 1u;
    for(unsigned t=0;t<CLIP_TRACKS;t++) {           /* every file must fit before anything is written */
        const struct mix_track *k=&m->track[t];
        for(unsigned i=0;i<k->count;i++) {
            if(first==CLIP_BOARD)first=k->first;
            if(!mix_open(m,t,m->piece[k->first+i].name))return 0;
            if(k->chans==2u)m->chans=2u;
        }
    }
    m->err=MIX_ERR_LONG;
    if(first==CLIP_BOARD || m->total<=0 || m->bpm<=0)return 0;
    uint64_t frames_=frames((uint32_t)m->total,m->rate,(uint32_t)m->bpm*16u);
    if(!frames_ || frames_*m->chans*3u>0xfffff000u)return 0;
    m->err=MIX_ERR_WRITE;
    m->frames=(uint32_t)frames_;
    const char *src=m->names[m->piece[first].name];
    unsigned k=0;
    while(src[k] && k<NAME_MAX-12u)k++;
    unsigned dot=k,dash=0,base=0;
    while(dot && src[dot-1]!='.' && src[dot-1]!='\\' && src[dot-1]!='/')dot--;
    if(dot && src[dot-1]=='.')k=dot-1u;
    for(unsigned n=0;n<k;n++)if(src[n]=='\\' || src[n]=='/')base=n+1u;
    for(unsigned n=base;n<k;n++)if(src[n]=='-' && ++dash==2u){k=n;break;}   /* track-name */
    for(unsigned n=0;n<k;n++)m->name[n]=src[n];
    for(unsigned n=1;n<100u;n++) {
        char *p=m->name+k;
        *p++='-';*p++='B';*p++='N';*p++='C';
        if(n>=10u)*p++=(char)('0'+n/10u);
        *p++=(char)('0'+n%10u);
        *p++='.';*p++='w';*p++='a';*p++='v';*p=0;
        for(unsigned i=0;i<MIX_FIL;i++)m->out[i]=0;
        card_path(m->path,m->name);
        if(!F_OPEN(m->out,m->path,FA_READ)){F_CLOSE(m->out);continue;}   /* taken */
        if(F_OPEN(m->out,m->path,FA_NEW))return 0;
        m->state=2;                                 /* open */
        uint8_t *h=m->pcm;
        uint32_t size=m->frames*m->chans*3u;
        unsigned put=0;
        for(unsigned i=0;i<512u;i++)h[i]=0;
        put4(h,"RIFF");put4(h+8,"WAVE");put4(h+12,"fmt ");put4(h+36,"JUNK");put4(h+504,"data");
        put32(h+4,504u+size);put32(h+16,16u);h[20]=1;h[22]=(uint8_t)m->chans;
        put32(h+24,m->rate);put32(h+28,m->rate*m->chans*3u);h[32]=(uint8_t)(m->chans*3u);h[34]=24;
        put32(h+40,460u);put32(h+508,size);
        return !F_WRITE(m->out,h,512u,&put) && put==512u;
    }
    return 0;
}
static void mix_rewind(struct wav_mix *m) {
    m->pos=0;
    for(unsigned t=0;t<CLIP_TRACKS;t++){m->track[t].at=0;m->track[t].lap=0;}
}
static int mix_block(struct wav_mix *m) {
    uint32_t count=m->frames-m->pos<MIX_FRAMES ? m->frames-m->pos : MIX_FRAMES,div=(uint32_t)m->bpm*16u;
    for(unsigned i=0;i<count*m->chans;i++)m->mix[i]=0.f;
    for(unsigned t=0;t<CLIP_TRACKS;t++) {
        struct mix_track *k=&m->track[t];
        unsigned at=k->at;
        int32_t lap=k->lap;
        while(at<k->count) {
            const struct clip_piece *x=&m->piece[k->first+at];
            const struct mix_fade c={(uint32_t)frames((uint32_t)x->at,m->rate,div),(uint32_t)frames((uint32_t)(x->at+x->len),m->rate,div),
                (uint32_t)frames((uint32_t)FADE_IN(x->fade),m->rate,div),(uint32_t)frames((uint32_t)FADE_OUT(x->fade),m->rate,div),
                (uint32_t)frames((uint32_t)FADE_IN(x->lead),m->rate,div),(uint32_t)frames((uint32_t)FADE_OUT(x->lead),m->rate,div)};
            int32_t in=lap ? 0 : x->phase,len=x->loop>0 ? x->loop-in : x->len,e=lap+len<x->len ? lap+len : x->len;
            uint32_t a=(uint32_t)frames((uint32_t)(x->at+lap),m->rate,div),b=(uint32_t)frames((uint32_t)(x->at+e),m->rate,div);
            if(a>=m->pos+count)break;
            if(b+FADE>m->pos && (!mix_open(m,t,x->name) || !mix_lap(m,t,a,b,(uint32_t)frames((uint32_t)(x->ofs+in),m->rate,div),count,&c)))return 0;
            int over=b+FADE<=m->pos+count && at==k->at && lap==k->lap;
            lap=e;
            if(lap>=x->len){lap=0;at++;}
            if(over){k->at=(uint16_t)at;k->lap=lap;}    /* not heard any more: the next block starts after it */
        }
    }
    uint8_t *p=m->pcm;
    for(unsigned i=0;i<count*m->chans;i++) {
        float v=m->mix[i],w=v<0.f ? -v : v;
        if(w>m->peak)m->peak=w;
        v*=m->scale*8388608.f;
        int32_t q=v>=8388607.f ? 8388607 : v<=-8388608.f ? -8388608 : (int32_t)(v<0.f ? v-.5f : v+.5f);
        *p++=(uint8_t)q;*p++=(uint8_t)(q>>8);*p++=(uint8_t)(q>>16);
    }
    unsigned put=0,n=count*m->chans*3u;
    if(F_WRITE(m->out,m->pcm,n,&put) || put!=n)return 0;
    m->pos+=count;
    return 1;
}
void mix_stop(struct wav_mix *m) {
    for(unsigned t=0;t<CLIP_TRACKS;t++)if(m->track[t].open){F_CLOSE(m->in[t]);m->track[t].open=0;}
    if(m->state>=2u)F_CLOSE(m->out);
    m->state=0;
}
/* What a failed bounce says. */
const char *mix_why(const struct wav_mix *m) {
    static const char *const w[]={"Failed","No file","Not WAV","Format","Read err","Too long","Card err"};
    return w[m->err<sizeof w/sizeof *w ? m->err : 0u];
}
/* ---- Reverse (File menu, step 56) ----
 * The file of piece[0] backwards into <its name>-REV<n>.wav, the first n
 * not on the card, in its own format (bits, channels, rate; the stock
 * 512-byte header). A block at a time from the end: read from a sector
 * start, the frames turned round, written. */
static int rev_begin(struct wav_mix *m) {
    m->chans=1u;
    if(!mix_open(m,0,m->piece[0].name))return 0;
    const struct mix_track *k=&m->track[0];
    m->err=MIX_ERR_WRITE;
    m->frames=k->size/k->block;
    if(!m->frames)return 0;
    const char *src=m->names[m->piece[0].name];
    unsigned n=0;
    while(src[n] && n<NAME_MAX-12u)n++;
    unsigned dot=n;
    while(dot && src[dot-1]!='.' && src[dot-1]!='\\' && src[dot-1]!='/')dot--;
    if(dot && src[dot-1]=='.')n=dot-1u;
    for(unsigned i=0;i<n;i++)m->name[i]=src[i];
    for(unsigned v=1;v<100u;v++) {
        char *p=m->name+n;
        *p++='-';*p++='R';*p++='E';*p++='V';
        if(v>=10u)*p++=(char)('0'+v/10u);
        *p++=(char)('0'+v%10u);
        *p++='.';*p++='w';*p++='a';*p++='v';*p=0;
        for(unsigned i=0;i<MIX_FIL;i++)m->out[i]=0;
        card_path(m->path,m->name);
        if(!F_OPEN(m->out,m->path,FA_READ)){F_CLOSE(m->out);continue;}   /* taken */
        if(F_OPEN(m->out,m->path,FA_NEW))return 0;
        m->state=2;
        uint8_t *h=m->pcm;
        uint32_t size=m->frames*k->block;
        unsigned put=0;
        for(unsigned i=0;i<512u;i++)h[i]=0;
        put4(h,"RIFF");put4(h+8,"WAVE");put4(h+12,"fmt ");put4(h+36,"JUNK");put4(h+504,"data");
        put32(h+4,504u+size);put32(h+16,16u);h[20]=k->real ? 3 : 1;h[22]=(uint8_t)k->chans;
        put32(h+24,m->rate);put32(h+28,m->rate*k->block);h[32]=(uint8_t)k->block;h[34]=(uint8_t)k->bits;
        put32(h+40,460u);put32(h+508,size);
        return !F_WRITE(m->out,h,512u,&put) && put==512u;
    }
    return 0;
}
static int rev_step(struct wav_mix *m) {
    const struct mix_track *k=&m->track[0];
    if(m->state==1u) {
        m->pass=0;m->rate=0;m->err=0;m->pos=0;m->level=0;
        if(rev_begin(m))return 1;
    } else if(m->pos<m->frames) {
        uint32_t count=m->frames-m->pos<MIX_FRAMES ? m->frames-m->pos : MIX_FRAMES,b=k->block;
        uint64_t byte=k->data+(uint64_t)(m->frames-m->pos-count)*b;
        unsigned skip=(unsigned)byte&511u,n=count*b,got=0,put=0;
        uint8_t *f=m->in[0],*out=(uint8_t *)m->mix;       /* the float buffer: room for 2048 frames of 8 bytes */
        m->err=MIX_ERR_READ;
        if(!F_LSEEK(f,byte-skip) && !F_READ(f,m->raw,skip+n,&got) && got==skip+n) {
            const uint8_t *p=(const uint8_t *)m->raw+skip+n;
            for(uint32_t i=0;i<count;i++) {
                p-=b;
                for(uint32_t j=0;j<b;j++)out[i*b+j]=p[j];
            }
            m->err=MIX_ERR_WRITE;
            if(!F_WRITE(m->out,out,n,&put) && put==n){m->pos+=count;m->err=0;return 1;}
        }
    } else {
        int bad=F_CLOSE(m->out);
        m->err=bad ? MIX_ERR_WRITE : 0u;
        m->state=1;
        mix_stop(m);
        return bad ? -1 : 0;
    }
    mix_stop(m);
    return -1;
}
int mix_step(struct wav_mix *m) {
    if(m->reverse)return rev_step(m);
    if(m->state==1u) {
        m->pass=0;m->rate=0;m->peak=0.f;m->scale=1.f;m->level=0;m->err=0;
        mix_rewind(m);
        if(mix_begin(m))return 1;
    } else if(m->pos<m->frames) {
        m->err=0;
        if(mix_block(m))return 1;
        if(!m->err)m->err=MIX_ERR_WRITE;
    } else if(!m->pass && m->peak>1.f) {
        while(mix_gain(m->level)<m->peak && m->level<60000)m->level+=100;
        m->scale=1.f/mix_gain(m->level);
        m->pass=1;
        mix_rewind(m);
        if(!F_LSEEK(m->out,512u))return 1;
        m->err=MIX_ERR_WRITE;
    } else {
        int bad=F_CLOSE(m->out);
        m->err=bad ? MIX_ERR_WRITE : 0u;
        m->state=1;                                 /* the output is closed */
        mix_stop(m);
        return bad ? -1 : 0;
    }
    mix_stop(m);
    return -1;
}
