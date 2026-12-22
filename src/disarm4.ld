/* Auto Disarm (M4, disarm_m4.c): zero flash in the tail of the cue icon M4
 * cave (0x0809C000, under 0x700 used), below track edits (0x0809E000).
 * Step 103: a second area (.cave2) at 0x0808D000, zero in stock
 * (0x0808A0D0..0x080E0000), after clip4's fourth area. */
MEMORY { CAVE (rx) : ORIGIN = 0x0809DC00, LENGTH = 0x400
         CAVE2 (rx) : ORIGIN = 0x0808D000, LENGTH = 0x1000 }
SECTIONS {
  .cave2 : { *(.cave2) } > CAVE2
  .cave : { *(.text .text.* .rodata .rodata.*) } > CAVE
  /DISCARD/ : { *(.data .data.* .bss .bss.* COMMON .ARM.exidx* .comment) }
}
