/* EDIT page (M4, edit_page_m4.c); the timeline drawing (.cave2) in zero
 * flash after the M7 cue code (0x08098000, under 0x1000 used). Main part: zero flash after
 * the M7 loop code (0x0809A000..0x0809A800) and below the cue icon M4
 * payload (0x0809C000); Auto Disarm at 0x0809DC00. */
MEMORY { CAVE (rx) : ORIGIN = 0x0809A800, LENGTH = 0x1800
         CAVE2 (rx) : ORIGIN = 0x08099000, LENGTH = 0x1000 }
SECTIONS {
  .cave2 : { *(.cave2) } > CAVE2
  .cave : { *(.text .text.* .rodata .rodata.*) } > CAVE
  /DISCARD/ : { *(.data .data.* .bss .bss.* COMMON .ARM.exidx* .comment) }
}
