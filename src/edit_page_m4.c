/* The EDIT page (EDIT_PAGE.md). Own M4 payload (src/edit4.ld, 0x0809A800).
 * Two pages; A switches. B: the automation view, and back (pc_m4.c calls
 * edit_page_flip through LOOP_LINE->spare[0]).
 *
 *   both         [  IN   ][<CLP>][ OUT  ][ BAR  ]
 *   1 recording  [ PUNCH ][ LOOP ][ UNDO ][ REDO ]
 *                [ <  ][ S  ][ M  ][ >  ][ AUTO ]
 *   2 editing    [  ALL  ][ RIPL ][ UNDO ][ REDO ]
 *                [ SPLIT ][ COPY ][ CUT  ][ PASTE ]
 *
 * START is the stock PLAY FROM with its Enable in one button: a tap sets it to
 * the play position and turns it on, a tap with the position already there
 * turns it off. Lit while on, and a green flag on the timeline.
 *
 * IN and OUT are the stock PUNCH IN / PUNCH OUT points: one range that
 * PUNCH, LOOP and the edits use. PUNCH sets both stock punch enables; LOOP is
 * Loop On (loop_params.h). M sets a marker at the play position, or
 * removes the one there; < and > jump to the previous / next marker or S (< with
 * none before goes to the start): stopped at once, the way a touch on the
 * timeline moves the cursor; playing at the next bar line.
 *
 * A tap on START, IN or OUT (the stock value buttons, events 0x170, 0x171, 0x172)
 * sets it to the play position on the SNAP grid and shows the time on the
 * timeline for a moment; two quick taps leave it and open the stock time
 * entry box. <CLP> between IN and OUT * puts them on the exact edges of the take
 * heard at the play position on the selected track, again: no range. No take
 * is selected: CUT and COPY take IN-OUT. Knobs: 0 zooms the timeline (the whole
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
 * SPLIT (at the play position), COPY, CUT and PASTE act on the selected
 * track, with ALL on every track (clip_m4.c, POINTER_CLIPS.md). With RIPL CUT
 * closes the gap and PASTE moves the rest later, with ALL markers and START too.
 *
 * SNAP (Off, 1/16, 1/8, 1/4, Bar; project setting 0x180) is the grid of
 * the knobs, taps and M; tap it to step it. Off: exact, knobs step 1/64
 * note. */
/*
 * Page 4, the automation view (step 122): the timeline stays, with one curve
 * of the selected track over it, and four boxes at its top: the track's curves
 * (name, value). A tap on a box chooses it, on the chosen or a free one it is
 * LEARN. One side (step 133), with the timeline's own knobs:
 *   [  IN ][<CLP>][ OUT ][SNAP]
 *   [COPY][PASTE][DRAW][UNDO][CLEAR]   IN to OUT, at the cursor; the finger draws;
 *                                      CLEAR: IN to OUT, else all; twice: all four
 *   [ < ][ S ][ M ][ > ][  AUTO ]      as on page 1
 * While a curve waits for LEARN knob 1 (the cursor's) steps through the parameters.
 *
 * Page 5, the LFO page (step 130; A on MAIN, not from here): the chosen LFO's
 * wave in the timeline's place, its knobs in the left half (lfo_paint), and
 *   [ 1 ][ 2 ][ 3 ][ 4 ]
 *   [ ON    ][ LEARN   ]   LEARN: the knob turned next, anywhere, or here
 *   [ SYNC ][  RETRIG  ]   SYNC: with the song, FREE: by itself
 * A or B: MAIN again.
 *
 * B goes round: the timeline, the automation view, the clip view (when there
 * is a take at the cursor), the timeline.
 *
 * Page 3, the clip view (the take at the cursor): also two quick taps
 * on a take on the timeline, open it. It opens as the timeline was zoomed (step 125). The timeline shows that take and its neighbours; the knobs are
 * drawn below where the real ones sit, with what they do (clip_view_op,
 * clip_m4.c). The buttons: < and > the take before and after, SNAP, UNDO, REDO and
 * the other set of values for the knobs (SET, or A). */
#include <stdint.h>
#include "loop_params.h"
#include "markers_m4.h"
#include "clip_params.h"
static struct edit_state *state(void);
#include "auto_params.h"
#include "timeline_m4.h"
int clip_button(unsigned which,struct clip_copy *cb);   /* clip4, --defsym */
int clip_view_op(struct clip_view *v,unsigned op,int32_t d);
void auto_button(void);                                  /* auto4, --defsym */
int auto_is_on(void);
const char *auto_word(void);
int auto_view_op(unsigned op,unsigned k,int d);
unsigned auto_view_due(int shown);
int auto_draw(const struct tl_geo *g,int32_t t,int y,int first);
void auto_marks(void *surface,const struct tl_geo *g);
void auto_view_paint(void *surface,const struct tl_geo *g,const struct auto_field *f);
void auto_clip(unsigned op,uint32_t tracks,int32_t a,int32_t b,uint32_t g);
void auto_move(unsigned c,int32_t t0,int32_t t1,int32_t to,uint32_t g);
int32_t clip_edge(int32_t p,int dir);
#include "lfo_m4.h"
void lfo_word(void *surface,int cx,int y,const char *t);
char *lfo_number(char *d,unsigned v);
static void knob_touch(uint8_t *view,const uint8_t *ev);
static int knob_event(uint8_t *w,const uint8_t *ev);
#define E3 __attribute__((section(".cave3"),noinline))   /* edit4's third area (edit4.ld) */
#define KNOB_CTOR ((void (*)(uint8_t *))0x08127199u)    /* stock knob widget (TRACK's) */
#define KNOB_RECT ((void (*)(uint8_t *,const int *))0x08127f89u)   /* places it and its text */
#define KNOB_ID   0xff00u                                /* ours: knob q posts KNOB_ID + q (+0x94) */
#define IS_KNOB(id) (((id)&0xfff0u)==KNOB_ID)   /* 12 of them (step 58) */
#define KNOB_VT   0x0814af64u                            /* its vtable; ours is a copy that draws nothing */
#define KNOB_VT_WORDS 20u
#define SESSION ((uint8_t *)0x300173d0u)
#define DIRTY (SESSION[0x73a1])
#define BUTTON_BYTES 160u
#define BUTTON_ID 0x14u
#define G_TITLE 0x34u
#define G_VALUE 0xc4u
#define G_ENABLE 0x164u
#define V_BUSY 0x4537u          /* stock: recording (from the transport block, 0x081300a2) */
#define EV_BUTTON 2u
#define EV_KNOB 50u
enum {B_LOOP,B_PUNCH,B_PREV,B_MARK,B_NEXT,B_RANGE,B_SNAP,B_COPY,B_CUT,B_PASTE,B_UNDO,B_SPLIT,B_ALL,B_REDO,B_RIPL,B_MUTE,B_AUTO,B_LEARN,B_CLEAR,B_DRAW,B_COUNT};   /* step 116: SOLO gone from the clip view (MUTE was taken for the track's) */
_Static_assert(B_MUTE==EB_MUTE,"clip4 sets MUTE");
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
        int64_t w=tl_whole(song,tl_touched(tl));
        tl_set(tl,start,&w);
        return;
    }
    int32_t pos=(int32_t)clamp_tick(markers_position()),w32=(int32_t)zoom_bars[z]*MK_BAR;
    /* this runs at every move of the cursor (stock refresh): with the cursor
     * in the view it stays (tl_follow turns the page), else a resting finger
     * and the cursor chased each other */
    struct tl_geo g;
    if(tl_geo(tl,&g) && g.span==w32 && pos>=g.start && pos<=g.start+g.span)return;
    /* a quarter of the view before the play position, from a bar line */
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
    unsigned v=set ? (unsigned)MK_GET(set,SNAP_ID) : SNAP_BAR;
    return v<SNAP_COUNT ? v : SNAP_BAR;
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

E3 static uint8_t *knob_w(unsigned q) {
    struct edit_state *s=state();
    return s && s->knobs ? (uint8_t *)s->knobs+q*CLIP_KNOB_BYTES : 0;
}
static void knob_quiet(uint8_t *w,void *ctx){(void)w;(void)ctx;}   /* the clip view draws the knobs (clip_view_paint) */
static void edit_show(void);
/* For clip4 (edit_state.redraw): the EDIT page again, while it shows. */
static void edit_redraw(void) {
    if(EDIT_VIEW && SESSION[0x739a]==29u)edit_show();
}
/* The LFO page's buttons are others' with other words: LFO 1..4, ON, LEARN, SYNC, RETRIG. */
static const uint8_t lfo_b[8]={B_LOOP,B_PUNCH,B_COPY,B_CUT,B_MUTE,B_LEARN,B_SNAP,B_CLEAR};
E3 static int lfo_show(void) {
    static const char *const here[8]={"1","2","3","4","ON","LEARN","SYNC","RETRIG"},*const there[8]={"LOOP","PUNCH","COPY","CUT","MUTE","LEARN","BAR","CLEAR"};
    struct edit_state *s=state();
    int on=s->page==5u;
    unsigned lit=on ? lfo_lit() : 0u;
    for(unsigned i=0;i<8u;i++) {
        if(!on && (i==4u || i==5u))continue;        /* the clip view lights MUTE; its word below */
        BUTTON_TEXT(button(lfo_b[i]),on ? i==6u && !(lit&LL_SYNC) ? "FREE" : here[i] : there[i]);
        BUTTON_STATE(button(lfo_b[i]),lit>>i&1u);
    }
    if(!on && s->lfo_was)BUTTON_TEXT(button(B_MUTE),"MUTE");
    s->lfo_was=(uint32_t)on;
    return on;
}
E3 static void edit_show(void) {
    if(!button(0))return;
    static const char *const names[SNAP_COUNT]={"OFF","1/16","1/8","1/4","BAR"};
    if(lfo_show())return;
    tl_redraw(EDIT_VIEW+TL_OFFSET);
    BUTTON_STATE(button(B_LOOP),loop_is_on());
    {   /* READ cyan, WRITE red, OFF grey (+0x8d: the colour when lit, +0x31: draw again) */
        uint8_t *w=button(B_AUTO),c=auto_is_on() ? 6u : 5u;
        const char *t=auto_word();
        if(w[0x8d]!=c){w[0x8d]=c;w[0x31]=1;}
        BUTTON_STATE(w,t[0]!='O');BUTTON_TEXT(w,t);
    }
    BUTTON_STATE(button(B_DRAW),state()->draw!=0);
    BUTTON_STATE(button(B_ALL),state()->store && state()->store->all);
    BUTTON_STATE(button(B_RIPL),state()->store && state()->store->ripl);
    BUTTON_STATE(button(B_PUNCH),SESSION[0x7401] || SESSION[0x7402]);
    BUTTON_TEXT(button(B_SNAP),names[snap()]);
    struct transport t;
    read_t(&t);
    /* stock writes the times there at every refresh */
    BUTTON_TEXT(EDIT_VIEW+COL_IN+G_VALUE,"IN");BUTTON_TEXT(EDIT_VIEW+COL_OUT+G_VALUE,"OUT");
    BUTTON_TEXT(EDIT_VIEW+COL_PLAY+G_VALUE,"S");
    BUTTON_STATE(EDIT_VIEW+COL_PLAY+G_VALUE,t.play_on!=0);
}

/* Show page 1, 2, 3 (the clip view) or 4 (automation): link its controls, unlink the others. */
E3 static void set_page(uint8_t *view,unsigned page) {
#define BOTH (1u<<B_RANGE|1u<<B_SNAP|1u<<B_UNDO|1u<<B_REDO)
    static const uint32_t shown[6]={0,BOTH|1u<<B_LOOP|1u<<B_PUNCH|1u<<B_PREV|1u<<B_MARK|1u<<B_NEXT|1u<<B_AUTO,
        BOTH|1u<<B_ALL|1u<<B_RIPL|1u<<B_COPY|1u<<B_CUT|1u<<B_PASTE|1u<<B_SPLIT,
        1u<<B_PREV|1u<<B_NEXT|1u<<B_MUTE|1u<<B_SNAP,   /* the clip view: knobs, and stock buttons in the third field (step 64) */
        1u<<B_AUTO|1u<<B_CLEAR|1u<<B_UNDO|1u<<B_COPY|1u<<B_PASTE|1u<<B_RANGE|1u<<B_SNAP|1u<<B_DRAW|1u<<B_PREV|1u<<B_MARK|1u<<B_NEXT,
        1u<<B_LOOP|1u<<B_PUNCH|1u<<B_COPY|1u<<B_CUT|1u<<B_MUTE|1u<<B_LEARN|1u<<B_SNAP|1u<<B_CLEAR};
    static const uint16_t cols[3]={COL_PLAY,COL_IN,COL_OUT};
    struct edit_state *s=state();
    if(!s)return;
    int knobs=page==5u;
    for(unsigned i=0;i<3u;i++)(page==3u || knobs || (!i && page!=1u && page!=4u) ? unlink : link)(view,view+cols[i]);
    for(unsigned i=0;i<B_COUNT;i++)(shown[page]>>i&1u ? link : unlink)(view,button(i));
    for(unsigned q=0;s->knobs && q<CLIP_KNOBS;q++)(page==3u || (knobs && q<4u) ? link : unlink)(view,knob_w(q));
    s->page=page;
}
static void go_page(uint8_t *view,unsigned page) {
    set_page(view,page);
    edit_page_layout(view);
    EDIT_REFRESH(view);                              /* another range */
    edit_show();
}
/* SPLIT, COPY, CUT, PASTE, UNDO, REDO, and the word for what came of it. */
E3 static void edit(uint8_t *view,unsigned which) {
    struct edit_state *s=state();
    if(!s)return;
    if(SESSION[0x7408] || SESSION[0x73d7]){tl_say(TL_MSG_STOP);return;}
    int r=clip_button(which,&s->copy);
    if(r>0) {
        if(s->page==3u)clip_view_op(&s->cv,CV_FIT,0);
        if(view)EDIT_REFRESH(view);              /* step 74: also from MIDI, the page never built */
    }
    tl_say(r>0 ? (which==CLIP_B_REDO ? (unsigned)TL_MSG_REDO : TL_MSG_COPY+which) : r ? TL_MSG_FULL : TL_MSG_NOTHING);
}

/* The clip view on the take at tick t, zoomed and placed as the timeline is. */
E3 static int open_clip(struct edit_state *s,int32_t t) {
    struct tl_geo g;
    s->cv.span=0;
    if(tl_geo(EDIT_VIEW+TL_OFFSET,&g)){s->cv.start=g.start;s->cv.span=g.span;}
    return clip_view_op(&s->cv,CV_OPEN,t);
}
/* A and B on EDIT (pc_m4.c, through LOOP_LINE->spare[0]). A: the other page,
 * in the clip view the other values for the knobs, in the automation view
 * nothing. B: round, the timeline, automation, the clip view. b 2: the clip
 * view on the take at the play position, and back. The
 * caller shows the view again, which draws it. */
unsigned edit_page_flip(unsigned b) {
    struct edit_state *s=state();
    uint8_t *view=EDIT_VIEW;
    if(!s || !view)return 0;
    unsigned page=s->page;
    if(b==3u || page==5u) {                          /* the LFO page: from MAIN, and back there (1) */
        if(page==3u)clip_view_op(&s->cv,CV_CLOSE,0);
        if(page<3u)s->auto_back=page;
        page=s->auto_back ? s->auto_back : 1u;
        s->draw=0;s->lfo=b==3u;
        if(b!=2u){go_page(view,b==3u ? 5u : page);return b!=3u;}
    }
    if(!b && page==3u){s->cv.set=(s->cv.set+1u)%CV_GROUPS;edit_show();return 0;}   /* step 64: two groups */
    if(!b && page==4u)return 0;                      /* step 133: one side */
    if(!b)page^=3u;         /* 1, 2 */
    else if(page==3u){clip_view_op(&s->cv,CV_CLOSE,0);page=s->auto_back;}
    else {
        if(page!=4u)s->auto_back=page;
        if(b==1u && page!=4u)page=4u;
        else if(open_clip(s,tl_clamp(markers_position())))page=3u;
        else if(b==1u)page=s->auto_back;
        else{tl_say(TL_MSG_NOTHING);return 0;}
    }
    s->draw=0;
    go_page(view,page ? page : 1u);
    return 0;
}

/* The tick under x on the timeline. */
static int32_t touch_tick(const struct tl_geo *g,int x) {
    x-=g->x0;
    x=x<0 ? 0 : x>g->width ? g->width : x;
    return g->start+(int32_t)((float)x*(float)g->span/(float)g->width);
}
/* The clip view: a touch moves the cursor, on the SNAP grid. */
E3 static int clip_touch(uint8_t *tl,const int *point) {
    struct tl_geo g;
    if(!tl_geo(tl,&g))return 0;
    struct transport t;
    read_t(&t);
    t.cursor=markers_round(touch_tick(&g,point[0]),snap());
    T_WRITE(SESSION,&t);
    state()->cv.end=2;                               /* ZOOM goes in on the cursor then */
    return 0;
}
/* A finger comes down (vtable slot 4, 0x0814b95c; slot 5 follows with every
 * move of it): the second tap within 450 ms at the same place opens the
 * take there in the clip view. */
#define TL_PRESS ((int (*)(uint8_t *,const int *))0x0812f679u)
#define POST_UI  ((void (*)(void *,void *))0x0813c385u)
struct ui_event {uint16_t id,pad;uint32_t type;uint16_t sub,pad2;uint32_t a,b,c;};
static void pages_again(void) {                     /* show the view again: all of it is drawn */
    struct ui_event e={0xceu,0,0x08148664u,0,0,0,0,0};
    POST_UI(SESSION,&e);
}
E3 static void show_clip(void) {
    struct edit_state *s=state();
    if(s->page<3u)s->auto_back=s->page;
    s->draw=0;
    go_page(EDIT_VIEW,3u);
    pages_again();
}
E3 int edit_timeline_press(uint8_t *tl,const int *point) {
    struct edit_state *s=state();
    if(s)s->stroke=1;
    if(tl_lfo())return 0;
    int r=TL_PRESS(tl,point);                    /* counts the finger, then slot 5 */
    if(!s || (s->page==4u && (s->draw || s->stroke==4u)))return r;
    struct clip_view *v=&s->cv;
    uint32_t now=TL_NOW;
    int dx=point[0]-v->tap_x,dy=point[1]-v->tap_y;
    int twice=v->tap && now-v->tap<450u && dx>-13 && dx<13 && dy>-13 && dy<13;
    v->tap=twice ? 0u : now|1u;v->tap_x=point[0];v->tap_y=point[1];
    struct tl_geo g;
    if(s->page==3u) {                            /* another take in the clip view: that one */
        if(tl_geo(tl,&g) && clip_view_op(v,CV_PICK,touch_tick(&g,point[0])))tl_redraw(tl);
        return r;
    }
    if(!tl_geo(tl,&g) || point[1]<tl_row_y(&g,g.rows-1)-1)return r;      /* the ruler: only the cursor */
    if(twice && open_clip(s,touch_tick(&g,point[0])))show_clip();
    return r;
}

E3 void *edit_page_build(uint8_t *view) {
    static const char *const text[B_COUNT]={"LOOP","PUNCH","<","M",">","<CLP>","BAR","COPY","CUT","PASTE","UNDO","SPLIT","ALL","REDO","RIPL","MUTE","READ","LEARN","CLEAR","DRAW"};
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
    static const uint16_t cols[3]={COL_PLAY,COL_IN,COL_OUT};
    for(unsigned i=0;i<3u;i++) {                     /* only the value button of each stock column is left */
        unlink(view+cols[i],view+cols[i]+G_ENABLE);
        unlink(view+cols[i],view+cols[i]+G_TITLE);
        unlink(view+cols[i],view+cols[i]+0x8cu);     /* the title's ground */
    }
    struct edit_state *s=(struct edit_state *)(b+B_COUNT*BUTTON_BYTES);
    /* the clip view's knobs: stock's widget for the touch and drag, with a
     * copy of its vtable whose paint (slot 1) does nothing */
    uint8_t *k=ALLOC(CLIP_KNOBS*CLIP_KNOB_BYTES+KNOB_VT_WORDS*4u,1);
    if(k) {
        for(unsigned i=0;i<CLIP_KNOBS*CLIP_KNOB_BYTES;i++)k[i]=0;
        uint32_t *vt=(uint32_t *)(k+CLIP_KNOBS*CLIP_KNOB_BYTES);
        for(unsigned i=0;i<KNOB_VT_WORDS;i++)vt[i]=((const uint32_t *)KNOB_VT)[i];
        vt[1]=(uint32_t)knob_quiet;vt[12]=(uint32_t)knob_event;
        for(unsigned q=0;q<CLIP_KNOBS;q++) {
            uint8_t *w=k+q*CLIP_KNOB_BYTES;
            KNOB_CTOR(w);
            *(uint16_t *)(w+0x94)=(uint16_t)(KNOB_ID+q);*(uint16_t *)(w+0x32)=0xffffu;
            *(uint32_t *)w=(uint32_t)vt;
            *(int32_t *)(w+0x88)=1001;*(int32_t *)(w+0x84)=*(int32_t *)(w+0x98)=500;   /* a drag moves it from the middle (+0x84: where stock's drag starts, 0x08127e00) */
            w[0x96]=5u;   /* step 66: its kind, the position as it is (0x08127730; kind 0 posted 0 on every drag: only left), no text (0x081278b0) */
        }
        s->knobs=(uint32_t)k;
    }
    s->redraw=(uint32_t)edit_redraw;
    s->auto_clip=(uint32_t)auto_clip|1u;s->auto_move=(uint32_t)auto_move|1u;   /* --defsym: no Thumb bit */
    struct clip_store *cs=(struct clip_store *)ALLOC(sizeof(struct clip_store),1);   /* SDRAM */
    if(cs) {
        cs->magic=CLIP_MAGIC;cs->project[0]=0;cs->board_n=cs->group=cs->redo_n=cs->rec=cs->rec_last=cs->undo_n=cs->names_n=cs->touched=cs->b_view=cs->b_page=cs->b_last=cs->add_buf=cs->info=0;cs->all=cs->ripl=cs->board_all=cs->hold=cs->spare_j=cs->spare_m[0]=cs->spare_m[1]=0;
        for(unsigned n=0;n<32u;n++)cs->marks[n]=cs->active[n]=0;
        for(unsigned t=0;t<CLIP_TRACKS;t++)cs->b_heard[t]=CLIP_NONE;
        s->store=cs;
    }
    LOOP_LINE->ui_button=(uint32_t)b;
    LOOP_LINE->spare[1]=(uint32_t)view;
    LOOP_LINE->spare[0]=(uint32_t)edit_page_flip;
    set_page(view,1);
    return view;
}

/* Rects are {x, y from the bottom, width, height}, 1 px between. Three rows
 * of 38 px (8.5 mm) under the timeline, which takes the rest. x, width,
 * button, row; 32 and up: the value of a stock column; w 0 ends a page. */
#define COLUMN_RECT ((void (*)(uint8_t *,const int *))0x08130da5u)
#define CHILD_RECT  ((void (*)(uint8_t *,const int *))0x0813f497u)
#define ROW_W 290
#define ROWS_H 116
#define AUTO_W 145   /* the LFO page's knobs: the left half */
struct cell {uint16_t x;uint8_t w,b,row;};
static const struct cell cells[]={
#define TOP {0,72,33,0},{73,72,B_RANGE,0},{146,72,34,0},{219,71,B_SNAP,0},{146,72,B_UNDO,1},{219,71,B_REDO,1}
    TOP,{0,72,B_PUNCH,1},{73,72,B_LOOP,1},{0,54,B_PREV,2},{55,54,32,2},{110,54,B_MARK,2},{165,53,B_NEXT,2},{219,71,B_AUTO,2},{0,0,0,0},
    TOP,{0,72,B_ALL,1},{73,72,B_RIPL,1},{0,72,B_SPLIT,2},{73,72,B_COPY,2},{146,72,B_CUT,2},{219,71,B_PASTE,2},{0,0,0,0},
    {0,0,0,0},
    {0,72,33,0},{73,72,B_RANGE,0},{146,72,34,0},{219,71,B_SNAP,0},{0,51,B_COPY,1},{52,62,B_PASTE,1},{115,51,B_DRAW,1},{167,51,B_UNDO,1},{219,71,B_CLEAR,1},
    {0,54,B_PREV,2},{55,54,32,2},{110,54,B_MARK,2},{165,53,B_NEXT,2},{219,71,B_AUTO,2},{0,0,0,0},
    {146,35,B_LOOP,0},{182,35,B_PUNCH,0},{218,35,B_COPY,0},{254,36,B_CUT,0},{146,72,B_MUTE,1},{219,71,B_LEARN,1},{146,62,B_SNAP,2},{209,81,B_CLEAR,2},{0,0,0,0}};
static void place(uint8_t *b,int x,int y,int w,int h) {
    int r[4]={x,y,w,h};
    BUTTON_RECT(b,r);
}
E3 void edit_page_layout(uint8_t *view) {
    STOCK_LAYOUT(view);
    struct edit_state *s=state();
    if(!s)return;
    static const uint16_t cols[3]={COL_PLAY,COL_IN,COL_OUT};
    const int *v=(const int *)(view+4);
    int x=v[0],bottom=v[1],h=(ROWS_H-2)/3;
    int r[4]={x,bottom+ROWS_H+1,ROW_W,220-ROWS_H-1};
    CHILD_RECT(view+TL_OFFSET+0x3038u,r);            /* the frame, then the timeline, as stock */
    for(unsigned i=0;i<4u;i++)((int *)(view+TL_OFFSET+4u))[i]=r[i];
    const struct cell *c=cells+(s->page==5u ? 43 : s->page==4u ? 28 : s->page==3u ? 27 : s->page==2u ? 14 : 0);
    for(;c->w;c++) {
        int y=bottom+(2-c->row)*(h+1);
        uint8_t *b=button(c->b);
        if(c->b>=32u) {
            uint8_t *col=view+cols[c->b-32u];
            int q[4]={x+c->x,bottom,c->w,144};
            COLUMN_RECT(col,q);
            b=col+G_VALUE;
        }
        place(b,x+c->x,y,c->w,h);
    }
    s->cv.kx=x;s->cv.ky=bottom;s->cv.kw=ROW_W;s->cv.kh=ROWS_H;   /* the clip view's knobs: all of it under the timeline */
    /* the cells clip_view_paint draws the knobs in: four columns of two,
     * CV_CELL wide, in the middle */
    for(unsigned q=0;s->knobs && q<CLIP_KNOBS;q++) {
        int col=(int)((q>>2)*2u+((q&3u)>>1)),row=(int)(q&1u);  /* encoder 0 upper left, 1 lower left, 2 upper right, 3 lower right */
        int ch=ROWS_H/2;
        int kr[4]={x+(ROW_W-(int)CV_COLS*CV_CELL)/2+col*CV_CELL,bottom+(row ? 0 : ch),CV_CELL,ch};
        if(s->page>=4u){kr[0]=x+col*(AUTO_W/2);kr[2]=AUTO_W/2;}   /* the automation view: two columns, wider */
        KNOB_RECT(knob_w(q),kr);
    }
    if(s->page==3u) {                                /* step 64: the third field, buttons only: < >, MUTE (step 116: alone), SNAP */
        int bx=x+(ROW_W-(int)CV_COLS*CV_CELL)/2+4*CV_CELL;
        int r1=(ROWS_H+2)/3,r2=2*r1;                 /* step 66: they cover the field whole (clip_view_paint leaves it to them) */
        place(button(B_PREV),bx,bottom+r2,CV_CELL,ROWS_H-r2);place(button(B_NEXT),bx+CV_CELL,bottom+r2,CV_CELL,ROWS_H-r2);
        place(button(B_MUTE),bx,bottom+r1,2*CV_CELL,r1);
        place(button(B_SNAP),bx,bottom,2*CV_CELL,r1);
    }
}

/* The selected track, d further. */
E3 static void track_step(uint8_t *view,int d) {
    int tr=(int)TL_SELECTED+d;
    int n=*(const int32_t *)(view+TL_OFFSET+TL_ROWS);     /* the tracks the project has */
    if(n<1 || n>(int)CLIP_TRACKS)n=(int)CLIP_TRACKS;
    tr=tr<0 ? 0 : tr>=n ? n-1 : tr;
    uint16_t ch=(uint16_t)tr;
    if(ch!=TL_SELECTED){TL_SELECT(SESSION,&ch);tl_redraw(view+TL_OFFSET);}
}
/* The word for what came of it in the automation view. */
E3 static void auto_told(int r) {
    static const uint8_t say[]={0,TL_MSG_NOTHING,TL_MSG_AUTO_LEARN,TL_MSG_AUTO_FIXED,TL_MSG_AUTO_CLR,TL_MSG_AUTO_BACK,TL_MSG_AUTO_RANGE,TL_MSG_FULL,TL_MSG_COPY,TL_MSG_PASTE,TL_MSG_NO_RANGE,TL_MSG_AUTO_ALL};
    if(r>0 && r<(int)sizeof say)tl_say(say[r]);
}
E3 static void tl_auto_paint(void *surface,const struct tl_geo *g) {
    struct edit_state *s=state();
    if(s && s->page<3u)auto_marks(surface,g);
    if(!s || s->page!=4u || !s->knobs)return;
    struct auto_field f;
    f.x=s->cv.kx;f.y=s->cv.ky;f.w=AUTO_W;f.h=ROWS_H;f.format=knob_w(0);
    auto_view_paint(surface,g,&f);
}
static int tl_boxes(void) {struct edit_state *s=state();return !s ? 0 : s->page==4u ? AUTO_BOX : s->page==3u ? VIEW_TITLE : 0;}
/* The clip view's title, over its picture (g: that): the track and the take's name. */
E3 static void tl_title(void *surface,const struct tl_geo *g,const struct clip_view *v) {
    static const char head[]="CLIP T";
    char t[48],*d=t;
    uint8_t *a=SESSION+0xef8u+(v->clip<1024u ? v->clip : 0u)*20u;
    const char *p=*(const char *const *)(a+16);
    if(v->clip>=1024u || !MK_GET(a,0x16du) || (unsigned)MK_GET(a,0x164u)!=TL_SELECTED)p=0;   /* NO CLIP */
    for(const char *k=head;*k;)*d++=*k++;
    d=lfo_number(d,TL_SELECTED+1u);
    if(p){*d++=':';*d++=' ';for(unsigned i=0;i<28u && *p && *p!='.';i++)*d++=*p++;}
    *d=0;
    tl_rect(surface,g->x0-1,g->top+1,g->width+6,VIEW_TITLE,C_BLACK);
    lfo_word(surface,g->x0+g->width/2,g->top+2,t);
}
static int tl_lfo(void) {struct edit_state *s=state();return s && s->page==5u;}
E3 static void tl_lfo_paint(void *surface,const struct tl_geo *g) {
    struct edit_state *s=state();
    struct auto_field f={s->cv.kx,s->cv.ky,AUTO_W,ROWS_H,0};
    lfo_paint(surface,g,&f);
}
static int32_t touch_tick(const struct tl_geo *g,int x);
/* 1: a tap on one of the four boxes, or with DRAW the finger draws; a touch
 * that begins in the ruler moves the cursor as always. */
E3 static int tl_auto_touch(const struct tl_geo *g,const int *point) {
    struct edit_state *s=state();
    if(!s || s->page!=4u)return 0;
    if(s->stroke==1u) {                              /* edit_timeline_press set 1: it came down now */
        int y=point[1],x=(point[0]-g->x0+9)*4/(g->width+14);
        s->stroke=y>g->top-AUTO_BOX ? 4u : s->draw && y>=g->bottom+13 ? 2u : 0u;
        if(s->stroke==4u){auto_told(auto_view_op(AV_PICK,x<0 ? 0u : x>3 ? 3u : (unsigned)x,0));edit_show();}
    }
    if(s->stroke==4u)return 1;
    if(!s->stroke)return 0;
    auto_told(auto_draw(g,touch_tick(g,point[0]),point[1],s->stroke==2u));
    s->stroke=3u;
    tl_redraw(EDIT_VIEW+TL_OFFSET);
    return 1;
}
E3 static void tl_auto_due(uint8_t *tl) {
    struct edit_state *s=state();
    unsigned due=!s ? 0u : s->page==5u ? lfo_due() : auto_view_due(s->page==4u);
    if(due&2u)edit_show();
    if(due&1u)tl_redraw(tl);
}
/* The next marker or START (while it is on) from a position; -1: none. */
E3 static int64_t point_next(const struct transport *t,int64_t from,int dir) {
    int64_t best=markers_next(from,dir),p=t->play_from;
    if(t->play_on && (dir>0 ? p>from && (best<0 || p<best) : p<from && p>best))best=p;
    return best;
}
/* Stopped: the cursor moves now. Playing: the M7 jumps when the play
 * position leaves its bar, keeping its place in the bar (loop_params.h), so
 * gear on MIDI clock stays in time. < goes to the marker before the current
 * bar (or the start), > to the next marker. */
E3 static void jump(int dir) {
    struct transport t;
    read_t(&t);
    if(!SESSION[0x7408]) {
        int64_t to=point_next(&t,t.cursor,dir);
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
    int64_t to=point_next(&t,dir<0 ? (int64_t)bar*MK_BAR : at,dir);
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
/* Step 124: IN or OUT at the cursor, on the grid; pressed while the cursor
 * is on it already: no range, and no punch (it would never record). */
E3 static void set_edge(struct transport *t,unsigned out) {
    int64_t p=markers_position(),at=markers_round(p,snap()),was=out ? t->out : t->in;
    if(t->out>t->in && (was==at || was==p)) {
        t->in=t->out=0;t->in_on=t->out_on=0;
        tl_say(TL_MSG_NO_RANGE);
    } else {
        if(out)t->out=at;else t->in=at;
        tl_say(TL_MSG_TIME|(1u+out)<<28|((uint32_t)tl_clamp(at)&0xfffffffu));
    }
    T_WRITE(SESSION,t);
}
/* A button on the LFO page. */
E3 static int lfo_event(unsigned b) {
    static const uint8_t ops[4]={LO_ON,LO_LEARN,LO_SYNC,LO_RETRIG};
    if(!tl_lfo())return 0;
    for(unsigned i=0;i<8u;i++)if(lfo_b[i]==b)auto_told(i<4u ? lfo_op(LO_PICK,i,0,0) : lfo_op(ops[i-4u],0,0,0));
    edit_show();
    return 1;
}
int edit_page_event(uint8_t *view,const uint8_t *ev) {
    unsigned id=*(const uint16_t *)(ev+12);
    if(IS_KNOB(id)){knob_touch(view,ev);return 0;}
    int ours=id>=EV_FIRST && id<EV_FIRST+B_COUNT,value=id>=EV_PLAY_VALUE && id<=EV_OUT_VALUE;
    if(!button(0) || *(const uint16_t *)ev!=EV_BUTTON || !(ours || value))
        return STOCK_EVENT(view,ev);
    if(ours && lfo_event(id-EV_FIRST))return 0;
    /* stock locks the page while recording; LOOP can still be turned off
     * (reported on the box, step 49: the loop could not be left) */
    if(view[V_BUSY] && id!=EV_FIRST+B_LOOP && (id<EV_FIRST+B_AUTO || id>EV_FIRST+B_CLEAR))return 0;
    if(value) {                     /* the play position, on the grid */
        struct transport t;
        struct edit_state *s=state();
        uint32_t now=TL_NOW;
        read_t(&t);
        if(s->tap && s->tap_id==id && now-s->tap<500u) {   /* twice quickly: as before the first tap, and the stock time box */
            s->tap=0;
            t.play_from=s->was[0];t.in=s->was[1];t.out=s->was[2];
            t.play_on=id==EV_PLAY_VALUE || (s->was_on&1u);t.in_on=s->was_on>>1&1u;t.out_on=s->was_on>>2&1u;
            T_WRITE(SESSION,&t);
            edit_show();
            return STOCK_EVENT(view,ev);
        }
        s->tap=now|1u;s->tap_id=id;s->was_on=(t.play_on ? 1u : 0u)|(t.in_on ? 2u : 0u)|(t.out_on ? 4u : 0u);
        s->was[0]=t.play_from;s->was[1]=t.in;s->was[2]=t.out;
        if(id==EV_PLAY_VALUE) {     /* START: there and on; already there: off */
            int64_t at=markers_round(markers_position(),snap());
            t.play_on=!(t.play_on && t.play_from==at);
            if(t.play_on)t.play_from=at;
            T_WRITE(SESSION,&t);
            if(t.play_on)tl_say(TL_MSG_TIME|((uint32_t)tl_clamp(at)&0xfffffffu));
        }
        else set_edge(&t,id==EV_OUT_VALUE);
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
    case B_UNDO: if(state()->page==4u){auto_told(auto_view_op(AV_UNDO,0,0));break;}   /* else as the others */
        __attribute__((fallthrough));
    case B_COPY: case B_CUT: case B_PASTE: case B_SPLIT:
        if(state()->page==4u && id!=EV_FIRST+B_UNDO){auto_told(auto_view_op(id==EV_FIRST+B_COPY ? AV_COPY : AV_PASTE,0,0));break;}
        edit(view,id-EV_FIRST-B_COPY);break;
    case B_REDO: edit(view,CLIP_B_REDO);break;
    case B_ALL: if(state()->store)state()->store->all^=1u;break;
    case B_RIPL: if(state()->store)state()->store->ripl^=1u;break;
    case B_SNAP: {
        void *set=loop_transport_set();
        if(set){MK_PUT(set,SNAP_ID,(int)((snap()+1u)%SNAP_COUNT));DIRTY=1;}
        break;
    }
    case B_AUTO: auto_button();break;                /* step 133: READ, WRITE, OFF */
    case B_CLEAR: auto_told(auto_view_op(AV_CLEAR,0,0));break;
    case B_DRAW: state()->draw^=1u;break;
    case B_MARK: markers_toggle(markers_position(),markers_grid(snap()));break;
    case B_MUTE:                                     /* step 114: the clip on/off */
        clip_view_op(&state()->cv,CV_MUTE,0);
        tl_redraw(view+TL_OFFSET);
        break;
    case B_RANGE: if(!clip_view_op(&state()->cv,CV_RANGE,tl_clamp(markers_position())))tl_say(TL_MSG_NOTHING);break;
    case B_PREV: case B_NEXT: {
        int dir=id-EV_FIRST==B_NEXT ? 1 : -1;
        if(state()->page!=3u)jump(dir);
        else if(!clip_view_op(&state()->cv,CV_NEXT,dir))tl_say(TL_MSG_NOTHING);
        break;
    }
    }
    edit_show();
    return 0;
}

/* MIDI Controls (pc_m4.c): the EDIT buttons and a cursor move by bars, from
 * any page. 0 LOOP, 1 MARK, 2 <, 3 >, 4 the cursor by `bars` (from where it
 * plays while playing). Step 74: 5 PUNCH, 6 UNDO, 7 REDO, 8 SPLIT, 9 COPY,
 * 10 PASTE, 11 to the start, 12 to IN, 13 to OUT, 14 IN here, 15 OUT here
 * (on the grid, as the IN and OUT buttons), 16 / 17 the timeline zoom. */
static void knob(uint8_t *view,unsigned k,int delta);
E3 void edit_action(unsigned which,int bars) {
    if(which>=5u) {
        struct transport t;
        struct edit_state *s=state();
        uint8_t *view=EDIT_VIEW;
        static const uint8_t ed[5]={0,0,4,0,2};      /* UNDO 3, REDO, SPLIT 4, COPY 0, PASTE 2 */
        read_t(&t);
        if(which==18u)auto_button();                 /* step 121 */
        else if(which==5u){uint8_t on=!(t.in_on || t.out_on);t.in_on=t.out_on=on;T_WRITE(SESSION,&t);}
        else if(which==6u)edit(view,3u);
        else if(which==7u)edit(view,CLIP_B_REDO);
        else if(which<=10u)edit(view,ed[which-6u]);
        else if(which<=13u){t.cursor=which==11u ? 0 : which==12u ? t.in : t.out;if(t.cursor<0)t.cursor=0;T_WRITE(SESSION,&t);}
        else if(which<=15u)set_edge(&t,which==15u);
        else if(which<=17u && s && view && s->page!=3u)knob(view,0x100u,which==17u ? 1 : -1);   /* as a drag: one step, the timeline zoom */
        edit_show();
        return;
    }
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
TL_SEC static float turn_speed(struct edit_state *s,int raw) {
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
/* The same for a drag on a knob on the screen: its units (about a pixel
 * each) per ms. Step 81: a step every TOUCH_UNITS (it was one a move, so even
 * a slow drag raced), a quick one up to 8. */
#define TOUCH_UNITS 12
static int touch_steps(float rate) {return rate<.3f ? 1 : rate<.6f ? 2 : rate<1.2f ? 4 : 8;}
/* Knob 3: the cursor to the next (or previous) point, one per click: the
 * song start, START while it is on, IN, OUT, the markers and the edges and
 * laps that show on the selected track (clip_edge). */
E3 static int64_t hop(int64_t from,int dir) {
    struct transport t;
    read_t(&t);
    int64_t best=point_next(&t,from,dir);
    const int64_t more[4]={0,t.in,t.out,clip_edge(tl_clamp(from),dir)};
    for(unsigned i=0;i<4u;i++) {
        int64_t p=more[i];
        if(p>=0 && (dir>0 ? p>from && (best<0 || p<best) : p<from && p>best))best=p;
    }
    return best<0 ? from : best;
}
/* Knobs: 0 zoom, 1 cursor, 2 track, 3 hop between points. The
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
    struct edit_state *s=state();
    int screen=(k&0x100u)!=0;k&=3u;
    int d=screen ? delta : knob_steps(view+(k==2u ? 88u : k==3u ? 120u : 56u),delta);
    if(!d)return;
    int dir=d>0 ? 1 : -1;
    if(s->page==3u) {                /* the clip view; only the upper knobs speed up (turned or dragged) */
        if(!screen && (k==0u || k==2u))d*=turn_steps(turn_speed(s,delta));
        int r=clip_view_op(&s->cv,CV_KNOB+k,d);
        if(r<=0)tl_say(r ? TL_MSG_STOP : TL_MSG_END);
        tl_redraw(view+TL_OFFSET);
        return;
    }
    if(s->page==5u) {                                /* the LFO page */
        if(screen)return;
        auto_told(lfo_op(LO_TURN,k,d,turn_steps(turn_speed(s,delta))));
        tl_redraw(view+TL_OFFSET);
        return;
    }
    if(s->page==4u && k==1u && auto_view_op(AV_LEARNING,0,0)) {auto_told(auto_view_op(AV_TURN,0,d));tl_redraw(view+TL_OFFSET);return;}
    if(k==0u) {
        /* the whole song, then only widths below it: a short song in "64
         * bars" looked wider than the whole song */
        int z=(int)s->zoom+dir;
        while(z>0 && z<(int)ZOOMS && (int32_t)zoom_bars[z]*MK_BAR>=tl_whole(s->whole,0))z+=dir;
        if(z<0 || z>=(int)ZOOMS)return;
        s->zoom=(uint32_t)z;
        tl_say((unsigned)z);                    /* the timeline shows the new width a moment */
        EDIT_REFRESH(view);
        return;
    }
    if(k==2u){track_step(view,d);return;}   /* track, one per step, no acceleration */
    unsigned sn=snap();
    int clicks=d*dir,steps=turn_steps(turn_speed(s,delta));
    struct transport t;
    read_t(&t);
    if(SESSION[0x7408])t.cursor=markers_position();   /* playing: from where it plays */
    if(k==1u)for(clicks*=steps;clicks;clicks--)t.cursor=markers_snap_step(t.cursor,dir,sn);
    else for(;clicks;clicks--)t.cursor=hop(t.cursor,dir);
    T_WRITE(SESSION,&t);
}

/* Step 55: a clip view knob on the screen, as stock's: a touch (0x16a)
 * moves the frame to its group, a drag (0x6e, the new value at +16; the
 * knob still holds the old one) turns it one step per change, in its
 * direction. Then the knobs show the values again (the knob keeps the
 * value the drag gave until then). */
static void knob(uint8_t *view,unsigned k,int delta);
/* Step 82: a double tap on knob q of the clip view: one lap, all of the clip
 * in view, the sound as recorded, no fade. START, END and MOVE: nothing. */
E3 static void knob_back(uint8_t *view,struct edit_state *s,unsigned q) {
    static const int16_t back[CLIP_KNOBS]={0,-1000,0,0,0,CV_HOME,-9999,9999};
    s->cv.set=q>>2;
    if(q==3u){uint32_t c=s->cv.changed;s->cv.zoom=255u;clip_view_op(&s->cv,CV_FIT,0);s->cv.changed=c;}
    else if(back[q] && clip_view_op(&s->cv,CV_KNOB+(q&3u),back[q])<0)tl_say(TL_MSG_STOP);
    edit_show();tl_redraw(view+TL_OFFSET);
}
/* The clip view knobs' events (vtable slot 12, else stock's 0x08127e98).
 * Step 82: a drag begins with 0x168 (+12: 1), without a touch before it (0x169
 * comes only when the finger is lifted without a drag), so the start from the
 * middle and the cleared distance belong here: several drags the same way ran
 * to the end of the knob and it stopped. */
E3 static int knob_event(uint8_t *w,const uint8_t *ev) {
    struct edit_state *s=state();
    if(*(const uint16_t *)ev==0x168u && *(const uint32_t *)(ev+12)) {
        *(int32_t *)(w+0x84)=*(int32_t *)(w+0x98)=500;
        if(s){s->knob_spare=0;s->turn_dir=0;}
    }
    return ((int (*)(uint8_t *,const uint8_t *))0x08127e99u)(w,ev);
}
/* The LFO page's knobs: two quick taps set one to its start value, a drag
 * turns it as far as the finger goes. */
E3 static void lfo_touch(uint8_t *view,struct edit_state *s,uint8_t *w,const uint8_t *ev,unsigned type,unsigned q) {
    if(type==0x16au) {
        s->knob_spare=0;
        if(w)*(int32_t *)(w+0x84)=*(int32_t *)(w+0x98)=500;
        if(*(const int32_t *)(ev+16)==1)lfo_op(LO_HOME,q,0,0);
    } else if(type==0x6eu) {
        int d=*(const int32_t *)(ev+16)-(w ? *(const int32_t *)(w+0x98) : 0);
        if(d)auto_told(lfo_drag(q,d,(int32_t *)&s->knob_spare));
    } else return;
    edit_show();tl_redraw(view+TL_OFFSET);
}
E3 static void knob_touch(uint8_t *view,const uint8_t *ev) {
    struct edit_state *s=state();
    unsigned type=*(const uint16_t *)ev,q=(*(const uint16_t *)(ev+12)-KNOB_ID)&15u;
    if(!s || s->page<3u || q>=CLIP_KNOBS)return;
    uint8_t *w=knob_w(q);
    if(s->page>=4u){lfo_touch(view,s,w,ev,type,q);return;}
    if(type==0x16au){s->knob_spare=0;s->turn_dir=0;}   /* a new drag: no distance, no speed from the last one */
    if(type==0x16au && w)*(int32_t *)(w+0x84)=*(int32_t *)(w+0x98)=500;   /* touched: a drag from the middle, both ways free (step 66) */
    if(type==0x16au && *(const int32_t *)(ev+16)==1){knob_back(view,s,q);return;}   /* step 82: a double tap */
    if(type==0x16au && s->cv.set%CV_GROUPS!=q>>2){s->cv.set=q>>2;edit_show();tl_redraw(view+TL_OFFSET);return;}
    if(type==0x16au)return;                          /* a tap in the group: nothing */
    if(type!=0x6eu)return;
    int d=*(const int32_t *)(ev+16)-(w ? *(const int32_t *)(w+0x98) : 0);   /* against the drag's last value (stock keeps it) */
    if(!d)return;
    s->cv.set=q>>2;
    int at=(int32_t)s->knob_spare,fast=touch_steps(turn_speed(s,d));
    if((at>0)!=(d>0))at=0;                          /* turned back: from here */
    at+=d;
    int n=at/TOUCH_UNITS;
    s->knob_spare=(uint32_t)(at-n*TOUCH_UNITS);
    if(n)knob(view,(q&3u)|0x100u,q&1u ? n : n*fast);   /* the upper knobs speed up */
}
/* Vtable slot 13 (0x0814ba00): knobs and refreshes. */
int edit_page_notify(uint8_t *view,const uint8_t *ev) {
    unsigned type=*(const uint16_t *)ev;
    if(IS_KNOB(*(const uint16_t *)(ev+12))){knob_touch(view,ev);return 0;}
    if(type==EV_KNOB && button(0) && (!view[V_BUSY] || state()->page>=4u)) {
        unsigned k=*(const uint16_t *)(ev+12);
        if(k<4u){knob(view,k,*(const int16_t *)(ev+16));return 0;}
    }
    if(type==212u && tl_lfo()) {                     /* shown: by A on MAIN, else (the EDIT button) the timeline */
        struct edit_state *s=state();
        if(!s->lfo)go_page(view,s->auto_back ? s->auto_back : 1u);
        s->lfo=0;
    }
    int r=STOCK_NOTIFY(view,ev);
    if(type==107u || type==108u || type==212u)edit_show();
    if(type==0x63u && button(0))tl_redraw(view+TL_OFFSET);   /* track selected */
    return r;
}

/* Stock's position text (0x081302a8: PLAY FROM, IN, OUT and the cursor on
 * EDIT) rounded to the nearest beat, bar:beat. In its place (step 67):
 * bar:beat:sixteenth, all three always, as the timeline writes them. */
void edit_time_text(void *view,const int64_t *ticks,char *out) {
    (void)view;
    /* The automation view's IN and OUT are too narrow for a position: their
     * names always (the return addresses of stock's two calls for them). */
    uint32_t from=(uint32_t)__builtin_return_address(0)&~1u;
    if((from==0x081308aeu || from==0x081309c0u) && state() && state()->page==4u) {
        const char *t=from==0x081308aeu ? "IN" : "OUT";
        while((*out++=*t++)!=0);
        return;
    }
    int64_t v=*ticks;
    int32_t t=v<0 ? 0 : v>0x3fffffff ? 0x3fffffff : (int32_t)v;
    tl_position(out,t);
}
/* The transport line's counter (stock snprintf "%d:%d" at 0x08139810, its own
 * text, which step 67 missed): bar:beat:sixteenth. Before bar 1 (count-in)
 * as stock. */
E3 int head_time_text(char *out,unsigned n,const char *fmt,int bar,int beat) {
    int64_t p=markers_position();
    if(p<0)return ((int (*)(char *,unsigned,const char *,...))0x08143777u)(out,n,fmt,bar,beat);
    tl_position(out,p>0x3fffffff ? 0x3fffffff : (int32_t)p);
    return 0;
}

/* Step 82: a double tap on a stock knob (0x08127e98: its tap posts 0x16a at
 * 0x08127ede, never at the end of a drag) gives it its factory value
 * (knob_defaults.h). As a drag does: the value (0x6e) to the page, then in
 * the knob. The time of the last tap is kept in the knob, in the two padding
 * bytes after +0x2dc. The tap itself goes last, as the page may change its
 * knobs on it. A knob of the clip view: its tap says 1 (knob_touch). */
#include "knob_defaults.h"
#define KNOB_SET ((void (*)(uint8_t *,unsigned,int32_t,int))0x08127b85u)
#define KNOB_POST ((int (*)(uint8_t *,const void *))0x0813a415u)
#define TAP_MS 400u
E3 static int factory(unsigned id,int32_t *v) {
    for(unsigned i=0;i<sizeof knob_value/sizeof *knob_value;i++)
        if(knob_value[i].id==id){*v=IS_EQ_Q(id) && TL_SELECTED>=CLIP_TRACKS ? EQ_Q_MAIN : knob_value[i].v;return 1;}
    *v=0;
    for(unsigned i=0;i<sizeof knob_zero/sizeof *knob_zero;i++)if(knob_zero[i]==id)return 1;
    return 0;
}
E3 int knob_tap(uint8_t *w,uint32_t *ev) {
    volatile uint16_t *last=(volatile uint16_t *)(w+0x2de);
    uint16_t now=(uint16_t)(*(volatile uint32_t *)0x3001eb3cu|1u);
    unsigned id=*(const uint16_t *)(w+0x94);
    int32_t v;
    int twice=*last && (uint16_t)(now-*last)<=TAP_MS;
    *last=twice ? 0 : now;
    if(twice && IS_KNOB(id))ev[4]=1;
    else if(twice && factory(id,&v) && *(const int32_t *)(w+0x98)!=v) {
        uint32_t e[6]={0x6eu,ev[1],ev[2],id,(uint32_t)v,0};
        KNOB_POST(w,e);
        KNOB_SET(w,id,v,1);
    }
    return KNOB_POST(w,ev);
}
