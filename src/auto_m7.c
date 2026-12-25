/* Automation playback (AUTOMATION.md), audio core. Once per block, before
 * the mixer's strips: a track with points gets the value at the song's
 * position as its fader level, through the fader's own setter (0x0805211c),
 * which stock calls for the Level parameter. The strip then ramps to it in
 * at most 5 ms, as when the fader is moved by hand. Nothing is done while the
 * transport stands still, or for a track the hand has (hold). */
#include "auto_m7.h"
#define SCB_DCIMVAC (*(volatile uint32_t *)0xe000ef5cu)
#define FADER_SET ((void (*)(void *,float))0x0805211du)
#define MIXER_VT 0x0806af2cu
static inline void fresh(const volatile void *p) {
    SCB_DCIMVAC=(uint32_t)p&~31u;
    __asm volatile("dsb":::"memory");
}
static struct auto_point point(const struct auto_box *b,unsigned lane,unsigned i) {
    const volatile struct auto_point *p=&b->p[lane][i];
    fresh(p);
    struct auto_point r={p->t,p->v};
    return r;
}
/* The piece of the lane around t. 0: it was being changed. */
static int seek(const struct auto_box *b,unsigned lane,struct auto_seg *s,int32_t t,uint8_t seq) {
    fresh(&b->n[lane]);
    unsigned n=*(const volatile uint16_t *)&b->n[lane],lo=0,hi;
    if(!n || n>AUTO_MAX)return 0;
    for(hi=n;lo<hi;) {                          /* the first point after t */
        unsigned mid=(lo+hi)/2u;
        if(point(b,lane,mid).t>t)hi=mid;else lo=mid+1u;
    }
    struct auto_point p={(int32_t)0x80000000,0},q={0x7fffffff,0};
    if(lo)p=point(b,lane,lo-1u);
    if(lo<n)q=point(b,lane,lo);
    if(!lo)p.v=q.v;                             /* before the first and after the last point: its value */
    if(lo==n)q.v=p.v;
    fresh(b);
    if(((const volatile uint8_t *)b->seq)[lane]!=seq)return 0;
    s->t0=p.t;s->t1=q.t;s->v0=p.v;s->v1=q.v;s->seq=seq;s->ok=1;
    return 1;
}
static const uint8_t *transport(void *ctx) {
    uint32_t t=*(uint32_t *)ctx;
    return (t>=0x20000000u && t<0x2001ffc0u) || (t>=0x24000000u && t<0x2407ffc0u) || (t>=0x30000000u && t<0x30047fc0u) ||
           (t>=0x38000000u && t<0x3800ffc0u) || (t>=0xc0000000u && t<0xc3ffffc0u) ? (const uint8_t *)t : 0;
}
void auto_block(void *ctx,struct auto_m7 *a,uint8_t *mixer) {
    const struct auto_box *b=a->box;
    const uint8_t *tr=transport(ctx);
    if(!mixer || *(uint32_t *)mixer!=MIXER_VT)return;
    if(!tr || !tr[0x38]) {
        for(unsigned c=0;c<AUTO_TRACKS;c++)a->seg[c].set=0;
        return;
    }
    fresh(b);
    if(*(const volatile uint32_t *)&b->magic!=AUTO_MAGIC)return;
    unsigned has=*(const volatile uint16_t *)&b->has[0],hold=*(const volatile uint16_t *)&b->hold[0];
    int64_t pos=*(const int64_t *)(tr+0x30);
    int32_t t=pos<0 ? 0 : pos>0x3fffffff ? 0x3fffffff : (int32_t)pos;
    for(unsigned c=0;c<AUTO_TRACKS;c++) {
        struct auto_seg *s=&a->seg[c];
        if(!(has>>c&1u) || hold>>c&1u){s->set=0;s->ok=0;continue;}
        uint8_t seq=((const volatile uint8_t *)b->seq)[c];
        if((!s->ok || s->seq!=seq || t<s->t0 || t>=s->t1) && !(seq&1u))seek(b,c,s,t,seq);
        if(!s->ok)continue;
        int32_t v=s->v1;
        if(t<s->t1)v=s->v0==s->v1 || t<=s->t0 ? s->v0 : s->v0+(int32_t)((float)(s->v1-s->v0)*(float)(t-s->t0)/(float)(s->t1-s->t0));
        if(s->set && s->sent==v)continue;
        s->sent=v;s->set=1;
        FADER_SET(mixer+0x48u+c*0x130u,(float)v*.001f);
    }
}
