#ifndef BLUEBOX_EXT_INSERT_M7_H
#define BLUEBOX_EXT_INSERT_M7_H
#include <stdint.h>
#include "ext_insert_params.h"
/* OUT2 Mode as the native output driver reads it (0x08051f78, graph+0x1b61a;
 * the node context is graph+0x50c8): nonzero Stereo, bus 16 to Out 2 L/R;
 * zero Mono, (L+R)/2 of bus 16 to Out 2 left and of bus 17 to the right. */
#define EI_OUT2_STEREO(ctx) (*((const volatile uint8_t *)(ctx)+0x16552u)!=0)
void *block_take(unsigned bytes,unsigned spare);   /* duck_engine_m7.c, same payload */
void ext_event(unsigned id,int32_t value);
void ext_output(void *ctx,unsigned clocks);
#endif
