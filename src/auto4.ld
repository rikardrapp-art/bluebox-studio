/* Automation (M4, auto_m4.c): zero flash after the card work (0x080CB800).
 * .cave2 (step 126): what goes with the clip edits, zero flash after auto7. */
MEMORY { CAVE (rx) : ORIGIN = 0x080CC000, LENGTH = 0x3000
         CAVE2 (rx) : ORIGIN = 0x080D0000, LENGTH = 0x2000
         CAVE3 (rx) : ORIGIN = 0x080D2000, LENGTH = 0x2000 }   /* step 130: the LFOs, lfo_m4.c */
SECTIONS {
  .cave2 : { *(.cave2) } > CAVE2
  .cave3 : { *lfo_m4*(.text .text.* .rodata .rodata.*) } > CAVE3
  .cave : { *(.text .text.* .rodata .rodata.*) } > CAVE
  /DISCARD/ : { *(.data .data.* .bss .bss.* COMMON .ARM.exidx* .comment) }
}
