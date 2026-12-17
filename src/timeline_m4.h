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
 * Drawn under the takes (edit_timeline_under, where the stock draw goes on to
 * its children, 0x0812f914), in place of the stock grid, which always had
 * 10-20 px between its lines and so looked the same at every zoom:
 * - the IN-OUT range as a filled area (dark cyan while LOOP is on, dark red
 *   while PUNCH is on, else grey);
 * - the grid: lines at numbered bars (the number in a ruler under the rows),
 *   dim beats when zoomed in, ticks for the bars between when zoomed out;
 * - the selected track: its box at the left is wide and white; the boxes of
 *   the other tracks are grey (red when armed).
 *
 * Drawn after the stock picture (draw slot 1, 0x0814b950):
 * - the IN-OUT range: a 3 px band along the top and 2 px lines at IN and OUT,
 *   cyan while LOOP is on, red while PUNCH is on, light grey otherwise;
 * - START while it is on: a green line with a flag at the foot;
 * - for a moment after a zoom, its width in bars;
 * - markers: a yellow line with a flag at the top with the marker's number
 *   (1..8 from left to right);
 * - the cursor position (stopped) in the bottom right corner.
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
#define TL_SEC __attribute__((section(".cave2"),noinline))
#define C_GREY 9u
#define C_CYAN 5u
#define C_RED 6u
#define C_WHITE 15u
#define C_YELLOW 20u
#define C_LIGHT 22u       /* aaaaaa */
#define C_DIM 25u         /* 2b2b2b */
#define C_LINE 1u         /* 56565a, the stock grid */
#define C_GREEN 11u       /* 22bb22 */
#define C_RANGE 16u       /* 444444 */
#define C_RANGE_LOOP 26u  /* 046b7a */
#define C_RANGE_PUNCH 21u /* bb2222 */
#define C_BLACK 14u
/* 3x5 font: five rows of three bits, bit 2 = left */
static const char tl_chars[]="0123456789:/ABCDEFGHILNOPRSTUYMVXZ";
static const uint8_t tl_font[34][5]={
    /* M V X Z are last */
    {7,5,5,5,7},{2,6,2,2,7},{6,1,2,4,7},{6,1,2,1,6},{5,5,7,1,1},{7,4,6,1,6},{3,4,6,5,2},{7,1,2,2,2},{2,5,2,5,2},{2,5,3,1,6},
    {0,2,0,2,0},{1,1,2,4,4},{2,5,7,5,5},{6,5,6,5,6},{3,4,4,4,3},{6,5,5,5,6},{7,4,6,4,7},{7,4,6,4,4},{3,4,5,5,3},{5,5,7,5,5},
    {7,2,2,2,7},{4,4,4,4,7},{6,5,5,5,5},{2,5,5,5,2},{6,5,6,4,4},{6,5,6,5,5},{3,4,2,1,6},{7,2,2,2,2},{5,5,5,5,7},{5,5,2,2,2},
    {5,7,7,5,5},{5,5,5,5,2},{5,5,2,5,5},{7,1,2,4,7}};
#define TL_SELECTED (*(volatile uint16_t *)(MK_SESSION+0x7398u))
#define TL_SELECT   ((void (*)(uint8_t *,const uint16_t *))0x08121c91u)

static void tl_redraw(uint8_t *tl) {tl[TL_REDRAW]=1;tl[TL_REDRAW+1]=1;}
static void tl_rect(void *surface,int x,int y,int w,int h,unsigned color) {
    int r[4]={x,y,w,h};
    if(w>0 && h>0)TL_FILL(r,color,surface);
}
/* text with its lower left corner at x, y; z: pixel size; returns its width */
TL_SEC static int tl_text(void *surface,int x,int y,const char *t,int z,unsigned color) {
    int x0=x;
    for(;*t;t++,x+=4*z)
        for(unsigned i=0;tl_chars[i];i++) {
            if(tl_chars[i]!=*t)continue;
            for(int row=0;row<5;row++)
                for(int col=0;col<3;col++)
                    if(tl_font[i][row]&(4>>col))tl_rect(surface,x+col*z,y+(4-row)*z,z,z,color);
        }
    return x-x0;
}
TL_SEC static char *tl_number(char *p,int32_t v) {
    char d[10];unsigned n=0;
    do{d[n++]=(char)('0'+v%10);v/=10;}while(v && n<9u);
    while(n)*p++=d[--n];
    *p=0;
    return p;
}
/* bar:beat, and :sixteenth when it is not on a beat */
TL_SEC static void tl_position(char *p,int32_t t) {
    p=tl_number(p,t/MK_BAR+1);*p++=':';
    p=tl_number(p,t%MK_BAR/MARKERS_BEAT+1);
    if(t%MARKERS_BEAT){*p++=':';tl_number(p,t%MARKERS_BEAT/(MARKERS_BEAT/4)+1);}
}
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
TL_SEC static void tl_sync(uint8_t *tl) {
    int rows=*(const int *)(tl+TL_ROWS);
    uint32_t *mask=tl_mute_mask(),m=0;
    for(int i=0;i<rows && i<12;i++) {
        uint8_t *ch=MK_SESSION+0xc08u+(unsigned)i*0x30u;
        uint8_t arm=MK_GET(ch,0x162u)!=0;
        if(MK_GET(ch,0x160u))m|=1u<<i;
        if(tl[TL_ARM+i]!=arm){tl[TL_ARM+i]=arm;tl_redraw(tl);}
    }
    if(mask && *mask!=m){*mask=m;tl_redraw(tl);}
}
/* Zoomed in, the view follows the play position (or the cursor, stopped):
 * when it leaves the view or passes 7/8 of it, the view jumps so that it
 * stands 1/8 in from the left, from a bar line. A page at a time, not a
 * scroll every frame, which would draw the whole timeline all the time. */
#define TL_SET_RANGE ((void (*)(uint8_t *,const int64_t *,const int64_t *))0x0812fcf5u)
/* Stock places the cursor only when its tick changes, so after a zoom it
 * stood where it had been on the old scale (0x0812fd40 places it). */
#define TL_CURSOR ((void (*)(uint8_t *))0x0812fd41u)
TL_SEC static void tl_set(uint8_t *tl,const int64_t *start,const int64_t *span) {
    TL_SET_RANGE(tl,start,span);
    TL_CURSOR(tl);
}
/* Rows as high as the tracks of the project allow (stock: always 4 px), over
 * a ruler with the bar numbers. */
#define TL_RULER 13
TL_SEC static void tl_rows_fit(uint8_t *tl) {
    int n=*(const int *)(tl+TL_ROWS),h=((const int *)(tl+4))[3];
    if(n<1 || h<40)return;
    h=(h-1-TL_RULER)/n-2;
    *(int *)(tl+TL_ROW_H)=h<3 ? 3 : h>12 ? 12 : h;
}
/* The whole song (zoom 0): to the end of the last take that plays, up to a
 * whole 4 bars, at least 8 (stock: at least 30). With the cursor after that
 * it shows half as much again, and keeps that until the cursor is back: a
 * range that followed the cursor each time made it jump left on the screen,
 * and under a resting finger, whose place then was an earlier bar, the cursor
 * ran back all by itself (until step 41). For the same reason no range
 * changes under a finger. */
#define TL_GROW (4*MK_BAR)
TL_SEC static int32_t tl_song_end(void) {
    int32_t end=0;
    for(unsigned i=0;i<1024u;i++) {
        uint8_t *a=MK_SESSION+0xef8u+i*20u;
        const char *f=*(const char *const *)(a+16);
        if(!f || !f[0] || !MK_GET(a,0x16du))continue;
        int32_t e=MK_GET(a,0x167u);
        if(e>end)end=e;
    }
    return end>0x3ff00000 ? 0x3ff00000 : end;
}
#define TL_NOW (*(volatile uint32_t *)0x3001eb3cu)
#define TL_FINGERS 0x30d4u             /* stock: presses less releases */
static int tl_touched(const uint8_t *tl) {
    struct edit_state *s=state();
    if(!s || !s->touch)return 0;
    int32_t ms=(int32_t)(TL_NOW-s->touch);       /* -1: just now (touch is odd) */
    return ms<300 || (ms<5000 && *(const int32_t *)(tl+TL_FINGERS)>0);
}
TL_SEC static int32_t tl_whole(int32_t end,int touched) {
    struct edit_state *s=state();
    int64_t p=markers_position();
    int32_t pos=p<0 ? 0 : p>0x2a000000 ? 0x2a000000 : (int32_t)p,was=s ? s->all : 0;
    if(end<2*TL_GROW)end=2*TL_GROW;
    end=(end+TL_GROW-1)/TL_GROW*TL_GROW;
    if((pos>=end || touched) && was>end && pos<was)end=was;
    else if(pos>=end)end=(pos+pos/2)/TL_GROW*TL_GROW+TL_GROW;
    if(s)s->all=end;
    return end;
}
static struct clip_view *tl_clip(void) {         /* the clip view while it shows */
    struct edit_state *s=state();
    return s && s->page==3u ? &s->cv : 0;
}
TL_SEC static void tl_follow(uint8_t *tl) {
    struct tl_geo g;
    if(!tl_geo(tl,&g))return;                    /* ticks fit 30 bits */
    struct clip_view *v=tl_clip();
    if(v) {
        if(v->start!=g.start || v->span!=g.span) {
            int64_t from=v->start,span=v->span;
            tl_set(tl,&from,&span);
            tl_redraw(tl);
        }
        return;
    }
    if(!tl_zoomed()) {
        struct edit_state *s=state();
        if(!s || !s->whole)return;
        int32_t w=tl_whole(s->whole,tl_touched(tl));
        if(w!=g.span){int64_t from=g.start,span=w;tl_set(tl,&from,&span);}
        return;
    }
    if(tl_touched(tl))return;
    int64_t p=markers_position();
    int32_t pos=p<0 ? 0 : p>0x3fffffff ? 0x3fffffff : (int32_t)p;
    if(pos>=g.start && pos<g.start+g.span-g.span/8)return;
    int32_t f=pos-g.span/8;
    int64_t from=f<=0 ? 0 : f/MK_BAR*MK_BAR,span=g.span;
    if(from!=g.start)tl_set(tl,&from,&span);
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
/* The IN-OUT range on the screen: its first and last x; 0 when outside. */
TL_SEC static int tl_range(const struct tl_geo *g,int *a,int *b) {
    int64_t in=*(const int64_t *)(MK_SESSION+0x73f0u),out=*(const int64_t *)(MK_SESSION+0x73f8u);
    if(out<=in || out<=g->start || in>=(int64_t)g->start+g->span)return 0;
    *a=in<g->start ? g->x0 : tl_x(g,in);
    *b=tl_x(g,out);
    if(*b<0)*b=g->x0+g->width;
    return 1;
}
static int tl_loop_on(void) {
    void *set=loop_transport_set();
    return set && MK_GET(set,LOOP_ID_ON)!=0;
}
static int tl_punch_on(void) {return MK_SESSION[0x7401] || MK_SESSION[0x7402];}
/* Called by the stock draw in place of 0x0813a1f8, which draws the takes and
 * the cursor. The screen is two layers, each drawn by a pass of its own
 * (0x08134060): the lower one with ctx[0] set, then the upper one (cleared
 * first; the cursor and the frames of the takes) with only ctx[1]. Stock comes
 * here in both. The ground belongs to the lower one: in the upper it hid the
 * takes' fill and all that edit_timeline_draw adds (steps 29-34). */
void clip_paint(void *surface,const struct tl_geo *g,uint32_t muted);   /* clip4, --defsym */
void clip_view_paint(void *surface,const struct tl_geo *g,struct clip_view *v,clip_text text);
/* The children here in place of the stock loop: the cursor and the timeline's
 * frame; clip_paint draws the takes instead of the stock boxes. */
static void tl_child(uint8_t *child,uint8_t *ctx) {
    if(!child[0x30])(*(void (***)(uint8_t *,uint8_t *))child)[1](child,ctx);
}
TL_SEC void edit_timeline_under(uint8_t *tl,uint8_t *ctx) {
    struct tl_geo g;
    if(ctx[0] && tl_geo(tl,&g)) {
        void *surface=*(void **)(ctx+4);
        int h=g.top-g.bottom+1,a,b,sel=TL_SELECTED;
        int low=g.bottom+TL_RULER;               /* the rows are over the ruler */
        tl_rect(surface,g.x0-10,g.bottom,g.width+15,h,C_BLACK);
        struct clip_view *v=tl_clip();
        if(!v && tl_range(&g,&a,&b)) {
            int loop=tl_loop_on(),punch=tl_punch_on();
            if(loop || !punch)tl_rect(surface,a,low,b-a+1,h-TL_RULER,loop ? C_RANGE_LOOP : C_RANGE);
            /* PUNCH: dark red lines, every other; with LOOP thicker ones on the cyan */
            if(punch)for(int y=low;y<=g.top;y+=2+2*loop)tl_rect(surface,a,y,b-a+1,1+loop,C_RANGE_PUNCH);
        }
        /* lines at the numbered bars, 1 or every 4, 8 ..., at least 15 px
         * apart; dim beats when there is room; the other bars as ticks */
        float bar=(float)MK_BAR*(float)g.width/(float)g.span;
        int32_t step=1,first=g.start/MK_BAR,last=(g.start+g.span)/MK_BAR;
        if(bar<15.f)for(step=4;step<0x8000 && bar*(float)step<15.f;step*=2);
        int right=g.x0+g.width+4;                /* not under the cursor position (edit_timeline_draw) */
        struct edit_state *st=state();
        if(st && st->shown>=0){char t[16];tl_position(t,st->shown);for(const char *c=t;*c;c++)right-=8;right-=6;}
        int32_t word=step;                       /* the numbers: at least 30 px apart */
        while(word<0x8000 && bar*(float)word<30.f)word*=2;
        if(bar>=28.f)for(int32_t q=first*4;q<=last*4+3;q++) {
            int x=q&3 ? tl_x(&g,(int64_t)q*MARKERS_BEAT) : -1;
            if(x>=0)tl_rect(surface,x,low,1,h-TL_RULER,C_DIM);
        }
        for(int32_t n=bar<4.f ? first/step*step : first;n<=last;n+=bar<4.f ? step : 1) {
            int x=tl_x(&g,(int64_t)n*MK_BAR);
            if(x<0)continue;
            if(n%step){tl_rect(surface,x,low-2,1,2,C_LINE);continue;}
            tl_rect(surface,x,g.bottom,1,h,C_LINE);
            char t[12];
            int w=(int)(tl_number(t,n+1)-t)*8;
            if(n%word==0 && x+3+w<=right)tl_text(surface,x+3,g.bottom+1,t,2,C_LIGHT);
        }
        for(int i=0;!v && i<g.rows && i<12;i++) {
            int y=tl_row_y(&g,i);
            if(i==sel) {                         /* white; armed: a red core in it */
                tl_rect(surface,g.x0-10,y-1,9,g.row_h+2,C_WHITE);
                if(tl[TL_ARM+i])tl_rect(surface,g.x0-7,y,4,g.row_h,C_RED);
            }
            else tl_rect(surface,g.x0-7,y,4,g.row_h,tl[TL_ARM+i] ? C_RED : C_GREY);
        }
        uint32_t *muted=tl_mute_mask();
        if(v)clip_view_paint(surface,&g,v,tl_text);
        else clip_paint(surface,&g,muted ? *muted : 0u);
    }
    tl_child(tl+0x3078u,ctx);
    tl_child(tl+0x3038u,ctx);
}
/* A word in the middle for TL_LABEL_MS: the width after a zoom, or what COPY,
 * CUT, PASTE or UNDO did. */
#define TL_LABEL_MS 1200u
enum {TL_MSG_COPY=6,TL_MSG_CUT,TL_MSG_PASTE,TL_MSG_UNDO,TL_MSG_SPLIT,TL_MSG_STOP,TL_MSG_NOTHING,TL_MSG_FULL,TL_MSG_COUNT};
#define TL_MSG_TIME 0x80000000u       /* bits 28, 29: S, IN or OUT; below: its ticks */
static void tl_say(unsigned message) {
    struct edit_state *s=state();
    if(!s)return;
    s->message=message;s->label=(TL_NOW+TL_LABEL_MS)|1u;
}
TL_SEC static void tl_label_draw(const struct tl_geo *g,void *surface,unsigned message) {
    static const char *const names[TL_MSG_COUNT]={"ALL","64 BARS","32 BARS","16 BARS","8 BARS","4 BARS",
        "COPIED","CUT","PASTED","UNDONE","SPLIT","STOP FIRST","NOTHING","FULL"};
    const char *t=names[message<TL_MSG_COUNT ? message : 0u];
    char time[24],*p=time;
    if(message&TL_MSG_TIME) {
        for(const char *k=&"S\0\0\0IN\0\0OUT"[(message>>28&3u)*4u];*k;)*p++=*k++;
        *p++=' ';
        tl_position(p,(int32_t)(message&0xfffffffu));
        t=time;
    }
    int n=0;
    while(t[n])n++;
    int w=n*8+6,x=g->x0+(g->width-w)/2,y=(g->top+g->bottom)/2-8;
    tl_rect(surface,x-1,y-1,w+2,18,C_WHITE);
    tl_rect(surface,x,y,w,16,C_BLACK);
    tl_text(surface,x+4,y+3,t,2,C_WHITE);
}
/* Stock moves the cursor here (0x08130096) to the position rounded to a
 * whole beat, so SNAP 1/8 and 1/16 looked like 1/4. The exact position;
 * while playing only when it moves a pixel. */
#define TL_CURSOR_SET ((void (*)(uint8_t *,const int64_t *))0x0812fe0du)
TL_SEC void edit_timeline_cursor(uint8_t *tl,const int64_t *beat) {
    (void)beat;
    struct tl_geo g;
    int64_t at=markers_position();
    if(MK_SESSION[0x7408] && tl_geo(tl,&g) && tl_x(&g,at)==tl_x(&g,*(const int64_t *)(tl+0x30b8u)))return;
    TL_CURSOR_SET(tl,&at);
}
TL_SEC void edit_timeline_draw(uint8_t *tl,uint8_t *ctx) {
    tl_follow(tl);
    struct edit_state *st=state();
    if(!st){TL_DRAW(tl,ctx);return;}
    if(st->label && (int32_t)(TL_NOW-st->label)>=0){st->label=0;tl_redraw(tl);}
    /* stopped: the cursor position is written out, drawn again when it moves */
    int32_t at=MK_SESSION[0x7408] ? -1 : tl_clamp(markers_position());
    if(at!=st->shown){st->shown=at;tl_redraw(tl);}
    struct tl_geo g0;
    int32_t ra=0,rb=0;
    int rec=tl_recording(tl,tl_geo(tl,&g0) ? &g0 : 0,&ra,&rb);
    tl_sync(tl);
    int dirty=ctx[0];
    TL_DRAW(tl,ctx);
    struct tl_geo g;
    if(!dirty || !tl_geo(tl,&g))return;
    void *surface=*(void **)(ctx+4);
    int h=g.top-g.bottom+1;
    /* range IN-OUT */
    int a,b,clip=tl_clip()!=0;                   /* the clip view: no range, no START */
    if(clip);
    else if(tl_range(&g,&a,&b)) {
        int64_t in=*(const int64_t *)(MK_SESSION+0x73f0u),out=*(const int64_t *)(MK_SESSION+0x73f8u);
        int loop=tl_loop_on(),punch=tl_punch_on();
        unsigned c=loop ? C_CYAN : punch ? C_RED : C_LIGHT;
        tl_rect(surface,a,g.top-2,b-a+1,3,c);
        if(loop && punch)tl_rect(surface,a,g.top-5,b-a+1,3,C_RED);
        if(in>=g.start)tl_rect(surface,a,g.bottom,2,h,c);
        if(tl_x(&g,out)>=0)tl_rect(surface,b-1,g.bottom,2,h,c);
    } else {
        /* no range yet (OUT not after IN): each point that is set, as a
         * bracket open towards where the range will be. 0 = not set. */
        for(unsigned i=0;i<2u;i++) {
            int64_t t=*(const int64_t *)(MK_SESSION+0x73f0u+8u*i);
            int x=t>0 ? tl_x(&g,t) : -1;
            if(x<0)continue;
            int foot=i ? x-5 : x;
            tl_rect(surface,x-(int)i,g.bottom,2,h,C_LIGHT);
            tl_rect(surface,foot,g.top-2,6,3,C_LIGHT);
            tl_rect(surface,foot,g.bottom,6,2,C_LIGHT);
        }
    }
    if(at>=0) {                                  /* bottom right, on the ruler: the cursor (stopped) */
        char t[16];
        int n=0;
        tl_position(t,at);
        while(t[n])n++;
        int w=n*8+4,x=g.x0+g.width+4-w;
        tl_rect(surface,x,g.bottom,w,TL_RULER-1,C_BLACK);
        tl_text(surface,x+3,g.bottom+1,t,2,C_YELLOW);
    }
    /* the take being recorded */
    if(!clip && rec && rb>g.start && ra<g.start+g.span) {
        int xa=ra<g.start ? g.x0 : tl_x(&g,ra),xb=tl_x(&g,rb);
        if(xb<0)xb=g.x0+g.width;
        for(int i=0;i<g.rows && i<12;i++)
            if(tl[TL_ARM+i])tl_rect(surface,xa,tl_row_y(&g,i),xb-xa+1,g.row_h,C_RED);
    }
    /* START (the stock play from) while it is on: a green flag at the foot */
    if(!clip && MK_SESSION[0x7400]) {
        int x=tl_x(&g,*(const int64_t *)(MK_SESSION+0x73e8u));
        if(x>=0) {
            tl_rect(surface,x,g.bottom+TL_RULER,1,h-TL_RULER,C_GREEN);
            tl_rect(surface,x,g.bottom+TL_RULER,7,9,C_GREEN);
            tl_text(surface,x+2,g.bottom+TL_RULER+2,"S",1,C_BLACK);
        }
    }
    /* markers, over all the rest: numbered from left to right */
    int32_t beats[MARKERS_MAX];
    markers_read(beats);
    for(unsigned i=0;i<MARKERS_MAX;i++) {
        if(beats[i]<0)continue;
        unsigned n=0;
        for(unsigned k=0;k<MARKERS_MAX;k++)
            if(beats[k]>=0 && (beats[k]<beats[i] || (beats[k]==beats[i] && k<i)))n++;
        int x=tl_x(&g,(int64_t)beats[i]*MARKERS_BEAT);
        if(x<0)continue;
        tl_rect(surface,x,g.bottom,1,h,C_YELLOW);
        tl_rect(surface,x,g.top-8,7,9,C_YELLOW);           /* flag: 7 x 9 */
        char t[2]={(char)('1'+n),0};
        tl_text(surface,x+2,g.top-6,t,1,C_BLACK);
    }
    if(st->label)tl_label_draw(&g,surface,st->message);
}

/* A touch on a row selects that track; the stock touch then moves the cursor. */
static int clip_touch(uint8_t *tl,const int *point);
TL_SEC int edit_timeline_touch(uint8_t *tl,const int *point) {
    struct tl_geo g;
    tl_geo(tl,&g);
    struct edit_state *s=state();
    if(s)s->touch=TL_NOW|1u;
    if(tl_clip())return clip_touch(tl,point);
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
