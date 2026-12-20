/* PC map M4 payload: own cave in the zero flash 0x0808A0D0-0x080A0000 (S9 moved
 * it from 0x080BC000: the insert UI needs the whole cm4 cave). */
MEMORY {
 PCMAP (rx) : ORIGIN = 0x08090000, LENGTH = 0x6000   /* 0x08096000..0x08098000: clip4's second area */
 PCMAP2 (rx) : ORIGIN = 0x080CA000, LENGTH = 0x1800   /* step 79: MIDI Controls, between edit4's third area and sd4 */
}
SECTIONS {
  .cave2 : { *(.cave2) } > PCMAP2
  .cave : { *(.text .text.* .rodata .rodata.*) } > PCMAP
  /DISCARD/ : { *(.data .data.* .bss .bss.* COMMON .ARM.exidx* .comment) }
}
