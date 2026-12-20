/* External insert on Out 2 (EXT_INSERT.md): a track's signal, after its EQ,
 * gate and built-in insert, leaves on Out 2, passes a hardware effect and
 * comes back on an input in the track's place, before its duck, pan, sends
 * and level. One stereo insert (OUT2 Mode Stereo) or two mono ones (Mono:
 * OUT2 = left, OUT3 = right). Part of the duck7 payload. Two hooks:
 * - ext_duck_process replaces the sidechain duck node's process function
 *   (vtable 0x0806a998), the first node after EQ and analyser: it takes the
 *   send into a buffer and puts the return on the track's bus;
 * - ext_output, from the output node's wrapper (cue_m7.c), writes the send
 *   over the OUT2/OUT3 bus, before the clock and the native level.
 * A change of setting fades the old insert out and the new one in (5 ms
 * each): track = dry*(1-w)+return*w, send = tap*w. */
#include "shared.h"
#include "ext_insert_m7.h"
#define EI_FRAMES 32u
#define EI_FADE 240.f
#define EI_MAGIC 0x45494e31u
/* cur/want: 0 none, else track (1..12) | return<<8 | kind<<16 */
enum {EI_LEFT=1,EI_RIGHT,EI_STEREO};
struct ei_slot {uint32_t cur,want,fresh;float w;float send[2][EI_FRAMES];};
struct ei_bank {struct ei_slot slot[2];};
/* Settings and the link to the SDRAM block, in the M7-only gap between the
 * gate bank (ends at 0x648) and the cue state (0x660). mask: tracks with an
 * insert running, so all other tracks cost one test. */
struct ei_link {uint32_t magic;struct ei_bank *bank;uint8_t track[2],ret[2];uint16_t mask,pad;};
#define EI ((volatile struct ei_link *)0x38800648u)
_Static_assert(0x648+sizeof(struct ei_link)<=0x660,"external insert link below the cue state");
struct ei_bus {uint32_t cap,n;float *l,*r;uint8_t silent,stereo;};
typedef unsigned (*ei_node_fn)(uint8_t *,void *);
#define ei_duck_native ((ei_node_fn)0x0804dc81u)
#define ei_bus_at ((struct ei_bus *(*)(void *,unsigned))0x0805331du)
#define ei_input_at ((struct ei_bus *(*)(void *,unsigned))0x08053331u)
#define ei_frames ((unsigned (*)(struct ei_bus *))0x0804cd41u)
#define ei_is_silent ((unsigned (*)(struct ei_bus *))0x0804cd4du)
#define ei_mono ((float *(*)(struct ei_bus *))0x0804cd5du)          /* zeroes a silent bus */
#define ei_stereo ((int (*)(struct ei_bus *,float **,float **))0x0804ce19u)   /* and copies a mono one */

static struct ei_bank *ei_bank(void) {
    if(EI->magic!=EI_MAGIC)return 0;
    struct ei_bank *b=EI->bank;
    return (uint32_t)b>=0xc0000000u && (uint32_t)b<0xc3400000u ? b : 0;
}
/* At boot, with the other blocks of the arena (duck_allocate). Off until the
 * project sends its settings; without room the inserts stay Off. */
void ext_allocate(void) {
    EI->magic=0;EI->bank=0;EI->track[0]=EI->track[1]=0;
    EI->ret[0]=EI_RET2_DEFAULT;EI->ret[1]=EI_RET3_DEFAULT;EI->mask=0;
    uint32_t bytes=(sizeof(struct ei_bank)+31u)&~31u;
    uint32_t cursor=*(volatile uint32_t *)0x24000004u,limit=*(volatile uint32_t *)0x24000000u;
    if(cursor<0xc0000000u || cursor>limit || limit>0xc3400000u || bytes>limit-cursor)return;
    uint32_t *b=((uint32_t *(*)(unsigned))0x080412a5u)(bytes);
    if(!b)return;
    for(unsigned i=0;i<bytes/4u;i++)b[i]=0;
    EI->bank=(struct ei_bank *)b;EI->magic=EI_MAGIC;
}
void ext_event(unsigned id,int32_t value) {
    if(id==EI_TRACK2 || id==EI_TRACK3)EI->track[id==EI_TRACK3]=(uint32_t)value<EI_TRACKS ? (uint8_t)value : 0;
    else if(id==EI_RET2 || id==EI_RET3)EI->ret[id==EI_RET3]=(uint32_t)value<EI_RETS ? (uint8_t)value : 0;
}
static void ei_run(struct ei_slot *s,struct ei_bus *bus,void *ctx) {
    unsigned n=ei_frames(bus),ret=s->cur>>8&255u,kind=s->cur>>16,part=ret%3u;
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
    /* Return: an input pair, or one side of it. */
    struct ei_bus *in=ei_input_at(ctx,ret/3u);
    const float *rl=0,*rr=0;
    if(in && !ei_is_silent(in) && in->l) {
        rl=in->l;rr=in->stereo && in->r ? in->r : in->l;
        if(part==1u)rr=rl;
        else if(part==2u)rl=rr;
    }
    float *ol,*or=0;
    if(part && (silent || !bus->stereo))ol=ei_mono(bus);   /* one side back: a mono track stays mono */
    else ei_stereo(bus,&ol,&or);
    if(!bus->n)bus->n=n;
    w=w0;
    for(unsigned i=0;i<n;i++) {
        w+=dw;
        ol[i]=ol[i]*(1.f-w)+(rl ? rl[i]*w : 0.f);
        if(or)or[i]=or[i]*(1.f-w)+(rr ? rr[i]*w : 0.f);
    }
}
static __attribute__((noinline)) void ei_track(uint8_t *obj,void *ctx,unsigned ch) {
    struct ei_bank *b=ei_bank();
    unsigned port=(*(unsigned (**)(void *))(*(uint32_t *)obj+0x54))(obj);
    struct ei_bus *bus=ei_bus_at(ctx,port);
    /* Both mono inserts on one track: two effects in series. */
    if(b && bus)for(unsigned i=0;i<2u;i++)if((b->slot[i].cur&255u)==ch+1u)ei_run(&b->slot[i],bus,ctx);
}
unsigned ext_duck_process(uint8_t *obj,void *ctx) {
    unsigned ch=*(uint32_t *)(obj+0x18);
    if(ch<12u && (EI->mask>>ch&1u))ei_track(obj,ctx,ch);
    return ei_duck_native(obj,ctx);
}
/* Once per block, after every track: bit 0/1 of clocks is Clk Out L/R. The
 * clock wins its side: the insert ends and the track is heard as usual. */
void ext_output(void *ctx,unsigned clocks) {
    struct ei_bank *b=ei_bank();
    if(!b)return;
    int stereo=EI_OUT2_STEREO(ctx);
    unsigned mask=0;
    for(unsigned i=0;i<2u;i++) {
        struct ei_slot *s=&b->slot[i];
        uint32_t want=EI->track[i],kind=stereo ? EI_STEREO : i ? EI_RIGHT : EI_LEFT;
        if((stereo && i) || (stereo ? clocks&3u : clocks>>i&1u))want=0;
        if(want)want|=(uint32_t)EI->ret[i]<<8|kind<<16;
        s->want=want;
        if(s->cur) {
            unsigned k=s->cur>>16;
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
        if(s->cur)mask|=1u<<((s->cur&255u)-1u);
    }
    if(EI->mask!=mask)EI->mask=(uint16_t)mask;
}
