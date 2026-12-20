#ifndef BLUEBOX_EXT_INSERT_PARAMS_H
#define BLUEBOX_EXT_INSERT_PARAMS_H
/* External insert on Out 2 (EXT_INSERT.md): four settings in the main
 * channel's set (cell 12), shown under OUT2 Mode. Ids free in the stock
 * definition table and in Cobalt (tests/test_ext_insert.py checks). */
#define EI_TRACK2 0x1d1u    /* OUT2 Insert: 0 Off, 1..12 track */
#define EI_RET2   0x1d2u    /* OUT2 Return: 0..17 = In1, In1L, In1R .. In6R */
#define EI_TRACK3 0x1d3u    /* OUT3 Insert (OUT2 Mode Mono only) */
#define EI_RET3   0x1bfu    /* OUT3 Return */
#define EI_TRACKS 13u
#define EI_RETS   18u
#define EI_RET2_DEFAULT 15  /* In6 */
#define EI_RET3_DEFAULT 17  /* In6R */
#endif
