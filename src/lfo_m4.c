/* The four LFOs, the interface core's part (LFO.md, step 130): settings,
 * Learn, the project, and the page's drawing. The parameters themselves are
 * never written here: a knob keeps saying the middle, which goes to the
 * audio core with the rest of the LFO's line when it changes. */
#include "lfo_m4.h"
#include "clip_params.h"
#define SES ((uint8_t *)0x300173d0u)
#define DIRTY (SES[0x73a1])
#define GET ((int (*)(const void *,unsigned))0x08120235u)
#define PUT ((void (*)(void *,unsigned,int))0x08120265u)
#define ALLOC ((uint8_t *(*)(unsigned,unsigned))0x08103129u)
#define NOW (*(volatile uint32_t *)0x3001eb3cu)
#define MAIN_SET (SES+0xe78u)
#define X_NEW ((void *(*)(void *,const char *))0x08107b17u)
#define X_INSERT ((void *(*)(void *,void *))0x08106c93u)
#define X_FIRST ((void *(*)(void *,const char *))0x08106ae9u)
#define X_NEXT ((void *(*)(void *,const char *))0x08106b2bu)
#define FILL ((void (*)(const int *,unsigned,void *))0x0813647fu)
#define FRAME ((void (*)(const int *,unsigned,void *))0x081363f1u)
struct def {uint16_t id;uint8_t type,pad;const char *name;uint32_t text;int32_t home,min,max;uint32_t xml;};
#define DEFS (*(const struct def *volatile *)0x3001eb30u)
void cv_knob(void *surface,int cx,int cy,float f,float mark);   /* clip4, --defsym */
void stock_text(void *surface,int cx,int y,const char *t);

static const uint16_t ticks[LFO_RATES]={120,160,240,320,480,640,960,1280,1920,3840,7680,11520,15360,30720,61440};
static const char *const rates[LFO_RATES]={"1/32","1/16T","1/16","1/8T","1/8","1/4T","1/4","1/2T","1/2","1 BAR","2 BARS","3 BARS","4 BARS","8 BARS","16 BARS"};
static const char *const shapes[LFO_SHAPES]={"SINE","TRIANGLE","FALL","RISE","SQUARE","RANDOM"};
static const uint8_t old_rate[LFO_OLD_RATES]={2,4,6,8,9,10,12,13};
#define RATE_HOME 9u
#define HZ_HOME 566u               /* 1 Hz */

static struct lfo_m4 *here(void) {
    struct auto_m4 *a=auto_here();
    struct lfo_m4 *l=a ? (struct lfo_m4 *)a->box.lfo : 0;
    return l && l->box.magic==LFO_MAGIC ? l : 0;
}
static void *track(unsigned c) {return SES+0xc08u+c*0x30u;}
static void barrier(void) {__asm volatile("dmb":::"memory");}
static char *cat(char *d,const char *s) {while(*s)*d++=*s++;*d=0;return d;}
static char *num(char *d,unsigned v) {
    char r[8];unsigned n=0;
    do{r[n++]=(char)('0'+v%10u);v/=10u;}while(v);
    while(n)*d++=r[--n];
    *d=0;
    return d;
}
/* 0.02 to 20 Hz, the same step everywhere. */
static float hertz(unsigned x) {
    float y=(float)x*.00996578f;                /* log2(1000)/1000 */
    unsigned n=(unsigned)y;
    float r=(y-(float)n)*.6931472f;
    return .02f*(float)(1u<<n)*(1.f+r*(1.f+r*(.5f+r*(.1666667f+r*(.0416667f+r*.0083333f)))));
}
static const struct lfo_set fresh={0,1,1,LFO_SINE,0,0,0,LFO_DEPTH_DEFAULT,0,RATE_HOME,HZ_HOME};
static void reset(struct lfo_m4 *l) {
    for(unsigned i=0;i<LFO_COUNT;i++)l->set[i]=fresh;
    l->sel=l->learn=l->old=l->was_of=0;
}
void lfo_reset(void) {struct lfo_m4 *l=here();if(l)reset(l);}
/* Once per boot, from auto_boot; the heap is not cleared. */
void lfo_boot(struct auto_box *b) {
    uint8_t *raw=ALLOC(sizeof(struct lfo_m4)+31u,1);
    struct lfo_m4 *l=(struct lfo_m4 *)(((uint32_t)raw+31u)&~31u);
    b->lfo=0;
    if((uint32_t)l<0xc0000000u || (uint32_t)l>=0xc4000000u-sizeof *l)return;
    for(uint32_t *p=(uint32_t *)l;p<(uint32_t *)(l+1);p++)*p=0;
    reset(l);
    barrier();
    l->box.magic=LFO_MAGIC;
    barrier();
    b->lfo=(uint32_t)l;
}
/* The LFO's line for the audio core, when anything in it is new. */
static void tell(struct lfo_m4 *l,unsigned i) {
    const struct lfo_set *s=&l->set[i];
    struct lfo_line *to=&l->box.line[i],n;
    /* off, or to another parameter: first off where it is for a moment, with
     * that knob's value as it is now, which the audio core leaves there */
    int on=s->on && s->id,moved=to->id!=s->id || to->track!=s->track;
    if(to->flags&LFO_ON && (!on || moved))l->wait[i]=(NOW+30u)|1u;
    if(l->wait[i] && (int32_t)(NOW-l->wait[i])>=0)l->wait[i]=0;
    unsigned id=l->wait[i] ? to->id : s->id,at=l->wait[i] ? to->track : s->track;
    const struct def *d=&DEFS[id];
    n.seq=n.seq2=to->seq;n.pad=0;
    n.flags=(uint8_t)((on && !l->wait[i] ? LFO_ON : 0)|(s->retrig ? LFO_RETRIG : 0));
    n.shape=s->shape;n.track=(uint8_t)at;n.id=(uint16_t)id;n.depth=s->depth;n.phase=s->phase;
    n.period=s->sync ? ticks[s->rate] : 0;n.inc=s->sync ? 0.f : hertz(s->hz)*(1.f/48000.f);
    n.min=id ? d->min : 0;n.max=id ? d->max : 0;
    n.base=id && id!=AUTO_LEVEL ? GET(track(at),id) : 0;
    const uint32_t *p=(const uint32_t *)&n;
    volatile uint32_t *q=(volatile uint32_t *)to;
    unsigned k=0;
    while(k<8u && p[k]==q[k])k++;
    if(k==8u)return;
    volatile struct lfo_line *v=to;
    uint8_t seq=(uint8_t)(to->seq+1u);
    v->seq=seq;barrier();
    n.seq=seq;                                  /* odd until the rest is there */
    for(k=0;k<8u;k++)q[k]=p[k];
    seq++;
    v->seq2=seq;barrier();
    v->seq=seq;barrier();
}
static void look(struct lfo_m4 *l,unsigned c) {
    unsigned id;
    for(unsigned i=0;i<AUTO_CHOICES && (id=auto_choice(i))!=0;i++)l->seen[c][i]=GET(track(c),id);
}
int lfo_main(struct auto_m4 *a,int busy) {
    struct lfo_m4 *l=here();
    int said=0;
    if(!l)return 0;
    if(l->old && !busy) {                       /* a project from step 120..129: its LFO is LFO 1 */
        l->old=0;
        int t=GET(MAIN_SET,LFO_TRACK);
        if(t>=1 && t<=(int)AUTO_TRACKS) {
            struct lfo_set *s=&l->set[0];
            unsigned r=(unsigned)GET(MAIN_SET,LFO_RATE),h=(unsigned)GET(MAIN_SET,LFO_SHAPE),d=(unsigned)GET(MAIN_SET,LFO_DEPTH);
            s->on=1;s->track=(uint8_t)(t-1);s->id=AUTO_LEVEL;
            s->rate=old_rate[r<LFO_OLD_RATES ? r : LFO_RATE_DEFAULT];
            s->shape=(uint8_t)(h<LFO_SHAPES ? h : LFO_SINE);s->depth=(uint16_t)(d<=1000u ? d : 1000u);
            PUT(MAIN_SET,LFO_TRACK,0);
        }
    }
    if(l->learn && !busy) {                     /* one track per pass */
        unsigned c=l->learn_at=(l->learn_at+1u)%AUTO_TRACKS,id;
        for(unsigned i=0;i<AUTO_CHOICES && (id=auto_choice(i))!=0;i++) {
            int32_t v=GET(track(c),id);
            if(v==l->seen[c][i])continue;
            l->seen[c][i]=v;
            if(auto_plays(a,c,id))continue;
            struct lfo_set *s=&l->set[l->sel];
            s->track=(uint8_t)c;s->id=(uint16_t)id;s->on=1;
            l->learn=0;DIRTY=1;said=1;
            break;
        }
    }
    for(unsigned i=0;i<LFO_COUNT;i++)tell(l,i);
    return said;
}
static char *target(char *d,const struct lfo_set *s,int shorter) {
    if(!s->id)return cat(d,shorter ? "- - -" : "NO TARGET");
    d=num(cat(d,shorter ? "T" : "TRACK "),s->track+1u);
    *d++=' ';
    auto_name(d,s->id);
    while(*d)d++;
    return d;
}
char *lfo_text(char *d) {
    struct lfo_m4 *l=here();
    if(!l)return d;
    d=cat(num(cat(d,"LFO "),l->sel+1u),": ");
    return target(d,&l->set[l->sel],0);
}

/* ------------------------------------------------------------ The page */
static int step(int v,int d,int top) {v+=d;return v<0 ? 0 : v>top ? top : v;}
/* Another target from the page itself, while LEARN is lit: the track, the parameter. */
static void aim(struct lfo_set *s,unsigned k,int d) {
    if(!k){s->track=(uint8_t)step(s->track,d,(int)AUTO_TRACKS-1);if(!s->id)s->id=AUTO_LEVEL;return;}
    int n=0,at=-1;
    for(unsigned id;(id=auto_choice((unsigned)n))!=0;n++)if(id==s->id)at=n;
    s->id=(uint16_t)auto_choice((unsigned)step(at,d,n-1));
}
/* Knobs: 0 RATE, 1 DEPTH, 2 SHAPE, 3 PHASE. How many values each has. */
static int values(const struct lfo_set *s,unsigned k) {return k==0u ? (int)(s->sync ? LFO_RATES : LFO_HZ) : k==1u ? 1001 : k==2u ? (int)LFO_SHAPES : 1000;}
static int now_of(const struct lfo_set *s,unsigned k) {return k==0u ? (s->sync ? s->rate : s->hz) : k==1u ? s->depth : k==2u ? s->shape : s->phase;}
static void change(struct lfo_set *s,unsigned k,int d) {
    int n=values(s,k),v;
    if(k==3u){v=(now_of(s,k)+d)%n;if(v<0)v+=n;}      /* round and round */
    else v=step(now_of(s,k),d,n-1);
    if(k==0u && s->sync)s->rate=(uint16_t)v;
    else if(k==0u)s->hz=(uint16_t)v;
    else if(k==1u)s->depth=(uint16_t)v;
    else if(k==2u)s->shape=(uint8_t)v;
    else s->phase=(uint16_t)v;
    DIRTY=1;
}
/* d: steps of the knob; fast: how many for each, turned quickly. */
int lfo_op(unsigned op,unsigned k,int d,int fast) {
    struct lfo_m4 *l=here();
    if(!l)return AV_NOTHING;
    struct lfo_set *s=&l->set[l->sel];
    k&=3u;
    if(op==LO_TURN) {
        if(l->learn && k<2u){aim(s,k,d);DIRTY=1;return AV_OK;}
        change(s,k,values(s,k)<100 ? d : d*fast*(k==0u ? 4 : k==1u ? 10 : 5));
    }
    else if(op==LO_HOME) {
        if(l->learn && k<2u)return AV_OK;
        if(k==0u){s->rate=RATE_HOME;s->hz=HZ_HOME;}
        else if(k==1u)s->depth=LFO_DEPTH_DEFAULT;
        else if(k==2u)s->shape=LFO_SINE;
        else s->phase=0;
        DIRTY=1;
    }
    else if(op==LO_PICK) {
        int learns=k==l->sel || !l->set[k].id;
        if(k!=l->sel)l->learn=0;
        l->sel=k;s=&l->set[k];
        if(!learns)return AV_OK;
        l->learn^=1u;
        if(l->learn)for(unsigned c=0;c<AUTO_TRACKS;c++)look(l,c);
        else if(s->id){s->on=1;DIRTY=1;}
    }
    else if(op==LO_ON) {
        if(!s->id)return AV_LEARN_FIRST;
        s->on^=1u;DIRTY=1;
    }
    else if(op==LO_CLEAR) {                     /* a free one again, as in a new project */
        l->learn=0;
        if(!s->id) {                            /* again at once: back as it was */
            if(l->was_of!=l->sel+1u)return AV_NOTHING;
            *s=l->was;l->was_of=0;DIRTY=1;
            return AV_UNDONE;
        }
        l->was=*s;l->was_of=l->sel+1u;
        *s=fresh;DIRTY=1;
    }
    else if(op==LO_COPY){l->copy=*s;l->copied=1;return AV_COPIED;}
    else if(op==LO_PASTE) {                     /* the wave, not what it moves: a free one waits for LEARN */
        if(!l->copied)return AV_NOTHING;
        struct lfo_set n=l->copy;
        n.on=s->on;n.track=s->track;n.id=s->id;
        *s=n;DIRTY=1;
        if(!s->id && !l->learn){l->learn=1;for(unsigned c=0;c<AUTO_TRACKS;c++)look(l,c);}
        return AV_PASTED;
    }
    else if(op==LO_SYNC){s->sync^=1u;DIRTY=1;}
    else if(op==LO_RETRIG){s->retrig^=1u;DIRTY=1;}
    return AV_OK;
}
/* Dragged on the screen. d: thousandths of the knob's way since the last time. */
int lfo_drag(unsigned k,int d,int32_t *rest) {
    struct lfo_m4 *l=here();
    if(!l)return AV_NOTHING;
    struct lfo_set *s=&l->set[l->sel];
    int aims=l->learn && k<2u;
    int32_t sum=*rest+d*(aims ? (k ? 24 : 11) : values(s,k)-1),n=sum/1000;
    *rest=sum-n*1000;
    if(n && aims){aim(s,k,n);DIRTY=1;}
    else if(n)change(s,k,n);
    return AV_OK;
}
unsigned lfo_lit(void) {
    struct lfo_m4 *l=here();
    if(!l)return 0;
    const struct lfo_set *s=&l->set[l->sel];
    return (s->on ? LL_ON : 0u)|(s->sync ? LL_SYNC : 0u)|(s->retrig ? LL_RETRIG : 0u);
}
/* Everything the page shows, but the wave's place. */
static uint32_t face(const struct lfo_m4 *l) {
    uint32_t h=lfo_lit()|l->sel<<4|l->learn<<6;
    for(unsigned i=0;i<LFO_COUNT;i++) {
        const uint32_t *p=(const uint32_t *)&l->box.line[i];
        for(unsigned k=1;k<8u;k++)if(k!=5u)h=h*31u+p[k];    /* not seq, not the middle */
        h=h*31u+l->set[i].on+2u*l->set[i].shape+16u*l->set[i].track;
    }
    return h;
}
unsigned lfo_due(void) {
    struct lfo_m4 *l=here();
    if(!l)return 0;
    uint32_t f=face(l),now=NOW;
    unsigned r=0;
    if(f!=l->face){l->face=f;r=3u;}
    else if(now-l->painted>=80u && l->set[l->sel].on)r=1u;      /* the dot moves */
    if(l->learn && now-l->painted>=300u)r|=1u;
    if(r)l->painted=now;
    return r;
}
static void box_at(void *surface,int x,int y,int w,int h,unsigned color) {
    int r[4]={x,y,w,h};
    if(w>0 && h>0)FILL(r,color,surface);
}
/* Stock's text, centred, as wide as it is (stock_text stops at a knob's column). */
static void word(void *surface,int cx,int y,const char *t) {
    int w=((int (*)(const char *))0x08136781u)(t),r[4]={cx-w/4,y,w/2+8,8};
    ((void (*)(const char *,const int *,unsigned,void *))0x08136e8du)(t,r,3u,surface);
}
void box_draw(void *surface,const struct tl_geo *g,unsigned k,const char *name,const char *value,unsigned color,int chosen) {
    int w=BOX_W(g),x=BOX_X0(g)+(int)k*w/4,x1=BOX_X0(g)+(int)(k+1u)*w/4,y=g->top-AUTO_BOX+1,cx=(x+x1)/2;
    box_at(surface,x,y,x1-x,AUTO_BOX,14u);
    box_at(surface,x,y+1,x1-x-1,AUTO_BOX-1,16u);          /* a button's grey, a thin line between two */
    word(surface,cx,y+16,name);
    word(surface,cx,y+7,value);
    if(color)box_at(surface,x+3,y+3,x1-x-7,2,color);
    if(chosen)for(int i=0;i<2;i++){int r[4]={x+i,y+1+i,x1-x-1-2*i,AUTO_BOX-1-2*i};FRAME(r,4u,surface);}
}
static void percent(char *d,unsigned v) {d=num(d,v/10u);*d++='.';d=num(d,v%10u);cat(d,"%");}
static void value_text(char *t,const struct lfo_set *s,unsigned k) {
    if(k==0u && s->sync)cat(t,rates[s->rate]);
    else if(k==0u) {
        unsigned c=(unsigned)(hertz(s->hz)*100.f+.5f);
        t=num(t,c/100u);*t++='.';*t++=(char)('0'+c/10u%10u);if(c<1000u)*t++=(char)('0'+c%10u);
        cat(t," HZ");
    }
    else if(k==1u)percent(t,s->depth);
    else if(k==2u)cat(t,shapes[s->shape]);
    else cat(num(t,(s->phase*360u+500u)/1000u)," DEG");
}
#define CYCLES 8u              /* Random: this many levels in the picture */
void lfo_paint(void *surface,const struct tl_geo *g,const struct auto_field *f) {
    struct lfo_m4 *l=here();
    if(!l)return;
    const struct lfo_set *s=&l->set[l->sel];
    char t[40];
    int x0=g->x0-8,w=g->width+12,top=g->top-AUTO_BOX,low=g->bottom+5;
    for(unsigned i=0;i<LFO_COUNT;i++) {          /* the four boxes: what each moves; a line while it is on */
        char n[8];
        num(cat(n,"LFO "),i+1u);
        char *end=target(t,&l->set[i],1);
        box_draw(surface,g,i,n,l->learn && i==l->sel ? NOW/300u&1u ? "LEARN" : "" : end-t>11 ? t+1 : t,   /* "12 EQ2 FREQ" */
            l->set[i].on ? 5u : l->set[i].id ? 9u : 0u,i==l->sel);
    }
    /* the wave: one cycle (Random: eight), from the knob's value and out */
    int h=top-5-low,mid=s->id==AUTO_LEVEL ? low+h-2 : low+h/2,was=-1,random=s->shape==LFO_RANDOM;
    float amp=(s->id==AUTO_LEVEL ? (float)(h-3) : (float)(h-3)*.5f)*(float)s->depth*.001f,ph=(float)s->phase*.001f;
    const volatile float *shown=l->box.shown;
    float p=shown[l->sel];
    uint32_t c=((const volatile uint32_t *)shown)[4u+l->sel],first=random ? c&~(CYCLES-1u) : 0u;
    if(!(p>=0.f && p<1.f))p=0.f;
    box_at(surface,x0,mid,w,1,1u);
    unsigned color=s->on ? 5u : 9u;
    int dot=(int)((random ? ((float)(c&(CYCLES-1u))+p)*(1.f/(float)CYCLES) : p)*(float)w);
    for(int x=0;x<w;x++) {
        float q=(float)x/(float)w+(random ? 0.f : ph);
        uint32_t n=first;
        if(random){q=q*(float)CYCLES+ph;n+=(uint32_t)q;q-=(float)(uint32_t)q;}
        else if(q>=1.f)q-=1.f;
        float v=lfo_wave(s->shape,q,n);
        int y=mid+(int)((s->id==AUTO_LEVEL ? v-1.f : 2.f*v-1.f)*amp);
        if(was<0)was=y;
        box_at(surface,x0+x,y<was ? y : was,1,(y<was ? was-y : y-was)+2,color);
        was=y;
        if(x==dot && s->on)box_at(surface,x0+x-3,y-2,6,6,15u);
    }
    /* the knobs, as they sit on the box */
    box_at(surface,f->x,f->y,f->w,f->h,2u);
    static const char *const names[4]={"RATE","DEPTH","SHAPE","PHASE"};
    int cw=f->w/2,ch=f->h/2;
    for(unsigned k=0;k<4u;k++) {
        int x=f->x+(int)(k>>1)*cw,y=f->y+(k&1u ? 0 : ch),cx=x+cw/2,cy=y+ch/2-3;
        if(l->learn && k<2u) {
            int n=0,at=0;
            for(unsigned id;(id=auto_choice((unsigned)n))!=0;n++)if(id==s->id)at=n;
            if(NOW/300u&1u){int r[4]={x+1,y+1,cw-2,ch-2};FRAME(r,4u,surface);}
            if(k){if(s->id)auto_name(t,s->id);else cat(t,"- - -");}else num(t,s->track+1u);
            stock_text(surface,cx,cy+19,t);
            stock_text(surface,cx,cy-16,k ? "TARGET" : "TRACK");
            cv_knob(surface,cx,cy,k ? (float)at/(float)(n-1) : (float)s->track*(1.f/11.f),-1.f);
            continue;
        }
        value_text(t,s,k);
        stock_text(surface,cx,cy+19,t);
        stock_text(surface,cx,cy-16,names[k]);
        cv_knob(surface,cx,cy,(float)now_of(s,k)/(float)(values(s,k)-1),-1.f);
    }
}

/* ------------------------------------------------------------ The project
 * <lfos><lfo n="0" on="1" track="2" param="99" .../>.. Only those that are not
 * as in a new project. */
static const char *const keys[10]={"on","sync","retrig","shape","track","param","depth","phase","rate","hz"};
static void pack(const struct lfo_set *s,int *v) {
    const int q[10]={s->on,s->sync,s->retrig,s->shape,s->track,s->id,s->depth,s->phase,s->rate,s->hz};
    for(unsigned i=0;i<10u;i++)v[i]=q[i];
}
void lfo_save(void *session,void *doc) {
    struct lfo_m4 *l=here();
    void *root=0;
    static const int fresh[10]={0,1,1,LFO_SINE,0,0,LFO_DEPTH_DEFAULT,0,RATE_HOME,HZ_HOME};
    for(unsigned i=0;l && i<LFO_COUNT;i++) {
        int v[10];
        unsigned k=0;
        pack(&l->set[i],v);
        while(k<10u && v[k]==fresh[k])k++;
        if(k==10u)continue;
        if(!root)root=auto_element(X_INSERT(session,X_NEW(doc,"lfos")));
        void *e=root ? auto_element(X_INSERT(root,X_NEW(doc,"lfo"))) : 0;
        if(!e)return;
        auto_set_int(e,"n",(int)i);
        for(k=0;k<10u;k++)auto_set_int(e,keys[k],v[k]);
    }
}
void lfo_load(void *session) {
    struct lfo_m4 *l=here();
    if(!l)return;
    reset(l);
    void *root=session ? X_FIRST(session,"lfos") : 0;
    l->old=!root;
    for(void *e=root ? X_FIRST(root,"lfo") : 0;e;e=X_NEXT(e,"lfo")) {
        static const uint16_t top[10]={1,1,1,LFO_SHAPES-1u,AUTO_TRACKS-1u,0xffff,1000,999,LFO_RATES-1u,LFO_HZ-1u};
        int n=auto_get_int(e,"n"),v[10];
        if(n<0 || n>=(int)LFO_COUNT)continue;
        struct lfo_set *s=&l->set[n];
        pack(s,v);
        for(unsigned k=0;k<10u;k++){int x=auto_get_int(e,keys[k]);if(x>=0 && x<=(int)top[k])v[k]=x;}
        unsigned ok=0;
        for(unsigned i=0,id;(id=auto_choice(i))!=0;i++)if(id==(unsigned)v[5])ok=1;
        if(!ok)v[5]=v[0]=0;
        *s=(struct lfo_set){(uint8_t)v[0],(uint8_t)v[1],(uint8_t)v[2],(uint8_t)v[3],(uint8_t)v[4],0,(uint16_t)v[5],(uint16_t)v[6],(uint16_t)v[7],(uint16_t)v[8],(uint16_t)v[9]};
    }
}
