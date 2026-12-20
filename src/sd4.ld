/* Card work on PcmThread (M4, sd_m4.c): the end of the zero flash after the
 * EDIT page's third part (0x080C8000, edit4.ld). */
MEMORY { CAVE (rx) : ORIGIN = 0x080CB800, LENGTH = 0x800 }
SECTIONS {
  .cave : { *(.text .text.* .rodata .rodata.*) } > CAVE
  /DISCARD/ : { *(.data .data.* .bss .bss.* COMMON .ARM.exidx* .comment) }
}
