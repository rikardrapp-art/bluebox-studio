/* Automation playback (M7, auto_m7.c): zero flash after auto4 (0x080CC000). */
MEMORY { CAVE (rx) : ORIGIN = 0x080CF000, LENGTH = 0x1000 }
SECTIONS {
  .cave : { *(.text .text.* .rodata .rodata.*) } > CAVE
  /DISCARD/ : { *(.data .data.* .bss .bss.* COMMON .ARM.exidx* .comment) }
}
