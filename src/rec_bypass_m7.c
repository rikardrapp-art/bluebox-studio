/* Rec Source Post Bypass (REC_BYPASS.md): a take holds the track's EQ,
 * built-in insert, gate, compressor, external insert and level, not its
 * pan; it plays back past all of them except level and pan, so nothing is
 * heard twice. Six hooks:
 * - rb_voice, from the track player's two direct renders of a voice into
 *   the track's bus (0x08057590, 0x0805759e: one voice playing, the usual
 *   case; the player cleared the bus first), and rb_play_hook, from its add
 *   of a rendered voice to the bus while two voices cross-fade
 *   (0x080573c0): in Post Bypass the voice goes to the track's own side
 *   bus instead, so the nodes after the player (EQ, analyser, duck, gate and
 *   compressor) do not see it;
 * - rb_mix, from the mixer node's wrapper (cue_m7.c), before the strips: the
 *   side bus is added to the track's bus, so pre-fader sends, the fader,
 *   pan, post-fader sends and the meters have it;
 * - rb_fader, from the strip's fader (0x0804f81a): while the track is armed
 *   and panned, a copy of the strip's bus after the level and before pan;
 * - rb_post_mono and rb_stereo, the strip's two Post Fader recordings
 *   (mono 0x0804fb8a through ext_post_mono, stereo 0x0804fa38): that copy.
 * The setting is the stock Rec Source (0x18b, channel 12); stock's M7 reads
 * any value but 0 as Post Fader. */
#include "shared.h"
#include "rec_bypass_m7.h"
#include "duck_m7.h"
#include "lfo_m7.h"
#include "auto_m7.h"
#define RB_FRAMES 32u   /* the audio block; a longer one plays and records as without Post Bypass */
#define RB_MAGIC 0x52425031u
struct rb_bus {uint32_t cap,n;float *l,*r;uint8_t silent,stereo,pad[2];};
struct rb_bank {
    uint32_t magic;
    uint8_t on,pad;
    uint16_t played,saved;      /* tracks with a side bus / a copy this block */
    uint16_t pad2;
    struct rb_bus side[12],save[12];
    struct rb_bus *track[12];   /* the track's bus the player rendered for this block */
    float buf[24][2][RB_FRAMES];
};
/* The link: the last word of the external insert's backup-SRAM line. */
#define RB_LINK (*(struct rb_bank *volatile *)0x3880065cu)
#define RB_CUE_MIXER (*(uint8_t *volatile *)0x3880066cu)   /* cue_state.mixer, cue_m7.c */
#define rb_frames ((unsigned (*)(struct rb_bus *))0x0804cd41u)
#define rb_clear ((void (*)(struct rb_bus *))0x0804cd35u)
#define rb_add ((void (*)(struct rb_bus *,struct rb_bus *))0x0804ce81u)
#define rb_fader_native ((void (*)(void *,struct rb_bus *,struct rb_bus *))0x08052199u)
#define rb_stereo_native ((int (*)(struct rb_bus *,float **,float **))0x0804ce19u)
#define rb_bus_at ((struct rb_bus *(*)(void *,unsigned))0x0805331du)
#define rb_render ((void (*)(uint8_t *,uint8_t *,struct rb_bus *,void *))0x08057099u)
void *block_take(unsigned bytes,unsigned spare);   /* duck_engine_m7.c, same payload */
/* Post Bypass is the largest of the small blocks: it is taken only while
 * 16 KB of the DTCM pool stay free for stock after it (the rule Freeze keeps). */
#define RB_SPARE 0x4000u

static struct rb_bank *rb_bank(void) {
    struct rb_bank *b=RB_LINK;
    if(!block_ok(b))return 0;
    return b->magic==RB_MAGIC ? b : 0;
}
void rb_allocate(void) {
    RB_LINK=0;
    struct rb_bank *b=block_take(sizeof *b,RB_SPARE);
    if(!b)return;
    b->on=0;b->played=b->saved=0;
    for(unsigned i=0;i<24u;i++) {
        struct rb_bus *s=i<12u ? &b->side[i] : &b->save[i-12u];
        s->cap=RB_FRAMES;s->l=b->buf[i][0];s->r=b->buf[i][1];
        rb_clear(s);
    }
    for(unsigned ch=0;ch<12u;ch++)b->track[ch]=0;
    b->magic=RB_MAGIC;
    RB_LINK=b;
}
void rb_mode(int32_t value) {
    struct rb_bank *b=rb_bank();
    if(!b)return;
    b->on=value==RB_POST_BYPASS;
    if(!b->on) {
        for(unsigned ch=0;ch<12u;ch++){rb_clear(&b->side[ch]);rb_clear(&b->save[ch]);b->track[ch]=0;}
        b->played=b->saved=0;
    }
}
/* The side bus of the player's track in Post Bypass, or 0. An empty side
 * bus takes the block's length as its capacity: the renderer marks a bus
 * full (0x0804ce64: n = cap), and the add to the track needs equal lengths. */
static struct rb_bus *rb_side(uint8_t *player,struct rb_bus *bus) {
    struct rb_bank *b=rb_bank();
    unsigned ch=*(const uint16_t *)(player+30),frames=rb_frames(bus);
    if(!b || !b->on || ch>=12u || !frames || frames>RB_FRAMES)return 0;
    struct rb_bus *s=&b->side[ch];
    if(s->silent){s->cap=frames;s->n=0;}
    b->played|=(uint16_t)(1u<<ch);
    b->track[ch]=bus;
    return s;
}
/* One voice: the player renders it straight into the track's bus. */
void rb_voice(uint8_t *player,uint8_t *voice,struct rb_bus *bus,void *ctx) {
    struct rb_bus *s=voice[0] ? rb_side(player,bus) : 0;
    rb_render(player,voice,s ? s : bus,ctx);
}
/* Two voices: r0 the track's bus, r1 the voice, r2 the player (r5 at the call). */
void rb_play(struct rb_bus *dst,struct rb_bus *voice,uint8_t *player) {
    struct rb_bus *s=rb_side(player,dst);
    if(s) {
        rb_add(s,voice);
        return;
    }
    rb_add(dst,voice);
}
__attribute__((naked)) void rb_play_hook(void) {
    __asm volatile("mov r2, r5\n\tb.w rb_play");
}
/* Step 92: an armed track hears its input in place of the take (stopped,
 * playing, or inside the punch while recording): after the voices the
 * player copies the input it kept over that part of the track's bus
 * (0x080575e6 left, 0x08057600 right; 0x08055c5c(src, n, dst)). In Post
 * Bypass the take is on the side bus, so the same part of it is silenced. */
static void rb_hush(float *side,const float *tl,const float *dst,unsigned cap,unsigned n) {
    if(!side || !tl || dst<tl || dst>=tl+cap)return;
    for(unsigned i=(unsigned)(dst-tl);n && i<cap;i++,n--)side[i]=0.f;
}
void rb_input_copy(const float *src,unsigned n,float *dst,uint8_t *player) {
    ((void (*)(const float *,unsigned,float *))0x08055c5du)(src,n,dst);
    struct rb_bank *b=rb_bank();
    unsigned ch=*(const uint16_t *)(player+30);
    if(!b || !b->on || ch>=12u || !(b->played>>ch&1u))return;
    struct rb_bus *s=&b->side[ch],*t=b->track[ch];
    if(!t || s->silent)return;
    unsigned cap=rb_frames(s);
    rb_hush(s->l,t->l,dst,cap,n);
    if(s->stereo)rb_hush(s->r,t->r,dst,cap,n);
}
__attribute__((naked)) void rb_input_hook(void) {   /* r4: the player */
    __asm volatile("mov r3, r4\n\tb.w rb_input_copy");
}
static float rb_peak(struct rb_bus *s) {
    float p=0.f;
    if(s->silent)return p;
    unsigned n=rb_frames(s);
    for(unsigned i=0;i<n;i++) {
        float a=s->l[i];if(a<0.f)a=-a;if(a>p)p=a;
        if(s->stereo){a=s->r[i];if(a<0.f)a=-a;if(a>p)p=a;}
    }
    return p;
}
void rb_mix(void *ctx) {
    struct auto_m7 *a=auto_state();
    if(a && a->box)auto_block(ctx,a,RB_CUE_MIXER);   /* before the strips take their level */
    struct rb_bank *b=rb_bank();
    if(!b)return;
    b->saved=0;   /* copies are for the block they were made in */
    if(!b->played)return;
    struct duck_bank *d=duck_bank();
    for(unsigned ch=0;ch<12u;ch++)if(b->played>>ch&1u) {
        struct rb_bus *s=&b->side[ch],*bus=rb_bus_at(ctx,ch);
        if(d && (d->key_mask>>ch&1u)){float p=rb_peak(s);if(p>d->peak[ch])d->peak[ch]=p;}   /* the FX duck hears the take */
        if(bus)rb_add(bus,s);
        rb_clear(s);
    }
    b->played=0;
}
/* The strip's index, from its bus (strip+0x14). */
static int rb_strip(struct rb_bus *bus) {
    uint32_t m=(uint32_t)RB_CUE_MIXER,s=(uint32_t)bus-0x14u-0x20u;
    if(!m || s<m || s>=m+12u*0x130u || (s-m)%0x130u)return -1;
    return (int)((s-m)/0x130u);
}
/* Stock's pan (0x0804f93c) on a copy: the other side turned down. */
static void rb_pan(struct rb_bus *s,float pan) {
    float *l=0,*r=0;
    if(!rb_stereo_native(s,&l,&r) || !l || !r)return;
    float gl=pan>0.f ? 1.f-pan : 1.f,gr=pan>0.f ? 1.f : 1.f+pan;
    unsigned n=rb_frames(s);
    for(unsigned i=0;i<n;i++){l[i]*=gl;r[i]*=gr;}
}
void rb_fader(void *gain,struct rb_bus *in,struct rb_bus *out) {
    rb_fader_native(gain,in,out);
    struct rb_bank *b=rb_bank();
    int bypass=b && b->on;
    struct lfo *f=lfo_state();
    if(!bypass && !(f && f->mask))return;
    int i=rb_strip(out);
    if(i<0 || rb_frames(out)>RB_FRAMES)return;
    float g0,g1;
    if(!lfo_gain(f,(unsigned)i,&g0,&g1))f=0;
    const uint8_t *strip=(const uint8_t *)out-0x14u;
    float pan=*(const float *)strip;
    /* The take: Post Bypass without the pan, and always without the LFO,
     * which plays on the take too (it would be heard twice). */
    if(b && strip[9] && (f || (bypass && pan!=0.f))) {
        struct rb_bus *s=&b->save[i];
        rb_clear(s);
        rb_add(s,out);
        if(!bypass && pan!=0.f && !s->silent)rb_pan(s,pan);
        b->saved|=(uint16_t)(1u<<i);
    }
    if(f && !out->silent && out->l)duck_apply(out->l,out->stereo ? out->r : 0,rb_frames(out),g0,g1);
}
static struct rb_bus *rb_take(struct rb_bus *bus) {
    struct rb_bank *b=rb_bank();
    if(!b || !b->saved)return bus;
    int i=rb_strip(bus);
    if(i<0 || !(b->saved>>i&1u))return bus;
    b->saved&=(uint16_t)~(1u<<i);
    return &b->save[i];
}
float *rb_post_mono(void *bus) {return (float *)rb_take(bus);}
int rb_stereo(struct rb_bus *bus,float **l,float **r) {return rb_stereo_native(rb_take(bus),l,r);}
