.code32
.section .text.entry,"ax"
.global kernel_entry
.extern kmain

kernel_entry:
  call kmain
hang:
  hlt
  jmp hang
