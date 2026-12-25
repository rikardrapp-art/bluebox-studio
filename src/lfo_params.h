#ifndef BLUEBOX_LFO_PARAMS_H
#define BLUEBOX_LFO_PARAMS_H
/* Track volume LFO (LFO.md, step 120): four settings in the main channel's
 * set (cell 12), saved by the project. Ids past the stock table, in the
 * extended one (make_release.py): no more are free below 0x20a. Not for MIDI
 * Learn, whose table on the audio core ends at 0x20a (ext_knob). */
#define LFO_TRACK 0x2a8u   /* 0 Off, 1..12 */
#define LFO_DEPTH 0x2a9u   /* 0..1000 */
#define LFO_RATE  0x2aau   /* index into lfo_ticks */
#define LFO_SHAPE 0x2abu
#define LFO_IS(id) ((unsigned)(id)-LFO_TRACK<4u)
#define LFO_RATES 8u
#define LFO_SHAPES 6u
enum {LFO_SINE,LFO_TRI,LFO_FALL,LFO_RISE,LFO_SQUARE,LFO_RANDOM};
#define LFO_DEPTH_DEFAULT 500
#define LFO_RATE_DEFAULT 4   /* 1 Bar */
#endif
