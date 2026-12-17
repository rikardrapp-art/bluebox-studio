/* Make WAV and Bounce (M4, wav_m4.c): zero flash in the cue icon M4 cave (0x0809C000,
 * under 0x800 used), before Auto Disarm (0x0809DC00). */
MEMORY { CAVE (rx) : ORIGIN = 0x0809C800, LENGTH = 0x1400 }
SECTIONS {
  .cave : { *(.text .text.* .rodata .rodata.*) } > CAVE
  /DISCARD/ : { *(.data .data.* .bss .bss.* COMMON .ARM.exidx* .comment) }
}
