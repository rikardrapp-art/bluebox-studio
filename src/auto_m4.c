/* Automation, the interface core's part (AUTOMATION.md): records, keeps,
 * saves and loads the points, and shows the played level on the fader.
 *
 * A move is seen as a stored Level that is not the one this code last saw
 * or set, so the mixer's knob, the screen and a mapped CC (which the audio
 * core reports back) all count the same, and so does a scene.
 *
 * READ (after a load): the lanes play; a move takes that knob over until
 * Stop, nothing is written. REC: as READ, but from the first move of a knob
 * its value is written over the old points (latch), until Stop or until the
 * song position jumps (a loop starts over, a marker): then the lane plays
 * again and the next move writes again. OFF: nothing plays, nothing is written.
 * The audio core leaves a lane alone while its hold bit is set.
 *
 * A track has four lanes, one for each knob of the automation view (B on
 * EDIT): the Level, Pan until another is learnt, and two free. Learn waits
 * for any of the track's parameters to change, whatever changed it. */
#include "auto_params.h"
#include "loop_params.h"
#include "clip_params.h"
#include "lfo_m4.h"
#define SES ((uint8_t *)0x300173d0u)
#define DIRTY (SES[0x73a1])
#define GET ((int (*)(const void *,unsigned))0x08120235u)
#define PUT ((void (*)(void *,unsigned,int))0x08120265u)
#define POST_UI ((void (*)(void *,void *))0x0813c385u)
#define M7_SEND ((void (*)(void *,unsigned,unsigned,uint32_t))0x08108785u)
#define M7 (*(void *volatile *)0x3000a894u)
#define ALLOC ((uint8_t *(*)(unsigned,unsigned))0x08103129u)
#define HEAP_AT (*(volatile uint32_t *)0x3000008cu)    /* stock's heap: the next free byte, its end (0x08103128) */
#define HEAP_END (*(volatile uint32_t *)0x30000088u)
#define NOW (*(volatile uint32_t *)0x3001eb3cu)
#define T_READ ((void (*)(uint8_t *,struct transport *))0x08122419u)
#define X_NEW ((void *(*)(void *,const char *))0x08107b17u)
#define X_INSERT ((void *(*)(void *,void *))0x08106c93u)
#define X_FIRST ((void *(*)(void *,const char *))0x08106ae9u)
#define X_NEXT ((void *(*)(void *,const char *))0x08106b2bu)
#define X_ATTR ((void *(*)(void *,const char *))0x081074ddu)
#define X_SETINT ((void (*)(void *,int))0x08106dc7u)
#define X_SETSTR ((void (*)(void *,const char *))0x08106dbbu)
#define X_FIND ((void *(*)(void *,const char *))0x0810747du)
#define X_QUERY ((int (*)(void *,int *))0x08106d9fu)
#define X_STR ((const char *(*)(void *))0x081067cdu)     /* an attribute's text: its string is at +16 */
#define AUTO_SHOW_MS 40u   /* the fader on the screen follows this often */
#define AUTO_LINK_MS 1000u
#define AUTO_TAP_MS 450u
#define BACK_TICKS 100     /* less than this back is jitter, not a jump */
#define FAR_TICKS 5760     /* 1.5 bars ahead between two looks: a jump */
#define MK_NEAR 2000       /* the loop end this near after the last look: written up to it */
struct transport {int64_t cursor,play_from,in,out;uint8_t play_on,in_on,out_on,pad[5];};
struct bank_ptr {uint32_t magic;uint8_t *bank;};
#define BANK_PTR ((volatile struct bank_ptr *)0x38800fd0u)
#define BANK_MAGIC 0x53434e31u

static struct auto_m4 *box(void) {
    volatile struct bank_ptr *p=BANK_PTR;
    if(p->magic!=BANK_MAGIC)return 0;
    struct auto_m4 *a=*(struct auto_m4 **)(p->bank+AUTO_PTR_AT);
    return (uint32_t)a>=0xc0000000u && (uint32_t)a<0xc4000000u-sizeof *a && a->box.magic==AUTO_MAGIC ? a : 0;
}
static void barrier(void) {__asm volatile("dmb":::"memory");}
#define TRACK_OF(l) ((l)%AUTO_TRACKS)
#define KNOB_OF(l) ((l)/AUTO_TRACKS)
#define BIT(l) ((uint16_t)(1u<<TRACK_OF(l)))
#define HELD(a,l) ((a)->box.hold[KNOB_OF(l)]&BIT(l))
#define WRITING(a,l) ((a)->writing[KNOB_OF(l)]&BIT(l))
static void open(struct auto_m4 *a,unsigned l) {++((volatile uint8_t *)a->box.seq)[l];barrier();}
static void close(struct auto_m4 *a,unsigned l) {
    uint16_t m=BIT(l),*has=&a->box.has[KNOB_OF(l)];
    if(a->box.n[l])*has|=m;else *has&=(uint16_t)~m;
    barrier();++((volatile uint8_t *)a->box.seq)[l];
}
static void *track(unsigned c) {return SES+0xc08u+c*0x30u;}
static int value(const struct auto_m4 *a,unsigned l) {return GET(track(TRACK_OF(l)),a->box.id[l]);}

/* The parameters that can be learnt: the track's that are a value, not a
 * choice. The names are the definitions' own. */
struct def {uint16_t id;uint8_t type,pad;const char *name;uint32_t text;int32_t home,min,max;uint32_t xml;};
#define DEFS (*(const struct def *volatile *)0x3001eb30u)
static const uint16_t choices[]={0x63,0xda,0xdb,0x15d,0x15e,0x15f,0x3,0x163,0x1ae,
    0x119,0x11a,0x11b,0x11e,0x11f,0x120,0x123,0x124,0x125,0x128,0x129,0x12a,0x1bb,0x1bc,0x1bd,0x1be};
#define CHOICES (sizeof choices/sizeof *choices)
_Static_assert(CHOICES<=AUTO_CHOICES,"room in seen[]");
#define PAN 0x63u
static int known(unsigned id) {
    if(id==AUTO_LEVEL)return 1;
    for(unsigned i=0;i<CHOICES;i++)if(choices[i]==id)return 1;
    return 0;
}
static int32_t limit(unsigned id,int32_t v) {const struct def *d=&DEFS[id];return v<d->min ? d->min : v>d->max ? d->max : v;}
/* A point is left out when the line passes it this near: 0.15 dB, 0.3 %. */
static float eps(unsigned id) {return DEFS[id].type==7u ? 150.f : (float)(DEFS[id].max-DEFS[id].min)*.003f;}

enum {SAY_MODE=1,SAY_FULL,SAY_LEARNT,SAY_LFO};
/* The first point after t. (l: a lane.) */
static unsigned after(const struct auto_m4 *a,unsigned l,int32_t t) {
    const struct auto_point *p=a->box.p[l];
    unsigned lo=0,hi=a->box.n[l];
    while(lo<hi) {
        unsigned mid=(lo+hi)/2u;
        if(p[mid].t>t)hi=mid;else lo=mid+1u;
    }
    return lo;
}
static int32_t between(int32_t t0,int32_t v0,int32_t t1,int32_t v1,int32_t t) {
    if(t<=t0 || v0==v1)return v0;
    if(t>=t1)return v1;
    return v0+(int32_t)((float)(v1-v0)*(float)(t-t0)/(float)(t1-t0));
}
static int32_t value_at(const struct auto_m4 *a,unsigned l,int32_t t) {
    const struct auto_point *p=a->box.p[l];
    unsigned n=a->box.n[l],i=after(a,l,t);
    if(!i)return p[0].v;
    if(i==n)return p[n-1u].v;
    return between(p[i-1u].t,p[i-1u].v,p[i].t,p[i].v,t);
}
static int insert(struct auto_m4 *a,unsigned l,unsigned i,int32_t t,int32_t v) {
    struct auto_point *p=a->box.p[l];
    unsigned n=a->box.n[l];
    if(n>=AUTO_MAX){a->say=SAY_FULL;return 0;}
    for(unsigned k=n;k>i;k--)p[k]=p[k-1u];
    p[i].t=t;p[i].v=v;
    a->box.n[l]=(uint16_t)(n+1u);
    return 1;
}
static void cut(struct auto_m4 *a,unsigned l,unsigned i,unsigned count) {
    struct auto_point *p=a->box.p[l];
    unsigned n=a->box.n[l];
    for(unsigned k=i;k+count<n;k++)p[k]=p[k+count];
    a->box.n[l]=(uint16_t)(n-count);
}
/* A point of the hand's at t. Between the anchor and the last point every
 * point left out is within eps() of the line. */
static void put(struct auto_m4 *a,unsigned l,int32_t t,int32_t v) {
    struct auto_write *w=&a->w[l];
    struct auto_point *p=a->box.p[l];
    unsigned b=w->i-1u;
    if(p[b].t>=t){p[b].v=v;return;}
    float dt=(float)(t-p[w->a].t),dv=(float)(v-p[w->a].v);
    if(b!=w->a && dt>0.f && dv>=w->lo*dt && dv<=w->hi*dt) {
        p[b].t=t;p[b].v=v;
    } else {
        if(!insert(a,l,w->i,t,v))return;
        w->a=(uint16_t)b;w->i++;
        dt=(float)(t-p[b].t);dv=(float)(v-p[b].v);
        w->lo=-1e9f;w->hi=1e9f;
    }
    float near=eps(a->box.id[l]),lo=(dv-near)/dt,hi=(dv+near)/dt;
    if(lo>w->lo)w->lo=lo;
    if(hi<w->hi)w->hi=hi;
}
/* From the last look to t: the old points there go, the hand's come. */
static void advance(struct auto_m4 *a,unsigned l,int32_t t,int32_t v) {
    struct auto_write *w=&a->w[l];
    struct auto_point *p=a->box.p[l];
    if(t<=w->t && v==w->v)return;
    if(t<w->t)t=w->t;
    open(a,l);
    unsigned n=a->box.n[l],k=w->i;
    while(k<n && p[k].t<=t)k++;
    if(k>w->i){w->ot=p[k-1u].t;w->ov=p[k-1u].v;cut(a,l,w->i,k-w->i);}
    put(a,l,t,v);
    w->t=t;w->v=v;
    close(a,l);
    DIRTY=1;
}
/* The writing ends at t: with old points left after it, the lane goes back
 * to them there; without, the last value stays. */
static void finish(struct auto_m4 *a,unsigned l,int32_t t) {
    struct auto_write *w=&a->w[l];
    a->writing[KNOB_OF(l)]&=(uint16_t)~BIT(l);
    advance(a,l,t,w->v);
    struct auto_point *p=a->box.p[l];
    if(w->i>=a->box.n[l])return;
    int32_t old=between(w->ot,w->ov,p[w->i].t,p[w->i].v,w->t);
    if(old==w->v)return;
    open(a,l);
    insert(a,l,w->i,w->t,old);
    close(a,l);
}
static void keep(struct auto_m4 *a,unsigned l);
static void begin(struct auto_m4 *a,unsigned l,int32_t t,int32_t v) {
    struct auto_write *w=&a->w[l];
    struct auto_point *p=a->box.p[l];
    if(a->box.n[l]+4u>AUTO_MAX){a->say=SAY_FULL;return;}
    int32_t old=a->box.n[l] ? value_at(a,l,t) : a->last[l];
    keep(a,l);
    unsigned i=after(a,l,t);
    if(i){w->ot=p[i-1u].t;w->ov=p[i-1u].v;}else{w->ot=t;w->ov=old;}
    open(a,l);
    insert(a,l,i++,t,old);
    insert(a,l,i++,t,v);
    w->i=(uint16_t)i;w->a=(uint16_t)(i-1u);w->t=t;w->v=v;
    close(a,l);
    a->writing[KNOB_OF(l)]|=BIT(l);
    DIRTY=1;
}
/* A value set by the hand. The lane may have moved the knob after the
 * audio core got the move: sent again once it lets go. */
static void touched(struct auto_m4 *a,unsigned l,int32_t t,int32_t v) {
    uint16_t m=BIT(l);
    if(WRITING(a,l)){advance(a,l,t,v);a->last[l]=v;return;}
    if(a->mode==AUTO_OFF || (a->mode==AUTO_READ && !a->box.n[l])){a->last[l]=v;return;}
    int was=HELD(a,l);
    a->box.hold[KNOB_OF(l)]|=m;barrier();
    if(a->mode==AUTO_REC)begin(a,l,t,v);        /* from the value before (last) */
    a->last[l]=v;
    if(!was && M7)M7_SEND(M7,TRACK_OF(l),a->box.id[l],(uint32_t)v);
}
static void hold_all(struct auto_m4 *a) {
    if(a->mode!=AUTO_REC)for(unsigned k=0;k<AUTO_PARAMS;k++)a->armed[k]=0;
    for(unsigned k=0;k<AUTO_PARAMS;k++)a->box.hold[k]=a->mode==AUTO_OFF ? (1u<<AUTO_TRACKS)-1u : a->armed[k];
    barrier();
}
static void stop(struct auto_m4 *a,int32_t t) {
    for(unsigned l=0;l<AUTO_LANES;l++)if(WRITING(a,l))finish(a,l,t);
}
/* The position moved: the end of what was written. A loop: up to its end. */
static int32_t jump_end(const struct auto_m4 *a,int back) {
    void *set=loop_transport_set();
    if(!back || !set || !GET(set,LOOP_ID_ON))return a->pos;
    struct transport t={0,0,0,0,0,0,0,{0}};
    T_READ(SES,&t);
    return t.out>a->pos && t.out-a->pos<MK_NEAR ? (int32_t)t.out : a->pos;
}
/* What the lanes play, on the screen's knobs. */
static void show(struct auto_m4 *a,int32_t t) {
    uint32_t changed=0;
    for(unsigned l=0;l<AUTO_LANES;l++) {
        if(!a->box.n[l] || HELD(a,l))continue;
        unsigned id=a->box.id[l];
        int32_t v=value_at(a,l,t);
        if(DEFS[id].type==7u)v=(v+(v<0 ? -50 : 50))/100*100;   /* 0.1 dB, as the fader shows */
        if(v==a->last[l])continue;
        PUT(track(TRACK_OF(l)),id,v);a->last[l]=v;
        changed|=1u<<TRACK_OF(l);
    }
    for(unsigned c=0;c<AUTO_TRACKS;c++)if(changed>>c&1u) {
        uint32_t ev[6]={0x66u,0x08148664u,c,0,0,0};  /* as stock after a knob: the page reads it again */
        POST_UI(SES,ev);
    }
}
/* ------------------------------------------------------------ Learn */
static unsigned selected(void) {unsigned c=*(volatile uint16_t *)(SES+0x7398u);return c<AUTO_TRACKS ? c : 0u;}
/* The knob of track c that has the parameter, or AUTO_PARAMS. */
static unsigned bound(const struct auto_m4 *a,unsigned c,unsigned id) {
    unsigned k=0;
    while(k<AUTO_PARAMS && a->box.id[k*AUTO_TRACKS+c]!=id)k++;
    return k;
}
static void keep(struct auto_m4 *a,unsigned l) {   /* for UNDO */
    unsigned n=a->box.n[l];
    for(unsigned i=0;i<n;i++)a->undo[i]=a->box.p[l][i];
    a->undo_n=(uint16_t)n;a->undo_lane=(uint16_t)l;a->undo_id=a->box.id[l];a->has_undo=1;
}
/* Another parameter on a knob: what it had written goes (UNDO brings it back). */
static void bind(struct auto_m4 *a,unsigned l,unsigned id) {
    if(a->box.id[l]==id)return;
    if(WRITING(a,l))finish(a,l,a->pos);
    if(a->box.n[l])keep(a,l);
    open(a,l);
    a->box.n[l]=0;a->box.id[l]=(uint16_t)id;
    close(a,l);
    a->last[l]=value(a,l);
    if(a->mode!=AUTO_OFF)a->box.hold[KNOB_OF(l)]&=(uint16_t)~BIT(l);
    DIRTY=1;
}
static void learn_look(struct auto_m4 *a,unsigned c) {
    for(unsigned i=0;i<CHOICES;i++)a->seen[i]=GET(track(c),choices[i]);
    a->learn_at=c;
}
static void learn(struct auto_m4 *a) {
    unsigned c=selected(),k=a->learn-1u;
    if(k>=AUTO_PARAMS){a->learn=0;return;}
    if(a->learn_at!=c){learn_look(a,c);return;}
    for(unsigned i=0;i<CHOICES;i++) {
        int32_t v=GET(track(c),choices[i]);
        if(v==a->seen[i])continue;
        a->seen[i]=v;
        unsigned at=bound(a,c,choices[i]);
        if(at<AUTO_PARAMS && a->playing && a->box.n[at*AUTO_TRACKS+c] && !HELD(a,at*AUTO_TRACKS+c))continue;   /* its own automation */
        if(at<AUTO_PARAMS)k=at;                 /* it has a knob already: that one */
        else bind(a,k*AUTO_TRACKS+c,choices[i]);
        a->knob=k;a->learn=0;a->say=SAY_LEARNT;
        return;
    }
}
/* For the LFOs (lfo_m4.c). */
struct auto_m4 *auto_here(void) {return box();}
unsigned auto_choice(unsigned i) {return !i ? AUTO_LEVEL : i<=CHOICES ? choices[i-1u] : 0u;}
int auto_plays(const struct auto_m4 *a,unsigned c,unsigned id) {
    unsigned k=bound(a,c,id);
    return k<AUTO_PARAMS && a->playing && a->box.n[k*AUTO_TRACKS+c] && !HELD(a,k*AUTO_TRACKS+c);
}
/* From the main loop. busy: a project is being loaded. Not 0: a word to show (auto_text). */
int auto_main(int busy) {
    struct auto_m4 *a=box();
    if(!a)return 0;
    uint32_t now=NOW;
    a->say=lfo_main(a,busy) ? SAY_LFO : 0u;
    if(now-a->sent>=AUTO_LINK_MS && M7){a->sent=now;M7_SEND(M7,12u,AUTO_LINK,(uint32_t)&a->box);}
    if(a->learn && !busy)learn(a);
    int playing=!busy && SES[0x7408]!=0 && M7;
    if(!playing) {
        if(a->playing) {
            stop(a,a->pos);
            if(!busy)show(a,a->pos);
        }
        /* turned in REC while stopped: it waits, and is written from where Play starts */
        for(unsigned l=0;l<AUTO_LANES;l++)if(a->box.id[l]) {
            int32_t v=value(a,l);
            if(a->idle && !busy && a->mode==AUTO_REC && v!=a->last[l])a->armed[KNOB_OF(l)]|=BIT(l);
            a->last[l]=v;
        }
        if(busy)for(unsigned k=0;k<AUTO_PARAMS;k++)a->armed[k]=0;
        a->idle=!busy;
        a->playing=0;
        for(unsigned k=0;k<AUTO_PARAMS;k++)a->writing[k]=0;
        hold_all(a);
        return (int)a->say;
    }
    int64_t at=*(volatile int64_t *)((uint8_t *)M7+0x78b0u);
    int32_t t=at<0 ? 0 : at>0x3fffffff ? 0x3fffffff : (int32_t)at;
    volatile struct loop_line *line=LOOP_LINE;
    if(!a->playing) {
        a->playing=1;a->pos=t;a->shown=now-AUTO_SHOW_MS;a->jump_to=0;
        for(unsigned l=0;l<AUTO_LANES;l++)if(a->box.id[l]) {
            a->last[l]=value(a,l);
            if(!(a->armed[KNOB_OF(l)]&BIT(l)))continue;
            a->box.hold[KNOB_OF(l)]|=BIT(l);barrier();
            begin(a,l,t,a->last[l]);
        }
        for(unsigned k=0;k<AUTO_PARAMS;k++)a->armed[k]=0;
        a->idle=0;
    }
    int back=t<a->pos-BACK_TICKS;
    /* a marker jump (loop_m4.h ends the request when the bar is left) */
    int marker=a->jump_to && t/LOOP_BAR!=(int32_t)a->jump_from && t/LOOP_BAR+1==(int32_t)a->jump_to && a->jump_to!=a->jump_from+2u;
    a->jump_to=line->jump_to;a->jump_from=line->jump_from;
    if(back || marker || t>a->pos+FAR_TICKS) {
        uint16_t was[AUTO_PARAMS];
        for(unsigned k=0;k<AUTO_PARAMS;k++)was[k]=a->writing[k];
        stop(a,marker && !back ? ((int32_t)(a->pos/LOOP_BAR)+1)*LOOP_BAR : jump_end(a,back));
        for(unsigned k=0;k<AUTO_PARAMS;k++)a->box.hold[k]&=(uint16_t)~was[k];   /* they play again */
        a->shown=now-AUTO_SHOW_MS;
        a->pos=t;
    }
    if(t<a->pos)t=a->pos;
    a->pos=t;
    for(unsigned l=0;l<AUTO_LANES;l++) {
        if(!a->box.id[l])continue;
        int32_t v=value(a,l);
        if(v!=a->last[l])touched(a,l,t,v);
        else if(WRITING(a,l))advance(a,l,t,v);
    }
    if(now-a->shown>=AUTO_SHOW_MS && !SES[0x73b3]){a->shown=now;show(a,t);}
    if(a->say==SAY_FULL)stop(a,t);
    return (int)a->say;
}
int auto_mode(void) {struct auto_m4 *a=box();return a ? (int)a->mode : AUTO_READ;}
const char *auto_word(void) {return "OFF\0 READ\0REC"+auto_mode()%3*5;}
int auto_is_on(void) {return auto_mode()==AUTO_REC;}   /* lit */
static void set_mode(struct auto_m4 *a,unsigned mode) {
    if(a->mode==AUTO_REC && a->mode!=mode)stop(a,a->pos);
    int off=a->mode==AUTO_OFF || mode==AUTO_OFF;
    a->mode=mode;
    if(off || !a->playing)hold_all(a);
}
/* The AUTO button, on EDIT or a MIDI controller: READ and REC; two quick
 * taps OFF; from OFF, READ. */
void auto_button(void) {
    struct auto_m4 *a=box();
    if(!a)return;
    uint32_t now=NOW;
    int twice=a->tap && now-a->tap<AUTO_TAP_MS;
    a->tap=twice ? 0u : now|1u;
    set_mode(a,twice ? AUTO_OFF : a->mode==AUTO_READ ? AUTO_REC : AUTO_READ);
}
static char *cat(char *d,const char *s) {while(*s)*d++=*s++;*d=0;return d;}
/* A parameter's name in capitals; the EQ's with its band. */
static void name(char *d,unsigned id) {
    const char *s=id ? DEFS[id].name : "- - -";
    if(id>=0x119u && id<=0x12cu){d=cat(d,"EQ1 ");d[-2]=(char)('1'+(id-0x119u)/5u);}
    while(*s && *s!=':'){char x=*s++;*d++=x>='a' && x<='z' ? (char)(x-32) : x;}
    *d=0;
}
void auto_name(char *d,unsigned id) {name(d,id);}
/* The message band's text (at least 32 bytes). mode: the mode, else what auto_main said. */
char *auto_text(char *d,unsigned mode) {
    struct auto_m4 *a=box();
    if(mode==SAY_LFO)return lfo_text(d);
    d=cat(d,"AUTO ");
    if(!a)return d;
    if(mode==SAY_FULL)return cat(d,"FULL");
    if(mode==SAY_LEARNT) {
        d=cat(d,"KNOB 1: ");d[-3]=(char)('1'+a->knob%AUTO_PARAMS);
        name(d,a->box.id[a->knob%AUTO_PARAMS*AUTO_TRACKS+selected()]);
        while(*d)d++;
        return d;
    }
    return cat(d,auto_word());
}

/* ------------------------------------------------------------ The view on EDIT */
#define SC_KNOB ((void (*)(void *,uint16_t *,unsigned,int,int))0x08124b45u)   /* the stock knob path: stores, sends */
static void set_value(unsigned l,unsigned id,int32_t v) {
    uint16_t c=(uint16_t)TRACK_OF(l);
    v=limit(id,v);
    if(v!=GET(track(c),id))SC_KNOB(SES,&c,id,v,0);
}
/* Another parameter for a knob that waits for Learn: the next one that no knob has. */
static void choose(struct auto_m4 *a,unsigned l,int dir) {
    int i=dir>0 ? -1 : (int)CHOICES;
    for(unsigned k=0;k<CHOICES;k++)if(choices[k]==a->box.id[l])i=(int)k;
    for(i+=dir;i>=0 && i<(int)CHOICES;i+=dir)if(bound(a,TRACK_OF(l),choices[i])==AUTO_PARAMS){bind(a,l,choices[i]);return;}
}
static int32_t left_of(const struct auto_m4 *a,unsigned l,int32_t t);
/* The points of t0..t1 go. draw: a line from v0 to v1 comes instead, a step
 * at each end where it is not what was there; joined 1: the finger goes on
 * from t0, 2: from t1. Else the values at the ends stay, a straight line between. */
static int span(struct auto_m4 *a,unsigned l,int32_t t0,int32_t v0,int32_t t1,int32_t v1,int draw,int joined) {
    struct auto_point *p=a->box.p[l],put_in[4];
    unsigned n=a->box.n[l],i=after(a,l,t0-1),j=after(a,l,t1),m=0;
    if(n+4u>AUTO_MAX)return AV_FULL;
    if(!draw && i==j)return AV_NOTHING;
    int32_t o0=n ? left_of(a,l,t0) : v0,o1=n ? value_at(a,l,t1) : v1;
    if(joined==1){unsigned q=i;while(q<j && p[q].t==t0 && p[q].v!=v0)q++;if(q<j && p[q].t==t0){i=q;o0=v0;}}
    if(joined==2){unsigned q=j;while(q>i && p[q-1u].t==t1 && p[q-1u].v!=v1)q--;if(q>i && p[q-1u].t==t1){j=q;o1=v1;}}
    if(draw) {
        if(o0!=v0)put_in[m++]=(struct auto_point){t0,o0};
        put_in[m++]=(struct auto_point){t0,v0};
        if(t1>t0)put_in[m++]=(struct auto_point){t1,v1};
        if(o1!=v1)put_in[m++]=(struct auto_point){t1,o1};
    } else {
        if(i)put_in[m++]=(struct auto_point){t0,o0};
        if(j<n)put_in[m++]=(struct auto_point){t1,o1};
    }
    open(a,l);
    cut(a,l,i,j-i);
    for(unsigned q=0;q<m;q++)insert(a,l,i+q,put_in[q].t,put_in[q].v);
    close(a,l);
    DIRTY=1;
    return AV_OK;
}
/* The hand lets go of a lane that is changed on the screen: it plays. */
static void let_go(struct auto_m4 *a,unsigned l) {
    if(WRITING(a,l))finish(a,l,a->pos);
    a->armed[KNOB_OF(l)]&=(uint16_t)~BIT(l);
    if(a->mode!=AUTO_OFF)a->box.hold[KNOB_OF(l)]&=(uint16_t)~BIT(l);
}
/* DRAW: the finger on the timeline, at tick t and height y. first: it came down there. */
#define LINE_Y0(g) ((g)->bottom+17)
#define LINE_H(g) ((g)->top-LINE_Y0(g)-12)
int auto_draw(const struct tl_geo *g,int32_t t,int y,int first) {
    struct auto_m4 *a=box();
    if(!a)return AV_NOTHING;
    unsigned l=a->knob*AUTO_TRACKS+selected(),id=a->box.id[l];
    if(!id)return AV_LEARN_FIRST;
    if(!first && a->drawing!=l+1u)return AV_OK;
    const struct def *f=&DEFS[id];
    int h=LINE_H(g),dy=y-LINE_Y0(g);
    dy=dy<0 ? 0 : dy>h ? h : dy;
    int32_t v=f->min+(int32_t)((float)(f->max-f->min)*(float)dy/(float)h);
    if(f->type==7u)v=(v+(v<0 ? -50 : 50))/100*100;
    if(first)a->drawing=(uint16_t)(l+1u);
    int32_t t0=a->draw_t,v0=a->draw_v;
    int r=AV_OK;
    if(!first && t!=t0) {                       /* a tap, or straight up: only where the line goes on from */
        if(!a->stroke){let_go(a,l);keep(a,l);}  /* UNDO takes the whole stroke */
        r=t>t0 ? span(a,l,t0,v0,t,v,1,a->stroke) : span(a,l,t,v,t0,v0,1,a->stroke ? 2 : 0);
        if(r==AV_OK)a->stroke=1;
    }
    if(first)a->stroke=0;
    if(r==AV_OK){a->draw_t=t;a->draw_v=v;}
    return r;
}
static int undo(struct auto_m4 *a) {               /* the last change, and again: as it was */
    unsigned l=a->undo_lane,c=TRACK_OF(l),at=bound(a,c,a->undo_id);
    if(!a->has_undo || c!=selected() || (at!=KNOB_OF(l) && at<AUTO_PARAMS))return AV_NOTHING;
    let_go(a,l);
    unsigned n=a->box.n[l],m=a->undo_n;
    uint16_t id=a->box.id[l];
    open(a,l);
    for(unsigned i=0;i<n || i<m;i++) {
        struct auto_point p=a->box.p[l][i];
        a->box.p[l][i]=a->undo[i];a->undo[i]=p;
    }
    a->box.n[l]=(uint16_t)m;a->undo_n=(uint16_t)n;
    a->box.id[l]=a->undo_id;a->undo_id=id;
    close(a,l);
    a->last[l]=value(a,l);a->knob=KNOB_OF(l);
    DIRTY=1;
    return AV_BACK;
}
#define A2 __attribute__((section(".cave2"),noinline))   /* auto4's second area (auto4.ld) */
/* ------------------------------------------------------------ with the clips (step 126)
 * COPY, CUT, PASTE, RIPL and MOVE take the points along, all four knobs of a
 * track. Only a lane with points in the range travels: a clip under a long
 * even line takes nothing with it and leaves nothing behind. */
A2 static int32_t left_of(const struct auto_m4 *a,unsigned l,int32_t t) {   /* the value just before t: of a step there the first */
    const struct auto_point *p=a->box.p[l];
    unsigned n=a->box.n[l],i=after(a,l,t-1);
    if(!i)return p[0].v;
    if(i==n)return p[n-1u].v;
    return between(p[i-1u].t,p[i-1u].v,p[i].t,p[i].v,t);
}
A2 static int inside(const struct auto_m4 *a,unsigned l,int32_t t0,int32_t t1) {return a->box.n[l] && after(a,l,t1-1)>after(a,l,t0-1);}
/* The lane from t0 to t1, ticks from t0. */
A2 static unsigned take_out(const struct auto_m4 *a,unsigned l,int32_t t0,int32_t t1,struct auto_point *q) {
    unsigned m=0;
    q[m++]=(struct auto_point){0,value_at(a,l,t0)};
    for(unsigned i=after(a,l,t0),j=after(a,l,t1-1);i<j;i++)q[m++]=(struct auto_point){a->box.p[l][i].t-t0,a->box.p[l][i].v};
    q[m++]=(struct auto_point){t1-t0,left_of(a,l,t1)};
    return m;
}
/* q's m points at t0..t0+len; before and after it as it was. An empty lane:
 * what the knob has now, with ends 0 nothing. 0: no room. */
A2 static int fill(struct auto_m4 *a,unsigned l,int32_t t0,int32_t len,const struct auto_point *q,unsigned m,int ends) {
    unsigned n=a->box.n[l],i=after(a,l,t0-1),j=after(a,l,t0+len);
    if(n-(j-i)+m+2u>AUTO_MAX){a->say=SAY_FULL;return 0;}
    int32_t o0=n ? left_of(a,l,t0) : ends ? value(a,l) : q[0].v,o1=n ? value_at(a,l,t0+len) : ends ? value(a,l) : q[m-1u].v;
    unsigned pre=o0!=q[0].v,post=o1!=q[m-1u].v,add=pre+m+post;
    struct auto_point *p=a->box.p[l];
    open(a,l);
    if(add>j-i)for(unsigned k=n;k>j;k--)p[k-1u+add-(j-i)]=p[k-1u];
    else for(unsigned k=j;k<n;k++)p[k-(j-i)+add]=p[k];
    a->box.n[l]=(uint16_t)(n-(j-i)+add);
    if(pre)p[i++]=(struct auto_point){t0,o0};
    for(unsigned k=0;k<m;k++)p[i++]=(struct auto_point){t0+q[k].t,q[k].v};
    if(post)p[i]=(struct auto_point){t0+len,o1};
    close(a,l);
    DIRTY=1;
    return 1;
}
/* t0..t1 goes and the rest closes up; with len room for it opens at t0 instead. */
A2 static void slide(struct auto_m4 *a,unsigned l,int32_t t0,int32_t t1,int32_t len) {
    unsigned n=a->box.n[l],i=after(a,l,t0-1),j=len ? i : after(a,l,t1);
    if(!n || i==n || n+2u>AUTO_MAX)return;
    int32_t by=len ? len : t0-t1,v0=left_of(a,l,t0),v1=len ? v0 : value_at(a,l,t1);
    int rest=j<n;
    open(a,l);
    cut(a,l,i,j-i);
    for(unsigned k=i;k<a->box.n[l];k++)a->box.p[l][k].t+=by;
    if(i || (!len && v0!=v1))insert(a,l,i++,t0,v0);
    if(rest && (len ? i : v0!=v1))insert(a,l,i,len ? t0+len : t0,v1);
    close(a,l);
    DIRTY=1;
}
/* A lane put aside in h, the oldest edits out when it is full. */
A2 static int aside(struct auto_hist *h,uint32_t g,unsigned l,unsigned id,const struct auto_point *q,unsigned m) {
    if(m>AUTO_KEPT)return 0;
    while(h->n && (h->n==sizeof h->e/sizeof *h->e || h->used+m>AUTO_KEPT)) {
        unsigned k=0,at;
        while(k<h->n && h->e[k].g==h->e[0].g)k++;
        if(h->e[0].g==g)return 0;                  /* one edit fills it */
        at=k<h->n ? h->e[k].at : h->used;
        for(unsigned i=at;i<h->used;i++)h->p[i-at]=h->p[i];
        for(unsigned i=k;i<h->n;i++){h->e[i-k]=h->e[i];h->e[i-k].at-=at;}
        h->n-=k;h->used-=at;
    }
    h->e[h->n++]=(struct auto_piece){g,(uint16_t)l,(uint16_t)id,(uint16_t)m,0,h->used};
    for(unsigned i=0;i<m;i++)h->p[h->used++]=q[i];
    return 1;
}
A2 static void restore(struct auto_m4 *a,const struct auto_hist *h,const struct auto_piece *x) {
    unsigned l=x->lane;
    let_go(a,l);
    open(a,l);
    for(unsigned i=0;i<x->n;i++)a->box.p[l][i]=h->p[x->at+i];
    a->box.n[l]=x->n;a->box.id[l]=x->id;
    close(a,l);
    a->last[l]=value(a,l);
    DIRTY=1;
}
/* Lane l before edit g changes it: once per edit. */
A2 static void note(struct auto_m4 *a,uint32_t g,unsigned l) {
    struct auto_hist *h=&a->more->undo;
    let_go(a,l);
    for(unsigned k=h->n;k && h->e[k-1u].g==g;k--)if(h->e[k-1u].lane==l)return;
    aside(h,g,l,a->box.id[l],a->box.p[l],a->box.n[l]);
}
/* The points the lanes travel with, from another knob or track: the knob of
 * track c that has the parameter, else a free one gets it; none: AUTO_PARAMS. */
A2 static unsigned knob_for(struct auto_m4 *a,uint32_t g,unsigned c,unsigned k,unsigned id) {
    unsigned at=bound(a,c,id);
    if(at<AUTO_PARAMS)return at;
    for(unsigned i=0;i<AUTO_PARAMS;i++) {
        unsigned q=i ? i-(i<=k) : k,l=q*AUTO_TRACKS+c;   /* the same knob first */
        if(!q || a->box.id[l])continue;
        note(a,g,l);
        open(a,l);a->box.id[l]=(uint16_t)id;close(a,l);
        a->last[l]=value(a,l);
        return q;
    }
    return AUTO_PARAMS;
}
/* b: the end of the range; PASTE: the track, or -1 for those it came from;
 * ROOM: how much; BACK, AGAIN (UNDO, REDO): the edit taken back, g what it is noted as. */
A2 void auto_clip(unsigned op,uint32_t tracks,int32_t t0,int32_t b,uint32_t g) {
    struct auto_m4 *a=box();
    struct auto_more *m=a ? a->more : 0;
    if(!m)return;
    a->has_undo=0;                                 /* the view's UNDO is of the lanes before */
    if(op==AC_BACK || op==AC_AGAIN) {
        struct auto_hist *from=op==AC_BACK ? &m->undo : &m->redo,*to=op==AC_BACK ? &m->redo : &m->undo;
        uint32_t was=(uint32_t)b;
        while(from->n && from->e[from->n-1u].g>was){from->n--;from->used=from->e[from->n].at;}   /* of edits that are gone */
        while(from->n && from->e[from->n-1u].g==was) {
            struct auto_piece *x=&from->e[--from->n];
            aside(to,g,x->lane,a->box.id[x->lane],a->box.p[x->lane],a->box.n[x->lane]);
            restore(a,from,x);
            from->used=x->at;
        }
        return;
    }
    if(op==AC_COPY){m->board.n=m->board.used=0;m->board_len=b-t0;m->board_all=g;}
    if(op==AC_PASTE) {
        for(unsigned i=0;i<m->board.n;i++) {
            const struct auto_piece *x=&m->board.e[i];
            unsigned c=b<0 ? TRACK_OF(x->lane) : (unsigned)b,k=knob_for(a,g,c,KNOB_OF(x->lane),x->id);
            if(k==AUTO_PARAMS)continue;
            note(a,g,k*AUTO_TRACKS+c);
            fill(a,k*AUTO_TRACKS+c,t0,m->board_len,&m->board.p[x->at],x->n,1);
        }
        return;
    }
    for(unsigned l=0;l<AUTO_LANES;l++) {
        if(!(tracks>>TRACK_OF(l)&1u) || !a->box.n[l])continue;
        if(op==AC_COPY){if(inside(a,l,t0,b))aside(&m->board,1,l,a->box.id[l],m->tmp,take_out(a,l,t0,b,m->tmp));continue;}
        if(op==AC_CUT && !inside(a,l,t0,b))continue;
        note(a,g,l);
        if(op==AC_CUT)span(a,l,t0,0,b,0,0,0);
        else slide(a,l,t0,b,op==AC_ROOM ? b : 0);
    }
}
/* MOVE: the clip was at t0..t1 before this turn of the knob, now it starts at
 * to. Every step begins again from how the lanes were when the turn began, so
 * what it only passes over stays. */
A2 void auto_move(unsigned c,int32_t t0,int32_t t1,int32_t to,uint32_t g) {
    struct auto_m4 *a=box();
    struct auto_more *m=a ? a->more : 0;
    if(!m || c>=AUTO_TRACKS)return;
    a->has_undo=0;
    if(m->move_g!=g){m->move_g=g;m->move_a=t0;m->move_b=t1;}
    for(unsigned l=c;l<AUTO_LANES;l+=AUTO_TRACKS) {
        struct auto_hist *h=&m->undo;
        unsigned k=h->n;
        while(k && h->e[k-1u].g==g && h->e[k-1u].lane!=l)k--;
        if(k && h->e[k-1u].g==g)restore(a,h,&h->e[k-1u]);
        if(!inside(a,l,m->move_a,m->move_b) || to==m->move_a)continue;
        note(a,g,l);
        unsigned n=take_out(a,l,m->move_a,m->move_b,m->tmp);
        if(span(a,l,m->move_a,0,m->move_b,0,0,0)!=AV_OK)continue;
        fill(a,l,to,m->move_b-m->move_a,m->tmp,n,0);
    }
}
int auto_view_op(unsigned op,unsigned k,int d) {
    struct auto_m4 *a=box();
    if(!a)return AV_NOTHING;
    if(op==AV_LEARNING)return a->learn!=0;
    if(op==AV_UNDO)return undo(a);
    if(op==AV_CURVE) {                          /* the track's next or previous curve; a free knob has none */
        do a->knob=(a->knob+(d>0 ? 1u : AUTO_PARAMS-1u))%AUTO_PARAMS;
        while(!a->box.id[a->knob*AUTO_TRACKS+selected()] && a->knob);
        a->learn=0;
        return AV_OK;
    }
    if(op<=AV_HOME)a->knob=k&3u;
    unsigned l=a->knob*AUTO_TRACKS+selected(),id=a->box.id[l];
    const struct def *f=&DEFS[id];
    int32_t range=f->max-f->min;
    if(op==AV_LEARN) {
        if(a->learn){a->learn=0;return AV_OK;}
        if(!a->knob)return AV_FIXED;
        a->learn=a->knob+1u;learn_look(a,selected());
        return AV_OK;
    }
    if(op==AV_COPY || op==AV_PASTE) {           /* one curve: IN to OUT, and at the cursor, also as another parameter */
        struct auto_more *m=a->more;
        struct transport t={0,0,0,0,0,0,0,{0}};
        T_READ(SES,&t);
        if(!m || !id)return AV_NOTHING;
        if(op==AV_COPY) {
            if(t.out<=t.in || t.in<0 || t.out>0x3fffffff)return AV_NO_RANGE;
            if(!a->box.n[l])return AV_NOTHING;
            m->one_n=take_out(a,l,(int32_t)t.in,(int32_t)t.out,m->one);
            m->one_len=(int32_t)(t.out-t.in);m->one_id=id;
            return AV_COPIED;
        }
        if(!m->one_n || t.cursor<0 || t.cursor>0x3fffffff-m->one_len)return AV_NOTHING;
        const struct def *o=&DEFS[m->one_id];
        for(unsigned i=0;i<m->one_n;i++) {
            m->tmp[i]=m->one[i];
            if(m->one_id!=id)m->tmp[i].v=f->min+(int32_t)((float)(m->one[i].v-o->min)*(float)range/(float)(o->max-o->min));
        }
        let_go(a,l);keep(a,l);
        return fill(a,l,(int32_t)t.cursor,m->one_len,m->tmp,m->one_n,1) ? AV_PASTED : AV_FULL;
    }
    if(op==AV_CLEAR) {                          /* between IN and OUT; without a range all of the knob's */
        int64_t in=*(const int64_t *)(SES+0x73f0u),out=*(const int64_t *)(SES+0x73f8u);
        int part=out>in && in>=0 && out<0x3fffffff;
        if(!a->box.n[l])return AV_NOTHING;
        let_go(a,l);
        if(part && after(a,l,(int32_t)in-1)==after(a,l,(int32_t)out))return AV_NOTHING;
        keep(a,l);
        if(part)return span(a,l,(int32_t)in,0,(int32_t)out,0,0,0)==AV_OK ? AV_RANGE : AV_FULL;
        open(a,l);a->box.n[l]=0;close(a,l);
        DIRTY=1;
        return AV_CLEARED;
    }
    if(op==AV_TOUCH){if(a->learn && a->knob)a->learn=a->knob+1u;return AV_OK;}
    if(a->learn==a->knob+1u) {
        if(op==AV_TURN)choose(a,l,d>0 ? 1 : -1);
        return AV_OK;
    }
    if(!id)return AV_LEARN_FIRST;
    if(op==AV_HOME) {                           /* twice quickly: 0; the gate off; not a frequency, Q or an insert's */
        if(f->type<10u && (id<0x1bbu || id>0x1bdu))set_value(l,id,id==0x1aeu ? f->min : f->home);
    }
    else if(op==AV_TURN) {
        int32_t step=f->type==7u ? 200 : range/200;
        set_value(l,id,GET(track(TRACK_OF(l)),id)+d*step);
    }
    return AV_OK;
}
/* A knob dragged on the screen. d: thousandths of its range since the last
 * time; what is left under a step of the value is kept in rest. */
int auto_view_drag(unsigned k,int d,int32_t *rest) {
    struct auto_m4 *a=box();
    if(!a)return AV_NOTHING;
    a->knob=k&3u;
    unsigned l=a->knob*AUTO_TRACKS+selected(),id=a->box.id[l];
    if(a->learn==a->knob+1u)return AV_OK;
    if(!id)return AV_LEARN_FIRST;
    const struct def *f=&DEFS[id];
    int32_t unit=f->type==7u ? 100 : 1,sum=*rest+d*((f->max-f->min)/unit),n=sum/1000;
    *rest=sum-n*1000;
    if(n)set_value(l,id,GET(track(TRACK_OF(l)),id)+n*unit);
    return AV_OK;
}
/* Is the view to be drawn again? Bit 0: what it shows changed (12 times a
 * second at most); bit 1: the buttons, on any page. */
/* The chosen curve's name, for a button of 8 letters. */
void auto_curve(char *out) {
    struct auto_m4 *a=box();
    char t[24];
    t[0]=0;
    if(a)name(t,a->box.id[a->knob*AUTO_TRACKS+selected()]);
    unsigned i=0;
    for(const char *s=t;i<8u && *s;s++)if(*s!=' ' || t[3]!=' ')out[i++]=*s;     /* EQ1GAIN: with the space too wide */
    out[i]=0;
}
unsigned auto_view_due(int shown) {
    struct auto_m4 *a=box();
    if(!a)return 0;
    unsigned r=0,c=selected(),face=1u|a->mode<<1|(a->learn!=0)<<3|a->knob<<4|c<<6|(uint32_t)a->box.id[a->knob*AUTO_TRACKS+c]<<10;
    if(face!=a->face){a->face=face;r=2u;}
    if(!shown) {                                /* the marks of auto_marks: which tracks, and their ends while written */
        uint32_t m=a->mode==AUTO_OFF,w=0;
        for(unsigned k=0;k<AUTO_PARAMS;k++){m=m*31u+a->box.has[k];w|=a->writing[k];}
        for(unsigned l=0;l<12u;l++)m+=a->box.seq[l];
        if(w)m=m*31u+NOW/500u;
        if(m!=a->marks && NOW-a->painted>=300u){a->marks=m;a->painted=NOW;r|=1u;}
        return r;
    }
    if(NOW-a->painted<80u && !r)return r;
    uint32_t sum=c|a->knob<<4|a->learn<<6|(a->learn ? NOW/300u&1u : 0u)<<9;
    for(unsigned k=0;k<AUTO_PARAMS;k++) {
        unsigned l=k*AUTO_TRACKS+c;
        sum=sum*31u+a->box.id[l];
        if(a->box.id[l])sum=sum*31u+(uint32_t)value(a,l);
        sum=sum*31u+(WRITING(a,l)!=0)+2u*((a->armed[k]&BIT(l))!=0);
        if(k==a->knob)sum=sum*31u+((const volatile uint8_t *)a->box.seq)[l]+((uint32_t)a->box.n[l]<<8);
    }
    if(sum!=a->drawn){a->drawn=sum;a->painted=NOW;r|=1u;}
    return r;
}
#define FILL ((void (*)(const int *,unsigned,void *))0x0813647fu)
#define FRAME ((void (*)(const int *,unsigned,void *))0x081363f1u)
#define FORMAT ((void (*)(uint8_t *))0x081278b1u)   /* a stock knob widget's value as text, by its kind */
void cv_knob(void *surface,int cx,int cy,float f,float mark);   /* clip4, --defsym */
void stock_text(void *surface,int cx,int y,const char *t);
static void box_at(void *surface,int x,int y,int w,int h,unsigned color) {
    int r[4]={x,y,w,h};
    if(w>0 && h>0)FILL(r,color,surface);
}
/* As stock writes it next to the knob: the widget gets the kind and the value a moment. */
static const char *value_text(uint8_t *w,unsigned kind,int32_t v) {
    uint8_t k=w[0x96],on=w[0x3c8];
    int32_t was=*(int32_t *)(w+0x98);
    w[0x96]=(uint8_t)kind;w[0x3c8]=1;*(int32_t *)(w+0x98)=v;
    FORMAT(w);
    w[0x96]=k;w[0x3c8]=on;*(int32_t *)(w+0x98)=was;
    return (const char *)w+0xa0+0x31;
}
void auto_view_paint(void *surface,const struct tl_geo *g,const struct auto_field *f) {
    struct auto_m4 *a=box();
    if(!a)return;
    unsigned c=selected(),l=a->knob*AUTO_TRACKS+c,id=a->box.id[l];
    if(id) {                                    /* the knob's line over the timeline */
        const struct def *d=&DEFS[id];
        int y0=LINE_Y0(g),h=LINE_H(g),was=-1,n=a->box.n[l];
        unsigned color=!n ? 9u : WRITING(a,l) ? 6u : a->mode==AUTO_OFF ? 22u : 20u;   /* grey: nothing written; red: being written */
        float px=(float)g->span/(float)g->width,py=(float)h/(float)(d->max-d->min);
        int32_t now=value(a,l);
        for(int x=0;x<g->width;x++) {
            int32_t v=n ? value_at(a,l,g->start+(int32_t)((float)x*px)) : now;
            int y=y0+(int)((float)(limit(id,v)-d->min)*py);
            if(was<0)was=y;
            box_at(surface,g->x0+x,y<was ? y : was,1,(y<was ? was-y : y-was)+2,color);
            was=y;
        }
    }
    if(!f->w)return;
    box_at(surface,f->x,f->y,f->w,f->h,2u);
    int cw=f->w/2,ch=f->h/2;
    for(unsigned k=0;k<AUTO_PARAMS;k++) {       /* 0 upper left, 1 lower left, 2 upper right, 3 lower right */
        unsigned q=k*AUTO_TRACKS+c,i=a->box.id[q];
        int x=f->x+(int)(k>>1)*cw,y=f->y+(k&1u ? 0 : ch),cx=x+cw/2,cy=y+ch/2-3;
        const struct def *d=&DEFS[i];
        char t[20];
        if(k==a->knob){int r[4]={x+1,y+1,cw-2,ch-2};FRAME(r,4u,surface);}
        if(WRITING(a,q) || a->armed[k]&BIT(q))box_at(surface,x+4,y+ch-10,6,6,6u);   /* a red dot: being written, or will be from Play; yellow: has automation */
        else if(a->box.n[q])box_at(surface,x+4,y+ch-10,6,6,20u);
        name(t,i);
        if(a->learn==k+1u && NOW/300u&1u)cat(t,"LEARN");
        stock_text(surface,cx,cy-16,t);
        if(!i)continue;
        int32_t v=value(a,q);
        cv_knob(surface,cx,cy,(float)(limit(i,v)-d->min)/(float)(d->max-d->min),-1.f);
        stock_text(surface,cx,cy+19,value_text(f->format,d->type,v));
    }
}
/* On the pages 1 and 2: a sparse row of light dots on a track's row, over its
 * takes, from its first point to its last (all four knobs); none in OFF. */
void auto_marks(void *surface,const struct tl_geo *g) {
    struct auto_m4 *a=box();
    if(!a || a->mode==AUTO_OFF)return;
    float px=(float)g->width/(float)g->span;
    for(unsigned c=0;c<AUTO_TRACKS && (int)c<g->rows;c++) {
        int32_t from=0x7fffffff,to=-1;
        for(unsigned l=c;l<AUTO_LANES;l+=AUTO_TRACKS) {
            unsigned n=a->box.n[l];
            if(!n)continue;
            if(a->box.p[l][0].t<from)from=a->box.p[l][0].t;
            if(a->box.p[l][n-1u].t>to)to=a->box.p[l][n-1u].t;
        }
        if(to<g->start || from>=g->start+g->span)continue;
        int xa=from<=g->start ? 0 : (int)((float)(from-g->start)*px),xb=to>=g->start+g->span ? g->width : (int)((float)(to-g->start)*px);
        for(int x=xa;(x<=xb || x==xa) && x<g->width;x+=6)box_at(surface,g->x0+x,g->top-((int)c+1)*(g->row_h+2)+(g->row_h>4 ? 2 : 1),2,1,22u);
    }
}
/* ------------------------------------------------------------ New project, before one is read */
/* The points go, the knobs' parameters stay (a project made from a template). */
static void forget(struct auto_m4 *a) {
    if(a->more)a->more->undo.n=a->more->undo.used=a->more->redo.n=a->more->redo.used=a->more->board.n=a->more->board.used=a->more->one_n=a->more->move_g=0;
}
void auto_wipe(void) {
    struct auto_m4 *a=box();
    if(!a)return;
    for(unsigned l=0;l<AUTO_LANES;l++){open(a,l);a->box.n[l]=0;close(a,l);}
    for(unsigned k=0;k<AUTO_PARAMS;k++)a->writing[k]=a->armed[k]=0;
    a->playing=a->has_undo=a->learn=a->idle=0;
    forget(a);
}
static void reset(struct auto_m4 *a) {
    for(unsigned l=0;l<AUTO_LANES;l++) {
        open(a,l);
        a->box.n[l]=0;a->box.id[l]=l<AUTO_TRACKS ? AUTO_LEVEL : l<2u*AUTO_TRACKS ? PAN : 0u;
        close(a,l);
    }
    for(unsigned k=0;k<AUTO_PARAMS;k++)a->writing[k]=a->armed[k]=0;
    a->mode=AUTO_READ;a->idle=a->drawing=0;a->playing=a->tap=a->learn=a->knob=a->say=0;a->has_undo=0;
    forget(a);
    hold_all(a);
}
void auto_clear(void) {
    struct auto_m4 *a=box();
    if(a)reset(a);
    lfo_reset();
}
/* Once per boot; the heap is not cleared. */
void *auto_boot(void) {
    uint8_t *raw=ALLOC(sizeof(struct auto_m4)+31u,1);
    struct auto_m4 *a=(struct auto_m4 *)(((uint32_t)raw+31u)&~31u);
    if((uint32_t)a<0xc0000000u || (uint32_t)a>=0xc4000000u-sizeof *a)return 0;
    for(uint32_t *p=(uint32_t *)a;p<(uint32_t *)a->box.p;p++)*p=0;
    for(uint32_t *p=(uint32_t *)&a->mode;p<(uint32_t *)a->undo;p++)*p=0;
    a->more=0;
    if(HEAP_END>HEAP_AT && HEAP_END-HEAP_AT>sizeof(struct auto_more)+0x100000u) {   /* only with a megabyte to spare after it */
        struct auto_more *m=(struct auto_more *)ALLOC(sizeof *m,1);
        if((uint32_t)m>=0xc0000000u && (uint32_t)m<0xc4000000u-sizeof *m)a->more=m;
    }
    reset(a);
    barrier();
    lfo_boot(&a->box);
    a->box.magic=AUTO_MAGIC;
    return a;
}

/* ------------------------------------------------------------ The project
 * <autom><lane track="0" param="4" knob="0"><p d="ticks value ticks value .."/>..
 * Ticks count from the point before. A lane without points: a knob's
 * parameter, when it is not the one a new project has. Without knob (step
 * 121): the Level. */
static void *element(void *node) {return node ? (*(void *(**)(void *))*(void **)node)(node) : 0;}
static void set_int(void *e,const char *name,int v) {void *x=X_ATTR(e,name);if(x)X_SETINT(x,v);}
static int get_int(void *e,const char *name) {int v=-1;void *x=X_FIND(e,name);return x && X_QUERY(x,&v)==0 ? v : -1;}
void *auto_element(void *node) {return element(node);}
void auto_set_int(void *e,const char *name,int v) {set_int(e,name,v);}
int auto_get_int(void *e,const char *name) {return get_int(e,name);}
static char *number(char *d,int32_t v) {
    char r[11];unsigned n=0;
    uint32_t u=v<0 ? 0u-(uint32_t)v : (uint32_t)v;
    if(v<0)*d++='-';
    do{r[n++]=(char)('0'+u%10u);u/=10u;}while(u);
    while(n)*d++=r[--n];
    return d;
}
static int is_new(const struct auto_m4 *a,unsigned l) {
    return !a->box.n[l] && a->box.id[l]==(l<AUTO_TRACKS ? AUTO_LEVEL : l<2u*AUTO_TRACKS ? PAN : 0u);
}
void auto_save(void *session,void *doc) {
    struct auto_m4 *a=box();
    unsigned c=0;
    lfo_save(session,doc);
    while(a && c<AUTO_LANES && is_new(a,c))c++;
    if(!a || c==AUTO_LANES)return;
    void *root=element(X_INSERT(session,X_NEW(doc,"autom")));
    for(c=0;root && c<AUTO_LANES;c++) {
        unsigned n=a->box.n[c];
        if(is_new(a,c))continue;
        void *lane=element(X_INSERT(root,X_NEW(doc,"lane")));
        if(!lane)continue;
        set_int(lane,"track",(int)TRACK_OF(c));set_int(lane,"param",(int)a->box.id[c]);set_int(lane,"knob",(int)KNOB_OF(c));
        int32_t t=0;
        for(unsigned i=0;i<n;) {
            char s[128],*d=s;
            while(i<n && d<s+sizeof s-26u) {
                const struct auto_point *p=&a->box.p[c][i++];
                if(d!=s)*d++=' ';
                d=number(d,p->t-t);*d++=' ';d=number(d,p->v);
                t=p->t;
            }
            *d=0;
            void *e=element(X_INSERT(lane,X_NEW(doc,"p")));
            void *x=e ? X_ATTR(e,"d") : 0;
            if(x)X_SETSTR(x,s);
        }
    }
}
static int next_number(const char **s,int32_t *out) {
    const char *p=*s;
    int minus=0;
    int32_t v=0;
    while(*p==' ')p++;
    if(*p=='-'){minus=1;p++;}
    if(*p<'0' || *p>'9')return 0;
    while(*p>='0' && *p<='9' && v<0x3fffffff/10)v=v*10+(*p++-'0');
    *out=minus ? -v : v;*s=p;
    return 1;
}
/* session: the project's <session>, or 0. */
void auto_load(void *session) {
    auto_clear();
    lfo_load(session);
    struct auto_m4 *a=box();
    void *root=a && session ? X_FIRST(session,"autom") : 0;
    for(void *lane=root ? X_FIRST(root,"lane") : 0;lane;lane=X_NEXT(lane,"lane")) {
        unsigned c=(unsigned)get_int(lane,"track"),id=(unsigned)get_int(lane,"param"),n=0;
        int k=get_int(lane,"knob");
        if(id==AUTO_LEVEL)k=0;
        if(c>=AUTO_TRACKS || k<0 || k>=(int)AUTO_PARAMS || !known(id) || (!k && id!=AUTO_LEVEL))continue;
        unsigned at=bound(a,c,id);
        if(at<AUTO_PARAMS && at!=(unsigned)k) {  /* the knob it has in a new project: another has it here */
            if(a->box.n[at*AUTO_TRACKS+c])continue;
            open(a,at*AUTO_TRACKS+c);a->box.id[at*AUTO_TRACKS+c]=0;close(a,at*AUTO_TRACKS+c);
        }
        c+=(unsigned)k*AUTO_TRACKS;
        if(a->box.n[c])continue;
        struct auto_point *p=a->box.p[c];
        int32_t t=0,dt,v;
        open(a,c);
        a->box.id[c]=(uint16_t)id;
        for(void *e=X_FIRST(lane,"p");e;e=X_NEXT(e,"p")) {
            void *x=X_FIND(e,"d");
            const char *s=x ? X_STR((uint8_t *)x+16) : 0;
            while(s && n<AUTO_MAX && next_number(&s,&dt) && next_number(&s,&v)) {
                if(dt<0 || dt>0x3fffffff-t)break;
                t+=dt;
                p[n].t=t;p[n++].v=limit(id,v);
            }
        }
        a->box.n[c]=(uint16_t)n;
        close(a,c);
    }
}
