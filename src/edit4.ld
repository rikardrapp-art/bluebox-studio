/* EDIT page (M4, edit_page_m4.c); the timeline drawing (.cave2) in zero
 * flash after the M7 cue code (0x08098000, under 0x1000 used). Main part: zero flash after
 * the M7 loop code (0x0809A000..0x0809A800) and below the cue icon M4
 * payload (0x0809C000); Auto Disarm at 0x0809DC00. */
MEMORY { CAVE (rx) : ORIGIN = 0x0809A800, LENGTH = 0x1800
         CAVE2 (rx) : ORIGIN = 0x08099000, LENGTH = 0x1000
         CAVE3 (rx) : ORIGIN = 0x080C8000, LENGTH = 0x2000 }   /* pcm4's second area from 0x080CA000, sd4 from 0x080CB800 */   /* step 54: zero flash (the synth's until step 53), step 55 */
SECTIONS {
  .cave3 : { *(.cave3) } > CAVE3
  .cave2 : { *(.cave2) } > CAVE2
  .cave : { *(.text .text.* .rodata .rodata.*) } > CAVE
  /DISCARD/ : { *(.data .data.* .bss .bss.* COMMON .ARM.exidx* .comment) }
}
