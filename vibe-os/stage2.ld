OUTPUT_FORMAT("binary")
ENTRY(stage2_start)

SECTIONS
{
  . = 0x8000;
  .text : { *(.text*) *(.rodata*) *(.data*) }

  /DISCARD/ : { *(.comment*) *(.note*) *(.eh_frame*) }
}
