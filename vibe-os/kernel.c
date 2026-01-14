#include <stddef.h>
#include <stdint.h>

struct fb_info {
  uint32_t magic;
  uint32_t addr;
  uint16_t width;
  uint16_t height;
  uint16_t pitch;
  uint8_t bpp;
  uint8_t reserved;
} __attribute__((packed));

static volatile uint8_t *fb = (uint8_t *)0xA0000;
static int screen_w = 320;
static int screen_h = 200;
static int fb_pitch = 320 * 2;
static int fb_bpp = 8;

static uint32_t palette[16] = {
  0x00121724, 0x001f2a3a, 0x0027344a, 0x0032415d,
  0x003e4f70, 0x0054698b, 0x006b82a4, 0x008ea2bd,
  0x00a9bed4, 0x00c3d7e8, 0x00d9e7f2, 0x00eaf2f8,
  0x0066b3ff, 0x00ffb357, 0x00f7f8fa, 0x00ffffff
};

static int taskbar_y = 178;
static const int taskbar_h = 22;
#define BIOS_PARAM_ADDR 0x7000
#define BIOS_DAP_ADDR 0x7100
#define BIOS_BOUNCE_ADDR 0x7200
#define BOOT_DRIVE_ADDR 0x5102


static inline void outb(uint16_t port, uint8_t value) {
  __asm__ volatile ("outb %0, %1" : : "a"(value), "Nd"(port));
}

static inline uint8_t inb(uint16_t port) {
  uint8_t value;
  __asm__ volatile ("inb %1, %0" : "=a"(value) : "Nd"(port));
  return value;
}

static void putpixel(int x, int y, uint8_t color) {
  uint32_t rgb;
  uint8_t *row;
  if (x < 0 || x >= screen_w || y < 0 || y >= screen_h) {
    return;
  }
  rgb = palette[color & 0x0f];
  row = (uint8_t *)fb + y * fb_pitch;
  if (fb_bpp >= 32) {
    ((uint32_t *)row)[x] = rgb;
  } else if (fb_bpp >= 24) {
    uint8_t *px = row + x * 3;
    px[0] = (uint8_t)(rgb & 0xff);
    px[1] = (uint8_t)((rgb >> 8) & 0xff);
    px[2] = (uint8_t)((rgb >> 16) & 0xff);
  } else if (fb_bpp == 16) {
    uint16_t r = (uint16_t)((rgb >> 16) & 0xff);
    uint16_t g = (uint16_t)((rgb >> 8) & 0xff);
    uint16_t b = (uint16_t)(rgb & 0xff);
    uint16_t rgb565 = (uint16_t)(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
    ((uint16_t *)row)[x] = rgb565;
  } else {
    row[x] = (uint8_t)color;
  }
}

static void fill_rect(int x, int y, int w, int h, uint8_t color) {
  int ix;
  int iy;

  for (iy = 0; iy < h; iy++) {
    for (ix = 0; ix < w; ix++) {
      putpixel(x + ix, y + iy, color);
    }
  }
}


static const uint8_t *glyph_for(char c) {
  static const uint8_t glyph_space[8] = {0,0,0,0,0,0,0,0};
  static const uint8_t glyph_dot[8]   = {0,0,0,0,0,0x18,0x18,0};
  static const uint8_t glyph_comma[8] = {0,0,0,0,0,0x18,0x10,0x20};
  static const uint8_t glyph_dash[8]  = {0,0,0,0x7E,0,0,0,0};
  static const uint8_t glyph_slash[8] = {0x02,0x04,0x08,0x10,0x20,0x40,0x80,0};
  static const uint8_t glyph_colon[8] = {0,0x18,0x18,0,0,0x18,0x18,0};
  static const uint8_t glyph_excl[8]  = {0x18,0x18,0x18,0x18,0x18,0,0x18,0};
  static const uint8_t glyph_qmark[8] = {0x3C,0x42,0x02,0x0C,0x10,0,0x10,0};
  static const uint8_t glyph_underscore[8] = {0,0,0,0,0,0,0x7E,0};
  static const uint8_t glyph_plus[8] = {0,0x10,0x10,0x7C,0x10,0x10,0,0};
  static const uint8_t glyph_equal[8] = {0,0,0x7C,0,0x7C,0,0,0};
  static const uint8_t glyph_lt[8] = {0x0C,0x18,0x30,0x60,0x30,0x18,0x0C,0};
  static const uint8_t glyph_gt[8] = {0x30,0x18,0x0C,0x06,0x0C,0x18,0x30,0};

  static const uint8_t glyph_0[8] = {0x3C,0x42,0x46,0x4A,0x52,0x62,0x3C,0};
  static const uint8_t glyph_1[8] = {0x10,0x30,0x10,0x10,0x10,0x10,0x38,0};
  static const uint8_t glyph_2[8] = {0x3C,0x42,0x02,0x0C,0x30,0x40,0x7E,0};
  static const uint8_t glyph_3[8] = {0x3C,0x42,0x02,0x1C,0x02,0x42,0x3C,0};
  static const uint8_t glyph_4[8] = {0x08,0x18,0x28,0x48,0x7E,0x08,0x08,0};
  static const uint8_t glyph_5[8] = {0x7E,0x40,0x7C,0x02,0x02,0x42,0x3C,0};
  static const uint8_t glyph_6[8] = {0x1C,0x20,0x40,0x7C,0x42,0x42,0x3C,0};
  static const uint8_t glyph_7[8] = {0x7E,0x02,0x04,0x08,0x10,0x20,0x20,0};
  static const uint8_t glyph_8[8] = {0x3C,0x42,0x42,0x3C,0x42,0x42,0x3C,0};
  static const uint8_t glyph_9[8] = {0x3C,0x42,0x42,0x3E,0x02,0x04,0x38,0};

  static const uint8_t glyph_a[8] = {0x18,0x24,0x42,0x7E,0x42,0x42,0x42,0};
  static const uint8_t glyph_b[8] = {0x7C,0x42,0x42,0x7C,0x42,0x42,0x7C,0};
  static const uint8_t glyph_c[8] = {0x3C,0x42,0x40,0x40,0x40,0x42,0x3C,0};
  static const uint8_t glyph_d[8] = {0x78,0x44,0x42,0x42,0x42,0x44,0x78,0};
  static const uint8_t glyph_e[8] = {0x7E,0x40,0x40,0x7C,0x40,0x40,0x7E,0};
  static const uint8_t glyph_f[8] = {0x7E,0x40,0x40,0x7C,0x40,0x40,0x40,0};
  static const uint8_t glyph_g[8] = {0x3C,0x42,0x40,0x4E,0x42,0x42,0x3C,0};
  static const uint8_t glyph_h[8] = {0x42,0x42,0x42,0x7E,0x42,0x42,0x42,0};
  static const uint8_t glyph_i[8] = {0x3E,0x08,0x08,0x08,0x08,0x08,0x3E,0};
  static const uint8_t glyph_j[8] = {0x1E,0x04,0x04,0x04,0x44,0x44,0x38,0};
  static const uint8_t glyph_k[8] = {0x42,0x44,0x48,0x70,0x48,0x44,0x42,0};
  static const uint8_t glyph_l[8] = {0x40,0x40,0x40,0x40,0x40,0x40,0x7E,0};
  static const uint8_t glyph_m[8] = {0x42,0x66,0x5A,0x42,0x42,0x42,0x42,0};
  static const uint8_t glyph_n[8] = {0x42,0x62,0x52,0x4A,0x46,0x42,0x42,0};
  static const uint8_t glyph_o[8] = {0x3C,0x42,0x42,0x42,0x42,0x42,0x3C,0};
  static const uint8_t glyph_p[8] = {0x7C,0x42,0x42,0x7C,0x40,0x40,0x40,0};
  static const uint8_t glyph_q[8] = {0x3C,0x42,0x42,0x42,0x4A,0x44,0x3A,0};
  static const uint8_t glyph_r[8] = {0x7C,0x42,0x42,0x7C,0x48,0x44,0x42,0};
  static const uint8_t glyph_s[8] = {0x3C,0x42,0x40,0x3C,0x02,0x42,0x3C,0};
  static const uint8_t glyph_t[8] = {0x7F,0x08,0x08,0x08,0x08,0x08,0x08,0};
  static const uint8_t glyph_u[8] = {0x42,0x42,0x42,0x42,0x42,0x42,0x3C,0};
  static const uint8_t glyph_v[8] = {0x42,0x42,0x42,0x42,0x42,0x24,0x18,0};
  static const uint8_t glyph_w[8] = {0x42,0x42,0x42,0x42,0x5A,0x66,0x42,0};
  static const uint8_t glyph_x[8] = {0x42,0x24,0x18,0x18,0x18,0x24,0x42,0};
  static const uint8_t glyph_y[8] = {0x42,0x24,0x18,0x08,0x08,0x08,0x08,0};
  static const uint8_t glyph_z[8] = {0x7E,0x04,0x08,0x10,0x20,0x40,0x7E,0};

  if (c >= 'a' && c <= 'z') {
    c = (char)(c - 'a' + 'A');
  }

  if (c >= 'A' && c <= 'Z') {
    const uint8_t *letters[] = {
      glyph_a,glyph_b,glyph_c,glyph_d,glyph_e,glyph_f,glyph_g,glyph_h,glyph_i,glyph_j,
      glyph_k,glyph_l,glyph_m,glyph_n,glyph_o,glyph_p,glyph_q,glyph_r,glyph_s,glyph_t,
      glyph_u,glyph_v,glyph_w,glyph_x,glyph_y,glyph_z
    };
    return letters[c - 'A'];
  }

  if (c >= '0' && c <= '9') {
    const uint8_t *digits[] = {
      glyph_0,glyph_1,glyph_2,glyph_3,glyph_4,glyph_5,glyph_6,glyph_7,glyph_8,glyph_9
    };
    return digits[c - '0'];
  }

  switch (c) {
    case ' ': return glyph_space;
    case '.': return glyph_dot;
    case ',': return glyph_comma;
    case '-': return glyph_dash;
    case '/': return glyph_slash;
    case ':': return glyph_colon;
    case '!': return glyph_excl;
    case '?': return glyph_qmark;
    case '_': return glyph_underscore;
    case '+': return glyph_plus;
    case '=': return glyph_equal;
    case '<': return glyph_lt;
    case '>': return glyph_gt;
    default: return glyph_space;
  }
}

static void draw_char(int x, int y, char c, uint8_t color) {
  const uint8_t *glyph = glyph_for(c);
  int row;
  int col;

  for (row = 0; row < 8; row++) {
    uint8_t bits = glyph[row];
    for (col = 0; col < 8; col++) {
      if (bits & (1 << (7 - col))) {
        putpixel(x + col, y + row, color);
      }
    }
  }
}

static void draw_string(int x, int y, const char *s, uint8_t color) {
  int cx = x;
  while (*s != '\0') {
    draw_char(cx, y, *s, color);
    cx += 8;
    s++;
  }
}

static void ps2_wait_read(void) {
  while ((inb(0x64) & 0x01) == 0) {
  }
}

static void ps2_wait_write(void) {
  while (inb(0x64) & 0x02) {
  }
}

static void ps2_write_cmd(uint8_t cmd) {
  ps2_wait_write();
  outb(0x64, cmd);
}

static void ps2_write_data(uint8_t data) {
  ps2_wait_write();
  outb(0x60, data);
}

static uint8_t ps2_read_data(void) {
  ps2_wait_read();
  return inb(0x60);
}

static void ps2_mouse_init(void) {
  uint8_t status;

  ps2_write_cmd(0xA8);
  ps2_write_cmd(0x20);
  status = ps2_read_data();
  status |= 0x02;
  status &= (uint8_t)~0x20;
  ps2_write_cmd(0x60);
  ps2_write_data(status);

  ps2_write_cmd(0xD4);
  ps2_write_data(0xF6);
  (void)ps2_read_data();

  ps2_write_cmd(0xD4);
  ps2_write_data(0xF4);
  (void)ps2_read_data();
}

struct mouse_state {
  int x;
  int y;
  int left_down;
  int right_down;
};

static uint8_t kbd_buf[32];
static int kbd_head = 0;
static int kbd_tail = 0;

static const char kbd_set2_base[128] = {
  [0x16] = '1', [0x1E] = '2', [0x26] = '3', [0x25] = '4', [0x2E] = '5',
  [0x36] = '6', [0x3D] = '7', [0x3E] = '8', [0x46] = '9', [0x45] = '0',
  [0x4E] = '-', [0x55] = '=', [0x29] = ' ',
  [0x15] = 'Q', [0x1D] = 'W', [0x24] = 'E', [0x2D] = 'R', [0x2C] = 'T',
  [0x35] = 'Y', [0x3C] = 'U', [0x43] = 'I', [0x44] = 'O', [0x4D] = 'P',
  [0x1C] = 'A', [0x1B] = 'S', [0x23] = 'D', [0x2B] = 'F', [0x34] = 'G',
  [0x33] = 'H', [0x3B] = 'J', [0x42] = 'K', [0x4B] = 'L',
  [0x1A] = 'Z', [0x22] = 'X', [0x21] = 'C', [0x2A] = 'V', [0x32] = 'B',
  [0x31] = 'N', [0x3A] = 'M', [0x41] = ',', [0x49] = '.', [0x4A] = '/'
};

static const char kbd_set2_shift[128] = {
  [0x16] = '!', [0x1E] = '2', [0x26] = '3', [0x25] = '4', [0x2E] = '5',
  [0x36] = '6', [0x3D] = '7', [0x3E] = '8', [0x46] = '9', [0x45] = '0',
  [0x4E] = '_', [0x55] = '+', [0x29] = ' ',
  [0x41] = '<', [0x49] = '>', [0x4A] = '?'
};

static const char kbd_set1_base[128] = {
  [0x02] = '1', [0x03] = '2', [0x04] = '3', [0x05] = '4', [0x06] = '5',
  [0x07] = '6', [0x08] = '7', [0x09] = '8', [0x0A] = '9', [0x0B] = '0',
  [0x0C] = '-', [0x0D] = '=', [0x39] = ' ',
  [0x10] = 'Q', [0x11] = 'W', [0x12] = 'E', [0x13] = 'R', [0x14] = 'T',
  [0x15] = 'Y', [0x16] = 'U', [0x17] = 'I', [0x18] = 'O', [0x19] = 'P',
  [0x1E] = 'A', [0x1F] = 'S', [0x20] = 'D', [0x21] = 'F', [0x22] = 'G',
  [0x23] = 'H', [0x24] = 'J', [0x25] = 'K', [0x26] = 'L',
  [0x2C] = 'Z', [0x2D] = 'X', [0x2E] = 'C', [0x2F] = 'V', [0x30] = 'B',
  [0x31] = 'N', [0x32] = 'M', [0x33] = ',', [0x34] = '.', [0x35] = '/'
};

static const char kbd_set1_shift[128] = {
  [0x02] = '!', [0x03] = '2', [0x04] = '3', [0x05] = '4', [0x06] = '5',
  [0x07] = '6', [0x08] = '7', [0x09] = '8', [0x0A] = '9', [0x0B] = '0',
  [0x0C] = '_', [0x0D] = '+', [0x39] = ' ',
  [0x33] = '<', [0x34] = '>', [0x35] = '?'
};

static void kbd_push(uint8_t scancode) {
  int next = (kbd_head + 1) & 31;
  if (next == kbd_tail) {
    return;
  }
  kbd_buf[kbd_head] = scancode;
  kbd_head = next;
}

static int kbd_pop(uint8_t *scancode) {
  if (kbd_head == kbd_tail) {
    return 0;
  }
  *scancode = kbd_buf[kbd_tail];
  kbd_tail = (kbd_tail + 1) & 31;
  return 1;
}

static int input_poll(struct mouse_state *state) {
  static uint8_t packet[3];
  static int index = 0;
  int updated = 0;

  for (;;) {
    uint8_t status = inb(0x64);
    if ((status & 0x01) == 0) {
      break;
    }
    uint8_t data = inb(0x60);

    if ((status & 0x20) || index > 0) {
      if (index == 0 && (data & 0x08) == 0) {
        continue;
      }

      packet[index++] = data;
      if (index == 3) {
        int8_t dx = (int8_t)packet[1];
        int8_t dy = (int8_t)packet[2];

        state->x += dx;
        state->y -= dy;
        if (state->x < 0) state->x = 0;
        if (state->x > screen_w - 1) state->x = screen_w - 1;
        if (state->y < 0) state->y = 0;
        if (state->y > screen_h - 1) state->y = screen_h - 1;

        state->left_down = (packet[0] & 0x01) ? 1 : 0;
        state->right_down = (packet[0] & 0x02) ? 1 : 0;
        updated = 1;
        index = 0;
      }
    } else {
      kbd_push(data);
    }
  }

  return updated;
}

enum {
  KEY_NONE = 0,
  KEY_UP = 0x100,
  KEY_DOWN = 0x101,
  KEY_F2 = 0x102,
  KEY_ENTER = 0x103,
  KEY_BACKSPACE = 0x104
};

static int kbd_translate(uint8_t scancode) {
  static int break_next = 0;
  static int extended = 0;
  static int shift = 0;
  static int use_set2 = -1;

  if (scancode == 0xE0) {
    extended = 1;
    return KEY_NONE;
  }
  if (scancode == 0xF0) {
    use_set2 = 1;
    break_next = 1;
    return KEY_NONE;
  }

  if (use_set2 < 0 && (scancode & 0x80)) {
    use_set2 = 0;
  }

  if (use_set2 == 0 && (scancode & 0x80)) {
    scancode &= 0x7F;
    if (scancode == 0x2A || scancode == 0x36) {
      shift = 0;
    }
    extended = 0;
    return KEY_NONE;
  }

  if (break_next) {
    if (scancode == 0x12 || scancode == 0x59) {
      shift = 0;
    }
    break_next = 0;
    extended = 0;
    return KEY_NONE;
  }

  if (extended) {
    extended = 0;
    if (use_set2 != 0) {
      if (scancode == 0x75) return KEY_UP;
      if (scancode == 0x72) return KEY_DOWN;
    } else {
      if (scancode == 0x48) return KEY_UP;
      if (scancode == 0x50) return KEY_DOWN;
    }
    return KEY_NONE;
  }

  if (use_set2 != 0) {
    if (scancode == 0x12 || scancode == 0x59) {
      shift = 1;
      return KEY_NONE;
    }
    if (scancode == 0x06) return KEY_F2;
    if (scancode == 0x5A) return KEY_ENTER;
    if (scancode == 0x66) return KEY_BACKSPACE;

    if (scancode < 128) {
      char c = shift ? kbd_set2_shift[scancode] : kbd_set2_base[scancode];
      if (c != 0) {
        return (int)c;
      }
    }
  } else {
    if (scancode == 0x2A || scancode == 0x36) {
      shift = 1;
      return KEY_NONE;
    }
    if (scancode == 0x3C) return KEY_F2;
    if (scancode == 0x1C) return KEY_ENTER;
    if (scancode == 0x0E) return KEY_BACKSPACE;

    if (scancode < 128) {
      char c = shift ? kbd_set1_shift[scancode] : kbd_set1_base[scancode];
      if (c != 0) {
        return (int)c;
      }
    }
  }

  return KEY_NONE;
}

#define FS_MAX_FILES 12
#define FS_MAX_FILE_SIZE 6144
#define EDIT_BUFFER_MAX 1024

#define FAT_LBA_START 0
#define FAT_TOTAL_SECTORS 2880
#define FAT_RESERVED 1
#define FAT_FATS 2
#define FAT_FAT_SECTORS 9
#define FAT_ROOT_ENTRIES 224
#define FAT_ROOT_SECTORS ((FAT_ROOT_ENTRIES * 32 + 511) / 512)
#define FAT_DATA_START (FAT_LBA_START + FAT_RESERVED + FAT_FATS * FAT_FAT_SECTORS + FAT_ROOT_SECTORS)
#define FAT_MEDIA 0xF8

struct fs_file {
  char name[12];
  int size;
  char data[FS_MAX_FILE_SIZE];
};

static struct fs_file fs_files[FS_MAX_FILES];
static int fs_count = 0;

struct bios_param {
  uint8_t op;
  uint8_t count;
  uint16_t es;
  uint16_t bx;
  uint8_t ch;
  uint8_t cl;
  uint8_t dh;
  uint8_t dl;
  uint8_t status;
  uint8_t carry;
  uint16_t si;
  uint16_t cx;
} __attribute__((packed));

extern void bios_int13(void);

struct bios_dap {
  uint8_t size;
  uint8_t reserved;
  uint16_t count;
  uint16_t offset;
  uint16_t segment;
  uint64_t lba;
} __attribute__((packed));

static uint8_t persist_drive = 0x80;
static int persist_use_edd = 0;
static int persist_ready = 0;

static int bios_edd_check(uint8_t drive);

static int bios_chs_io(uint8_t op, uint16_t cylinder, uint8_t head, uint8_t sector, uint8_t count, void *buffer) {
  volatile struct bios_param *param = (volatile struct bios_param *)(uintptr_t)BIOS_PARAM_ADDR;
  uint32_t addr = (uint32_t)(uintptr_t)buffer;
  uint16_t es = (uint16_t)(addr >> 4);
  uint16_t bx = (uint16_t)(addr & 0x0f);

  param->op = op;
  param->count = count;
  param->es = es;
  param->bx = bx;
  param->cx = 0;
  param->si = 0;
  param->ch = (uint8_t)(cylinder & 0xff);
  param->cl = (uint8_t)((sector & 0x3f) | ((cylinder >> 2) & 0xc0));
  param->dh = head;
  param->dl = persist_drive;
  param->status = 0;
  param->carry = 0;

  bios_int13();

  return param->carry ? -1 : 0;
}

static int bios_read_sector(uint32_t lba, uint8_t *dst) {
  const uint16_t spt = 18;
  const uint16_t heads = 2;
  uint32_t c = lba / (heads * spt);
  uint32_t temp = lba % (heads * spt);
  uint32_t h = temp / spt;
  uint32_t s = (temp % spt) + 1;
  uint8_t *bounce = (uint8_t *)(uintptr_t)BIOS_BOUNCE_ADDR;
  int i;

  if (bios_chs_io(0x02, (uint16_t)c, (uint8_t)h, (uint8_t)s, 1, bounce) != 0) {
    return -1;
  }
  for (i = 0; i < 512; i++) {
    dst[i] = bounce[i];
  }
  return 0;
}

static int bios_write_sector(uint32_t lba, const uint8_t *src) {
  const uint16_t spt = 18;
  const uint16_t heads = 2;
  uint32_t c = lba / (heads * spt);
  uint32_t temp = lba % (heads * spt);
  uint32_t h = temp / spt;
  uint32_t s = (temp % spt) + 1;
  uint8_t *bounce = (uint8_t *)(uintptr_t)BIOS_BOUNCE_ADDR;
  int i;

  for (i = 0; i < 512; i++) {
    bounce[i] = src[i];
  }
  return bios_chs_io(0x03, (uint16_t)c, (uint8_t)h, (uint8_t)s, 1, bounce);
}

static void disk_init(void) {
  persist_drive = 0x80;
  persist_use_edd = bios_edd_check(persist_drive);
  persist_ready = persist_use_edd;
}

static int bios_edd_check(uint8_t drive) {
  volatile struct bios_param *param = (volatile struct bios_param *)(uintptr_t)BIOS_PARAM_ADDR;
  param->op = 0x41;
  param->count = 0;
  param->es = 0;
  param->bx = 0x55aa;
  param->cx = 0;
  param->si = 0;
  param->ch = 0;
  param->cl = 0;
  param->dh = 0;
  param->dl = drive;
  param->status = 0;
  param->carry = 0;
  bios_int13();
  if (param->carry) return 0;
  return (param->bx == 0xaa55);
}

static int bios_lba_io(uint8_t op, uint8_t drive, uint32_t lba, uint8_t *buffer) {
  volatile struct bios_param *param = (volatile struct bios_param *)(uintptr_t)BIOS_PARAM_ADDR;
  struct bios_dap *dap = (struct bios_dap *)(uintptr_t)BIOS_DAP_ADDR;
  uint32_t addr = (uint32_t)(uintptr_t)buffer;

  dap->size = 0x10;
  dap->reserved = 0;
  dap->count = 1;
  dap->offset = (uint16_t)(addr & 0x0f);
  dap->segment = (uint16_t)(addr >> 4);
  dap->lba = (uint64_t)lba;

  param->op = op;
  param->count = 0;
  param->es = 0;
  param->bx = 0;
  param->cx = 0;
  param->si = (uint16_t)(BIOS_DAP_ADDR - BIOS_PARAM_ADDR);
  param->ch = 0;
  param->cl = 0;
  param->dh = 0;
  param->dl = drive;
  param->status = 0;
  param->carry = 0;

  bios_int13();
  return param->carry ? -1 : 0;
}

static int disk_read_sector(uint32_t lba, uint8_t *dst) {
  uint8_t *bounce = (uint8_t *)(uintptr_t)BIOS_BOUNCE_ADDR;
  int i;

  if (!persist_ready) {
    return -1;
  }

  if (persist_use_edd) {
    if (bios_lba_io(0x42, persist_drive, lba, bounce) != 0) {
      return -1;
    }
  } else {
    if (bios_read_sector(lba, bounce) != 0) {
      return -1;
    }
  }

  for (i = 0; i < 512; i++) {
    dst[i] = bounce[i];
  }
  return 0;
}

static int disk_write_sector(uint32_t lba, const uint8_t *src) {
  uint8_t *bounce = (uint8_t *)(uintptr_t)BIOS_BOUNCE_ADDR;
  int i;

  if (!persist_ready) {
    return -1;
  }

  for (i = 0; i < 512; i++) {
    bounce[i] = src[i];
  }

  if (persist_use_edd) {
    return bios_lba_io(0x43, persist_drive, lba, bounce);
  }
  return bios_write_sector(lba, bounce);
}

static void fs_clear(void) {
  fs_count = 0;
}

static void fs_add_file(const char *name, const char *content) {
  int i = fs_count;
  int len = 0;

  if (i >= FS_MAX_FILES) {
    return;
  }

  while (name[len] && len < 11) {
    fs_files[i].name[len] = name[len];
    len++;
  }
  fs_files[i].name[len] = '\0';

  len = 0;
  while (content[len] && len < FS_MAX_FILE_SIZE - 1) {
    fs_files[i].data[len] = content[len];
    len++;
  }
  fs_files[i].data[len] = '\0';
  fs_files[i].size = len;
  fs_count++;
}

static void fs_add_file_bytes(const char *name, const uint8_t *data, int size) {
  int i = fs_count;
  int len = 0;

  if (i >= FS_MAX_FILES) {
    return;
  }

  while (name[len] && len < 11) {
    fs_files[i].name[len] = name[len];
    len++;
  }
  fs_files[i].name[len] = '\0';

  if (size > FS_MAX_FILE_SIZE) {
    size = FS_MAX_FILE_SIZE;
  }
  for (len = 0; len < size; len++) {
    fs_files[i].data[len] = (char)data[len];
  }
  if (size < FS_MAX_FILE_SIZE) {
    fs_files[i].data[size] = '\0';
  }
  fs_files[i].size = size;
  fs_count++;
}

static struct fs_file *fs_find(const char *name) {
  int i;
  for (i = 0; i < fs_count; i++) {
    int j = 0;
    int match = 1;
    while (name[j] || fs_files[i].name[j]) {
      if (name[j] != fs_files[i].name[j]) {
        match = 0;
        break;
      }
      j++;
    }
    if (match) {
      return &fs_files[i];
    }
  }
  return NULL;
}

static void fs_set_file_bytes(const char *name, const uint8_t *data, int size) {
  struct fs_file *file = fs_find(name);
  int len = 0;

  if (!file) {
    fs_add_file_bytes(name, data, size);
    return;
  }

  while (name[len] && len < 11) {
    file->name[len] = name[len];
    len++;
  }
  file->name[len] = '\0';

  if (size > FS_MAX_FILE_SIZE) {
    size = FS_MAX_FILE_SIZE;
  }
  for (len = 0; len < size; len++) {
    file->data[len] = (char)data[len];
  }
  if (size < FS_MAX_FILE_SIZE) {
    file->data[size] = '\0';
  }
  file->size = size;
}

static int fs_new_file(char *out_name, size_t out_size) {
  int idx;
  if (fs_count >= FS_MAX_FILES || out_size < 10) {
    return 0;
  }
  for (idx = 1; idx < 100; idx++) {
    char name[12];
    int len = 0;
    name[len++] = 'N';
    name[len++] = 'E';
    name[len++] = 'W';
    if (idx >= 10) {
      name[len++] = (char)('0' + (idx / 10));
    }
    name[len++] = (char)('0' + (idx % 10));
    name[len++] = '.';
    name[len++] = 'T';
    name[len++] = 'X';
    name[len++] = 'T';
    name[len++] = '\0';

    if (!fs_find(name)) {
      int i;
      for (i = 0; name[i] && i < (int)out_size - 1; i++) {
        out_name[i] = name[i];
      }
      out_name[i] = '\0';
      fs_add_file(out_name, "");
      return 1;
    }
  }
  return 0;
}

static void fs_init(void) {
  fs_add_file("README.TXT", "Welcome to Vibe OS!\nTry the new apps.\nF2 to save.");
  fs_add_file("NOTES.TXT", "Ideas:\n- Windowing API\n- Paint\n- Mines");
  fs_add_file("TODO.TXT", "- FAT12\n- Shell\n- Sound");
}

static int fat_get_entry(const uint8_t *fat, int cluster) {
  int offset = cluster + (cluster / 2);
  if (cluster & 1) {
    return ((fat[offset] >> 4) | (fat[offset + 1] << 4)) & 0xfff;
  }
  return (fat[offset] | ((fat[offset + 1] & 0x0f) << 8)) & 0xfff;
}

static void fat_set_entry(uint8_t *fat, int cluster, uint16_t value) {
  int offset = cluster + (cluster / 2);
  if (cluster & 1) {
    fat[offset] = (uint8_t)((fat[offset] & 0x0f) | ((value << 4) & 0xf0));
    fat[offset + 1] = (uint8_t)((value >> 4) & 0xff);
  } else {
    fat[offset] = (uint8_t)(value & 0xff);
    fat[offset + 1] = (uint8_t)((fat[offset + 1] & 0xf0) | ((value >> 8) & 0x0f));
  }
}

static void fat_make_name(const char *name, uint8_t out[11]) {
  int i = 0;
  int j = 0;
  while (i < 8) {
    if (name[j] == '\0' || name[j] == '.') break;
    out[i++] = (uint8_t)name[j++];
  }
  while (i < 8) out[i++] = ' ';
  if (name[j] == '.') j++;
  i = 8;
  while (i < 11) {
    if (name[j] == '\0') break;
    out[i++] = (uint8_t)name[j++];
  }
  while (i < 11) out[i++] = ' ';
}

static void fat_name_to_string(const uint8_t name[11], char *out) {
  int i = 0;
  int j = 0;
  while (i < 8 && name[i] != ' ') {
    out[j++] = (char)name[i++];
  }
  if (name[8] != ' ') {
    out[j++] = '.';
    i = 8;
    while (i < 11 && name[i] != ' ') {
      out[j++] = (char)name[i++];
    }
  }
  out[j] = '\0';
}

static int fat_load_all(void) {
  uint8_t sector[512];
  uint8_t fat[FAT_FAT_SECTORS * 512];
  uint8_t root[FAT_ROOT_SECTORS * 512];
  int i;

  if (!persist_ready) {
    return -1;
  }

  if (disk_read_sector(FAT_LBA_START, sector) != 0) {
    return -1;
  }
  if (sector[510] != 0x55 || sector[511] != 0xaa) {
    return 0;
  }
  if (sector[11] != 0x00 || sector[12] != 0x02) return 0;
  if (sector[13] != 0x01) return 0;
  if (sector[14] != (FAT_RESERVED & 0xff) || sector[15] != ((FAT_RESERVED >> 8) & 0xff)) return 0;
  if (sector[16] != FAT_FATS) return 0;
  if (sector[17] != (FAT_ROOT_ENTRIES & 0xff) || sector[18] != ((FAT_ROOT_ENTRIES >> 8) & 0xff)) return 0;
  if (sector[22] != (FAT_FAT_SECTORS & 0xff) || sector[23] != ((FAT_FAT_SECTORS >> 8) & 0xff)) return 0;

  for (i = 0; i < FAT_FAT_SECTORS; i++) {
    if (disk_read_sector(FAT_LBA_START + FAT_RESERVED + i, fat + i * 512) != 0) {
      return -1;
    }
  }
  for (i = 0; i < FAT_ROOT_SECTORS; i++) {
    if (disk_read_sector(FAT_LBA_START + FAT_RESERVED + FAT_FATS * FAT_FAT_SECTORS + i, root + i * 512) != 0) {
      return -1;
    }
  }

  fs_clear();
  for (i = 0; i < FAT_ROOT_ENTRIES; i++) {
    uint8_t *entry = root + i * 32;
    uint8_t first = entry[0];
    uint16_t cluster;
    uint32_t size;
    char name[12];
    uint32_t remaining;
    uint8_t *buf;
    int offset = 0;

    if (first == 0x00) break;
    if (first == 0xe5) continue;
    if (entry[11] == 0x0f) continue;

    cluster = (uint16_t)(entry[26] | (entry[27] << 8));
    size = (uint32_t)(entry[28] | (entry[29] << 8) | (entry[30] << 16) | (entry[31] << 24));
    if (size > FS_MAX_FILE_SIZE) size = FS_MAX_FILE_SIZE;
    fat_name_to_string(entry, name);
    fs_add_file(name, "");
    buf = (uint8_t *)fs_files[fs_count - 1].data;
    remaining = size;

    while (cluster >= 2 && cluster < 0xff8 && remaining > 0) {
      uint32_t lba = FAT_DATA_START + (cluster - 2);
      if (disk_read_sector(lba, sector) != 0) break;
      for (offset = 0; offset < 512 && remaining > 0; offset++) {
        buf[size - remaining] = sector[offset];
        remaining--;
      }
      cluster = (uint16_t)fat_get_entry(fat, cluster);
    }
    fs_files[fs_count - 1].size = (int)(size - remaining);
    if (fs_files[fs_count - 1].size < FS_MAX_FILE_SIZE) {
      fs_files[fs_count - 1].data[fs_files[fs_count - 1].size] = '\0';
    }
  }

  return 1;
}

static int fat_format(void) {
  uint8_t sector[512];
  int i;

  if (!persist_ready) {
    return -1;
  }

  for (i = 0; i < 512; i++) sector[i] = 0;
  sector[0] = 0xeb;
  sector[1] = 0x3c;
  sector[2] = 0x90;
  sector[3] = 'V';
  sector[4] = 'I';
  sector[5] = 'B';
  sector[6] = 'E';
  sector[7] = 'O';
  sector[8] = 'S';
  sector[9] = ' ';
  sector[10] = ' ';
  sector[11] = 0x00;
  sector[12] = 0x02;
  sector[13] = 0x01;
  sector[14] = FAT_RESERVED & 0xff;
  sector[15] = (FAT_RESERVED >> 8) & 0xff;
  sector[16] = FAT_FATS;
  sector[17] = FAT_ROOT_ENTRIES & 0xff;
  sector[18] = (FAT_ROOT_ENTRIES >> 8) & 0xff;
  sector[19] = FAT_TOTAL_SECTORS & 0xff;
  sector[20] = (FAT_TOTAL_SECTORS >> 8) & 0xff;
  sector[21] = FAT_MEDIA;
  sector[22] = FAT_FAT_SECTORS & 0xff;
  sector[23] = (FAT_FAT_SECTORS >> 8) & 0xff;
  sector[24] = 18;
  sector[25] = 0;
  sector[26] = 2;
  sector[27] = 0;
  sector[28] = 0;
  sector[29] = 0;
  sector[30] = 0;
  sector[31] = 0;
  sector[32] = 0;
  sector[33] = 0;
  sector[34] = 0;
  sector[35] = 0;
  sector[36] = 0x80;
  sector[37] = 0;
  sector[38] = 0x29;
  sector[39] = 0x12;
  sector[40] = 0x34;
  sector[41] = 0x56;
  sector[42] = 0x78;
  sector[43] = 'V';
  sector[44] = 'I';
  sector[45] = 'B';
  sector[46] = 'E';
  sector[47] = 'O';
  sector[48] = 'S';
  sector[49] = 'D';
  sector[50] = 'I';
  sector[51] = 'S';
  sector[52] = 'K';
  sector[53] = ' ';
  sector[54] = 'F';
  sector[55] = 'A';
  sector[56] = 'T';
  sector[57] = '1';
  sector[58] = '2';
  sector[59] = ' ';
  sector[60] = ' ';
  sector[61] = ' ';
  sector[510] = 0x55;
  sector[511] = 0xaa;

  return disk_write_sector(FAT_LBA_START, sector);
}

static int fat_sync_all(void) {
  uint8_t fat[FAT_FAT_SECTORS * 512];
  uint8_t root[FAT_ROOT_SECTORS * 512];
  uint8_t sector[512];
  int i;
  int root_index = 0;
  int cluster = 2;

  if (!persist_ready) {
    return -1;
  }

  if (fat_format() != 0) return -1;

  for (i = 0; i < (int)sizeof(fat); i++) fat[i] = 0;
  fat[0] = FAT_MEDIA;
  fat[1] = 0xff;
  fat[2] = 0xff;

  for (i = 0; i < (int)sizeof(root); i++) root[i] = 0;

  for (i = 0; i < fs_count && root_index < FAT_ROOT_ENTRIES; i++) {
    uint8_t name[11];
    int size = fs_files[i].size;
    int clusters = (size + 511) / 512;
    int c;
    uint16_t first_cluster = (uint16_t)cluster;

    if (size < 0) size = 0;
    if (size > FS_MAX_FILE_SIZE) size = FS_MAX_FILE_SIZE;
    fat_make_name(fs_files[i].name, name);

    for (c = 0; c < clusters; c++) {
      int current = cluster + c;
      int next = (c == clusters - 1) ? 0xfff : (current + 1);
      fat_set_entry(fat, current, (uint16_t)next);
    }

    for (c = 0; c < clusters; c++) {
      int current = cluster + c;
      int offset = c * 512;
      int copy = size - offset;
      int b;
      if (copy > 512) copy = 512;
      for (b = 0; b < 512; b++) sector[b] = 0;
      for (b = 0; b < copy; b++) {
        sector[b] = (uint8_t)fs_files[i].data[offset + b];
      }
      disk_write_sector(FAT_DATA_START + (current - 2), sector);
    }

    {
      uint8_t *entry = root + root_index * 32;
      int b;
      for (b = 0; b < 11; b++) entry[b] = name[b];
      entry[11] = 0x20;
      entry[26] = (uint8_t)(first_cluster & 0xff);
      entry[27] = (uint8_t)(first_cluster >> 8);
      entry[28] = (uint8_t)(size & 0xff);
      entry[29] = (uint8_t)((size >> 8) & 0xff);
      entry[30] = (uint8_t)((size >> 16) & 0xff);
      entry[31] = (uint8_t)((size >> 24) & 0xff);
    }

    cluster += clusters;
    root_index++;
  }

  for (i = 0; i < FAT_FATS; i++) {
    int s;
    for (s = 0; s < FAT_FAT_SECTORS; s++) {
      disk_write_sector(FAT_LBA_START + FAT_RESERVED + i * FAT_FAT_SECTORS + s, fat + s * 512);
    }
  }
  for (i = 0; i < FAT_ROOT_SECTORS; i++) {
    disk_write_sector(FAT_LBA_START + FAT_RESERVED + FAT_FATS * FAT_FAT_SECTORS + i, root + i * 512);
  }

  return 0;
}

struct editor_state {
  char buffer[EDIT_BUFFER_MAX];
  int len;
  int cursor;
  const char *filename;
  char status[32];
};

static void editor_load(struct editor_state *ed, const char *filename) {
  struct fs_file *file = fs_find(filename);
  int i;

  ed->filename = filename;
  ed->len = 0;
  ed->cursor = 0;
  ed->status[0] = '\0';

  if (!file) {
    return;
  }

  for (i = 0; i < file->size && i < EDIT_BUFFER_MAX - 1; i++) {
    ed->buffer[i] = file->data[i];
  }
  ed->buffer[i] = '\0';
  ed->len = i;
  ed->cursor = i;
}

static void editor_save(struct editor_state *ed) {
  struct fs_file *file = fs_find(ed->filename);
  int i;

  if (!file) {
    return;
  }

  for (i = 0; i < ed->len && i < FS_MAX_FILE_SIZE - 1; i++) {
    file->data[i] = ed->buffer[i];
  }
  file->data[i] = '\0';
  file->size = i;

  ed->status[0] = 'S';
  ed->status[1] = 'A';
  ed->status[2] = 'V';
  ed->status[3] = 'E';
  ed->status[4] = 'D';
  ed->status[5] = '\0';
}

static void persist_request_save(const struct editor_state *ed) {
  (void)ed;
  if (!persist_ready) {
    disk_init();
  }
  if (!persist_ready) {
    return;
  }
  fat_sync_all();
}

static void editor_handle_char(struct editor_state *ed, char c) {
  if (c == '\b') {
    if (ed->len > 0) {
      ed->len--;
      ed->buffer[ed->len] = '\0';
      ed->cursor = ed->len;
    }
    return;
  }

  if (c == '\n') {
    if (ed->len < EDIT_BUFFER_MAX - 1) {
      ed->buffer[ed->len++] = '\n';
      ed->buffer[ed->len] = '\0';
      ed->cursor = ed->len;
    }
    return;
  }

  if (c == 0) {
    return;
  }

  if (ed->len < EDIT_BUFFER_MAX - 1) {
    ed->buffer[ed->len++] = c;
    ed->buffer[ed->len] = '\0';
    ed->cursor = ed->len;
  }
}

enum window_type {
  WIN_EDITOR,
  WIN_BROWSER,
  WIN_ABOUT,
  WIN_PAINT,
  WIN_MINE
};

struct window {
  int x;
  int y;
  int w;
  int h;
  const char *title;
  enum window_type type;
  int focused;
  int visible;
};

struct browser_state {
  int selected;
  char status[32];
};

struct paint_state {
  int canvas_w;
  int canvas_h;
  int brush;
  uint8_t color;
  uint8_t pixels[80 * 60];
};

struct mine_state {
  int w;
  int h;
  uint8_t mine[64];
  uint8_t revealed[64];
  uint8_t flagged[64];
  int game_over;
  int win;
};

static void browser_init(struct browser_state *browser) {
  browser->selected = 0;
  browser->status[0] = '\0';
}

static void paint_init(struct paint_state *paint) {
  int i;
  paint->canvas_w = 80;
  paint->canvas_h = 60;
  paint->color = 15;
  paint->brush = 1;
  for (i = 0; i < paint->canvas_w * paint->canvas_h; i++) {
    paint->pixels[i] = 0;
  }
}

static void paint_clear(struct paint_state *paint) {
  int i;
  for (i = 0; i < paint->canvas_w * paint->canvas_h; i++) {
    paint->pixels[i] = 0;
  }
}

static void paint_save_fs(const struct paint_state *paint) {
  uint8_t buffer[8 + 80 * 60];
  uint16_t w = (uint16_t)paint->canvas_w;
  uint16_t h = (uint16_t)paint->canvas_h;
  int size = 8 + w * h;
  int i;

  buffer[0] = 'P';
  buffer[1] = 'N';
  buffer[2] = 'T';
  buffer[3] = '1';
  buffer[4] = (uint8_t)(w & 0xff);
  buffer[5] = (uint8_t)(w >> 8);
  buffer[6] = (uint8_t)(h & 0xff);
  buffer[7] = (uint8_t)(h >> 8);
  for (i = 0; i < w * h; i++) {
    buffer[8 + i] = paint->pixels[i];
  }
  fs_set_file_bytes("PAINT.VIB", buffer, size);
}

static int paint_load_fs(struct paint_state *paint) {
  struct fs_file *file = fs_find("PAINT.VIB");
  uint16_t w;
  uint16_t h;
  int i;

  if (!file || file->size < 8) {
    return 0;
  }
  if (file->data[0] != 'P' || file->data[1] != 'N' || file->data[2] != 'T' || file->data[3] != '1') {
    return 0;
  }
  w = (uint16_t)(uint8_t)file->data[4] | ((uint16_t)(uint8_t)file->data[5] << 8);
  h = (uint16_t)(uint8_t)file->data[6] | ((uint16_t)(uint8_t)file->data[7] << 8);
  if (w != paint->canvas_w || h != paint->canvas_h) {
    return 0;
  }
  if (file->size < 8 + w * h) {
    return 0;
  }
  for (i = 0; i < w * h; i++) {
    paint->pixels[i] = (uint8_t)file->data[8 + i];
  }
  return 1;
}

static void mine_reset(struct mine_state *mine) {
  int i;
  mine->w = 8;
  mine->h = 8;
  mine->game_over = 0;
  mine->win = 0;
  for (i = 0; i < 64; i++) {
    mine->mine[i] = 0;
    mine->revealed[i] = 0;
    mine->flagged[i] = 0;
  }
  mine->mine[3] = 1;
  mine->mine[9] = 1;
  mine->mine[22] = 1;
  mine->mine[41] = 1;
  mine->mine[55] = 1;
  mine->mine[60] = 1;
}

static void draw_desktop(void) {
  int y;
  int x;
  int cx = 250;
  int cy = 40;
  for (y = 0; y < screen_h; y++) {
    uint8_t shade = (uint8_t)(1 + (y * 6) / screen_h);
    fill_rect(0, y, screen_w, 1, shade);
  }

  for (y = 0; y < screen_h; y++) {
    for (x = 0; x < screen_w; x++) {
      int dx = x - cx;
      int dy = y - cy;
      if (dx * dx + dy * dy < 1800) {
        putpixel(x, y, 10);
      }
    }
  }

  fill_rect(0, taskbar_y, screen_w, taskbar_h, 3);
  fill_rect(0, taskbar_y, screen_w, 2, 0);
  fill_rect(6, taskbar_y + 4, 70, 14, 12);
  fill_rect(6, taskbar_y + 4, 70, 1, 15);
  fill_rect(6, taskbar_y + 4, 1, 14, 15);
  draw_string(14, taskbar_y + 8, "VIBE", 0);

  fill_rect(86, taskbar_y + 4, 70, 14, 9);
  draw_string(94, taskbar_y + 8, "FILES", 15);
  fill_rect(166, taskbar_y + 4, 70, 14, 9);
  draw_string(174, taskbar_y + 8, "PAINT", 15);
  fill_rect(246, taskbar_y + 4, 70, 14, 9);
  draw_string(254, taskbar_y + 8, "MINE", 15);


}

static void win_draw_frame(const struct window *win) {
  uint8_t frame = win->focused ? 15 : 8;
  uint8_t body = 4;
  uint8_t title = win->focused ? 11 : 9;

  fill_rect(win->x + 2, win->y + 2, win->w, win->h, 1);
  fill_rect(win->x, win->y, win->w, win->h, body);
  fill_rect(win->x, win->y, win->w, 16, title);
  fill_rect(win->x, win->y, win->w, 2, frame);
  fill_rect(win->x, win->y, 2, win->h, frame);
  fill_rect(win->x, win->y + win->h - 2, win->w, 2, 1);
  fill_rect(win->x + win->w - 2, win->y, 2, win->h, 1);
  draw_string(win->x + 8, win->y + 5, win->title, 15);

  fill_rect(win->x + win->w - 22, win->y + 4, 12, 8, 12);
  draw_char(win->x + win->w - 20, win->y + 5, 'X', 15);
  fill_rect(win->x + win->w - 36, win->y + 4, 12, 8, 9);
  draw_char(win->x + win->w - 34, win->y + 5, '_', 15);
}

static void win_draw_string(const struct window *win, int x, int y, const char *text, uint8_t color) {
  draw_string(win->x + x, win->y + y, text, color);
}

static void editor_draw(const struct window *win, const struct editor_state *ed) {
  int padding = 6;
  int text_x = win->x + padding;
  int text_y = win->y + 18;
  int cols = (win->w - padding * 2) / 8;
  int rows = (win->h - 30) / 8;
  int line = 0;
  int col = 0;
  int i;

  for (i = 0; i < ed->len && line < rows; i++) {
    char c = ed->buffer[i];
    if (c == '\n') {
      line++;
      col = 0;
      continue;
    }

    if (col < cols) {
      draw_char(text_x + col * 8, text_y + line * 8, c, 15);
      col++;
    }
  }

  if (win->focused && line < rows && col < cols) {
    fill_rect(text_x + col * 8, text_y + line * 8 + 7, 8, 1, 15);
  }

  win_draw_string(win, 6, win->h - 12, "F2 SAVE", 15);
  if (ed->status[0]) {
    win_draw_string(win, win->w - 60, win->h - 12, ed->status, 15);
  }
}

static void browser_draw(const struct window *win, const struct browser_state *browser) {
  int start_y = win->y + 20;
  int i;

  for (i = 0; i < fs_count; i++) {
    uint8_t color = (i == browser->selected && win->focused) ? 14 : 15;
    draw_string(win->x + 8, start_y + i * 10, fs_files[i].name, color);
  }

  win_draw_string(win, 6, win->h - 12, "N NEW  ENTER OPEN  P SAVE", 15);
  if (browser->status[0]) {
    win_draw_string(win, win->w - 80, win->h - 12, browser->status, 15);
  }
}

static void paint_draw(const struct window *win, const struct paint_state *paint) {
  int x;
  int y;
  int base_x = win->x + 8;
  int base_y = win->y + 32;

  fill_rect(win->x + 8, win->y + 18, 100, 10, 2);
  win_draw_string(win, 10, 20, "BRUSH", 15);
  fill_rect(win->x + 60, win->y + 18, 12, 10, paint->brush == 1 ? 12 : 4);
  draw_char(win->x + 62, win->y + 20, '1', 15);
  fill_rect(win->x + 76, win->y + 18, 12, 10, paint->brush == 3 ? 12 : 4);
  draw_char(win->x + 78, win->y + 20, '3', 15);
  fill_rect(win->x + 92, win->y + 18, 12, 10, paint->brush == 5 ? 12 : 4);
  draw_char(win->x + 94, win->y + 20, '5', 15);
  fill_rect(win->x + 112, win->y + 18, 28, 10, 4);
  win_draw_string(win, 114, 20, "CLR", 15);

  fill_rect(base_x - 2, base_y - 2, paint->canvas_w + 4, paint->canvas_h + 4, 1);
  for (y = 0; y < paint->canvas_h; y++) {
    for (x = 0; x < paint->canvas_w; x++) {
      uint8_t c = paint->pixels[y * paint->canvas_w + x];
      putpixel(base_x + x, base_y + y, c);
    }
  }
  win_draw_string(win, 6, win->h - 12, "LMB DRAW  RMB COLOR  S SAVE  L LOAD", 15);
}

static int mine_count(const struct mine_state *mine, int x, int y) {
  int dx;
  int dy;
  int count = 0;
  for (dy = -1; dy <= 1; dy++) {
    for (dx = -1; dx <= 1; dx++) {
      int nx = x + dx;
      int ny = y + dy;
      if (nx < 0 || ny < 0 || nx >= mine->w || ny >= mine->h) {
        continue;
      }
      if (mine->mine[ny * mine->w + nx]) {
        count++;
      }
    }
  }
  return count;
}

static void mine_reveal(struct mine_state *mine, int x, int y) {
  int idx = y * mine->w + x;
  int stack[64];
  int sp = 0;

  if (mine->revealed[idx] || mine->flagged[idx]) {
    return;
  }

  stack[sp++] = idx;
  while (sp > 0) {
    int cur = stack[--sp];
    int cx = cur % mine->w;
    int cy = cur / mine->w;
    int count = mine_count(mine, cx, cy);
    mine->revealed[cur] = 1;

    if (count == 0) {
      int dx;
      int dy;
      for (dy = -1; dy <= 1; dy++) {
        for (dx = -1; dx <= 1; dx++) {
          int nx = cx + dx;
          int ny = cy + dy;
          int nidx;
          if (nx < 0 || ny < 0 || nx >= mine->w || ny >= mine->h) {
            continue;
          }
          nidx = ny * mine->w + nx;
          if (!mine->revealed[nidx] && !mine->flagged[nidx]) {
            stack[sp++] = nidx;
          }
        }
      }
    }
  }
}

static void mine_check_win(struct mine_state *mine) {
  int i;
  for (i = 0; i < mine->w * mine->h; i++) {
    if (!mine->mine[i] && !mine->revealed[i]) {
      return;
    }
  }
  mine->win = 1;
}

static void mine_draw(const struct window *win, const struct mine_state *mine) {
  int cell = 12;
  int base_x = win->x + 8;
  int base_y = win->y + 28;
  int x;
  int y;

  fill_rect(win->x + 8, win->y + 18, 40, 8, 4);
  win_draw_string(win, 10, 20, "NEW", 15);

  for (y = 0; y < mine->h; y++) {
    for (x = 0; x < mine->w; x++) {
      int idx = y * mine->w + x;
      int px = base_x + x * cell;
      int py = base_y + y * cell;
      uint8_t color = mine->revealed[idx] ? 7 : 2;
      if (mine->game_over && mine->mine[idx]) {
        color = 12;
      }
      fill_rect(px, py, cell - 1, cell - 1, color);
      if (mine->revealed[idx]) {
        if (mine->mine[idx]) {
          draw_char(px + 2, py + 2, 'M', 0);
        } else {
          int count = mine_count(mine, x, y);
          if (count > 0) {
            char digit = (char)('0' + count);
            draw_char(px + 2, py + 2, digit, 0);
          }
        }
      } else if (mine->flagged[idx]) {
        draw_char(px + 2, py + 2, 'F', 14);
      }
    }
  }

  if (mine->game_over) {
    win_draw_string(win, win->w - 54, 20, "BOOM", 12);
  } else if (mine->win) {
    win_draw_string(win, win->w - 42, 20, "WIN", 14);
  }
}

static void draw_cursor(int x, int y, uint8_t color) {
  fill_rect(x, y, 7, 7, 0);
  fill_rect(x + 1, y + 1, 5, 5, color);
  fill_rect(x + 2, y + 2, 3, 3, 15);
}

static int point_in_window(const struct window *win, int x, int y) {
  return x >= win->x && x < win->x + win->w && y >= win->y && y < win->y + win->h;
}

static int top_window_index(const int *order, int count, const struct window *windows) {
  int i;
  for (i = count - 1; i >= 0; i--) {
    int idx = order[i];
    if (windows[idx].visible) {
      return idx;
    }
  }
  return order[count - 1];
}

static void bring_to_front(int *order, int count, int index) {
  int i;
  int pos = -1;

  for (i = 0; i < count; i++) {
    if (order[i] == index) {
      pos = i;
      break;
    }
  }

  if (pos < 0 || pos == count - 1) {
    return;
  }

  for (i = pos; i < count - 1; i++) {
    order[i] = order[i + 1];
  }
  order[count - 1] = index;
}

static void focus_window(struct window *windows, int *order, int count, int index) {
  int i;
  bring_to_front(order, count, index);
  for (i = 0; i < count; i++) {
    windows[i].focused = (i == index);
  }
}

void kmain(void) {
  struct fb_info *info = (struct fb_info *)0x5000;

  if (info->magic == 0x31454256 && info->bpp >= 16) {
    fb = (uint8_t *)(uintptr_t)info->addr;
    screen_w = info->width;
    screen_h = info->height;
    fb_pitch = info->pitch;
    fb_bpp = info->bpp;
  }
  if (screen_w > 1024) {
    screen_w = 1024;
  }
  if (screen_h > 720) {
    screen_h = 720;
  }
  taskbar_y = screen_h - taskbar_h;
  if (taskbar_y < 0) {
    taskbar_y = 0;
  }

  struct mouse_state mouse = {0, 0, 0, 0};
  int last_x = -1;
  int last_y = -1;
  int last_left = 0;
  int last_right = 0;
  int redraw = 1;

  const int editor_idx = 0;
  const int browser_idx = 1;
  const int paint_idx = 3;
  const int mine_idx = 4;

  struct window windows[5] = {
    {20, 22, 210, 120, "EDITOR", WIN_EDITOR, 1, 1},
    {10, 50, 150, 90, "FILES", WIN_BROWSER, 0, 0},
    {70, 40, 180, 90, "ABOUT", WIN_ABOUT, 0, 0},
    {160, 30, 150, 120, "PAINT", WIN_PAINT, 0, 0},
    {160, 20, 150, 140, "MINES", WIN_MINE, 0, 0}
  };
  int order[5] = {2, 4, 3, 1, 0};
  int dragging = -1;
  int drag_off_x = 0;
  int drag_off_y = 0;

  struct editor_state editor;
  struct browser_state browser;
  struct paint_state paint;
  struct mine_state mine;

  fs_init();
  if (fb && screen_w > 0 && screen_h > 16) {
    fill_rect(0, 14, 1, 1, 13);
  }
  editor_load(&editor, "README.TXT");
  browser_init(&browser);
  paint_init(&paint);
  mine_reset(&mine);
  ps2_mouse_init();
  mouse.x = screen_w / 2;
  mouse.y = screen_h / 2;

  for (;;) {
    uint8_t scancode = 0;
    int mouse_updated = input_poll(&mouse);
    int focus = top_window_index(order, 5, windows);

    while (kbd_pop(&scancode)) {
      int key = kbd_translate(scancode);
      if (key == KEY_NONE || !windows[focus].visible) {
        continue;
      }

      if (windows[focus].type == WIN_EDITOR) {
        if (key == KEY_F2) {
          editor_save(&editor);
          persist_request_save(&editor);
          redraw = 1;
        } else if (key == KEY_ENTER) {
          editor_handle_char(&editor, '\n');
          redraw = 1;
        } else if (key == KEY_BACKSPACE) {
          editor_handle_char(&editor, '\b');
          redraw = 1;
        } else if (key < 0x80) {
          editor_handle_char(&editor, (char)key);
          redraw = 1;
        }
      } else if (windows[focus].type == WIN_BROWSER) {
        if (key == KEY_DOWN && browser.selected < fs_count - 1) {
          browser.selected++;
          redraw = 1;
        } else if (key == KEY_UP && browser.selected > 0) {
          browser.selected--;
          redraw = 1;
        } else if (key == KEY_ENTER) {
          editor_load(&editor, fs_files[browser.selected].name);
          browser.status[0] = 'O';
          browser.status[1] = 'P';
          browser.status[2] = 'E';
          browser.status[3] = 'N';
          browser.status[4] = 'E';
          browser.status[5] = 'D';
          browser.status[6] = '\0';
          windows[editor_idx].visible = 1;
          focus_window(windows, order, 5, editor_idx);
          redraw = 1;
        } else if (key == 'N' || key == 'n') {
          char name[12];
          if (fs_new_file(name, sizeof(name))) {
            browser.selected = fs_count - 1;
            browser.status[0] = 'N';
            browser.status[1] = 'E';
            browser.status[2] = 'W';
            browser.status[3] = '\0';
            redraw = 1;
          }
        } else if (key == 'P' || key == 'p') {
          persist_request_save(&editor);
          browser.status[0] = 'S';
          browser.status[1] = 'A';
          browser.status[2] = 'V';
          browser.status[3] = 'E';
          browser.status[4] = 'D';
          browser.status[5] = '\0';
          redraw = 1;
        }
      } else if (windows[focus].type == WIN_PAINT) {
        if (key == 'S' || key == 's') {
          paint_save_fs(&paint);
          persist_request_save(&editor);
          redraw = 1;
        } else if (key == 'L' || key == 'l') {
          paint_load_fs(&paint);
          redraw = 1;
        }
      }
    }

    if (mouse_updated || mouse.x != last_x || mouse.y != last_y) {
      redraw = 1;
    }

    if (mouse_updated) {
      int left_pressed = mouse.left_down && !last_left;
      int right_pressed = mouse.right_down && !last_right;

      if (left_pressed) {
        if (mouse.y >= taskbar_y + 4 && mouse.y < taskbar_y + 18) {
          if (mouse.x >= 86 && mouse.x < 156) {
            windows[browser_idx].visible = !windows[browser_idx].visible;
            if (windows[browser_idx].visible) {
              focus_window(windows, order, 5, browser_idx);
            }
          } else if (mouse.x >= 166 && mouse.x < 236) {
            windows[paint_idx].visible = !windows[paint_idx].visible;
            if (windows[paint_idx].visible) {
              focus_window(windows, order, 5, paint_idx);
            }
          } else if (mouse.x >= 246 && mouse.x < 316) {
            windows[mine_idx].visible = !windows[mine_idx].visible;
            if (windows[mine_idx].visible) {
              focus_window(windows, order, 5, mine_idx);
            }
          }
        }
      }

      if (left_pressed) {
        int i;
        dragging = -1;
        for (i = 4; i >= 0; i--) {
          int idx = order[i];
          if (!windows[idx].visible) {
            continue;
          }
          if (point_in_window(&windows[idx], mouse.x, mouse.y)) {
            focus_window(windows, order, 5, idx);
            if (mouse.y < windows[idx].y + 14) {
              dragging = idx;
              drag_off_x = mouse.x - windows[idx].x;
              drag_off_y = mouse.y - windows[idx].y;
            }
            break;
          }
        }
      }

      if (!mouse.left_down) {
        dragging = -1;
      }

      if (dragging >= 0 && mouse.left_down) {
        int nx = mouse.x - drag_off_x;
        int ny = mouse.y - drag_off_y;
        if (nx < 0) nx = 0;
        if (ny < 0) ny = 0;
        if (nx > screen_w - windows[dragging].w) nx = screen_w - windows[dragging].w;
        if (ny > screen_h - windows[dragging].h) ny = screen_h - windows[dragging].h;
        windows[dragging].x = nx;
        windows[dragging].y = ny;
      }

      if (windows[paint_idx].visible && windows[paint_idx].focused) {
        int base_x = windows[paint_idx].x + 8;
        int base_y = windows[paint_idx].y + 32;
        int px = mouse.x - base_x;
        int py = mouse.y - base_y;

        if (left_pressed) {
          if (mouse.y >= windows[paint_idx].y + 18 && mouse.y < windows[paint_idx].y + 28) {
            if (mouse.x >= windows[paint_idx].x + 60 && mouse.x < windows[paint_idx].x + 72) {
              paint.brush = 1;
            } else if (mouse.x >= windows[paint_idx].x + 76 && mouse.x < windows[paint_idx].x + 88) {
              paint.brush = 3;
            } else if (mouse.x >= windows[paint_idx].x + 92 && mouse.x < windows[paint_idx].x + 104) {
              paint.brush = 5;
            } else if (mouse.x >= windows[paint_idx].x + 112 && mouse.x < windows[paint_idx].x + 140) {
              paint_clear(&paint);
            }
          }
        }

        if (mouse.left_down && px >= 0 && py >= 0 && px < paint.canvas_w && py < paint.canvas_h) {
          int bx;
          int by;
          for (by = -paint.brush / 2; by <= paint.brush / 2; by++) {
            for (bx = -paint.brush / 2; bx <= paint.brush / 2; bx++) {
              int dx = px + bx;
              int dy = py + by;
              if (dx >= 0 && dy >= 0 && dx < paint.canvas_w && dy < paint.canvas_h) {
                paint.pixels[dy * paint.canvas_w + dx] = paint.color;
              }
            }
          }
        }

        if (right_pressed) {
          paint.color = (uint8_t)((paint.color + 1) & 0x0F);
          if (paint.color == 0) {
            paint.color = 1;
          }
        }
      }

      if (windows[mine_idx].visible && windows[mine_idx].focused && (left_pressed || right_pressed)) {
        int cell = 12;
        int base_x = windows[mine_idx].x + 8;
        int base_y = windows[mine_idx].y + 28;

        if (left_pressed && mouse.y >= windows[mine_idx].y + 18 && mouse.y < windows[mine_idx].y + 26 &&
            mouse.x >= windows[mine_idx].x + 8 && mouse.x < windows[mine_idx].x + 48) {
          mine_reset(&mine);
        } else if (!mine.game_over && !mine.win) {
          int mx = (mouse.x - base_x) / cell;
          int my = (mouse.y - base_y) / cell;
          if (mx >= 0 && my >= 0 && mx < mine.w && my < mine.h) {
            int idx = my * mine.w + mx;
            if (right_pressed) {
              mine.flagged[idx] = !mine.flagged[idx];
            } else if (left_pressed) {
              if (!mine.mine[idx]) {
                mine_reveal(&mine, mx, my);
                mine_check_win(&mine);
              } else {
                mine.revealed[idx] = 1;
                mine.game_over = 1;
              }
            }
          }
        }
      }
    }

    if (redraw) {
      int i;
      draw_desktop();
      for (i = 0; i < 5; i++) {
        int idx = order[i];
        if (!windows[idx].visible) {
          continue;
        }
        win_draw_frame(&windows[idx]);
        if (windows[idx].type == WIN_EDITOR) {
          editor_draw(&windows[idx], &editor);
        } else if (windows[idx].type == WIN_BROWSER) {
          browser_draw(&windows[idx], &browser);
        } else if (windows[idx].type == WIN_PAINT) {
          paint_draw(&windows[idx], &paint);
        } else if (windows[idx].type == WIN_MINE) {
          mine_draw(&windows[idx], &mine);
        } else {
          win_draw_string(&windows[idx], 10, 30, "VIBE OS", 15);
          win_draw_string(&windows[idx], 10, 42, "BETA BUILD", 15);
        }
      }
      draw_cursor(mouse.x, mouse.y, mouse.left_down ? 12 : 15);
      redraw = 0;
    }

    last_x = mouse.x;
    last_y = mouse.y;
    last_left = mouse.left_down;
    last_right = mouse.right_down;
  }
}
