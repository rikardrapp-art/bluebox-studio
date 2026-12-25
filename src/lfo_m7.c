/* Track volume LFO, the audio part (LFO.md). The gain falls from the fader's
 * level (1) by up to Depth, so the LFO never makes a track louder than its
 * fader. While the transport runs the cycle follows the song position (bar 1
 * starts a cycle, and a passage sounds the same every time); stopped, it runs
 * on at the last tempo. Applied by rb_fader (rec_bypass_m7.c) after the
 * strip's level: Main and the post-fader sends follow, a take does not. */
#include "lfo_m7.h"
#include "duck_m7.h"
static const uint16_t lfo_ticks[LFO_RATES]={240,480,960,1920,3840,7680,15360,30720};   /* 1/16 .. 8 bars, 960 per quarter */
#define LFO_SLEW 240.f      /* samples for the whole range: 5 ms, no clicks */
#define LFO_SNAP 24.f       /* ticks off the song: a jump, not jitter */
#define LFO_TPS 0.04f       /* 120 BPM until the song has told */
void lfo_event(unsigned id,int32_t value) {
    struct lfo *f=lfo_state();
    if(!f)return;
    unsigned v=value<0 ? 0u : (unsigned)value;
    if(id==LFO_TRACK)f->want=v<13u ? (uint8_t)v : 0;
    else if(id==LFO_DEPTH)f->depth=v>1000u ? 1000 : (int32_t)v;
    else if(id==LFO_RATE){f->rate=v<LFO_RATES ? (uint8_t)v : LFO_RATE_DEFAULT;f->playing=0;}
    else if(id==LFO_SHAPE)f->shape=v<LFO_SHAPES ? (uint8_t)v : LFO_SINE;
}
/* 1 at the top of the cycle, 0 at the bottom. p: 0..1. */
static float lfo_wave(unsigned shape,float p,uint32_t cycle) {
    if(shape==LFO_FALL)return 1.f-p;
    if(shape==LFO_RISE)return p;
    if(shape==LFO_SQUARE)return p<.5f ? 1.f : 0.f;
    if(shape==LFO_RANDOM) {        /* a level per cycle, the same each time the song passes */
        uint32_t h=(cycle+1u)*2654435761u;
        h^=h>>15;h*=2246822519u;h^=h>>13;
        return (float)(h&0xffffu)*(1.f/65535.f);
    }
    float t=p<.5f ? 1.f-2.f*p : 2.f*p-1.f;     /* triangle, 1 at the start */
    if(shape==LFO_TRI)return t;
    float x=2.f*t-1.f,a=x<0.f ? -x : x;        /* cosine: sin(pi/2*x), within 0.0002 */
    float s=x*(1.5706268f-a*a*(.6432292f-a*a*.0727102f));
    return .5f+.5f*s;
}
static uint8_t *lfo_transport(void *ctx) {
    uint32_t t=*(uint32_t *)ctx;
    return (t>=0x20000000u && t<0x2001ffc0u) || (t>=0x24000000u && t<0x2407ffc0u) || (t>=0x30000000u && t<0x30047fc0u) ||
           (t>=0x38000000u && t<0x3800ffc0u) || (t>=0xc0000000u && t<0xc3ffffc0u) ? (uint8_t *)t : 0;
}
void lfo_block(void *ctx) {
    struct lfo *f=lfo_state();
    if(!f || !(f->want | f->cur))return;
    unsigned n=((unsigned (*)(void *))0x0804cd41u)(((void *(*)(void *,unsigned))0x0805331du)(ctx,0));
    if(!n)return;
    if(!f->cur){f->cur=f->want;f->g1=1.f;f->playing=0;}
    if(!(f->tps>0.f))f->tps=LFO_TPS;
    float period=(float)lfo_ticks[f->rate],step=f->tps*(float)n;
    uint8_t *tr=lfo_transport(ctx);
    if(tr && tr[0x38]) {
        int32_t pos=*(const int32_t *)(tr+0x30),t=(int32_t)lfo_ticks[f->rate],c=pos/t,r=pos%t;
        if(r<0){r+=t;c--;}
        /* The position comes in whole ticks: the cycle runs on at the
         * measured tempo and is pulled gently to it. */
        f->samples+=n;
        uint32_t went=(uint32_t)pos-f->ref;
        float err=0.f;
        if(f->playing) {
            f->acc+=step;
            if(f->acc>=period)f->acc-=period;
            err=(float)r-f->acc;
            if(err>.5f*period)err-=period;
            if(err<-.5f*period)err+=period;
        }
        if(!f->playing || err>LFO_SNAP || err<-LFO_SNAP) {   /* start, loop or jump */
            f->acc=(float)r;f->playing=1;f->ref=(uint32_t)pos;f->samples=0;
        } else {
            f->acc+=f->samples<512u ? err : .05f*err;
            if(f->acc<0.f)f->acc+=period;
            if(f->acc>=period)f->acc-=period;
            if(f->samples>=512u) {
                float m=(float)went/(float)f->samples;
                if(m>.005f && m<.2f)f->tps=m;
                if(f->samples>=24000u){f->ref=(uint32_t)pos;f->samples=0;}
            }
        }
        /* The cycle's number near its seam, from the pulled phase. */
        if((float)r-f->acc>.5f*period)c++;
        else if(f->acc-(float)r>.5f*period)c--;
        f->cycle=(uint32_t)c;
    } else {
        f->playing=0;f->acc+=step;
        if(f->acc>=period){f->acc-=period;f->cycle++;}
        if(!(f->acc>=0.f && f->acc<period))f->acc=0.f;
    }
    float to=1.f;
    if(f->cur==f->want)to-=(float)f->depth*(1.f/1000.f)*(1.f-lfo_wave(f->shape,f->acc/period,f->cycle));
    float d=(float)n*(1.f/LFO_SLEW);
    f->g0=f->g1;
    f->g1=to>f->g0+d ? f->g0+d : to<f->g0-d ? f->g0-d : to;
    /* Another track, or Off: back at the fader's level first. */
    if(f->cur!=f->want && f->g0==1.f && f->g1==1.f)f->cur=f->want;
}
