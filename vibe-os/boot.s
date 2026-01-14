.code16
.global _start

.set STAGE2_SECTORS, 4
.set STAGE2_LOAD, 0x8000

_start:
  cli
  xor %ax, %ax
  mov %ax, %ds
  mov %ax, %es
  mov %ax, %ss
  mov $0x7c00, %sp
  sti

  mov %dl, boot_drive

  mov $0x0000, %ax
  mov %ax, %es
  mov $STAGE2_LOAD, %bx

  mov $0x02, %ah
  mov $STAGE2_SECTORS, %al
  mov $0x00, %ch
  mov $0x02, %cl
  mov $0x00, %dh
  mov boot_drive, %dl
  int $0x13
  jc disk_error

  jmp $0x0000, $STAGE2_LOAD

hang:
  hlt
  jmp hang

.code16

disk_error:
  mov $msg_disk, %si
print:
  lodsb
  test %al, %al
  jz hang
  mov $0x0e, %ah
  mov $0x07, %bl
  int $0x10
  jmp print

msg_disk:
  .ascii "Boot disk error\r\n"
  .byte 0

boot_drive:
  .byte 0

  .org 510
  .word 0xaa55
