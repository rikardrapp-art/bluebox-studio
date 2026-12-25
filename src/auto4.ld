/* Automation (M4, auto_m4.c): zero flash after the card work (0x080CB800). */
MEMORY { CAVE (rx) : ORIGIN = 0x080CC000, LENGTH = 0x3000 }
SECTIONS {
  .cave : { *(.text .text.* .rodata .rodata.*) } > CAVE
  /DISCARD/ : { *(.data .data.* .bss .bss.* COMMON .ARM.exidx* .comment) }
}
