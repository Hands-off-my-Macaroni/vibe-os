# Vibe OS - Bootable Floppy

This boots a 16-bit boot sector that loads a second-stage loader. Stage2 sets up VBE, loads the 32-bit kernel, and jumps into protected mode. The kernel draws a basic desktop with mouse + apps.

## Build

Requirements: `as`, `ld`, `gcc`, `make` (GNU binutils).

```sh
make
```

This creates `floppy.img` (1.44MB).

## Run in VirtualBox

1. Create a new VM (Type: Other, Version: Other/Unknown).
2. Add a floppy controller (if it does not exist).
3. Attach `floppy.img` as the floppy disk.
4. Add a small HDD (VDI is fine) for persistence.
5. Boot the VM.

## Persistence (FAT12)

The kernel formats the first 1.44MB of the attached HDD as a FAT12 volume and writes editor/paint files there. It uses BIOS int13 extensions (EDD), so the HDD must be present for persistence.

## Clean

```sh
make clean
```
