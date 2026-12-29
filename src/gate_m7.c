#include "shared.h"
#include "noise_gate.h"
#include "duck_m7.h"
#include "gate_diag_m7.h"
#include "insert_drive.h"
#include "loop_params.h"   /* LINE_LISTEN */
void insert_drive_audio(struct insert_drive *,float *,float *,unsigned);
#define NG_MAGIC 0x4e473937u
struct gate_bank {uint32_t magic;struct noise_gate track[12];};
#define NG_BANK ((struct gate_bank *)0x38800400u)
_Static_assert(sizeof(struct noise_gate)==40,"gate track ABI");
_Static_assert(0x400+sizeof(struct gate_bank)<=0x648,"gate before the external insert link (ext_insert_m7.c)");
_Static_assert(0x400+sizeof(struct gate_bank)<=0xb00,"gate below M4 UI state");
struct ng_bus {uint32_t cap,n;float *l,*r;uint8_t silent,stereo;};
struct ng_event {uint8_t type,pad[7];uint32_t target;uint16_t id,pad2;int32_t value;uint32_t pad3;};
typedef unsigned (*ng_fn)(uint8_t *,void *);
#define ng_native ((ng_fn)0x08043b91u)
static struct gate_bank *ng_bank(void) {
    backup_enable();PWR_CR1|=1u<<8;
    if(NG_BANK->magic!=NG_MAGIC) {
        for(unsigned i=0;i<12;i++)ng_reset(&NG_BANK->track[i],0);
        NG_BANK->magic=NG_MAGIC;
    }
    return NG_BANK;
}
/* Is track ch an FX duck key (duck_m7.h)? The duck link shares the gate's
 * backup-SRAM page, so its flags are read at an offset from the bank pointer
 * the node already holds: one halfword load, no literal (instruction budget,
 * test_insert_shared). Same value as duck_is_key(ch). */
#define NG_DUCK_FLAGS ((uint32_t)DUCK_LINK+__builtin_offsetof(struct duck_link,flags)-(uint32_t)NG_BANK)
_Static_assert(NG_DUCK_FLAGS<4096u,"duck flags within an immediate offset of the gate bank");
/* LOOP_LINE->on the same way. */
#define NG_LINE_ON ((uint32_t)LOOP_LINE+__builtin_offsetof(struct loop_line,on)-(uint32_t)NG_BANK)
_Static_assert(NG_LINE_ON<4096u,"the loop line within an immediate offset of the gate bank");
static inline int ng_duck_key(const struct gate_bank *b,unsigned ch) {
    return (int)(*(const uint16_t *)((const uint8_t *)b+NG_DUCK_FLAGS)>>ch&1u);
}
void *gate_construct(uint8_t *obj,unsigned bands) {
    void *result=((void *(*)(void *,unsigned))0x08042e61u)(obj,bands);
    struct gate_bank *b=ng_bank();
    gd_audio_reset();
    *(uint32_t *)(obj+INS_CHANNEL_OFFSET)=0xffffffffu;
    ins_reset((struct insert_drive *)(obj+INS_STATE_OFFSET));
    for(unsigned i=0;i<12;i++)if(b->track[i].owner==obj)ng_reset(&b->track[i],obj);
    return result;
}
unsigned gate_process(uint8_t *obj,void *ctx) {
    unsigned ch=*(uint32_t *)(obj+0x18);
    /* The same native EQ class is also used on Main. Never gate that node. */
    if(ch>=12) {
        /* MIDI-learned Gate CCs arrive on Main's queue, addressed to the track. */
        void *q=((void *(*)(void *,unsigned))0x080532d5u)(ctx,ch);
        struct ng_event ev;
        for(unsigned i=0;((int (*)(void *,unsigned,void *))0x0804e1b9u)(q,i,&ev);i++)
            if(ev.type==0x39 && ev.target<12 && ev.id==NG_ID && ng_bank()->track[ev.target].owner)
                ng_event(&ng_bank()->track[ev.target],ev.value);
        return ng_native(obj,ctx);
    }
    struct gate_bank *bank=ng_bank();
    struct noise_gate *g=&bank->track[ch];if(g->owner!=obj)ng_reset(g,obj);
    struct insert_drive *insert=(struct insert_drive *)(obj+INS_STATE_OFFSET);
    if(*(uint32_t *)(obj+INS_CHANNEL_OFFSET)!=ch) {
        ins_reset(insert);*(uint32_t *)(obj+INS_CHANNEL_OFFSET)=ch;
    }
    void *q=((void *(*)(void *,unsigned))0x080532d5u)(ctx,ch);
    struct ng_event ev;
    unsigned received=0;
    for(unsigned i=0;((int (*)(void *,unsigned,void *))0x0804e1b9u)(q,i,&ev);i++)
        if(ev.type==0x39 && ev.target==ch) {
            if(ev.id==NG_ID){ng_event(g,ev.value);received++;}
            else if(insert->magic==INS_MAGIC)ins_event(insert,ev.id,ev.value);
        }
    /* Off keeps the original cheap exact bypass, except while Gate Learn
     * listens (LINE_LISTEN, read fresh by this block's transport step). */
    int metering=(int)(*(volatile const uint32_t *)((const uint8_t *)bank+NG_LINE_ON)&LINE_LISTEN);
    int active=g->threshold!=NG_OFF || g->gain!=1.f;
    /* An FX duck keyed by this track (duck_m7.h) uses the same scan. */
    float diag_left=0.f,diag_right=0.f;
    if(active || metering || ng_duck_key(bank,ch)) {
        unsigned port=(*(unsigned (**)(void *))(*(uint32_t *)obj+0x54))(obj);
        struct ng_bus *bus=((struct ng_bus *(*)(void *,unsigned))0x0805331du)(ctx,port);
        unsigned n=((unsigned (*)(void *))0x0804cd41u)(bus);if(n>32)n=32;
        float left=0.f,right=0.f;
        if(!bus->silent && bus->n) {
            left=bus->l?ng_scan(bus->l,n):0.f;
            right=bus->stereo && bus->r?ng_scan(bus->r,n):left;
        }
        if(ng_duck_key(bank,ch))duck_peak(ch,left>right?left:right);
        diag_left=left;diag_right=right;
        if(active) {
            if(bus->silent || !bus->n)ng_process_peak(g,0,0,n,0.f);
            else ng_process_peak(g,bus->l,bus->stereo?bus->r:0,n,left>right?left:right);
        }
    }
    gd_audio_tick(ch,g,received,diag_left,diag_right,active || metering);
    if(insert->magic==INS_MAGIC && ins_active(insert)) {
        unsigned port=(*(unsigned (**)(void *))(*(uint32_t *)obj+0x54))(obj);
        struct ng_bus *bus=((struct ng_bus *(*)(void *,unsigned))0x0805331du)(ctx,port);
        if(bus && !bus->silent && bus->n) {
            unsigned n=((unsigned (*)(void *))0x0804cd41u)(bus);
            insert_drive_audio(insert,bus->l,bus->stereo?bus->r:0,n);
        } else {
            ins_quiet(insert);insert->enable=0.f;
            if(INS_IS_BANK(insert->running_mode)){struct fsh_state *fs=fsh_bank_state(ch);
                if(fs){if(INS_IS_RESO(insert->running_mode))rsn_quiet((struct rsn_state *)fs);else fsh_quiet(fs);}}
        }
    }
    return ng_native(obj,ctx);
}

/* S9b: the inserts add their ranges and their track-queue routing to the
 * shared MIDI map code (learn_m7.h; Cobalt's own ids, the Gate threshold
 * included, are already in its table). */
#define LEARN_EXTRA_RANGES \
    {INS_MODE,5,0,16,0,0},{INS_DRIVE,8,0,0,0,1000},{INS_TONE,8,0,0,0,1000},{INS_MIX,8,0,0,0,1000}, \
    {INS_OUTPUT,7,0,0,-18000,6000},{INS_ON,5,0,2,0,0},{INS_CHORD,5,0,INS_CHORD_COUNT,0,0},
/* 0x162 chrecenable (stock): a MIDI-mapped Rec button armed only on paper.
 * The M4 showed it armed and opened a take, but the track player, which
 * monitors and records the input, reads arm from its own queue only: the
 * take came out empty and nothing was heard. */
#define LEARN_EXTRA_TRACK(id) (((id)>=INS_MODE && (id)<=INS_ON) || (id)==INS_CHORD || (id)==0x162u)
#include "learn_m7.h"
