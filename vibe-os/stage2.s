.code16
.global stage2_start

.set KERNEL_LBA, 5
.set KERNEL_SECTORS, 42
.set KERNEL_LOAD_SEG, 0x1000
.set KERNEL_LOAD_OFF, 0x0000

.set VBE_MODE_BUF, 0x9000
.set FB_INFO, 0x5000
.set BOOT_DRIVE_ADDR, 0x5102
.set VBE_MODE, 0x118

stage2_start:
  cli
  xor %ax, %ax
  mov %ax, %ds
  mov %ax, %es
  mov %ax, %ss
  mov $0x7c00, %sp
  sti

  mov %dl, boot_drive
  mov %dl, BOOT_DRIVE_ADDR

  mov $KERNEL_LOAD_SEG, %ax
  mov %ax, %es
  mov $KERNEL_LOAD_OFF, %bx

  movw $KERNEL_LBA, lba_cur
  movw $KERNEL_SECTORS, count_cur
  call read_lba_count
  jc disk_error

  call enable_a20

  movw $VBE_MODE, vbe_mode
  call vbe_setup
  jnc vbe_done
  mov $0x0013, %ax
  int $0x10
vbe_done:

  cli
  lgdt gdt_descriptor
  mov %cr0, %eax
  or $0x1, %eax
  mov %eax, %cr0
  ljmp $0x08, $protected_mode

.code32
protected_mode:
  mov $0x10, %ax
  mov %ax, %ds
  mov %ax, %es
  mov %ax, %fs
  mov %ax, %gs
  mov %ax, %ss
  mov $0x90000, %esp

  mov $0x10000, %eax
  call *%eax

hang:
  hlt
  jmp hang

.code16

vbe_setup:
  xor %ax, %ax
  mov %ax, %es
  mov $VBE_MODE_BUF, %di
  movl $0x32454256, %eax
  movl %eax, (%di)
  mov $0x4f00, %ax
  int $0x10
  cmp $0x004f, %ax
  jne vbe_fail

  xor %ax, %ax
  mov %ax, %es
  mov $VBE_MODE_BUF, %di
  mov vbe_mode, %cx
  mov $0x4f01, %ax
  int $0x10
  cmp $0x004f, %ax
  jne vbe_fail

  mov VBE_MODE_BUF + 0x00, %ax
  and $0x0081, %ax
  cmp $0x0081, %ax
  jne vbe_fail

  mov VBE_MODE_BUF + 0x19, %al
  cmp $16, %al
  jb vbe_fail

  mov vbe_mode, %bx
  or $0x4000, %bx
  mov $0x4f02, %ax
  int $0x10
  cmp $0x004f, %ax
  jne vbe_fail

  xor %ax, %ax
  mov %ax, %es
  mov $FB_INFO, %di
  movl $0x31454256, %eax
  movl %eax, (%di)

  mov VBE_MODE_BUF + 0x28, %eax
  movl %eax, 0x04(%di)
  mov VBE_MODE_BUF + 0x12, %ax
  mov %ax, 0x08(%di)
  mov VBE_MODE_BUF + 0x14, %ax
  mov %ax, 0x0a(%di)
  mov VBE_MODE_BUF + 0x10, %ax
  mov %ax, 0x0c(%di)
  mov VBE_MODE_BUF + 0x19, %al
  mov %al, 0x0e(%di)

  clc
  ret

vbe_fail:
  stc
  ret

enable_a20:
  mov $0x2401, %ax
  int $0x15
  jc enable_a20_fast
  ret
enable_a20_fast:
  in $0x92, %al
  or $0x02, %al
  out %al, $0x92
  ret

read_lba_count:
  push %ax
  push %bx
  push %cx
  push %dx

read_loop:
  mov lba_cur, %ax
  mov count_cur, %cx
  cmp $0, %cx
  je read_done

  xor %dx, %dx
  mov $36, %si
  div %si
  mov %ax, %bp
  mov %dx, %ax
  xor %dx, %dx
  mov $18, %si
  div %si

  mov %bp, %cx
  mov %cl, %ch
  mov %al, %dh
  mov %dl, %cl
  inc %cl

  mov $3, %si
read_retry:
  mov $0x00, %ah
  mov boot_drive, %dl
  int $0x13
  mov $0x02, %ah
  mov $0x01, %al
  mov boot_drive, %dl
  int $0x13
  jnc read_ok
  dec %si
  jnz read_retry
  jmp read_fail
read_ok:

  add $512, %bx
  incw lba_cur
  decw count_cur
  jmp read_loop

read_fail:
  stc
  jmp read_exit

read_done:
  clc

read_exit:
  pop %dx
  pop %cx
  pop %bx
  pop %ax
  ret

write_lba_count:
  push %ax
  push %bx
  push %cx
  push %dx

write_loop:
  mov lba_cur, %ax
  mov count_cur, %cx
  cmp $0, %cx
  je write_done

  xor %dx, %dx
  mov $36, %si
  div %si
  mov %ax, %bp
  mov %dx, %ax
  xor %dx, %dx
  mov $18, %si
  div %si

  mov %bp, %cx
  mov %cl, %ch
  mov %al, %dh
  mov %dl, %cl
  inc %cl

  mov $3, %si
write_retry:
  mov $0x00, %ah
  mov boot_drive, %dl
  int $0x13
  mov $0x03, %ah
  mov $0x01, %al
  mov boot_drive, %dl
  int $0x13
  jnc write_ok
  dec %si
  jnz write_retry
  jmp write_fail
write_ok:

  add $512, %bx
  incw lba_cur
  decw count_cur
  jmp write_loop

write_fail:
  stc
  jmp write_exit

write_done:
  clc

write_exit:
  pop %dx
  pop %cx
  pop %bx
  pop %ax
  ret

vbe_error:
  mov $0x0003, %ax
  int $0x10
  mov $msg_vbe, %si
  call print
  jmp hang

disk_error:
  mov $0x0003, %ax
  int $0x10
  mov $msg_disk, %si
  call print
  jmp hang

print:
  lodsb
  test %al, %al
  jz print_done
  mov $0x0e, %ah
  mov $0x07, %bl
  int $0x10
  jmp print

print_done:
  ret

msg_disk:
  .ascii "Disk read error\r\n"
  .byte 0

msg_vbe:
  .ascii "VBE mode error\r\n"
  .byte 0

boot_drive:
  .byte 0
lba_cur:
  .word 0
count_cur:
  .word 0
vbe_mode:
  .word VBE_MODE

.align 8

gdt_start:
  .quad 0x0000000000000000
  .quad 0x00cf9a000000ffff
  .quad 0x00cf92000000ffff

gdt_end:

gdt_descriptor:
  .word gdt_end - gdt_start - 1
  .long gdt_start
