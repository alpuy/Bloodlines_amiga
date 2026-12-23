ENTRY(_start)
SECTIONS
{
  . = BASE + 0x122000;
  .text : { *vdp.o(.text) *(.text .text.*) *(.rodata .rodata.*) *(.data .data.*) }
  . = ALIGN(4); __bss_start = .;
  .bss : { *(.bss .bss.*) *(COMMON) }
  . = ALIGN(4); _end = .;
  rom0 = BASE; gram = BASE + 0x100000; vram = BASE + 0x110000; zram = BASE + 0x120000;
  /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) }
}
