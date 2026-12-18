/* Cue icon M4 payload: after the M7 cue code (0x08098000), past the PC map cave. */
MEMORY { CAVE (rx) : ORIGIN = 0x0809C000, LENGTH = 0x800 }   /* Make WAV from 0x0809C800, Auto Disarm from 0x0809DC00, track edits (clip4) from 0x0809E000 */
SECTIONS {
  .cave : { *(.text .text.* .rodata .rodata.*) } > CAVE
  /DISCARD/ : { *(.data .data.* .bss .bss.* COMMON .ARM.exidx* .comment) }
}
