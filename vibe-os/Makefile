AS=as
CC=gcc
LD=ld

KERNEL_SECTORS=42
STAGE2_SECTORS=4
KERNEL_LBA=5

ASFLAGS=--32
CFLAGS=-m32 -ffreestanding -fno-pic -fno-builtin -fno-stack-protector -Wall -Wextra
LDFLAGS_BOOT=-m elf_i386 -T boot.ld
LDFLAGS_STAGE2=-m elf_i386 -T stage2.ld
LDFLAGS_KERNEL=-m elf_i386 -T kernel.ld

all: floppy.img

boot.o: boot.s
	$(AS) $(ASFLAGS) -o $@ $<

boot.bin: boot.o boot.ld
	$(LD) $(LDFLAGS_BOOT) -o $@ boot.o

stage2.o: stage2.s
	$(AS) $(ASFLAGS) -o $@ $<

stage2.bin: stage2.o stage2.ld
	$(LD) $(LDFLAGS_STAGE2) -o $@ stage2.o

bios.o: bios.s
	$(AS) $(ASFLAGS) -o $@ $<

kernel_entry.o: kernel_entry.s
	$(AS) $(ASFLAGS) -o $@ $<

kernel.o: kernel.c
	$(CC) $(CFLAGS) -c -o $@ $<

kernel.bin: bios.o kernel_entry.o kernel.o kernel.ld
	$(LD) $(LDFLAGS_KERNEL) -o $@ kernel_entry.o bios.o kernel.o

check-kernel-size: kernel.bin
	@size=$$(stat -c %s kernel.bin); \
	max=$$(( $(KERNEL_SECTORS) * 512 )); \
	if [ $$size -gt $$max ]; then \
		echo "kernel.bin too large ($$size bytes, max $$max)"; \
		exit 1; \
	fi

check-stage2-size: stage2.bin
	@size=$$(stat -c %s stage2.bin); \
	max=$$(( $(STAGE2_SECTORS) * 512 )); \
	if [ $$size -gt $$max ]; then \
		echo "stage2.bin too large ($$size bytes, max $$max)"; \
		exit 1; \
	fi

floppy.img: boot.bin stage2.bin kernel.bin check-kernel-size check-stage2-size
	dd if=/dev/zero of=$@ bs=512 count=2880
	dd if=boot.bin of=$@ conv=notrunc
	dd if=stage2.bin of=$@ bs=512 seek=1 conv=notrunc
	dd if=kernel.bin of=$@ bs=512 seek=$(KERNEL_LBA) conv=notrunc

clean:
	rm -f boot.o boot.bin stage2.o stage2.bin bios.o kernel_entry.o kernel.o kernel.bin floppy.img

.PHONY: all clean check-kernel-size check-stage2-size
