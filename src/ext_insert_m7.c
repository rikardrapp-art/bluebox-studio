/* External insert on Out 2 (EXT_INSERT.md): a track's signal, after its EQ,
 * gate and built-in insert, leaves on Out 2, passes a hardware effect and
 * comes back on an input in the track's place, before its duck, pan, sends
 * and level (Ins Pos Track); or the same on the track's input, before the
 * recording and the playback (Ins Pos Input). One stereo insert (OUT2 Mode
 * Stereo) or two mono ones (Mono: OUT2 = left, OUT3 = right). Part of the
 * duck7 payload. Hooks:
 * - ext_input_process replaces the input node's process function (vtable
 *   0x0806a924): the insert on the filled track bus, before the recorder;
 * - ext_post_mono: Rec Source Post Fader on a mono track records (L+R)/2;
 * - ext_duck_process replaces the sidechain duck node's process function
 *   (vtable 0x0806a998), the first node after EQ and analyser: it takes the
 *   send into a buffer and puts the return on the track's bus;
 * - ext_output, from the output node's wrapper (cue_m7.c), writes the send
 *   over the OUT2/OUT3 bus, before the clock and the native level.
 * A change of setting fades the old insert out and the new one in (5 ms
 * each): track = dry*(1-w)+return*w, send = tap*w. */
#include "shared.h"
#include "ext_insert_m7.h"
#include "rec_bypass_m7.h"
#include "lfo_m7.h"
#include "auto_m7.h"
#define EI_FRAMES 32u
#define EI_FADE 240.f
#define EI_MAGIC 0x45494e31u
/* cur/want: 0 none, else track (1..12) | return<<8 | kind<<16 | pos<<24 */
enum {EI_LEFT=1,EI_RIGHT,EI_STEREO};
struct ei_slot {uint32_t cur,want,fresh;float w;float send[2][EI_FRAMES];};
struct ei_bank {struct ei_slot slot[2];struct lfo lfo;struct auto_m7 autom;};
/* Settings and the link to the SDRAM block, in the M7-only gap between the
 * gate bank (ends at 0x648) and the cue state (0x660). mask: tracks with a
 * Track insert running, so all other tracks cost one test. input: an Input
 * insert runs. typed: tracks (1..12) made stereo for the recording. */
struct ei_link {uint32_t magic;struct ei_bank *bank;uint8_t track[2],ret[2],pos[2],typed[2];uint16_t mask,input;uint32_t rec_bypass;};   /* rec_bypass: rec_bypass_m7.c's */
#define EI ((volatile struct ei_link *)0x38800648u)
_Static_assert(0x648+sizeof(struct ei_link)==0x660 && __builtin_offsetof(struct ei_link,rec_bypass)==0x14,"external insert link below the cue state");
struct ei_bus {uint32_t cap,n;float *l,*r;uint8_t silent,stereo;};
typedef unsigned (*ei_node_fn)(uint8_t *,void *);
#define ei_duck_native ((ei_node_fn)0x0804dc81u)
#define ei_input_native ((ei_node_fn)0x0804d1d9u)
#define ei_bus_at ((struct ei_bus *(*)(void *,unsigned))0x0805331du)
#define ei_input_at ((struct ei_bus *(*)(void *,unsigned))0x08053331u)
#define ei_frames ((unsigned (*)(struct ei_bus *))0x0804cd41u)
#define ei_is_silent ((unsigned (*)(struct ei_bus *))0x0804cd4du)
#define ei_mono ((float *(*)(struct ei_bus *))0x0804cd5du)          /* zeroes a silent bus */
#define ei_stereo ((int (*)(struct ei_bus *,float **,float **))0x0804ce19u)   /* and copies a mono one */

static struct ei_bank *ei_bank(void) {
    if(EI->magic!=EI_MAGIC)return 0;
    struct ei_bank *b=EI->bank;
    return (uint32_t)b>=0x20000000u && (uint32_t)b<0x2001f800u ? b : 0;   /* the DTCM pool (block_take) */
}
struct lfo *lfo_state(void) {struct ei_bank *b=ei_bank();return b ? &b->lfo : 0;}
struct auto_m7 *auto_state(void) {struct ei_bank *b=ei_bank();return b ? &b->autom : 0;}
/* At boot, with the other blocks of the arena (duck_allocate). Off until the
 * project sends its settings; without room the inserts stay Off. */
void ext_allocate(void) {
    EI->magic=0;EI->bank=0;EI->track[0]=EI->track[1]=0;
    EI->ret[0]=EI_RET2_DEFAULT;EI->ret[1]=EI_RET3_DEFAULT;EI->mask=0;
    EI->pos[0]=EI->pos[1]=EI_POS_INPUT;EI->typed[0]=EI->typed[1]=0;EI->input=0;EI->rec_bypass=0;
    uint32_t *b=block_take(sizeof(struct ei_bank),0);
    if(!b)return;
    for(unsigned i=0;i<sizeof(struct ei_bank)/4u;i++)b[i]=0;
    EI->bank=(struct ei_bank *)b;EI->magic=EI_MAGIC;
    rb_allocate();   /* Rec Source Post Bypass (rec_bypass_m7.c), after the insert's small block */
}
void ext_event(unsigned id,int32_t value) {
    if(id==EI_TRACK2 || id==EI_TRACK3)EI->track[id==EI_TRACK3]=(uint32_t)value<EI_TRACKS ? (uint8_t)value : 0;
    else if(id==EI_RET2 || id==EI_RET3)EI->ret[id==EI_RET3]=(uint32_t)value<EI_RETS ? (uint8_t)value : 0;
    else if(id==EI_POS2 || id==EI_POS3)EI->pos[id==EI_POS3]=value==EI_POS_TRACK;
    else if(id==RB_REC_SOURCE)rb_mode(value);
    else if(LFO_IS(id))lfo_event(id,value);
    else if(id==AUTO_LINK)auto_event(value);
}
static void ei_run(struct ei_slot *s,struct ei_bus *bus,void *ctx) {
    unsigned n=ei_frames(bus),ret=s->cur>>8&255u,kind=s->cur>>16&255u,part=EI_RET_PART(ret);
    if(n>EI_FRAMES)n=EI_FRAMES;
    if(!n)return;
    float w0=s->w,w1=s->cur==s->want ? w0+(float)n/EI_FADE : w0-(float)n/EI_FADE;
    if(w1>1.f)w1=1.f;
    if(w1<0.f)w1=0.f;
    float dw=(w1-w0)/(float)n;
    /* Send: a mono track to a stereo insert on both sides, a stereo track to
     * a mono insert as (L+R)/2. */
    int silent=ei_is_silent(bus)!=0;
    const float *l=bus->l,*r=bus->stereo ? bus->r : bus->l;
    float w=w0;
    for(unsigned i=0;i<n;i++) {
        w+=dw;
        float a=silent ? 0.f : l[i],b=silent ? 0.f : r[i];
        if(kind!=EI_STEREO)a=b=.5f*(a+b);
        s->send[0][i]=a*w;s->send[1][i]=b*w;
    }
    s->fresh=1;s->w=w1;
    /* Return: an input pair, one side of it, or both sides as (L+R)/2. */
    struct ei_bus *in=ei_input_at(ctx,EI_RET_INPUT(ret));
    const float *rl=0,*rr=0;
    if(in && !ei_is_silent(in) && in->l) {
        rl=in->l;rr=in->stereo && in->r ? in->r : in->l;
        if(part==1u)rr=rl;
        else if(part==2u)rl=rr;
    }
    float *ol,*or=0;
    if(part && (silent || !bus->stereo))ol=ei_mono(bus);   /* not a pair: a mono track stays mono */
    else ei_stereo(bus,&ol,&or);
    if(!bus->n)bus->n=n;
    w=w0;
    for(unsigned i=0;i<n;i++) {
        w+=dw;
        float a=0.f,b=0.f;
        if(rl){a=rl[i];b=rr[i];if(part==3u)a=b=.5f*(a+b);}
        ol[i]=ol[i]*(1.f-w)+a*w;
        if(or)or[i]=or[i]*(1.f-w)+b*w;
    }
}
static __attribute__((noinline)) void ei_track(uint8_t *obj,void *ctx,unsigned ch) {
    struct ei_bank *b=ei_bank();
    unsigned port=(*(unsigned (**)(void *))(*(uint32_t *)obj+0x54))(obj);
    struct ei_bus *bus=ei_bus_at(ctx,port);
    /* Both mono inserts on one track: two effects in series. */
    if(b && bus)for(unsigned i=0;i<2u;i++)
        if((b->slot[i].cur&255u)==ch+1u && b->slot[i].cur>>24==EI_POS_TRACK)ei_run(&b->slot[i],bus,ctx);
}
unsigned ext_duck_process(uint8_t *obj,void *ctx) {
    unsigned ch=*(uint32_t *)(obj+0x18);
    if(ch<12u && (EI->mask>>ch&1u))ei_track(obj,ctx,ch);
    return ei_duck_native(obj,ctx);
}
/* Input node (stock 0x0804d1d8): +0x1a0 track count, per track at +0x20 the
 * input and at +0x24 its type: 0 no Source, 1 left, 2 right, 3 the pair.
 * Recorder node (next): per track at +0x22 the type 1 mono, 3 stereo, as the
 * Source says; the mixer's strips (+0x26) have the same for Post Fader. */
#define EI_SOURCE(in,ch) ((in)[0x24u+(ch)*32u])
#define EI_RECORDER_VT 0x0806b470u
#define EI_MIXER_VT 0x0806af2cu
#define EI_CUE_MIXER (*(uint8_t *volatile *)0x3880066cu)   /* cue_state.mixer, cue_m7.c */
static void ei_type(uint8_t *in,unsigned ch,unsigned type) {
    uint8_t *rec=*(uint8_t **)(in+8),*mix=EI_CUE_MIXER;
    if(rec && *(uint32_t *)rec==EI_RECORDER_VT)rec[0x22u+ch*4u]=(uint8_t)type;
    uint32_t m=(uint32_t)mix;
    if(((m>=0x24000000u && m<0x24080000u-0xe80u) || (m>=0x30000000u && m<0x30048000u-0xe80u) || (m>=0xc0000000u && m<0xc4000000u-0xe80u)) &&
       *(uint32_t *)mix==EI_MIXER_VT)mix[0x26u+ch*0x130u]=(uint8_t)type;
}
static __attribute__((noinline)) unsigned ei_input(uint8_t *obj,void *ctx) {
    struct ei_bank *b=ei_bank();
    uint8_t *next=*(uint8_t **)(obj+8);
    *(uint8_t **)(obj+8)=0;                /* the stock node alone */
    unsigned result=ei_input_native(obj,ctx);
    *(uint8_t **)(obj+8)=next;
    /* Step 87: an input a running insert returns on is the insert's: a
     * track with it as Source hears silence there (no second copy of the
     * effect, no loop back into Out 2). The Source itself is kept. */
    unsigned held=0;
    if(b)for(unsigned i=0;i<2u;i++)if(b->slot[i].cur) {
        unsigned ret=b->slot[i].cur>>8&255u,part=EI_RET_PART(ret);
        held|=(part==1u ? 1u : part==2u ? 2u : 3u)<<2u*EI_RET_INPUT(ret);
    }
    if(held)for(unsigned ch=0;ch<12u;ch++) {
        unsigned src=EI_SOURCE(obj,ch),in=obj[0x20u+ch*32u];
        if(!src || in>5u)continue;
        unsigned mask=held>>2u*in&3u,want=src==3u ? 3u : src;
        struct ei_bus *bus=mask&want ? ei_bus_at(ctx,ch) : 0;
        if(!bus || ei_is_silent(bus) || !bus->l)continue;
        if((mask&want)==want){bus->silent=1;bus->stereo=0;continue;}
        float *side=mask&1u ? bus->l : bus->r;   /* a pair with one side held */
        if(!side || !bus->stereo)continue;
        for(unsigned f=0,n=ei_frames(bus);f<n && f<1024u;f++)side[f]=0.f;
    }
    if(b)for(unsigned i=0;i<2u;i++) {
        struct ei_slot *s=&b->slot[i];
        unsigned ch=(s->cur&255u)-1u;
        if(ch<12u && s->cur>>24==EI_POS_INPUT && EI_SOURCE(obj,ch))ei_run(s,ei_bus_at(ctx,ch),ctx);
    }
    /* The take of a track with a stereo return is stereo. From the settings
     * alone, as the M4 makes the file (ext_insert_m4.h). */
    int stereo=EI_OUT2_STEREO(ctx);
    uint8_t typed[2];
    for(unsigned i=0;i<2u;i++) {
        unsigned t=(stereo && i) || EI->pos[i]!=EI_POS_INPUT || EI_RET_PART(EI->ret[i]) ? 0u : EI->track[i];
        typed[i]=t && EI_SOURCE(obj,t-1u) ? (uint8_t)t : 0u;
        unsigned old=EI->typed[i];
        if(old && old<=12u && old!=typed[i]) {
            unsigned src=EI_SOURCE(obj,old-1u);
            ei_type(obj,old-1u,src==2u ? 1u : src);
        }
    }
    for(unsigned i=0;i<2u;i++) {
        if(typed[i])ei_type(obj,typed[i]-1u,3u);
        EI->typed[i]=typed[i];
    }
    return next ? (*(ei_node_fn **)next)[3](next,ctx) : result;
}
unsigned ext_input_process(uint8_t *obj,void *ctx) {
    struct auto_m7 *a=auto_state();
    if(a && a->box)auto_events(ctx,a);           /* the graph's first node: the automation's other knobs */
    if(EI->magic==EI_MAGIC && (EI->input | EI->track[0] | EI->track[1] | EI->typed[0] | EI->typed[1]))return ei_input(obj,ctx);
    return ei_input_native(obj,ctx);
}
/* Rec Source Post Fader on a mono track (mixer, 0x0804fb8a): stock records
 * only the left side of a track that pan or an insert made stereo. */
float *ext_post_mono(struct ei_bus *bus) {
    bus=(struct ei_bus *)rb_post_mono(bus);   /* Post Bypass: before pan */
    if(!ei_is_silent(bus) && bus->stereo) {
        unsigned n=ei_frames(bus);
        for(unsigned i=0;i<n;i++)bus->l[i]=.5f*(bus->l[i]+bus->r[i]);
    }
    return ei_mono(bus);
}
/* Once per block, after every track: bit 0/1 of clocks is Clk Out L/R. The
 * clock wins its side: the insert ends and the track is heard as usual. */
void ext_output(void *ctx,unsigned clocks) {
    struct ei_bank *b=ei_bank();
    if(!b)return;
    int stereo=EI_OUT2_STEREO(ctx);
    unsigned mask=0,input=0;
    for(unsigned i=0;i<2u;i++) {
        struct ei_slot *s=&b->slot[i];
        uint32_t want=EI->track[i],kind=stereo ? EI_STEREO : i ? EI_RIGHT : EI_LEFT;
        if((stereo && i) || (stereo ? clocks&3u : clocks>>i&1u))want=0;
        if(want)want|=(uint32_t)EI->ret[i]<<8|kind<<16|(uint32_t)EI->pos[i]<<24;
        s->want=want;
        if(s->cur) {
            unsigned k=s->cur>>16&255u;
            struct ei_bus *bus=ei_bus_at(ctx,k==EI_RIGHT ? 17u : 16u);
            unsigned n=ei_frames(bus);
            if(n>EI_FRAMES)n=EI_FRAMES;
            float *o[2]={0,0};
            if(k==EI_STEREO)ei_stereo(bus,&o[0],&o[1]);
            else o[0]=ei_mono(bus);
            if(!bus->n)bus->n=n;
            for(unsigned c=0;c<2u;c++)if(o[c])
                for(unsigned f=0;f<n;f++)o[c][f]=s->fresh ? s->send[c][f] : 0.f;
        }
        if(!s->fresh)s->w=0.f;   /* the track did not run */
        s->fresh=0;
        if(s->cur!=want && s->w==0.f)s->cur=want;
        if(s->cur) {
            if(s->cur>>24==EI_POS_TRACK)mask|=1u<<((s->cur&255u)-1u);
            else input=1;
        }
    }
    if(EI->input!=input)EI->input=(uint16_t)input;
    if(EI->mask!=mask)EI->mask=(uint16_t)mask;
}
