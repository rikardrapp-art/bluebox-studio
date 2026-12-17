/* DJ EQ M4 payload: 0x0808C000-0x0808E000 (then clip4's third area). */
MEMORY { CAVE (rx) : ORIGIN = 0x0808C000, LENGTH = 0x2000 }
SECTIONS {
  .cave : { *(.text .text.* .rodata .rodata.*) } > CAVE
  /DISCARD/ : { *(.data .data.* .bss .bss.* COMMON .ARM.exidx* .comment) }
}
