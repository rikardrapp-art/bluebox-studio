/* EDIT pages 1 (TRANSPORT) and 2 (EDIT) (EDIT_PAGE.md). Own M4 payload
 * (src/edit4.ld, 0x0809A800). A on EDIT switches between them (pc_m4.c
 * calls edit_page_flip through LOOP_LINE->spare[0]).
 *
 * Page 1:
 *   START      ┃      IN    S     OUT
 *   [ 9:1  ]   ┃  [ 17:1 ] [E] [ 25:1 ]
 *   [ SNAP ]   ┃  [ PUNCH ]     [ LOOP  ]
 *   [  <   ]   [   MARK   ]     [   >   ]
 *
 * START is the stock PLAY FROM with its Enable in one button: a tap sets it to
 * the play position and turns it on, a tap with the position already there
 * turns it off ("OFF"). Green flag on the timeline.
 *
 * IN and OUT are the stock PUNCH IN / PUNCH OUT points: one range that
 * PUNCH, LOOP and the edits use. PUNCH sets both stock punch enables; LOOP is
 * Loop On (loop_params.h). MARK sets a marker at the play position, or
 * removes the one there; < and > jump to the previous / next marker (< with
 * none before goes to the start): stopped at once, the way a touch on the
 * timeline moves the cursor; playing at the next bar line.
 *
 * Both pages: a tap on the PLAY FROM, IN or OUT value (stock events 0x170,
 * 0x171, 0x172; stock opened a time entry box) sets it to the play position
 * on the SNAP grid. SEL, standing between IN and OUT over the title and value
 * rows, sets IN and OUT to the edges of the take heard under the play
 * position on the selected track. Knobs: 0 zooms the timeline (the whole
 * song, 64, 32, 16, 8, 4 bars; the view follows the play position), 1 moves
 * the cursor by SNAP steps, 2 selects the track (the stock selection, as on
 * the mixer), 3 slides the whole IN-OUT range by SNAP steps, keeping its
 * length. Turning fast takes more SNAP steps per click. Nothing is forced
 * onto bars.
 *
 * Stock EDIT view (built by 0x08130bbc into the UI root at +0x126000, 0x4538
 * bytes, no room left): three column groups at +0x3188/+0x338c/+0x3590
 * (title label +0x34, value button +0xc4, Enable button +0x164). The five
 * buttons (160 bytes each, 0x08138154) are allocated once, together, from the
 * permanent arena; LOOP_LINE->ui_button holds the block. Layout 0x08130e24
 * places the stock columns; this then lays out three rows. The stock punch
 * Enable buttons are unlinked from their column group (stock 0x0813a362), so
 * they are neither drawn nor touched; stock code still sets their state.
 *
 * Transport block: 0x08122418(session, &t) reads cursor, play from, in, out
 * (int64 ticks) and the three enables; 0x08125440(session, &t) stores it,
 * sends it to the M7 and refreshes the page (stock: every column change).
 *
 * Page 2:
 *
 *   SNAP       ┃      IN            OUT
 *   [ 1/16 ]   ┃  [ 17:1  ]     [ 25:1  ]
 *   [SPLIT] [COPY] [ CUT ] [PASTE] [UNDO]
 *   [  <   ]   [   MARK   ]     [   >   ]
 *
 * SPLIT (at the play position), COPY, CUT, PASTE and UNDO act on the selected track (clip_m4.c, POINTER_CLIPS.md).
 *
 * SNAP (Bar, 1/4, 1/8, 1/16, Off; project setting 0x180) is the grid of
 * both pages (knobs, taps, MARK); tap it to step it. Off: exact, knobs step
 * 1/64 note. The PLAY FROM value and Enable, PUNCH and LOOP are unlinked
 * while page 2 shows, SNAP and the edit buttons while page 1 shows. */
/*
 * Page 3, the clip view: two quick taps on SEL (the take at the cursor) or on a take on the timeline open it, A
 * goes back. The timeline shows that take and its neighbours; the knobs are
 * drawn below where the real ones sit, with what they do (clip_view_op,
 * clip_m4.c). The buttons: < and > the take before and after, SNAP, UNDO and
 * the other set of values for the knobs (SET). */
#include <stdint.h>
#include "loop_params.h"
#include "markers_m4.h"
#include "clip_params.h"
static struct edit_state *state(void);
#include "timeline_m4.h"
int clip_button(unsigned which,struct clip_copy *cb);   /* clip4, --defsym */
int clip_view_op(struct clip_view *v,unsigned op,int32_t d);
#define SESSION ((uint8_t *)0x300173d0u)
#define DIRTY (SESSION[0x73a1])
#define BUTTON_BYTES 160u
#define BUTTON_ID 0x14u
#define G_TITLE 0x34u
#define G_VALUE 0xc4u
#define G_ENABLE 0x164u
#define V_BUSY 0x4537u
#define EV_BUTTON 2u
#define EV_KNOB 50u
enum {B_LOOP,B_PUNCH,B_PREV,B_MARK,B_NEXT,B_SEL,B_SNAP,B_COPY,B_CUT,B_PASTE,B_UNDO,B_SPLIT,B_SET,B_COUNT};
#define B_PAGE2 B_COPY            /* from here on: page 2 only */
#define EV_PLAY_VALUE 0x170u      /* stock value buttons: PLAY FROM, IN, OUT */
#define EV_OUT_VALUE  0x172u
/* struct edit_state (clip_params.h) follows the buttons in the same block */
_Static_assert(B_COUNT==EDIT_BUTTONS && BUTTON_BYTES==EDIT_BUTTON_BYTES,"clip4 finds the edit list after the buttons");
#define EV_FIRST 0x178u           /* the stock column buttons are 0x170..0x175 */
#define STOCK_BUILD   ((void *(*)(uint8_t *))0x08130bbdu)
#define STOCK_LAYOUT  ((void (*)(uint8_t *))0x08130e25u)
#define STOCK_EVENT   ((int (*)(uint8_t *,const uint8_t *))0x0813041du)
#define STOCK_NOTIFY  ((int (*)(uint8_t *,const uint8_t *))0x08130ed9u)
#define ALLOC         ((uint8_t *(*)(unsigned,unsigned))0x08103129u)
#define BUTTON_CTOR   ((void (*)(uint8_t *))0x08138155u)
#define BUTTON_RECT   ((void (*)(uint8_t *,const int *))0x08137d05u)
#define ADD_CHILD     ((void (*)(uint8_t *,uint8_t *))0x0813a345u)
#define REMOVE_CHILD  ((void (*)(uint8_t *,uint8_t *))0x0813a363u)
#define BUTTON_TEXT   ((void (*)(uint8_t *,const char *))0x0813820du)
#define BUTTON_STATE  ((void (*)(uint8_t *,unsigned))0x08138221u)
#define LABEL_TEXT    ((void (*)(uint8_t *,const char *))0x0813fe4bu)
#define KNOB_MODEL    ((void (*)(uint8_t *,int))0x0813b695u)
#define T_READ        ((void (*)(uint8_t *,struct transport *))0x08122419u)
#define T_WRITE       ((void (*)(uint8_t *,struct transport *))0x08125441u)
#define EDIT_VIEW ((uint8_t *)LOOP_LINE->spare[1])   /* set when built */
#define COL_PLAY 0x3188u
#define COL_IN   0x338cu
#define COL_OUT  0x3590u
struct transport {int64_t cursor,play_from,in,out;uint8_t play_on,in_on,out_on,pad[5];};
void edit_page_layout(uint8_t *view);

static uint8_t *button(unsigned i) {
    uint32_t base=LOOP_LINE->ui_button;
    return base ? (uint8_t *)base+i*BUTTON_BYTES : 0;
}
static struct edit_state *state(void) {
    uint8_t *b=button(0);
    return b ? (struct edit_state *)(b+B_COUNT*BUTTON_BYTES) : 0;
}
static unsigned tl_zoomed(void) {
    struct edit_state *s=state();
    return s ? s->zoom : 0u;
}
static int32_t *tl_rec(void) {
    struct edit_state *s=state();
    return s ? s->rec : 0;
}
static uint32_t *tl_mute_mask(void) {
    struct edit_state *s=state();
    return s ? &s->tl_mute : 0;
}
/* The timeline: stock adds one clip box per take (clips are takes,
 * POINTER_CLIPS.md); the range is set here for the zoom. */
#define EDIT_REFRESH ((void (*)(uint8_t *))0x081305cdu)
static int64_t clamp_tick(int64_t v) {return v<0 ? 0 : v>0x3fffffff ? 0x3fffffff : v;}
/* Zoom levels in bars (0: the whole song, the stock range). */
#define ZOOMS 6u
static const uint8_t zoom_bars[ZOOMS]={0,64,32,16,8,4};
void edit_timeline_range(uint8_t *tl,const int64_t *start,const int64_t *span) {
    struct edit_state *s=state();
    unsigned z=s && s->zoom<ZOOMS ? s->zoom : 0u;
    tl_rows_fit(tl);(void)span;
    int32_t song=tl_song_end();
    if(s)s->whole=song ? song : 1;
    if(s && s->page==3u) {
        int64_t from=s->cv.start,w=s->cv.span;
        tl_set(tl,&from,&w);
        return;
    }
    if(!z) {                        /* the whole song, and where it plays after its end */
        int64_t w=tl_whole(song);
        tl_set(tl,start,&w);
        return;
    }
    /* a quarter of the view before the play position, from a bar line */
    int32_t pos=(int32_t)clamp_tick(markers_position()),w32=(int32_t)zoom_bars[z]*MK_BAR;
    int32_t f=pos-w32/4;
    int64_t w=w32,from=f<0 ? 0 : f/MK_BAR*MK_BAR;
    tl_set(tl,&from,&w);
}
/* Children are in a doubly linked list: first +24 / next +32, which touch
 * follows, and last +28 / previous +36, which drawing follows. The stock
 * functions keep both; a child left in the first one is invisible but still
 * takes the touches. */
static void unlink(uint8_t *group,uint8_t *child) {REMOVE_CHILD(group,child);}
static void link(uint8_t *group,uint8_t *child) {
    REMOVE_CHILD(group,child);
    ADD_CHILD(group,child);
}
static unsigned snap(void) {
    void *set=loop_transport_set();
    unsigned v=set ? (unsigned)MK_GET(set,SNAP_ID) : 0u;
    return v<SNAP_COUNT ? v : 0u;
}
static int loop_is_on(void) {
    void *set=loop_transport_set();
    return set && MK_GET(set,LOOP_ID_ON)!=0;
}
static void read_t(struct transport *t) {
    uint8_t *p=(uint8_t *)t;
    for(unsigned i=0;i<sizeof *t;i++)p[i]=0;
    T_READ(SESSION,t);
}

/* IN and OUT off the beat: the sixteenth too (stock shows bar:beat). */
static void show_value(unsigned column,int64_t at) {
    char t[16];
    int32_t p=(int32_t)clamp_tick(at);
    if(p%MARKERS_BEAT){tl_position(t,p);BUTTON_TEXT(EDIT_VIEW+column+G_VALUE,t);}
}
static void edit_show(void) {
    if(!button(0))return;
    static const char *const names[SNAP_COUNT]={"BAR","1/4","1/8","1/16","OFF"};
    tl_redraw(EDIT_VIEW+TL_OFFSET);
    BUTTON_STATE(button(B_LOOP),loop_is_on());
    BUTTON_STATE(button(B_SET),state()->cv.set!=0);
    BUTTON_STATE(button(B_PUNCH),SESSION[0x7401] || SESSION[0x7402]);
    BUTTON_TEXT(button(B_SNAP),names[snap()]);
    struct transport t;
    read_t(&t);
    show_value(COL_IN,t.in);show_value(COL_OUT,t.out);
    char v[16];
    tl_position(v,(int32_t)clamp_tick(t.play_from));
    BUTTON_TEXT(EDIT_VIEW+COL_PLAY+G_VALUE,t.play_on ? v : "OFF");
    BUTTON_STATE(EDIT_VIEW+COL_PLAY+G_VALUE,t.play_on!=0);
}

/* Show page 1, 2 or 3: link the page's controls, unlink the others'. */
static void set_page(uint8_t *view,unsigned page) {
    static const uint16_t shown[4]={0,
        1u<<B_LOOP|1u<<B_PUNCH|1u<<B_PREV|1u<<B_MARK|1u<<B_NEXT|1u<<B_SEL|1u<<B_SNAP,
        1u<<B_PREV|1u<<B_MARK|1u<<B_NEXT|1u<<B_SEL|1u<<B_SNAP|1u<<B_COPY|1u<<B_CUT|1u<<B_PASTE|1u<<B_UNDO|1u<<B_SPLIT,
        1u<<B_PREV|1u<<B_NEXT|1u<<B_SNAP|1u<<B_UNDO|1u<<B_SET};
    static const uint16_t cols[3]={COL_PLAY,COL_IN,COL_OUT};
    struct edit_state *s=state();
    if(!s)return;
    for(unsigned i=0;i<3u;i++)(page==3u ? unlink : link)(view,view+cols[i]);
    (page==1u ? link : unlink)(view+COL_PLAY,view+COL_PLAY+G_VALUE);
    for(unsigned i=0;i<B_COUNT;i++)(shown[page]>>i&1u ? link : unlink)(view,button(i));
    LABEL_TEXT(view+COL_PLAY+G_TITLE,page==2u ? "SNAP" : "START");
    s->page=page;
}
static void go_page(uint8_t *view,unsigned page) {
    unsigned from=state()->page;
    set_page(view,page);
    edit_page_layout(view);
    if(from==3u || page==3u)EDIT_REFRESH(view);      /* another range */
    edit_show();
}

/* A on EDIT (pc_m4.c, through LOOP_LINE->spare[0]): the other page; from
 * the clip view back. The caller shows the view again, which draws it. */
void edit_page_flip(void) {
    struct edit_state *s=state();
    uint8_t *view=EDIT_VIEW;
    if(!s || !view)return;
    go_page(view,s->page==3u ? s->cv.back : s->page==2u ? 1u : 2u);
}

/* The tick under x on the timeline. */
static int32_t touch_tick(const struct tl_geo *g,int x) {
    x-=g->x0;
    x=x<0 ? 0 : x>g->width ? g->width : x;
    return g->start+(int32_t)((float)x*(float)g->span/(float)g->width);
}
/* The clip view: a touch moves the cursor, on the SNAP grid. */
static int clip_touch(uint8_t *tl,const int *point) {
    struct tl_geo g;
    if(!tl_geo(tl,&g))return 0;
    struct transport t;
    read_t(&t);
    t.cursor=markers_round(touch_tick(&g,point[0]),snap());
    T_WRITE(SESSION,&t);
    return 0;
}
/* A finger comes down (vtable slot 4, 0x0814b95c; slot 5 follows with every
 * move of it): the second tap within 450 ms at the same place opens the
 * take there in the clip view. */
#define TL_PRESS ((int (*)(uint8_t *,const int *))0x0812f679u)
#define POST_UI  ((void (*)(void *,void *))0x0813c385u)
struct ui_event {uint16_t id,pad;uint32_t type;uint16_t sub,pad2;uint32_t a,b,c;};
TL_SEC static void open_clip(int32_t tick) {
    struct edit_state *s=state();
    if(!clip_view_op(&s->cv,CV_OPEN,tick)){tl_say(TL_MSG_NOTHING);return;}
    s->cv.back=s->page;
    go_page(EDIT_VIEW,3u);
    struct ui_event e={0xceu,0,0x08148664u,0,0,0,0,0};   /* show the view again: all of it is drawn */
    POST_UI(SESSION,&e);
}
int edit_timeline_press(uint8_t *tl,const int *point) {
    int r=TL_PRESS(tl,point);
    struct edit_state *s=state();
    if(!s || s->page==3u)return r;
    struct clip_view *v=&s->cv;
    uint32_t now=TL_NOW;
    int dx=point[0]-v->tap_x,dy=point[1]-v->tap_y;
    int twice=v->tap && now-v->tap<450u && dx>-13 && dx<13 && dy>-13 && dy<13;
    v->tap=twice ? 0u : now|1u;v->tap_x=point[0];v->tap_y=point[1];
    struct tl_geo g;
    if(twice && tl_geo(tl,&g))open_clip(touch_tick(&g,point[0]));
    return r;
}

void *edit_page_build(uint8_t *view) {
    static const char *const text[B_COUNT]={"LOOP","PUNCH","<","MARK",">","SEL","BAR","COPY","CUT","PASTE","UNDO","SPLIT","SET"};
    LOOP_LINE->ui_button=0;
    LOOP_LINE->spare[0]=0;
    STOCK_BUILD(view);
    unsigned bytes=B_COUNT*BUTTON_BYTES+sizeof(struct edit_state);
    uint8_t *b=ALLOC(bytes,1);
    if(!b)return view;
    for(unsigned i=0;i<bytes;i++)b[i]=0;
    for(unsigned i=0;i<B_COUNT;i++) {
        uint8_t *x=b+i*BUTTON_BYTES;
        BUTTON_CTOR(x);
        ADD_CHILD(view,x);
        BUTTON_TEXT(x,text[i]);
        *(uint32_t *)(x+BUTTON_ID)=EV_FIRST+i;
    }
    unlink(view+COL_PLAY,view+COL_PLAY+G_ENABLE);
    unlink(view+COL_IN,view+COL_IN+G_ENABLE);
    unlink(view+COL_OUT,view+COL_OUT+G_ENABLE);
    LABEL_TEXT(view+COL_PLAY+G_TITLE,"START");
    LABEL_TEXT(view+COL_IN+G_TITLE,"IN");
    LABEL_TEXT(view+COL_OUT+G_TITLE,"OUT");
    struct edit_state *s=(struct edit_state *)(b+B_COUNT*BUTTON_BYTES);
    struct clip_store *cs=(struct clip_store *)ALLOC(sizeof(struct clip_store),1);   /* SDRAM */
    if(cs) {
        cs->magic=CLIP_MAGIC;cs->project[0]=0;cs->board_n=cs->group=cs->undo_n=cs->names_n=cs->touched=cs->b_view=cs->b_page=cs->b_last=cs->b_range=0;cs->wav_buf=0;cs->hold=cs->only=cs->mark_on=cs->mark_knob=0;
        for(unsigned n=0;n<32u;n++)cs->marks[n]=0;
        for(unsigned t=0;t<CLIP_TRACKS;t++)cs->b_heard[t]=CLIP_NONE;
        s->store=cs;
    }
    s->page=1;
    for(unsigned i=B_PAGE2;i<B_COUNT;i++)unlink(view,b+i*BUTTON_BYTES);
    LOOP_LINE->ui_button=(uint32_t)b;
    LOOP_LINE->spare[1]=(uint32_t)view;
    LOOP_LINE->spare[0]=(uint32_t)edit_page_flip;
    return view;
}

/* Rects are {x, y from the bottom, width, height}. Below the stock titles,
 * three rows with the stock 1 px gaps. */
#define SEL_W 40
void edit_page_layout(uint8_t *view) {
    STOCK_LAYOUT(view);
    if(!button(0))return;
    const int *play=(const int *)(view+COL_PLAY+G_ENABLE+4);
    const int *out=(const int *)(view+COL_OUT+G_ENABLE+4);
    const int *title=(const int *)(view+COL_PLAY+G_TITLE+4);
    const int *in=(const int *)(view+COL_IN+G_ENABLE+4);
    int bottom=play[1],top=title[1];             /* rows from bottom to top-1 */
    int h=(top-bottom-2)/3,h1=top-bottom-2-2*h;
    int y3=bottom,y2=bottom+h+1,y1=y2+h+1;
    int xp=play[0],wp=play[2],xi=in[0],wi=in[2],xo=out[0],wo=out[2];
    int r[4];
    /* SEL: 40 px wide between the IN and OUT values, over the value row and
     * the titles (about 9 x 13 mm to touch); the values give up 20 px each */
    int ws=SEL_W/2;
    r[0]=xp;r[1]=y1;r[2]=wp;r[3]=h1;BUTTON_RECT(view+COL_PLAY+G_VALUE,r);
    if(state()->page==2u)BUTTON_RECT(button(B_SNAP),r);         /* SNAP: the column on page 2, under START on page 1 */
    else{int q[4]={xp,y2,wp,h};BUTTON_RECT(button(B_SNAP),q);}
    r[0]=xi;r[2]=wi-ws;BUTTON_RECT(view+COL_IN+G_VALUE,r);
    r[0]=xo+ws;r[2]=wo-ws;BUTTON_RECT(view+COL_OUT+G_VALUE,r);
    r[0]=xi+wi-ws+1;r[2]=xo+ws-1-r[0];r[3]=title[1]+title[3]-y1;BUTTON_RECT(button(B_SEL),r);   /* 1 px gaps */
    r[0]=xi;r[1]=y2;r[2]=wi;r[3]=h;BUTTON_RECT(button(B_PUNCH),r);
    r[0]=xo;r[1]=y2;r[2]=wo;r[3]=h;BUTTON_RECT(button(B_LOOP),r);
    r[0]=xp;r[1]=y3;r[2]=wp;r[3]=h;BUTTON_RECT(button(B_PREV),r);
    r[0]=xi;r[1]=y3;r[2]=wi;r[3]=h;BUTTON_RECT(button(B_MARK),r);
    r[0]=xo;r[1]=y3;r[2]=wo;r[3]=h;BUTTON_RECT(button(B_NEXT),r);
    /* over the whole width (290 px), as wide as the words need (12 px a letter) */
    if(state()->page==3u) {          /* the clip view: five buttons, the knobs over them */
        static const uint8_t five[5][2]={{B_PREV,46},{B_SNAP,66},{B_UNDO,66},{B_SET,64},{B_NEXT,0}};
        struct clip_view *v=&state()->cv;
        v->kx=xp;v->ky=y2;v->kw=xo+wo-xp;v->kh=title[1]+title[3]-y2+1;   /* and the row the stock grid hangs down */
        r[0]=xp;r[1]=y3;r[3]=h;
        for(unsigned i=0;i<5u;i++) {
            r[2]=i<4u ? five[i][1] : xo+wo-r[0];
            BUTTON_RECT(button(five[i][0]),r);
            r[0]+=r[2]+1;
        }
        return;
    }
    static const uint8_t row[5][2]={{B_SPLIT,64},{B_COPY,54},{B_CUT,46},{B_PASTE,64},{B_UNDO,0}};
    r[0]=xp;r[1]=y2;r[3]=h;
    for(unsigned i=0;i<5u;i++) {
        r[2]=i<4u ? row[i][1] : xo+wo-r[0];
        BUTTON_RECT(button(row[i][0]),r);
        r[0]+=r[2]+1;
    }
}

/* SEL: IN and OUT on the edges of the take heard at the play position on
 * the selected track (the newest take with Play on there; clips are takes);
 * again: no range. 0: no take there. */
#define ASSET(i) (SESSION+0xef8u+(i)*20u)
static int select_heard(void) {
    unsigned tr=TL_SELECTED;
    if(tr>=CLIP_TRACKS)return 0;
    int64_t pos=markers_position(),a=0,b=0;
    int best=-1;
    for(unsigned i=0;i<1024u;i++) {
        uint8_t *x=ASSET(i);
        const char *name=*(const char *const *)(x+16u);
        if(!name || !name[0] || (unsigned)MK_GET(x,0x164)!=tr || !MK_GET(x,0x16d))continue;
        int s=MK_GET(x,0x166),e=MK_GET(x,0x167),take=MK_GET(x,0x169);
        if(pos>=s && pos<e && take>best){best=take;a=s<0 ? 0 : s;b=e;}   /* a count-in starts before 0 */
    }
    if(b<=a)return 0;
    struct transport t;
    read_t(&t);
    if(t.in==a && t.out==b)a=b=0;                /* selected already: no range */
    t.in=a;t.out=b;
    T_WRITE(SESSION,&t);
    return 1;
}

/* Stopped: the cursor moves now. Playing: the M7 jumps when the play
 * position leaves its bar, keeping its place in the bar (loop_params.h), so
 * gear on MIDI clock stays in time. < goes to the marker before the current
 * bar (or the start), > to the next marker. */
static void jump(int dir) {
    struct transport t;
    read_t(&t);
    if(!SESSION[0x7408]) {
        int64_t to=markers_next(t.cursor,dir);
        if(to<0) {
            if(dir>0)return;
            to=0;
        }
        t.cursor=to;
        T_WRITE(SESSION,&t);
        return;
    }
    int64_t at=markers_position();
    int32_t bar=(int32_t)(at<0 ? 0 : at>0x3fffffff ? 0x3fffffff : at)/MK_BAR;
    int64_t to=markers_next(dir<0 ? (int64_t)bar*MK_BAR : at,dir);
    if(to<0) {
        if(dir>0 || !bar)return;
        to=0;
    }
    volatile struct loop_line *l=LOOP_LINE;
    l->jump_to=0;
    l->jump_from=(uint32_t)bar;
    l->jump_to=(uint32_t)((int32_t)to/MK_BAR)+1u;
}

/* Vtable slot 12 (0x0814b9fc): button events. */
int edit_page_event(uint8_t *view,const uint8_t *ev) {
    unsigned id=*(const uint16_t *)(ev+12);
    int ours=id>=EV_FIRST && id<EV_FIRST+B_COUNT,value=id>=EV_PLAY_VALUE && id<=EV_OUT_VALUE;
    if(!button(0) || *(const uint16_t *)ev!=EV_BUTTON || !(ours || value))
        return STOCK_EVENT(view,ev);
    if(view[V_BUSY])return 0;
    if(value) {                     /* the play position, on the grid */
        struct transport t;
        read_t(&t);
        int64_t at=markers_round(markers_position(),snap());
        if(id==EV_PLAY_VALUE) {     /* START: there and on; already there: off */
            t.play_on=!(t.play_on && t.play_from==at);
            if(t.play_on)t.play_from=at;
        }
        else if(id==EV_OUT_VALUE)t.out=at;
        else t.in=at;
        T_WRITE(SESSION,&t);
        edit_show();
        return 0;
    }
    switch(id-EV_FIRST) {
    case B_LOOP: {
        void *set=loop_transport_set();
        if(!set)break;
        MK_PUT(set,LOOP_ID_ON,!MK_GET(set,LOOP_ID_ON));DIRTY=1;
        break;
    }
    case B_PUNCH: {
        struct transport t;
        read_t(&t);
        uint8_t on=!(t.in_on || t.out_on);
        t.in_on=t.out_on=on;
        T_WRITE(SESSION,&t);
        break;
    }
    case B_COPY: case B_CUT: case B_PASTE: case B_UNDO: case B_SPLIT:
        if(SESSION[0x7408] || SESSION[0x73d7])tl_say(TL_MSG_STOP);
        else if(clip_button(id-EV_FIRST-B_COPY,&state()->copy)){
            if(state()->page==3u)clip_view_op(&state()->cv,CV_FIT,0);
            EDIT_REFRESH(view);tl_say(TL_MSG_COPY+(id-EV_FIRST-B_COPY));}
        else tl_say(TL_MSG_NOTHING);
        break;
    case B_SNAP: {
        void *set=loop_transport_set();
        if(set){MK_PUT(set,SNAP_ID,(int)((snap()+1u)%SNAP_COUNT));DIRTY=1;}
        break;
    }
    case B_MARK: markers_toggle(markers_position(),markers_grid(snap()));break;
    case B_SEL: {                   /* twice, quickly: the clip view */
        struct clip_view *v=&state()->cv;
        uint32_t now=TL_NOW,last=v->sel;
        v->sel=now|1u;
        if(last && now-last<500u){v->sel=0;open_clip(tl_clamp(markers_position()));return 0;}
        if(!select_heard())tl_say(TL_MSG_NOTHING);
        break;
    }
    case B_PREV: case B_NEXT: {
        int dir=id-EV_FIRST==B_NEXT ? 1 : -1;
        if(state()->page!=3u)jump(dir);
        else if(!clip_view_op(&state()->cv,CV_NEXT,dir))tl_say(TL_MSG_NOTHING);
        break;
    }
    case B_SET: state()->cv.set^=1u;break;
    }
    edit_show();
    return 0;
}

/* MIDI Controls (pc_m4.c): the EDIT buttons and a cursor move by bars, from
 * any page. 0 LOOP, 1 MARK, 2 <, 3 >, 4 the cursor by `bars` (from where it
 * plays while playing). */
void edit_action(unsigned which,int bars) {
    if(which==0u) {
        void *set=loop_transport_set();
        if(set){MK_PUT(set,LOOP_ID_ON,!MK_GET(set,LOOP_ID_ON));DIRTY=1;}
    }
    else if(which==1u)markers_toggle(markers_position(),markers_grid(snap()));
    else if(which<4u)jump(which==2u ? -1 : 1);
    else {
        struct transport t;
        read_t(&t);
        int64_t p=markers_position()+(int64_t)bars*MK_BAR;
        t.cursor=p<0 ? 0 : p;
        T_WRITE(SESSION,&t);
    }
    edit_show();
}

/* Turn speed, raw units per ms (as gate_ux.h), smoothed over the last
 * clicks; a pause over 250 ms or a direction change starts again from 0. */
#define UI_NOW TL_NOW   /* stock ms clock */
static float turn_speed(struct edit_state *s,int raw) {
    uint32_t now=UI_NOW,dt=now-s->turn_last;
    int dir=raw>0 ? 1 : -1,n=raw>0 ? raw : -raw;
    float rate=s->turn_rate;
    if(s->turn_dir!=dir || dt>250u || !(rate>=0.f && rate<1e6f))rate=0.f;
    else rate=.5f*rate+.5f*(float)n/(float)(dt ? dt : 1u);
    s->turn_last=now;s->turn_dir=dir;s->turn_rate=rate;
    return rate;
}
/* SNAP steps per click: one when slow, up to 8 when fast, the same at every
 * zoom. */
static int turn_steps(float rate) {return rate<1.5f ? 1 : rate<3.f ? 2 : rate<5.f ? 4 : 8;}
/* Knob 3: the cursor to the next (or previous) point, one per click: the
 * song start, IN, OUT, the markers and the edges of the active takes on the
 * selected track. */
static int64_t hop(int64_t from,int dir) {
    int64_t best=-1;
    int32_t beats[MARKERS_MAX];
    markers_read(beats);
    struct transport t;
    read_t(&t);
    for(unsigned i=0;i<1024u+MARKERS_MAX+3u;i++) {
        int64_t p;
        if(i<1024u) {
            uint8_t *a=SESSION+0xef8u+i*20u;
            const char *f=*(const char *const *)(a+16);
            if(!f || !f[0] || !MK_GET(a,0x16du) || (unsigned)MK_GET(a,0x164u)!=TL_SELECTED)continue;
            for(unsigned e=0;e<2u;e++) {
                p=MK_GET(a,e ? 0x167u : 0x166u);
                if(dir>0 ? p>from && (best<0 || p<best) : p<from && p>best)best=p;
            }
            continue;
        }
        unsigned m=i-1024u;
        if(m<MARKERS_MAX){if(beats[m]<0)continue;p=(int64_t)beats[m]*MARKERS_BEAT;}
        else p=m==MARKERS_MAX ? 0 : m==MARKERS_MAX+1u ? t.in : t.out;
        if(dir>0 ? p>from && (best<0 || p<best) : p<from && p>best)best=p;
    }
    return best<0 ? from : best;
}
/* Knobs (both pages): 0 zoom, 1 cursor, 2 track, 3 hop between points. The
 * stock model counts the turn (0 and 1 share the PLAY FROM model); steps are
 * SNAP steps from where the point is. */
/* The stock model stops at 0 and at its step count, and knobs 0 and 1 share
 * one: at an end a turn one way did nothing. Only the steps matter here, so
 * it is put back to its middle first, keeping the part of a step turned. */
static int knob_steps(uint8_t *model,int delta) {
    int32_t *value=(int32_t *)(model+12),*last=(int32_t *)(model+24);
    int32_t mid=*(const int32_t *)(model+16)/2;
    *(int64_t *)model+=(int64_t)(mid-*value)**(const int32_t *)(model+8);
    *value=mid;
    KNOB_MODEL(model,delta);
    *last=*value;
    return *value-mid;
}
static void knob(uint8_t *view,unsigned k,int delta) {
    int d=knob_steps(view+(k==2u ? 88u : k==3u ? 120u : 56u),delta);
    if(!d)return;
    int dir=d>0 ? 1 : -1;
    struct edit_state *s=state();
    if(s->page==3u) {                /* the clip view; REPEAT and ZOOM one at a time */
        if(!(k==3u || (k==1u && !s->cv.set)))d*=turn_steps(turn_speed(s,delta));
        int r=clip_view_op(&s->cv,CV_KNOB+k,d);
        if(r<0)tl_say(TL_MSG_STOP);
        if(r)tl_redraw(view+TL_OFFSET);
        return;
    }
    if(k==0u) {
        /* the whole song, then only widths below it: a short song in "64
         * bars" looked wider than the whole song */
        int z=(int)s->zoom+dir;
        while(z>0 && z<(int)ZOOMS && (int32_t)zoom_bars[z]*MK_BAR>=tl_whole(s->whole))z+=dir;
        if(z<0 || z>=(int)ZOOMS)return;
        s->zoom=(uint32_t)z;
        tl_say((unsigned)z);                    /* the timeline shows the new width a moment */
        EDIT_REFRESH(view);
        return;
    }
    if(k==2u) {                     /* track, one per step, no acceleration */
        int tr=(int)TL_SELECTED+d;
        int n=*(const int32_t *)(view+TL_OFFSET+TL_ROWS);     /* the tracks the project has */
        if(n<1 || n>(int)CLIP_TRACKS)n=(int)CLIP_TRACKS;
        tr=tr<0 ? 0 : tr>=n ? n-1 : tr;
        uint16_t ch=(uint16_t)tr;
        if(ch!=TL_SELECTED){TL_SELECT(SESSION,&ch);tl_redraw(view+TL_OFFSET);}
        return;
    }
    unsigned sn=snap();
    int clicks=d*dir,steps=turn_steps(turn_speed(s,delta));
    struct transport t;
    read_t(&t);
    if(SESSION[0x7408])t.cursor=markers_position();   /* playing: from where it plays */
    if(k==1u)for(clicks*=steps;clicks;clicks--)t.cursor=markers_snap_step(t.cursor,dir,sn);
    else for(;clicks;clicks--)t.cursor=hop(t.cursor,dir);
    T_WRITE(SESSION,&t);
}

/* Vtable slot 13 (0x0814ba00): knobs and refreshes. */
int edit_page_notify(uint8_t *view,const uint8_t *ev) {
    unsigned type=*(const uint16_t *)ev;
    if(type==EV_KNOB && button(0) && !view[V_BUSY]) {
        unsigned k=*(const uint16_t *)(ev+12);
        if(k<4u){knob(view,k,*(const int16_t *)(ev+16));return 0;}
    }
    int r=STOCK_NOTIFY(view,ev);
    if(type==107u || type==108u || type==212u)edit_show();
    if(type==0x63u && button(0))tl_redraw(view+TL_OFFSET);   /* track selected */
    return r;
}
