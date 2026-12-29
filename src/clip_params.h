/* Pointer clips (POINTER_CLIPS.md): takes that play a part of a file, and
 * the EDIT page 2 edits on them. Shared by clip_m4.c (payload clip4) and
 * edit_page_m4.c (payload edit4). */
#ifndef BLUEBOX_CLIP_PARAMS_H
#define BLUEBOX_CLIP_PARAMS_H
#include <stdint.h>
#define CLIP_TRACKS  12u
#define CLIP_MAGIC   0x50494c43u     /* "CLIP" */
/* The clipboard (COPY, CUT): what the track played between IN and OUT, or
 * with ALL every track, as pieces of files; at is from the start of the
 * copied range. A piece from a looping clip that is longer than the rest of
 * its lap keeps the loop (loop > 0, starting phase ticks into a lap). */
#define CLIP_BOARD 256u
/* fade: FADE_PACK of its take's fades that reach it; lead: FADE_PACK of how
 * far the piece starts after its take's start and ends before its take's end
 * (inside the fades; step 65). PASTE gives a fade only where the lead is 0;
 * (Bounce, which rendered the curve, went in step 114.) */
struct clip_piece {int32_t at,len,ofs,loop,phase;uint16_t name,track;int32_t fade,lead,slip;};
/* UNDO: the takes an edit changed, as they were before it (group = the
 * edit). name CLIP_NONE: the take did not exist (the edit made it). */
#define CLIP_UNDO  1024u
#define CLIP_NONE  0xffffu
#define CLIP_MARKS 0xfffeu           /* asset: the markers (start, end, take, play) and START (ofs) */
struct clip_undo {uint16_t asset,name;uint32_t group;int32_t track,start,end,take,play,ofs,loop,phase,fade,slip;};
/* File names the clipboard and UNDO need (a cut take loses its own). */
#define CLIP_NAMES 512u
#define CLIP_NAME  128u
/* The EDIT timeline on the screen: x of its start, width, y of its bottom and
 * top, first tick, ticks shown, rows and their height (timeline_m4.h). */
struct tl_geo {int x0,width,top,bottom,start,span,rows,row_h;};
/* A take on the timeline: its number (newest on top), slot, x from a to
 * before b, track. */
struct clip_box {int32_t no;uint16_t i;int16_t a,b;uint16_t t;};
/* RAM only (SDRAM, allocated with the EDIT page); cleared when another
 * project is loaded. The takes themselves are saved by stock (assets.xml). */
struct clip_store {uint32_t magic;char project[64];
    uint32_t board_n,group,undo_n,names_n,touched;     /* touched: tracks to build again */
    /* B page highlight: its view and page, the last check (ms) and the take
     * heard on each track then (CLIP_NONE: none) */
    uint32_t b_view,b_page,b_last;uint16_t b_heard[CLIP_TRACKS];
    uint32_t all,board_all;                           /* ALL: the edits take every track; the clipboard was filled with it */
    uint32_t ripl;int32_t board_len;                  /* RIPL: CUT closes the gap, PASTE makes room; ticks of the copied range */
    struct clip_piece board[CLIP_BOARD];struct clip_undo undo[CLIP_UNDO];
    char names[CLIP_NAMES][CLIP_NAME];
    /* hold: an edit is running, its saves wait (2: one is due); marks: the
     * files a Remove, Delete or Clean takes; spare_j: the Bounce/Reverse job
     * until step 114, spare_m: Mark's state until step 113 */
    uint32_t hold,spare_j,spare_m[2],marks[32];
    struct clip_box boxes[1024];                      /* clip_paint: the takes on the screen */
    /* REDO: what UNDO took back, the same way; a new edit empties it. rec:
     * 1 recording, 2 just stopped (rec_time), 0 noted; active: the takes with
     * Play on before it, seen 10 times a second (rec_last) */
    uint32_t redo_n;struct clip_undo redo[CLIP_UNDO];
    uint32_t rec,rec_time,rec_last,active[32];
    uint32_t add_buf;                                 /* File -> Add: room to read a WAV header, 0: not made */
    uint32_t info;};                                  /* B page: stock's Delete question shows a notice */
/* Unused since the pointer clips (kept so the EDIT page layout stays). */
struct clip_copy {uint32_t valid,track;int64_t in,out;};
/* Clip fields of a take (asset set, type 6), saved in assets.xml:
 * CLIP_ID_OFS, "trackofs": where in its file the take starts playing, in
 * ticks (0: the start, as stock);
 * CLIP_ID_LOOP, "trackloop": bits 0..29 the loop length in ticks (0: plays
 * through), bit 30 set for a clip that points into a file it shares (drawn
 * in its own colour). Takes with the same file name share the file.
 * CLIP_ID_PHASE, "trackphase": how far into a lap a looping take starts.
 * CLIP_ID_FADE, "trackfade": the take's fade in (bits 0..14) and fade out
 * (bits 15..29) in units of 15 ticks, at most 16 bars each (FADE.md); bit
 * 30 (CLIP_MUTE, step 114): the clip is muted, drawn grey, not played.
 * CLIP_ID_SLIP, "trackslip" (step 97): how far SLIP has moved the sound in
 * the clip, in ticks, bit 29 set when negative (0: as recorded, whatever
 * START, END and MOVE did). Only the clip view reads it. */
#define CLIP_ID_OFS   0x86u
#define CLIP_ID_LOOP  0x87u
#define CLIP_ID_PHASE 0x88u
#define CLIP_ID_FADE  0x89u
#define CLIP_ID_SLIP  0x8au
#define SLIP_NEG      0x20000000
#define SLIP_PACK(x)  ((x)<0 ? (int32_t)SLIP_NEG|-(x) : (x))
#define SLIP_VAL(v)   ((v)&SLIP_NEG ? -((v)&(SLIP_NEG-1)) : (v))
#define FADE_UNIT     15                 /* ticks */
#define FADE_MAX      (16*3840)          /* ticks: 16 bars; the audio core takes 16 bits */
#define FADE_IN(f)    ((int32_t)((uint32_t)(f)&0x7fffu)*FADE_UNIT)
#define FADE_OUT(f)   ((int32_t)((uint32_t)(f)>>15&0x7fffu)*FADE_UNIT)
#define FADE_PACK(i,o) ((int32_t)((uint32_t)((i)/FADE_UNIT)|(uint32_t)((o)/FADE_UNIT)<<15))
#define CLIP_MUTE     0x40000000         /* step 114: bit 30 of CLIP_ID_FADE, the clip is muted (MUTE in the clip view) */
#define CLIP_LOOP_LEN 0x3fffffffu
#define CLIP_POINTER  0x40000000u
/* What the EDIT page buttons ask (clip_button). */
enum {CLIP_B_COPY,CLIP_B_CUT,CLIP_B_PASTE,CLIP_B_UNDO,CLIP_B_SPLIT,CLIP_B_REDO,CLIP_B_COUNT};
/* The EDIT page's state follows its buttons in one arena block, whose
 * address is LOOP_LINE->ui_button (loop_params.h). */
#define EDIT_BUTTONS 20u
/* step 60: the clip view's REV and SOLO are stock buttons (the last two);
 * step 64: with < > and SNAP in the third field, which has no knobs */
#define EB_MUTE 15u
#define EDIT_BUTTON_BYTES 160u
/* The clip view (EDIT page 3): the take shown and where it was, the knob
 * group, what the timeline shows (zoom 0: all of it, then halves around the
 * edge turned last), the last change (knob, ms, UNDO group), a save that
 * waits (ms, 0: none), the page under it, the last tap on the timeline and
 * the area of the knobs on the screen. */
struct clip_view {uint32_t clip;int32_t pos;uint32_t set,zoom;int32_t start,span;uint32_t end;
    uint32_t knob,time,group,save,back,tap;int32_t tap_x,tap_y,kx,ky,kw,kh;
    /* changed since it was opened: it was at was_a..was_b then */
    uint32_t changed;int32_t was_a,was_b;};
enum {CV_OPEN,CV_NEXT,CV_FIT,CV_RANGE,CV_CLOSE,CV_PICK,CV_KNOB};          /* clip_view_op; CV_KNOB + the knob */
#define CV_HOME 0x4000         /* SLIP, steps: back to 0, the sound as recorded in the clip (step 97) */
#define CV_MUTE (CV_KNOB+4u)   /* the MUTE button (REV until step 114; SOLO beside it until step 116) */
typedef int (*clip_text)(void *surface,int x,int y,const char *t,int z,unsigned color);
/* zoom: timeline level (0 = the whole song, as stock); turn_*: knob
 * acceleration (last event in ms, direction, speed in raw units per ms). */
struct edit_state {uint32_t page;char play_title[32];struct clip_copy copy;struct clip_store *store;
    uint32_t zoom,turn_last;int32_t turn_dir;float turn_rate;uint32_t tl_mute;   /* tl_mute: muted tracks (bits 0..11), soloed (16..27) */
    int32_t rec[3];     /* timeline while recording: start, last x drawn, on (bit 0; bit 1, step 98: the PUNCH lines hidden, blinking) */
    uint32_t label,message;  /* a word on the timeline until this time (ms, 0: none): TL_MSG_* or the zoom */
    int32_t whole,shown;     /* ticks of the whole song view; the cursor position last drawn (stopped) */
    struct clip_view cv;
    uint32_t tap,tap_id,was_on;int64_t was[3];   /* a tap on START, IN or OUT: when (ms), which, and what they were */
    int32_t all;uint32_t touch;                    /* ticks the whole song view shows; the last touch on the timeline (ms) */
    /* the clip view's stock knob widgets (CLIP_KNOBS of CLIP_KNOB_BYTES, then
     * their vtable that draws nothing): touch and drag only. knob_spare:
     * what a drag has moved since its last step (step 81) */
    uint32_t knobs,knob_spare;
    /* when MOVE was turned (ms, direction: its arrow lights), and edit4's
     * redraw (clip4 cannot link to it) */
    uint32_t move_ms;int32_t move_dir;uint32_t redraw;
    uint32_t auto_back,auto_spare,draw,stroke;
    uint32_t auto_clip,auto_move;uint32_t lfo,lfo_was;
    /* PASTE (steps 135, 138): copies in a row, where the last one left the cursor, the edit (clip_store.group), how many UNDO took back */
    uint32_t paste_n;int32_t paste_at;uint32_t paste_g,paste_back;};   /* lfo: the LFO page is being opened (step 130) */   /* step 126: auto4's, for clip4 (it links before it) */
/* step 122: the timeline page B comes back to; stroke: the finger on the timeline (tl_auto_touch) */
#define CLIP_KNOBS 8u        /* step 64: two groups of four (A switches them) */
#define CV_GROUPS 2u
#define CV_COLS 6u           /* columns of CV_CELL: the knobs' four, then the buttons' two */
#define CLIP_KNOB_BYTES 0x3d0u
#define CV_CELL 48           /* a clip view knob's column, as TRACK's */
#endif
