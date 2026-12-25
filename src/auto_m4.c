/* Automation, the interface core's part (AUTOMATION.md): records, keeps,
 * saves and loads the points, and shows the played level on the fader.
 *
 * A move is seen as a stored Level that is not the one this code last saw
 * or set, so the mixer's knob, the screen and a mapped CC (which the audio
 * core reports back) all count the same, and so does a scene.
 *
 * AUTO on: from the first move of a track its level is written over the old
 * points (latch), until Stop or until the song position jumps (a loop starts
 * over, a marker): then the lane plays again and the next move writes again.
 * AUTO off: a move takes the fader over until Stop; nothing is written.
 * The audio core leaves a track alone while its hold bit is set. */
#include "auto_params.h"
#include "loop_params.h"
#define SES ((uint8_t *)0x300173d0u)
#define DIRTY (SES[0x73a1])
#define GET ((int (*)(const void *,unsigned))0x08120235u)
#define PUT ((void (*)(void *,unsigned,int))0x08120265u)
#define POST_UI ((void (*)(void *,void *))0x0813c385u)
#define M7_SEND ((void (*)(void *,unsigned,unsigned,uint32_t))0x08108785u)
#define M7 (*(void *volatile *)0x3000a894u)
#define ALLOC ((uint8_t *(*)(unsigned,unsigned))0x08103129u)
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
#define AUTO_EPS 150.f     /* a point is left out when the line passes it within 0.15 dB */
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
static uint8_t *seq_of(struct auto_m4 *a,unsigned c) {return &a->box.seq[c];}
static void open(struct auto_m4 *a,unsigned c) {++*(volatile uint8_t *)seq_of(a,c);barrier();}
static void close(struct auto_m4 *a,unsigned c) {
    uint16_t m=(uint16_t)(1u<<c);
    if(a->box.n[c])a->box.has[0]|=m;else a->box.has[0]&=(uint16_t)~m;
    barrier();++*(volatile uint8_t *)seq_of(a,c);
}
static void *track(unsigned c) {return SES+0xc08u+c*0x30u;}

/* The first point after t. */
static unsigned after(const struct auto_m4 *a,unsigned c,int32_t t) {
    const struct auto_point *p=a->box.p[c];
    unsigned lo=0,hi=a->box.n[c];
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
static int32_t value_at(const struct auto_m4 *a,unsigned c,int32_t t) {
    const struct auto_point *p=a->box.p[c];
    unsigned n=a->box.n[c],i=after(a,c,t);
    if(!i)return p[0].v;
    if(i==n)return p[n-1u].v;
    return between(p[i-1u].t,p[i-1u].v,p[i].t,p[i].v,t);
}
static int insert(struct auto_m4 *a,unsigned c,unsigned i,int32_t t,int32_t v) {
    struct auto_point *p=a->box.p[c];
    unsigned n=a->box.n[c];
    if(n>=AUTO_MAX){a->full=1;return 0;}
    for(unsigned k=n;k>i;k--)p[k]=p[k-1u];
    p[i].t=t;p[i].v=v;
    a->box.n[c]=(uint16_t)(n+1u);
    return 1;
}
static void cut(struct auto_m4 *a,unsigned c,unsigned i,unsigned count) {
    struct auto_point *p=a->box.p[c];
    unsigned n=a->box.n[c];
    for(unsigned k=i;k+count<n;k++)p[k]=p[k+count];
    a->box.n[c]=(uint16_t)(n-count);
}
/* A point of the hand's at t. Between the anchor and the last point every
 * point left out is within AUTO_EPS of the line. */
static void put(struct auto_m4 *a,unsigned c,int32_t t,int32_t v) {
    struct auto_write *w=&a->w[c];
    struct auto_point *p=a->box.p[c];
    unsigned b=w->i-1u;
    if(p[b].t>=t){p[b].v=v;return;}
    float dt=(float)(t-p[w->a].t),dv=(float)(v-p[w->a].v);
    if(b!=w->a && dt>0.f && dv>=w->lo*dt && dv<=w->hi*dt) {
        p[b].t=t;p[b].v=v;
    } else {
        if(!insert(a,c,w->i,t,v))return;
        w->a=(uint16_t)b;w->i++;
        dt=(float)(t-p[b].t);dv=(float)(v-p[b].v);
        w->lo=-1e9f;w->hi=1e9f;
    }
    float lo=(dv-AUTO_EPS)/dt,hi=(dv+AUTO_EPS)/dt;
    if(lo>w->lo)w->lo=lo;
    if(hi<w->hi)w->hi=hi;
}
/* From the last look to t: the old points there go, the hand's come. */
static void advance(struct auto_m4 *a,unsigned c,int32_t t,int32_t v) {
    struct auto_write *w=&a->w[c];
    struct auto_point *p=a->box.p[c];
    if(t<=w->t && v==w->v)return;
    if(t<w->t)t=w->t;
    open(a,c);
    unsigned n=a->box.n[c],k=w->i;
    while(k<n && p[k].t<=t)k++;
    if(k>w->i){w->ot=p[k-1u].t;w->ov=p[k-1u].v;cut(a,c,w->i,k-w->i);}
    put(a,c,t,v);
    w->t=t;w->v=v;
    close(a,c);
    DIRTY=1;
}
/* The writing ends at t: with old points left after it, the lane goes back
 * to them there; without, the last value stays. */
static void finish(struct auto_m4 *a,unsigned c,int32_t t) {
    struct auto_write *w=&a->w[c];
    a->writing&=(uint16_t)~(1u<<c);
    advance(a,c,t,w->v);
    struct auto_point *p=a->box.p[c];
    if(w->i>=a->box.n[c])return;
    int32_t old=between(w->ot,w->ov,p[w->i].t,p[w->i].v,w->t);
    if(old==w->v)return;
    open(a,c);
    insert(a,c,w->i,w->t,old);
    close(a,c);
}
static void begin(struct auto_m4 *a,unsigned c,int32_t t,int32_t v) {
    struct auto_write *w=&a->w[c];
    struct auto_point *p=a->box.p[c];
    if(a->box.n[c]+4u>AUTO_MAX){a->full=1;return;}
    int32_t old=a->box.n[c] ? value_at(a,c,t) : a->last[c];
    unsigned i=after(a,c,t);
    if(i){w->ot=p[i-1u].t;w->ov=p[i-1u].v;}else{w->ot=t;w->ov=old;}
    open(a,c);
    insert(a,c,i++,t,old);
    insert(a,c,i++,t,v);
    w->i=(uint16_t)i;w->a=(uint16_t)(i-1u);w->t=t;w->v=v;
    close(a,c);
    a->writing|=(uint16_t)(1u<<c);
    DIRTY=1;
}
/* A level set by the hand. The lane may have moved the fader after the
 * audio core got the move: sent again once it lets go. */
static void touched(struct auto_m4 *a,unsigned c,int32_t t,int32_t v) {
    uint16_t m=(uint16_t)(1u<<c);
    if(a->writing&m){advance(a,c,t,v);a->last[c]=v;return;}
    if(!a->on && !a->box.n[c]){a->last[c]=v;return;}
    int was=a->box.hold[0]&m;
    a->box.hold[0]|=m;barrier();
    if(a->on)begin(a,c,t,v);
    a->last[c]=v;
    if(!was && M7)M7_SEND(M7,c,AUTO_LEVEL,(uint32_t)v);
}
static void stop(struct auto_m4 *a,int32_t t) {
    for(unsigned c=0;c<AUTO_TRACKS;c++)if(a->writing>>c&1u)finish(a,c,t);
}
/* The position moved: the end of what was written. A loop: up to its end. */
static int32_t jump_end(const struct auto_m4 *a,int back) {
    void *set=loop_transport_set();
    if(!back || !set || !GET(set,LOOP_ID_ON))return a->pos;
    struct transport t={0,0,0,0,0,0,0,{0}};
    T_READ(SES,&t);
    return t.out>a->pos && t.out-a->pos<MK_NEAR ? (int32_t)t.out : a->pos;
}
static void show(struct auto_m4 *a,unsigned c,int32_t t) {
    int32_t v=value_at(a,c,t);
    v=(v+(v<0 ? -50 : 50))/100*100;             /* 0.1 dB, as the fader shows */
    if(v==a->last[c])return;
    PUT(track(c),AUTO_LEVEL,v);a->last[c]=v;
    uint32_t ev[6]={0x66u,0x08148664u,c,0,0,0};  /* as stock after a knob: the page reads it again */
    POST_UI(SES,ev);
}
/* From the main loop. busy: a project is being loaded. 1: a lane is full. */
int auto_main(int busy) {
    struct auto_m4 *a=box();
    if(!a)return 0;
    uint32_t now=NOW;
    if(now-a->sent>=AUTO_LINK_MS && M7){a->sent=now;M7_SEND(M7,12u,AUTO_LINK,(uint32_t)&a->box);}
    int playing=!busy && SES[0x7408]!=0 && M7;
    if(!playing) {
        if(a->playing) {
            stop(a,a->pos);
            for(unsigned c=0;!busy && c<AUTO_TRACKS;c++)if(a->box.n[c] && !(a->box.hold[0]>>c&1u))show(a,c,a->pos);
        }
        a->playing=0;a->writing=0;a->box.hold[0]=0;
        return 0;
    }
    int64_t at=*(volatile int64_t *)((uint8_t *)M7+0x78b0u);
    int32_t t=at<0 ? 0 : at>0x3fffffff ? 0x3fffffff : (int32_t)at;
    volatile struct loop_line *l=LOOP_LINE;
    if(!a->playing) {
        a->playing=1;a->pos=t;a->shown=now-AUTO_SHOW_MS;a->jump_to=0;
        for(unsigned c=0;c<AUTO_TRACKS;c++)a->last[c]=GET(track(c),AUTO_LEVEL);
    }
    int back=t<a->pos-BACK_TICKS;
    /* a marker jump (loop_m4.h ends the request when the bar is left) */
    int marker=a->jump_to && t/LOOP_BAR!=(int32_t)a->jump_from && t/LOOP_BAR+1==(int32_t)a->jump_to && a->jump_to!=a->jump_from+2u;
    a->jump_to=l->jump_to;a->jump_from=l->jump_from;
    if(back || marker || t>a->pos+FAR_TICKS) {
        uint16_t was=a->writing;
        stop(a,marker && !back ? ((int32_t)(a->pos/LOOP_BAR)+1)*LOOP_BAR : jump_end(a,back));
        a->box.hold[0]&=(uint16_t)~was;          /* they play again */
        a->shown=now-AUTO_SHOW_MS;
        a->pos=t;
    }
    if(t<a->pos)t=a->pos;
    a->pos=t;
    int due=now-a->shown>=AUTO_SHOW_MS && !SES[0x73b3];
    if(due)a->shown=now;
    for(unsigned c=0;c<AUTO_TRACKS;c++) {
        int32_t v=GET(track(c),AUTO_LEVEL);
        if(v!=a->last[c])touched(a,c,t,v);
        else if(a->writing>>c&1u)advance(a,c,t,v);
        if(due && a->box.n[c] && !(a->box.hold[0]>>c&1u))show(a,c,t);
    }
    int full=(int)a->full;
    a->full=0;
    if(full)stop(a,t);
    return full;
}
int auto_is_on(void) {struct auto_m4 *a=box();return a && a->on;}
int auto_is_writing(void) {struct auto_m4 *a=box();return a && a->writing;}
/* AUTO: on or off; off ends what is written, and the hand keeps the fader until Stop. */
void auto_toggle(void) {
    struct auto_m4 *a=box();
    if(!a)return;
    a->on^=1u;
    if(!a->on)stop(a,a->pos);
}
/* The button on EDIT. Two quick taps: AUTO as it was, and the selected
 * track's points are gone; the same again: they are back (until another
 * track's are cleared). 0 toggled, 1 cleared, 2 back, 3 nothing to clear. */
int auto_button(void) {
    struct auto_m4 *a=box();
    if(!a)return 0;
    uint32_t now=NOW;
    int twice=a->tap && now-a->tap<AUTO_TAP_MS;
    a->tap=twice ? 0u : now|1u;
    auto_toggle();
    if(!twice)return 0;
    unsigned c=*(volatile uint16_t *)(SES+0x7398u);
    if(c>=AUTO_TRACKS)return 3;
    if(a->writing>>c&1u)finish(a,c,a->pos);
    struct auto_point *p=a->box.p[c];
    unsigned n=a->box.n[c];
    int put_back=!n && a->has_undo && a->undo_track==c;
    if(!n && !put_back)return 3;
    open(a,c);
    if(put_back) {
        n=a->undo_n;
        for(unsigned i=0;i<n;i++)p[i]=a->undo[i];
        a->box.n[c]=(uint16_t)n;a->has_undo=0;
    } else {
        for(unsigned i=0;i<n;i++)a->undo[i]=p[i];
        a->undo_n=(uint16_t)n;a->undo_track=(uint16_t)c;a->has_undo=1;
        a->box.n[c]=0;
    }
    close(a,c);
    DIRTY=1;
    return put_back ? 2 : 1;
}
/* New project, or before one is read. */
void auto_clear(void) {
    struct auto_m4 *a=box();
    if(!a)return;
    for(unsigned c=0;c<AUTO_TRACKS;c++){open(a,c);a->box.n[c]=0;close(a,c);}
    a->on=a->playing=a->full=a->tap=0;a->writing=a->has_undo=0;a->box.hold[0]=0;
}
/* Once per boot; the heap is not cleared. */
void *auto_boot(void) {
    uint8_t *raw=ALLOC(sizeof(struct auto_m4)+31u,1);
    struct auto_m4 *a=(struct auto_m4 *)(((uint32_t)raw+31u)&~31u);
    if((uint32_t)a<0xc0000000u || (uint32_t)a>=0xc4000000u-sizeof *a)return 0;
    for(uint32_t *p=(uint32_t *)a;p<(uint32_t *)a->box.p;p++)*p=0;
    for(uint32_t *p=(uint32_t *)&a->on;p<(uint32_t *)a->undo;p++)*p=0;
    barrier();
    a->box.magic=AUTO_MAGIC;
    return a;
}

/* ------------------------------------------------------------ The project
 * <autom><lane track="0" param="4"><p d="ticks value ticks value .."/>..
 * Ticks count from the point before. */
static void *element(void *node) {return node ? (*(void *(**)(void *))*(void **)node)(node) : 0;}
static void set_int(void *e,const char *name,int v) {void *x=X_ATTR(e,name);if(x)X_SETINT(x,v);}
static int get_int(void *e,const char *name) {int v=-1;void *x=X_FIND(e,name);return x && X_QUERY(x,&v)==0 ? v : -1;}
static char *number(char *d,int32_t v) {
    char r[11];unsigned n=0;
    uint32_t u=v<0 ? 0u-(uint32_t)v : (uint32_t)v;
    if(v<0)*d++='-';
    do{r[n++]=(char)('0'+u%10u);u/=10u;}while(u);
    while(n)*d++=r[--n];
    return d;
}
void auto_save(void *session,void *doc) {
    struct auto_m4 *a=box();
    if(!a || !a->box.has[0])return;
    void *root=element(X_INSERT(session,X_NEW(doc,"autom")));
    for(unsigned c=0;root && c<AUTO_TRACKS;c++) {
        unsigned n=a->box.n[c];
        if(!n)continue;
        void *lane=element(X_INSERT(root,X_NEW(doc,"lane")));
        if(!lane)continue;
        set_int(lane,"track",(int)c);set_int(lane,"param",(int)AUTO_LEVEL);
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
    struct auto_m4 *a=box();
    void *root=a && session ? X_FIRST(session,"autom") : 0;
    for(void *lane=root ? X_FIRST(root,"lane") : 0;lane;lane=X_NEXT(lane,"lane")) {
        unsigned c=(unsigned)get_int(lane,"track"),n=0;
        if(c>=AUTO_TRACKS || get_int(lane,"param")!=(int)AUTO_LEVEL || a->box.n[c])continue;
        struct auto_point *p=a->box.p[c];
        int32_t t=0,dt,v;
        open(a,c);
        for(void *e=X_FIRST(lane,"p");e;e=X_NEXT(e,"p")) {
            void *x=X_FIND(e,"d");
            const char *s=x ? X_STR((uint8_t *)x+16) : 0;
            while(s && n<AUTO_MAX && next_number(&s,&dt) && next_number(&s,&v)) {
                if(dt<0 || dt>0x3fffffff-t)break;
                t+=dt;
                p[n].t=t;p[n++].v=v<-60000 ? -60000 : v>6000 ? 6000 : v;
            }
        }
        a->box.n[c]=(uint16_t)n;
        close(a,c);
    }
}
