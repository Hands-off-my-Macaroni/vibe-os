OUTPUT_FORMAT("binary")
ENTRY(kernel_entry)

SECTIONS
{
  . = 0x10000;
  .text.entry : { *(.text.entry) }
  .text : { *(.text*) }
  .rodata : { *(.rodata*) }
  .data : { *(.data*) }
  .bss : { *(.bss*) *(COMMON) }

  /DISCARD/ : { *(.comment*) *(.note*) *(.eh_frame*) }
}
