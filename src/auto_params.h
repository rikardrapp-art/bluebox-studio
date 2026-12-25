#ifndef BLUEBOX_AUTO_PARAMS_H
#define BLUEBOX_AUTO_PARAMS_H
/* Automation (AUTOMATION.md, step 121). One block in the M4's heap (SDRAM),
 * written by the M4 only (auto_m4.c, no data cache) and read by the audio
 * core (auto_m7.c), which drops its cached copy of a line before it reads it.
 * A lane is one parameter of one track: lane = parameter*12 + track; so far
 * parameter 0, the volume. The rest are room for the next steps. */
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
struct auto_box {
    /* the line the audio core reads every block. hold: tracks whose fader
     * the hand has (bit per track); has: tracks with points. seq: odd while
     * the lane is being changed. */
    uint32_t magic;
    uint16_t hold[AUTO_PARAMS],has[AUTO_PARAMS];
    uint8_t seq[12];
    /* the second and later lines */
    uint8_t seq_more[AUTO_LANES-12u];uint8_t pad[28];
    uint16_t n[AUTO_LANES];
    struct auto_point p[AUTO_LANES][AUTO_MAX];
};
_Static_assert(__builtin_offsetof(struct auto_box,seq_more)==32u && __builtin_offsetof(struct auto_box,n)==96u && !(__builtin_offsetof(struct auto_box,p)&31u),"the lines the audio core reads");
/* The M4's own part, behind it: never read by the audio core. */
struct auto_write {                 /* a lane being written */
    int32_t t,v;                    /* written up to here, with this value */
    int32_t ot,ov;                  /* the last old point passed */
    float lo,hi;                    /* slopes from the anchor that pass every point left out */
    uint16_t i,a;                   /* where the next old point is; the anchor */
};
struct auto_m4 {
    struct auto_box box;
    uint32_t on,playing,sent,shown,tap,jump_to,jump_from,full;
    int32_t pos;                    /* the last play position seen */
    uint16_t writing,has_undo,undo_track,undo_n;
    int32_t last[AUTO_TRACKS];      /* the level last seen or set here */
    struct auto_write w[AUTO_TRACKS];
    struct auto_point undo[AUTO_MAX];
};
#define AUTO_PTR_AT 53748u          /* where the scene bank keeps the pointer (pc_m4.c checks it) */
#endif
