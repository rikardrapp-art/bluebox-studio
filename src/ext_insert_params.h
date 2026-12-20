#ifndef BLUEBOX_EXT_INSERT_PARAMS_H
#define BLUEBOX_EXT_INSERT_PARAMS_H
/* External insert on Out 2 (EXT_INSERT.md): six settings in the main
 * channel's set (cell 12), shown under OUT2 Mode. Ids free in the stock
 * definition table and in Cobalt (tests/test_ext_insert.py checks). */
#define EI_TRACK2 0x1d1u    /* OUT2 Insert: 0 Off, 1..12 track */
#define EI_RET2   0x1d2u    /* OUT2 Return: per input In1, In1L, In1R, In1 L+R */
#define EI_POS2   0x1dau    /* OUT2 Ins Pos: 0 Input, 1 Track */
#define EI_TRACK3 0x1d3u    /* OUT3 Insert (OUT2 Mode Mono only) */
#define EI_RET3   0x1bfu    /* OUT3 Return */
#define EI_POS3   0x1dbu    /* OUT3 Ins Pos */
#define EI_TRACKS 13u
#define EI_RETS   24u
#define EI_RET_INPUT(r) ((r)>>2)        /* 0..5 = In1..In6 */
#define EI_RET_PART(r)  ((r)&3u)        /* 0 the pair, 1 left, 2 right, 3 (L+R)/2 */
#define EI_RET2_DEFAULT 20  /* In6 */
#define EI_RET3_DEFAULT 22  /* In6R */
/* Input: the insert is on the track's input, before the recording: takes get
 * the effect and play back without it being added again. A stereo return
 * makes the take stereo. Track: on the whole track, after its EQ. */
#define EI_POS_INPUT 0
#define EI_POS_TRACK 1
#endif
