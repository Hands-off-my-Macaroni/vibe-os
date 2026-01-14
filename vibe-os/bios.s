.code32
.global bios_int13

.equ PARAM_ADDR, 0x7000
.equ KERNEL_BASE, 0x10000

.bss
.align 4
saved_esp:
  .long 0

.text
.equ PARAM_OP, 0
.equ PARAM_COUNT, 1
.equ PARAM_ES, 2
.equ PARAM_BX, 4
.equ PARAM_CH, 6
.equ PARAM_CL, 7
.equ PARAM_DH, 8
.equ PARAM_DL, 9
.equ PARAM_STATUS, 10
.equ PARAM_CARRY, 11
.equ PARAM_SI, 12
.equ PARAM_CX, 14

bios_int13:
  pushal
  pushfl
  mov %esp, saved_esp
  cli
  mov %cr0, %eax
  and $0xfffffffe, %eax
  mov %eax, %cr0
  ljmp $0x1000, $bios_real_entry - KERNEL_BASE

.code16
bios_real_entry:
  mov $0x0000, %ax
  mov %ax, %ss
  mov $0x7c00, %sp

  mov $0x0700, %ax
  mov %ax, %ds

  mov PARAM_ES, %ax
  mov %ax, %es
  mov PARAM_BX, %bx
  mov PARAM_SI, %si

  mov PARAM_OP, %ah
  mov PARAM_COUNT, %al
  mov PARAM_CH, %ch
  mov PARAM_CL, %cl
  mov PARAM_DH, %dh
  mov PARAM_DL, %dl
  int $0x13
  setc PARAM_CARRY
  mov %ah, PARAM_STATUS
  mov %bx, PARAM_BX
  mov %cx, PARAM_CX

  cli
  mov %cr0, %eax
  or $0x1, %eax
  mov %eax, %cr0
  ljmpl $0x08, $bios_pm_entry

.code32
bios_pm_entry:
  mov $0x10, %ax
  mov %ax, %ds
  mov %ax, %es
  mov %ax, %fs
  mov %ax, %gs
  mov %ax, %ss
  mov saved_esp, %esp
  popfl
  popal
  ret
