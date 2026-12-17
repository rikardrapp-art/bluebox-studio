/* Track edits (M4, clip_m4.c): zero flash after the cue icon M4 payload
 * (0x0809C000, under 0x2000 used) and below 0x080A0000. */
MEMORY { CAVE (rx) : ORIGIN = 0x0809E000, LENGTH = 0x2000
         CAVE2 (rx) : ORIGIN = 0x08096000, LENGTH = 0x2000     /* the B page menu (.cave2), after the PC map */
         CAVE3 (rx) : ORIGIN = 0x0808E000, LENGTH = 0x2000 }   /* UNDO, REDO, RIPL (.cave3), after the DJ EQ */
SECTIONS {
  .cave3 : { *(.cave3) } > CAVE3
  .cave2 : { *(.cave2) } > CAVE2
  .cave : { *(.text .text.* .rodata .rodata.*) } > CAVE
  /DISCARD/ : { *(.data .data.* .bss .bss.* COMMON .ARM.exidx* .comment) }
}
