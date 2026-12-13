/* EDIT timeline overlay (TIMELINE.md). Included by edit_page_m4.c.
 *
 * Stock timeline widget (EDIT view +0x98, built by 0x0812ff14, vtable
 * 0x0814b94c, used only by EDIT): rect at +4 {x, y from the bottom, w, h};
 * the visible ticks start at +0x30c0 and span +0x30c8 (int64); a tick maps to
 * x = rect.x+10 + (tick-start)/span*(rect.w-15) (stock draw 0x0812f720 and
 * touch 0x0812f9a4). Rows (one per track, row i = channel i): count +0x30d8,
 * height +0x30dc, row i at y = top-(i+1)*(height+2), the arm box (red when
 * armed) at its left. +0x30d0/+0x30d1 set = draw again.
 *
 * Drawn after the stock picture (draw slot 1, 0x0814b950):
 * - the IN-OUT range: a 2 px band along the top and a line at IN and at OUT,
 *   cyan while LOOP is on, red while PUNCH is on, grey otherwise;
 * - markers: a small yellow flag at the top with the marker's number (1..8
 *   from left to right) in a 3x5 pixel font, no line, so they stay quiet;
 * - the selected track: a white line above and below its row;
 * - SNAP (the grid of the cursor knob, taps and MARK) in the bottom right
 *   corner, in the same 3x5 pixel font, so page 1 shows it too.
 * The selected track is the stock one (session+0x7398, set by 0x08121c90,
 * which tells every page with notification 0x63): the track chosen on the
 * mixer. Rows are only 4 px (+2 between), too thin to aim at reliably, so a
 * touch (slot 5, 0x0814b960) on a row selecting it is a convenience; then the
 * stock touch moves the cursor as before (to the nearest bar). */
#ifndef BLUEBOX_TIMELINE_M4_H
#define BLUEBOX_TIMELINE_M4_H
#include <stdint.h>
#include "loop_params.h"
#include "markers_m4.h"
#define TL_OFFSET   0x98u
#define TL_START    0x30c0u
#define TL_SPAN     0x30c8u
#define TL_REDRAW   0x30d0u
#define TL_ROWS     0x30d8u
#define TL_ROW_H    0x30dcu
#define TL_DRAW     ((void (*)(uint8_t *,uint8_t *))0x0812f721u)
#define TL_TOUCH    ((int (*)(uint8_t *,const int *))0x0812f9a5u)
#define TL_FILL     ((void (*)(const int *,unsigned,void *))0x0813647fu)
#define C_GREY 9u
#define C_CYAN 5u
#define C_RED 6u
#define C_WHITE 15u
#define C_YELLOW 20u
#define C_BLACK 14u
/* 3x5 digits 1..8: five rows of three bits, bit 2 = left */
static const uint8_t tl_digits[8][5]={
    {2,6,2,2,7},{6,1,2,4,7},{6,1,2,1,6},{5,5,7,1,1},
    {7,4,6,1,6},{3,4,6,5,2},{7,1,2,2,2},{2,5,2,5,2}};
/* the letters of the SNAP names (BAR 1/4 1/8 1/16 OFF), same rows */
static const char tl_letters[]="BAR/OF";
static const uint8_t tl_letter_rows[6][5]={
    {6,5,6,5,6},{2,5,7,5,5},{6,5,6,5,5},{1,1,2,4,4},{2,5,5,5,2},{7,4,6,4,4}};
static const char *const tl_snap_names[SNAP_COUNT]={"BAR","1/4","1/8","1/16","OFF"};
static const uint8_t *tl_glyph(char c) {
    if(c>='1' && c<='8')return tl_digits[c-'1'];
    for(unsigned i=0;tl_letters[i];i++)if(tl_letters[i]==c)return tl_letter_rows[i];
    return 0;
}
#define TL_SELECTED (*(volatile uint16_t *)(MK_SESSION+0x7398u))
#define TL_SELECT   ((void (*)(uint8_t *,const uint16_t *))0x08121c91u)

static void tl_redraw(uint8_t *tl) {tl[TL_REDRAW]=1;tl[TL_REDRAW+1]=1;}
static void tl_rect(void *surface,int x,int y,int w,int h,unsigned color) {
    int r[4]={x,y,w,h};
    if(w>0 && h>0)TL_FILL(r,color,surface);
}
struct tl_geo {int x0,width,top,bottom,start,span,rows,row_h;};
static int tl_geo(const uint8_t *tl,struct tl_geo *g) {
    const int *r=(const int *)(tl+4);
    int64_t start=*(const int64_t *)(tl+TL_START),span=*(const int64_t *)(tl+TL_SPAN);
    g->x0=r[0]+10;g->width=r[2]-15;g->bottom=r[1];g->top=r[1]+r[3]-1;
    g->start=start<0 ? 0 : start>0x3fffffff ? 0x3fffffff : (int)start;
    g->span=span<=0 || span>0x3fffffff ? 0 : (int)span;
    g->rows=*(const int *)(tl+TL_ROWS);g->row_h=*(const int *)(tl+TL_ROW_H);
    return g->width>0 && g->span>0;
}
/* x of a tick, or -1 off screen */
static int tl_x(const struct tl_geo *g,int64_t tick) {
    if(tick<g->start || tick>(int64_t)g->start+g->span)return -1;
    return g->x0+(int)((float)(int32_t)(tick-g->start)*(float)g->width/(float)g->span);
}
static int tl_row_y(const struct tl_geo *g,int i) {return g->top-(i+1)*(g->row_h+2);}

/* The stock arm boxes (+0x30e0+i) are copied from the session only when the
 * view is built, so arming by MIDI showed only after a page change. Synced
 * every frame here, with mute (a bit per track in the page state) to grey a
 * muted row; a change draws again. */
#define TL_ARM   0x30e0u
static uint32_t *tl_mute_mask(void);
static unsigned tl_zoomed(void);
static int32_t *tl_rec(void);
#define TL_SEC __attribute__((section(".cave2"),noinline))
TL_SEC static uint32_t tl_sync(uint8_t *tl) {
    int rows=*(const int *)(tl+TL_ROWS);
    uint32_t *mask=tl_mute_mask(),m=0;
    for(int i=0;i<rows && i<12;i++) {
        uint8_t *ch=MK_SESSION+0xc08u+(unsigned)i*0x30u;
        uint8_t arm=MK_GET(ch,0x162u)!=0;
        if(MK_GET(ch,0x160u))m|=1u<<i;
        if(tl[TL_ARM+i]!=arm){tl[TL_ARM+i]=arm;tl_redraw(tl);}
    }
    if(mask && *mask!=m){*mask=m;tl_redraw(tl);}
    return m;
}
/* Zoomed in, the view follows the play position (or the cursor, stopped):
 * when it leaves the view or passes 7/8 of it, the view jumps so that it
 * stands 1/8 in from the left, from a bar line. A page at a time, not a
 * scroll every frame, which would draw the whole timeline all the time. */
#define TL_SET_RANGE ((void (*)(uint8_t *,const int64_t *,const int64_t *))0x0812fcf5u)
TL_SEC static void tl_follow(uint8_t *tl) {
    if(!tl_zoomed())return;
    struct tl_geo g;
    if(!tl_geo(tl,&g))return;                    /* ticks fit 30 bits */
    int64_t p=markers_position();
    int32_t pos=p<0 ? 0 : p>0x3fffffff ? 0x3fffffff : (int32_t)p;
    if(pos>=g.start && pos<g.start+g.span-g.span/8)return;
    int32_t f=pos-g.span/8;
    int64_t from=f<=0 ? 0 : f/MK_BAR*MK_BAR,span=g.span;
    if(from!=g.start)TL_SET_RANGE(tl,&from,&span);
}
/* While recording, the take so far: red on each armed row from where it
 * started (the play position when recording began, or IN with PUNCH on) to
 * the play position (or OUT with Punch Out on). Stock adds the take only at
 * the stop. Drawn again when its end moves a pixel, not every frame. */
static int32_t tl_clamp(int64_t v) {return v<0 ? 0 : v>0x3fffffff ? 0x3fffffff : (int32_t)v;}
TL_SEC static int tl_recording(uint8_t *tl,const struct tl_geo *g,int32_t *a,int32_t *b) {
    int32_t *r=tl_rec();
    if(!r)return 0;
    int32_t pos=tl_clamp(markers_position());
    if(!MK_SESSION[0x73d7]){if(r[2]){r[2]=0;tl_redraw(tl);}return 0;}
    if(!r[2]){r[2]=1;r[0]=pos;r[1]=-1;}
    int32_t from=r[0],to=pos;
    if(MK_SESSION[0x7401]){int32_t in=tl_clamp(*(const int64_t *)(MK_SESSION+0x73f0u));if(in>from)from=in;}
    if(MK_SESSION[0x7402]){int32_t out=tl_clamp(*(const int64_t *)(MK_SESSION+0x73f8u));if(out<to)to=out;}
    if(to<from)to=from;
    *a=from;*b=to;
    int x=g ? tl_x(g,to) : -1;
    if(x!=r[1]){r[1]=x;tl_redraw(tl);}
    return to>from;
}
TL_SEC void edit_timeline_draw(uint8_t *tl,uint8_t *ctx) {
    tl_follow(tl);
    struct tl_geo g0;
    int32_t ra=0,rb=0;
    int rec=tl_recording(tl,tl_geo(tl,&g0) ? &g0 : 0,&ra,&rb);
    uint32_t muted=tl_sync(tl);
    int dirty=ctx[0];
    TL_DRAW(tl,ctx);
    struct tl_geo g;
    if(!dirty || !tl_geo(tl,&g))return;
    void *surface=*(void **)(ctx+4);
    int h=g.top-g.bottom+1;
    /* range IN-OUT */
    int64_t in=*(const int64_t *)(MK_SESSION+0x73f0u),out=*(const int64_t *)(MK_SESSION+0x73f8u);
    if(out>in) {
        void *set=loop_transport_set();
        unsigned c=set && MK_GET(set,LOOP_ID_ON) ? C_CYAN : MK_SESSION[0x7401] || MK_SESSION[0x7402] ? C_RED : C_GREY;
        int a=in<g.start ? g.x0 : tl_x(&g,in),b=tl_x(&g,out);
        if(b<0 && out>in)b=out>(int64_t)g.start ? g.x0+g.width : -1;
        if(a>=0 && b>=a) {
            tl_rect(surface,a,g.top-1,b-a+1,2,c);
            if(in>=g.start)tl_rect(surface,a,g.bottom,1,h,c);
            if(tl_x(&g,out)>=0)tl_rect(surface,b,g.bottom,1,h,c);
        }
    }
    /* markers: numbered from left to right */
    int32_t beats[MARKERS_MAX];
    markers_read(beats);
    for(unsigned i=0;i<MARKERS_MAX;i++) {
        if(beats[i]<0)continue;
        unsigned n=0;
        for(unsigned k=0;k<MARKERS_MAX;k++)
            if(beats[k]>=0 && (beats[k]<beats[i] || (beats[k]==beats[i] && k<i)))n++;
        int x=tl_x(&g,(int64_t)beats[i]*MARKERS_BEAT);
        if(x<0)continue;
        tl_rect(surface,x,g.top-6,5,7,C_YELLOW);           /* flag: 5 x 7 */
        for(int row=0;row<5;row++)
            for(int col=0;col<3;col++)
                if(tl_digits[n][row]&(4>>col))tl_rect(surface,x+1+col,g.top-1-row,1,1,C_BLACK);
    }
    /* SNAP, bottom right: white 3x5 letters on black */
    {
        void *set=loop_transport_set();
        unsigned sn=set ? (unsigned)MK_GET(set,SNAP_ID) : 0u;
        const char *t=tl_snap_names[sn<SNAP_COUNT ? sn : 0u];
        unsigned n=0;
        while(t[n])n++;
        int w=(int)n*4+1,x=g.x0+g.width+4-w,y=g.bottom+1;
        tl_rect(surface,x,y,w,7,C_BLACK);
        for(unsigned i=0;i<n;i++) {
            const uint8_t *gl=tl_glyph(t[i]);
            for(int row=0;gl && row<5;row++)
                for(int col=0;col<3;col++)
                    if(gl[row]&(4>>col))tl_rect(surface,x+1+(int)i*4+col,y+5-row,1,1,C_WHITE);
        }
    }
    /* looping clips: a black line across the row at each lap (every k-th
     * when laps are closer than 3 px) */
    for(unsigned i=0;i<1024u;i++) {
        uint8_t *a=MK_SESSION+0xef8u+i*20u;
        const char *f=*(const char *const *)(a+16);
        if(!f || !f[0] || !MK_GET(a,0x16du))continue;
        int32_t len=MK_GET(a,0x87u)&0x3fffffff,st=MK_GET(a,0x166u),e=MK_GET(a,0x167u),t=MK_GET(a,0x164u);
        if(len<=0 || e-st<=len || t<0 || t>=g.rows)continue;
        int32_t k=(int32_t)(3.0f*(float)g.span/((float)len*(float)g.width))+1;
        int y=tl_row_y(&g,t);
        for(int32_t p=st+k*len;p<e;p+=k*len) {
            int x=tl_x(&g,p);
            if(x>=0)tl_rect(surface,x,y,1,g.row_h,C_BLACK);
        }
    }
    /* muted tracks: their takes grey instead of pink */
    for(unsigned i=0;i<1024u;i++) {
        uint8_t *a=MK_SESSION+0xef8u+i*20u;
        const char *f=*(const char *const *)(a+16);
        if(!f || !f[0] || !MK_GET(a,0x16du))continue;
        int32_t st=MK_GET(a,0x166u),e=MK_GET(a,0x167u),t=MK_GET(a,0x164u);
        if(t<0 || t>=g.rows || t>=12 || !(muted>>t&1u) || e<=st)continue;
        if(e<=g.start || st>=g.start+g.span)continue;
        int xa=st<g.start ? g.x0 : tl_x(&g,st),xb=tl_x(&g,e);
        if(xb<0)xb=g.x0+g.width;
        tl_rect(surface,xa,tl_row_y(&g,t),xb-xa+1,g.row_h,C_GREY);
    }
    /* the take being recorded */
    if(rec && rb>g.start && ra<g.start+g.span) {
        int xa=ra<g.start ? g.x0 : tl_x(&g,ra),xb=tl_x(&g,rb);
        if(xb<0)xb=g.x0+g.width;
        for(int i=0;i<g.rows && i<12;i++)
            if(tl[TL_ARM+i])tl_rect(surface,xa,tl_row_y(&g,i),xb-xa+1,g.row_h,C_RED);
    }
    /* selected track */
    int sel=TL_SELECTED;
    if(sel<g.rows) {
        int y=tl_row_y(&g,sel);
        tl_rect(surface,g.x0-10,y-1,g.width+15,1,C_WHITE);
        tl_rect(surface,g.x0-10,y+g.row_h,g.width+15,1,C_WHITE);
    }
}

/* A touch on a row selects that track; the stock touch then moves the cursor. */
TL_SEC int edit_timeline_touch(uint8_t *tl,const int *point) {
    struct tl_geo g;
    tl_geo(tl,&g);
    for(int i=0;i<g.rows;i++) {
        int y=tl_row_y(&g,i);
        if(point[1]>=y-1 && point[1]<=y+g.row_h) {
            uint16_t ch=(uint16_t)i;
            if(TL_SELECTED!=ch){TL_SELECT(MK_SESSION,&ch);tl_redraw(tl);}
            break;
        }
    }
    return TL_TOUCH(tl,point);
}
#endif
