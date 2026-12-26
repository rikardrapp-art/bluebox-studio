/* The four LFOs, the audio part (LFO.md). Once per block in the graph's first
 * node, after the automation's events.
 *
 * On a Level the wave is a gain after the fader (rb_fader, rec_bypass_m7.c),
 * from the fader's level and down by up to Depth: Main and the post-fader
 * sends follow, a take does not, and a track is never louder than its fader.
 * Another parameter gets the knob's value plus the wave, up to half its range
 * each way at Depth 100 %, sent as stock sends a knob's (as auto_events does).
 * The middle is the knob's value, or the automation's while that plays.
 *
 * With the song (period): the cycle is the song's position, so a passage sounds the same
 * every time; stopped, it runs on at the last tempo. Free: by itself. With RETRIG
 * both begin from the top at Play: with the song, the cycle is counted from
 * where Play was pressed (step 132), so every turn of a loop is the same. */
#include "auto_m7.h"
#include "lfo_m7.h"
#define SCB_DCIMVAC (*(volatile uint32_t *)0xe000ef5cu)
#define SCB_DCCMVAC (*(volatile uint32_t *)0xe000ef68u)
#define QUEUE ((void *(*)(void *,unsigned))0x080532d5u)
#define POST ((void (*)(void *,const void *))0x0804e1e9u)
#define FRAMES ((unsigned (*)(void *))0x0804cd41u)
#define BUS_AT ((void *(*)(void *,unsigned))0x0805331du)
#define LFO_SLEW 240.f      /* samples for the whole range: 5 ms, no clicks */
#define LFO_SNAP 24.f       /* ticks off the song: a jump, not jitter */
#define LFO_TPS 0.04f       /* 120 BPM until the song has told */
#define LFO_REBASE 3840
static inline void fresh(const volatile void *p) {
    SCB_DCIMVAC=(uint32_t)p&~31u;
    __asm volatile("dsb":::"memory");
}
static const uint8_t *transport(void *ctx) {
    uint32_t t=*(uint32_t *)ctx;
    return (t>=0x20000000u && t<0x2001ffc0u) || (t>=0x24000000u && t<0x2407ffc0u) || (t>=0x30000000u && t<0x30047fc0u) ||
           (t>=0x38000000u && t<0x3800ffc0u) || (t>=0xc0000000u && t<0xc3ffffc0u) ? (const uint8_t *)t : 0;
}
static struct lfo_box *box_of(const struct auto_box *b) {
    if(!b)return 0;
    fresh(&b->lfo);
    uint32_t p=*(const volatile uint32_t *)&b->lfo;
    if(p<0xc0000000u || p>=0xc4000000u-sizeof(struct lfo_box) || p&31u)return 0;
    struct lfo_box *l=(struct lfo_box *)p;
    fresh(&l->magic);
    return l->magic==LFO_MAGIC ? l : 0;
}
/* The position comes in whole ticks: acc runs on at the measured tempo and is
 * pulled gently to it. 1: the song started here. */
static int follow(struct lfo *f,const uint8_t *tr,unsigned n) {
    int start=0;
    if(!(f->tps>0.f))f->tps=LFO_TPS;
    f->acc+=f->tps*(float)n;
    if(tr && tr[0x38]) {
        int32_t pos=*(const int32_t *)(tr+0x30);
        f->samples+=n;
        float err=(float)(pos-f->at)-f->acc;
        start=!f->playing;
        if(start || err>LFO_SNAP || err<-LFO_SNAP) {   /* start, loop or jump */
            f->at=pos;f->acc=0.f;f->playing=1;
            if(start)f->from=pos>0 ? (uint32_t)pos&0x3fffffffu : 0u;
            f->ref=(uint32_t)pos;f->samples=0;
        } else {
            f->acc+=f->samples<512u ? err : .05f*err;
            if(f->samples>=512u) {
                float m=(float)((uint32_t)pos-f->ref)/(float)f->samples;
                if(m>.005f && m<.2f)f->tps=m;
                if(f->samples>=24000u){f->ref=(uint32_t)pos;f->samples=0;}
            }
        }
    } else f->playing=0;
    if(f->acc>=(float)LFO_REBASE){f->acc-=(float)LFO_REBASE;f->at+=LFO_REBASE;}
    if(!(f->acc>-1000.f && f->acc<2.f*LFO_REBASE))f->acc=0.f;
    if(f->at<0 || f->at>0x3fffffff)f->at=0;
    return start;
}
static void read_line(const struct lfo_line *l,struct lfo_line *to) {
    fresh(l);
    const volatile uint32_t *p=(const volatile uint32_t *)l;
    uint32_t w[8];
    for(unsigned i=0;i<8u;i++)w[i]=p[i];
    const struct lfo_line *r=(const struct lfo_line *)w;
    if(r->seq&1u || r->seq!=r->seq2 || r->track>=AUTO_TRACKS || r->shape>=LFO_SHAPES)return;   /* being written: the last one */
    for(unsigned i=0;i<8u;i++)((uint32_t *)to)[i]=w[i];
}
/* The automation's value for the parameter, while it plays it. */
static int32_t middle(const struct auto_m7 *a,const struct lfo_own *o) {
    if(o->id!=o->in.id || o->track!=o->in.track)return o->base;       /* on its way to another one */
    for(unsigned l=o->track;l<AUTO_MORE;l+=AUTO_TRACKS) {
        const struct auto_seg *s=&a->box->play[l];
        if(s->set && s->id==o->id)return s->sent;
    }
    return o->in.base;
}
static void send(void *ctx,struct lfo_own *o,int32_t v) {
    uint32_t ev[6]={0x39u,0,o->track,o->id,(uint32_t)v,0};
    POST(QUEUE(ctx,12),ev);POST(QUEUE(ctx,o->track),ev);
    o->sent=v;o->age=0;
}
void lfo_run(void *ctx,struct lfo *f,struct auto_m7 *a) {
    struct lfo_box *b=box_of(a->box);
    if(!b){f->mask=0;return;}
    if(!f->laid) {                              /* once: drop what the cache has there, then clear */
        for(uint8_t *p=(uint8_t *)b->own;p<(uint8_t *)&b->magic;p+=32)fresh(p);
        for(unsigned i=0;i<sizeof b->own/4u;i++)((uint32_t *)b->own)[i]=0;
        f->laid=1;
    }
    unsigned n=FRAMES(BUS_AT(ctx,0));
    if(!n)return;
    int start=follow(f,transport(ctx),n);
    float d=(float)n*(1.f/LFO_SLEW);
    unsigned turn=f->turn++,levels=0,mask=0;
    for(unsigned i=0;i<LFO_COUNT;i++) {
        struct lfo_own *o=&b->own[i];
        const struct lfo_line *l=&o->in;
        read_line(&b->line[i],&o->in);
        int on=(l->flags&LFO_ON) && l->id;
        if(!on && !o->live)continue;
        if(!o->live) {                          /* begins at the knob's value */
            o->live=1;o->x=0.f;o->id=l->id;o->track=l->track;o->base=o->sent=l->base;o->min=l->min;o->max=l->max;o->age=0;o->ph=0.f;o->cycle=0;
        }
        /* where in the cycle */
        float p;
        uint32_t c;
        if(l->period>0) {
            int32_t at=f->at-(l->flags&LFO_RETRIG ? (int32_t)f->from : 0),q=at/l->period;
            float r=(float)(at-q*l->period)+f->acc,t=(float)l->period;
            for(unsigned k=0;k<70u && r>=t;k++){r-=t;q++;}
            if(r<0.f){r+=t;q--;}
            p=r/t;c=(uint32_t)q;o->ph=p;o->cycle=c;
        } else {
            if(start && l->flags&LFO_RETRIG){o->ph=0.f;o->cycle=0;}
            else o->ph+=l->inc*(float)n;
            if(o->ph>=1.f){o->ph-=1.f;o->cycle++;}
            if(!(o->ph>=0.f && o->ph<1.f))o->ph=0.f;
            p=o->ph;c=o->cycle;
        }
        p+=(float)l->phase*.001f;
        if(p>=1.f){p-=1.f;c++;}
        /* how far from the knob, no faster than 5 ms for all of it */
        int same=o->id==l->id && o->track==l->track,level=o->id==AUTO_LEVEL;
        float to=0.f,w=lfo_wave(l->shape,p,c),depth=(float)l->depth*.001f,was=o->x,by=level ? d : 2.f*d;
        if(on && same)to=level ? depth*(w-1.f) : depth*(2.f*w-1.f);
        o->x=to>was+by ? was+by : to<was-by ? was-by : to;
        if(level) {
            f->track[levels]=o->track;f->g0[levels]=1.f+was;f->g1[levels]=1.f+o->x;levels++;
            mask|=1u<<o->track;
        }
        if(same) {
            int32_t m=middle(a,o);
            if(m!=o->base){o->base=m;o->live=2;}
        }
    }
    f->n=(uint8_t)levels;f->mask=(uint16_t)mask;
    for(unsigned i=0;i<LFO_COUNT;i++) {
        struct lfo_own *o=&b->own[i];
        const struct lfo_line *l=&o->in;
        if(!o->live)continue;
        int on=(l->flags&LFO_ON) && l->id,same=o->id==l->id && o->track==l->track;
        int done=o->x==0.f && !(on && same);    /* Off, or another parameter: back at the knob's value first */
        unsigned other=0;
        if(o->id!=AUTO_LEVEL) {
            float x=0.f;
            for(unsigned k=0;k<LFO_COUNT;k++) {  /* two on one parameter add up; the first sends */
                const struct lfo_own *q=&b->own[k];
                if(!q->live || q->id!=o->id || q->track!=o->track)continue;
                x+=q->x;
                if(k<i)other=1;
            }
            if(!other || done) {
                float v=(float)o->base+x*.5f*(float)(o->max-o->min);
                int32_t s=v<(float)o->min ? o->min : v>(float)o->max ? o->max : (int32_t)(v+(v<0.f ? -.5f : .5f));
                /* a new middle: a knob or the automation has just sent its own value, ours after it;
                 * pan and sends every block, the EQ and the insert every fourth; now and then again, for a knob's own event */
                int mixer=o->id<0x100u || o->id-0x15du<3u;
                o->age++;
                if(o->live==2u || (s!=o->sent && (mixer || ((turn+i)&3u)==0u)) || o->age>=64u || (done && !other))send(ctx,o,s);
            }
        }
        o->live=!done;
    }
    if(!(turn&31u)) {                           /* where they are, for the page */
        for(unsigned i=0;i<LFO_COUNT;i++){b->shown[i]=b->own[i].ph;((uint32_t *)b->shown)[4u+i]=b->own[i].cycle;}
        __asm volatile("dsb":::"memory");
        SCB_DCCMVAC=(uint32_t)b->shown;
        __asm volatile("dsb":::"memory");
    }
}
