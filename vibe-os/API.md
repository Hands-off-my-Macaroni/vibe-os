# Vibe OS UI/API Notes

This kernel provides a tiny windowing and input API. It also exposes minimal BIOS-backed disk I/O for FAT12 persistence on an attached HDD.

## Graphics primitives

- `putpixel(x, y, color_index)`
- `fill_rect(x, y, w, h, color_index)`
- `draw_char(x, y, ch, color_index)`
- `draw_string(x, y, "TEXT", color_index)`

## Window helpers

- `win_draw_frame(window)`
- `win_draw_string(window, x, y, text, color_index)`
- `point_in_window(window, x, y)`
- `focus_window(windows, order, count, index)`

## Input handling

- `input_poll(mouse_state)` reads PS/2 mouse + keyboard from ports 0x60/0x64.
- `kbd_translate(scancode)` produces ASCII or special keys.

## BIOS disk I/O (FAT12)

The kernel uses a real-mode thunk in `bios.s` to call `int 13h` from protected mode. Persistence uses EDD LBA calls (0x42/0x43) against BIOS drive 0x80.

- `disk_read_sector(lba, dst)`
- `disk_write_sector(lba, src)`

## FAT12 storage

The first 1.44MB of the HDD is formatted as a FAT12 volume (superfloppy layout). The kernel reads this on boot and writes it on save.

- `fat_load_all()` loads root directory files into the in-memory FS.
- `fat_sync_all()` writes the in-memory FS back to disk.

## Apps

- Editor: `F2` saves to FAT12.
- File browser: `N` new file, `P` saves all to FAT12.
- Paint: `S` saves `PAINT.VIB`, `L` loads it.
