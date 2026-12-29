#ifndef BLUEBOX_AUTO_PARAMS_H
#define BLUEBOX_AUTO_PARAMS_H
/* Automation (AUTOMATION.md, step 121). One block in the M4's heap (SDRAM),
 * written by the M4 only (auto_m4.c, no data cache) and read by the audio
 * core (auto_m7.c), which drops its cached copy of a line before it reads it.
 * A track has four lanes, one for each knob of the automation view: lane =
 * knob*12 + track. Knob 0 is always the Level; the others are learnt (step
 * 122): id[lane] is the parameter. */
#include <stdint.h>
#define AUTO_TRACKS 12u
#define AUTO_PARAMS 4u
#define AUTO_LANES (AUTO_TRACKS*AUTO_PARAMS)
#define AUTO_MAX 2048u             /* points in a lane */
#define AUTO_MAGIC 0x4155544fu     /* "AUTO" */
#define AUTO_LINK 0x2adu           /* event to the audio core (Main's queue, not a setting): where the block is */
#define AUTO_LEVEL 0x4u            /* the track's Level, 1/1000 dB, -60000..6000 */
#define AUTO_CTRL 0x2acu           /* MIDI Controls "Auto:" */
struct auto_point {int32_t t,v;};  /* ticks (960 per quarter), value; sorted by t, two at one tick are a step */
/* The piece of a lane being played (audio core only). */
struct auto_seg {int32_t t0,t1,v0,v1;int32_t sent;uint8_t seq,ok;uint16_t id:15,set:1;};
#define AUTO_MORE (AUTO_LANES-AUTO_TRACKS)
struct auto_box {
    /* the line the audio core reads every block. hold: tracks whose fader
     * the hand has (bit per track); has: tracks with points. seq: odd while
     * the lane is being changed. */
    uint32_t magic;
    uint16_t hold[AUTO_PARAMS],has[AUTO_PARAMS];
    uint8_t seq[12];                /* seq[lane] goes on in seq_more */
    /* the second and later lines */
    uint8_t seq_more[AUTO_LANES-12u];uint32_t lfo;uint8_t pad[24];   /* lfo: where the LFOs' block is (lfo_params.h) */
    uint16_t n[AUTO_LANES],id[AUTO_LANES];
    struct auto_point p[AUTO_LANES][AUTO_MAX];
    /* on lines of its own, the audio core's only (cached there): where the
     * lanes of the knobs 1..3 are. Not in DTCM: Post Bypass and Freeze need
     * what is left of that. */
    struct auto_seg play[AUTO_MORE] __attribute__((aligned(32)));
    uint8_t play_end[0] __attribute__((aligned(32)));
};
_Static_assert(__builtin_offsetof(struct auto_box,seq_more)==32u && __builtin_offsetof(struct auto_box,n)==96u && !(__builtin_offsetof(struct auto_box,p)&31u),"the lines the audio core reads");
/* The M4's own part, behind it: never read by the audio core. */
struct auto_write {                 /* a lane being written */
    int32_t t,v;                    /* written up to here, with this value */
    int32_t ot,ov;                  /* the last old point passed */
    float lo,hi;                    /* slopes from the anchor that pass every point left out */
    uint16_t i,a;                   /* where the next old point is; the anchor */
};
enum {AUTO_OFF,AUTO_READ,AUTO_REC};
#define AUTO_CHOICES 40u            /* at most this many parameters can be learnt */
struct auto_m4 {
    struct auto_box box;
    uint32_t mode,playing,sent,shown,tap,jump_to,jump_from;
    uint32_t say;                   /* a word for the message band (auto_text), 0 none */
    uint32_t knob,learn;            /* the view: the knob last used; the one waiting for Learn + 1 */
    uint32_t learn_at;              /* the track seen[] is of */
    uint32_t painted,drawn,face;    /* the view: when it was drawn (ms), what it showed, what the buttons showed */
    int32_t pos;                    /* the last play position seen */
    uint32_t idle;                  /* last[] is what the knobs were while stopped */
    uint32_t marks;                 /* what the pages 1 and 2 showed */
    int32_t draw_t,draw_v;          /* the finger's last point */
    uint16_t drawing,stroke;       /* lane + 1; stroke: it has written */
    uint16_t armed[AUTO_PARAMS];    /* turned in REC while stopped: written from where Play starts */
    uint16_t writing[AUTO_PARAMS],has_undo,undo_lane,undo_n,undo_id;
    int32_t last[AUTO_LANES];       /* the value last seen or set here */
    int32_t seen[AUTO_CHOICES];     /* the track's parameters when Learn began */
    struct auto_write w[AUTO_LANES];
    struct auto_point undo[AUTO_MAX];
    struct auto_more *more;
    uint32_t clear_tap,clear_did,undo_all;   /* CLEAR: when, did it change something; undo_all: the knobs in more->all (bits) */
};
/* Step 126: what the clip edits do to the points, their UNDO and REDO, and the
 * clipboards. A block of its own, made when the heap has room for it. */
struct auto_piece {uint32_t g;uint16_t lane,id,n,pad;uint32_t at;};   /* a lane as it was; g: the clip edit (clip_store.group) */
#define AUTO_KEPT 16384u
struct auto_hist {uint32_t n,used;struct auto_piece e[256];struct auto_point p[AUTO_KEPT];};
struct auto_more {
    struct auto_hist undo,redo,board;      /* board: the pieces copied with the clips, ticks from IN */
    int32_t board_len;uint32_t board_all;
    uint32_t move_g;int32_t move_a,move_b;  /* the MOVE under way: its edit, where the clip was */
    uint32_t one_n,one_id;int32_t one_len;struct auto_point one[AUTO_MAX+4u];   /* COPY in the automation view */
    struct auto_point tmp[AUTO_MAX+4u];
    /* CLEAR twice (step 133): the track's other lanes as they were, for UNDO */
    uint16_t all_n[AUTO_PARAMS],all_id[AUTO_PARAMS];struct auto_point all[AUTO_PARAMS][AUTO_MAX];
    /* PASTE (steps 135, 138): the last change is one (1), taken back by UNDO
     * (2); its lane, the cursor since, and where the next one goes: the cursor,
     * which moved there, or while the song plays the end of the copy */
    uint32_t again,again_l;int32_t again_at,again_next;
};
enum {AC_COPY,AC_CUT,AC_CLOSE,AC_ROOM,AC_PASTE,AC_MOVE,AC_BACK,AC_AGAIN};   /* auto_clip */
typedef void (*auto_clip_fn)(unsigned op,uint32_t tracks,int32_t a,int32_t b,uint32_t g);
/* The automation view on EDIT (auto_m4.c, called by edit_page_m4.c). */
struct tl_geo;
/* AV_TURN: another parameter for the curve that waits for LEARN; AV_PICK: a
 * tap on box k: that curve; on the chosen one or a free one LEARN (step 133). */
enum {AV_TURN,AV_LEARN=4,AV_CLEAR,AV_LEARNING,AV_UNDO,AV_PICK,AV_COPY,AV_PASTE};
enum {AV_OK,AV_NOTHING,AV_LEARN_FIRST,AV_FIXED,AV_CLEARED,AV_BACK,AV_RANGE,AV_FULL,AV_COPIED,AV_PASTED,AV_NO_RANGE,AV_ALL_CLEARED,AV_UNDONE};   /* what came of it */
struct auto_field {int x,y,w,h;uint8_t *format;};
#define AUTO_BOX 27            /* four boxes at the top of the timeline, on the automation view and the LFO page: their height */
#define BOX_X0(g) ((g)->x0-1)  /* right of the tracks' dots */
#define BOX_W(g) ((g)->width+6)
/* One of them (step 134): two lines, a line below them (color 0: none), a frame when chosen. lfo_m4.c */
struct tl_geo;
void box_draw(void *surface,const struct tl_geo *g,unsigned k,const char *name,const char *value,unsigned color,int chosen);
#define AUTO_PTR_AT 53748u          /* where the scene bank keeps the pointer (pc_m4.c checks it) */
#endif
