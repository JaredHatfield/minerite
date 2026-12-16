#include "art.h"
#include "game.h"
#include "version.h"
#define REG(n) (*(volatile uint16_t *)(0x04000000 + (n)))
static uint8_t frame[240 * 160] __attribute__((aligned(4)));
extern const uint8_t boards[][240 * 160];

static void copy_screen(const void *src, void *dst) {
  volatile uint32_t *dma = (volatile uint32_t *)0x040000d4;
  __asm__ volatile("" ::: "memory");
  dma[0] = (uintptr_t)src;
  dma[1] = (uintptr_t)dst;
  dma[2] = 0x84000000 | 9600;
  __asm__ volatile("nop; nop" ::: "memory");
}
static void rect(int x, int y, int w, int h, int color) {
  for (int j = 0; j < h; j++)
    for (int i = 0; i < w; i++)
      frame[(y + j) * 240 + x + i] = color;
}
static void label(int x, int y, const char *s, int color) {
  for (; *s; s++, x += 8)
    for (int j = 0; j < 7; j++) {
      unsigned bits = font[(*s - 32) * 7 + j];
      for (int i = 0; i < 8; i++)
        if (bits & (128 >> i))
          frame[(y + j) * 240 + x + i] = color;
    }
}
static void number(int x, int y, int n, int color) {
  char digits[] = {'0' + n / 10, '0' + n % 10, 0};
  label(x, y, digits, color);
}
static void stage(int x, int y, int l, int color) {
  char digits[] = {'0' + l / 100, '0' + l / 10 % 10, '0' + l % 10, 0};
  label(x, y, digits, color);
}
static void heart(int x, int y, int color) {
  rect(x + 1, y, 3, 2, color);
  rect(x + 6, y, 3, 2, color);
  rect(x, y + 2, 10, 3, color);
  for (int i = 1; i < 5; i++)
    rect(x + i, y + 4 + i, 10 - 2 * i, 1, color);
  rect(x + 2, y + 1, 2, 1, 3);
}
static void sparkle(int x, int y, int size) {
  rect(x - size, y, size * 2 + 1, 1, 23);
  rect(x, y - size, 1, size * 2 + 1, 23);
  rect(x - 1, y - 1, 3, 3, 3);
}
static void jewel(int x, int y, int group, int scale) {
  const uint8_t *art = gem + group * 255;
  for (int i = 0; i < 255; i++) {
    int v = art[i];
    if (v)
      rect(x + i % 17 * scale, y + i / 17 * scale, scale, scale,
           v == 24 ? 0 : v);
  }
}
static void centered(int y, const char *s, int color) {
  int length = 0;
  while (s[length])
    length++;
  label(120 - length * 4, y, s, color);
}
static void clock_text(int x, int y, unsigned t, int color) {
  if (!t) {
    label(x, y, "--:--.--", 7);
    return;
  }
  number(x, y, t / 6000, color);
  label(x + 16, y, ":", 7);
  number(x + 24, y, t / 100 % 60, color);
  label(x + 40, y, ".", 7);
  number(x + 48, y, t % 100, color);
}
static void picker(void) {
  int group = game.level / 10, locked = group > game.unlocked;
  int accent = 37 + 4 * group;
  copy_screen(night, frame);
  rect(6, 5, 228, 32, 0);
  rect(6, 36, 228, 2, accent);
  label(13, 17, "L", 7);
  jewel(32, 13, group, 1);
  label(58, 17, names[group], accent);
  number(164, 17, cleared(group), 3);
  label(180, 17, "/10", 7);
  label(219, 17, "R", 7);
  for (int i = 0; i < 10; i++) {
    int level = group * 10 + i, x = 10 + (i % 5) * 45, y = 45 + (i / 5) * 36;
    int selected = level == game.level;
    rect(x, y, 40, 32, selected ? 4 : 0);
    rect(x + 2, y + 2, 36, 28, selected ? 2 : 1);
    stage(x + 8, y + 7, level + 1, locked ? 7 : selected ? 4 : 3);
    int medal = game.medal[level];
    if (locked) {
      rect(x + 17, y + 18, 6, 6, 7);
      rect(x + 18, y + 19, 4, 4, 1);
      rect(x + 15, y + 21, 10, 6, 7);
    } else if (medal) {
      int color = medal == 3 ? 4 : medal == 2 ? 32 : 24;
      for (int j = 0; j < medal; j++)
        rect(x + 20 - medal * 4 + j * 8, y + 20, 6, 5, color);
    } else
      rect(x + 16, y + 22, 8, 2, 2);
  }
  rect(6, 119, 228, 36, 0);
  if (locked) {
    centered(126, "LOCKED / CLEAR ALL 10 IN", 7);
    centered(140, names[group - 1], accent - 4);
  } else {
    label(17, 126, "BEST", 7);
    clock_text(63, 126, game.best[game.level], 3);
    label(169, 126,
          game.level < 30   ? "6X6"
          : game.level < 65 ? "7X7"
          : game.level < 85 ? "8X8"
                            : "9X9",
          accent);
    label(17, 141, "L/R GROUP", 7);
    label(169, 141, "A PLAY", 4);
  }
}
static void celebrate(int t) {
  int g = game.level / 10;
  copy_screen(night, frame);
  centered(14, game.finale ? "ALL 100 CLEARED!" : "GROUP UNLOCKED!", 4);
  int bob = t % 16;
  if (bob > 8)
    bob = 16 - bob;
  jewel(86, 38 + bob, g, 4);
  for (int j = 0; j < 12; j++) {
    static const int8_t dir[] = {10, 9, 5, 0, -5, -9, -10, -9, -5, 0, 5, 9};
    int k = (t + j * 5) % 16;
    int x = 120 + dir[j] * (5 + k / 3);
    int y = 73 + dir[(j + 3) % 12] * (3 + k / 7);
    sparkle(x, y, 1 + k % 4);
  }
  centered(114, names[g], 37 + 4 * g);
  centered(138, "PRESS START", 3);
}
static void board(int seconds) {
  int group = game.level / 10;
  const Puzzle *p = game.p;
  int n = p->n, s = p->step;
  copy_screen(boards[game.level], frame);
  int phase = 24 - game.flash;
  for (int i = 0; i < n * n; i++) {
    int x = 7 + i % n * s + s / 2, y = 7 + i / n * s + s / 2;
    if (game.cells[i] == GEM) {
      int w = n >= 8 ? 13 : 17, h = n >= 8 ? 11 : 15;
      const uint8_t *art = n >= 8 ? small + group * 143 : gem + group * 255;
      for (int j = 0; j < h; j++)
        for (int k = 0; k < w; k++) {
          int v = art[j * w + k];
          if (v)
            frame[(y + j - h / 2) * 240 + x + k - w / 2] = v == 24 ? 0 : v;
        }
    } else if (game.cells[i] == MARK) {
      for (int k = -4; k <= 4; k++) {
        rect(x + k, y + k, 2, 2, 1);
        rect(x - k, y + k, 2, 2, 1);
      }
    }
    if (game.flash && !game.wrong && i == game.origin) {
      int pulse = phase % 12;
      int size = 1 + (pulse < 6 ? pulse : 11 - pulse) / 2;
      sparkle(x + (phase < 12 ? 4 : -4), y - 3, size);
    }
  }
  if (game.state == PLAY || game.state == LOST) {
    int pos = game.flash && game.wrong ? game.origin : game.cursor;
    int col = game.flash && game.wrong ? 5 : 23;
    for (int j = 0; j < 4; j++) {
      int x = 6 + pos % n * s + (j % 2) * (s - 3),
          y = 6 + pos / n * s + (j / 2) * (s - 3);
      rect(x - (j % 2) * 3, y, 7, 4, 0);
      rect(x, y - (j / 2) * 3, 4, 7, 0);
      rect(x + 1 - (j % 2) * 3, y + 1, 5, 2, col);
      rect(x + 1, y + 1 - (j / 2) * 3, 2, 5, col);
    }
  }
  label(166, 12, "LV.", 0);
  stage(193, 12, game.level + 1, 0);
  for (int i = 0; i < 3; i++)
    heart(174 + i * 18, 31, i < game.lives ? 5 : 2);
  label(166, 49, "GEMS", 7);
  char count[] = {'0' + game.count, '/', '0' + n, 0};
  label(206, 49, count, 3);
  if (game.state == WIN)
    clock_text(166, 64, seconds * 100 + game.ticks * 100 / 16384, 3);
  else {
    number(177, 64, seconds / 60, 3);
    label(193, 64, ":", 7);
    number(201, 64, seconds % 60, 3);
  }
  if (game.state == WIN || game.state == LOST) {
    int win = game.state == WIN;
    rect(159, 80, 77, 20, win ? 6 : 5);
    label(166, 87, win ? "CLEARED!" : "NO LIVES", 0);
    if (win) {
      int medal = game.lives == 3 && game.hint ? 3 : game.lives >= 2 ? 2 : 1;
      label(174, 106,
            medal == 3   ? "GOLD"
            : medal == 2 ? "SILVER"
                         : "BRONZE",
            medal == 3 ? 4 : 3);
    }
    if (win)
      clock_text(166, 121, game.best[game.level], game.record ? 4 : 3);
    else
      label(166, 123, "A RETRY", 4);
    label(166, 137,
          win ? (game.celebration ? "UNLOCK >"
                 : game.record    ? "NEW BEST"
                                  : "BEST")
              : "B LEVELS",
          3);
  } else {
    rect(159, 80, 77, 17, game.flash && game.wrong ? 5 : 2);
    label(166, 85,
          game.flash && game.wrong ? "MISS!"
          : game.hint              ? " HINT 1"
                                   : " HINT 0",
          game.flash && game.wrong ? 0 : 6);
    int len = 0;
    while (names[group][len])
      len++;
    label(198 - 4 * len, 102, names[group], 37 + 4 * group);
    rect(166, 115, 63, 1, 2);
    label(174, 124, "SELECT", 7);
    label(182, 137, "HELP", 3);
  }
}
static void tutorial(void) {
  int page = game.lesson;
  copy_screen(night, frame);
  rect(6, 6, 228, 148, 0);
  label(16, 15, "HOW TO PLAY", 4);
  char step[] = {'1' + page, '/', '4', 0};
  label(195, 15, step, 7);
  static const int solution[] = {1, 3, 0, 2};
  for (int r = 0; r < 4; r++)
    for (int c = 0; c < 4; c++) {
      int x = 16 + 23 * c, y = 35 + 23 * r;
      int region = r / 2 * 2 + c / 2;
      rect(x, y, c == 1 ? 20 : 22, r == 1 ? 20 : 22, 8 + region);
      if ((page == 3 && solution[r] == c) || (!r && c == 1))
        jewel(x + 2, y + 3, 0, 1);
      else if ((page == 0 && (!r || c == 1)) || (page == 1 && !region) ||
               (page == 2 && r == 1 && (c == 0 || c == 2))) {
        for (int k = -4; k <= 4; k++) {
          rect(x + 10 + k, y + 10 + k, 2, 2, 0);
          rect(x + 10 - k, y + 10 + k, 2, 2, 0);
        }
      }
    }
  static const char *const text[][5] = {
      {"PLACE ONE GEM", "IN EACH ROW", "AND COLUMN.", "", "X MEANS NO."},
      {"EACH COLOR", "REGION NEEDS", "ONE GEM.", "", "ONLY ONE!"},
      {"GEMS CANNOT", "TOUCH, EVEN", "DIAGONALLY.", "", "AVOID THE XS."},
      {"SOLVED!", "A PLACES A GEM", "B TOGGLES X", "A MISS COSTS",
       "ONE HEART."}};
  for (int i = 0; i < 5; i++)
    label(115, 43 + i * 16, text[page][i], i ? 3 : 6);
  label(16, 137, page ? "B BACK" : "START SKIP", 7);
  label(173, 137, page == 3 ? "A DONE" : "A NEXT", 4);
}

static void draw(int t) {
  if (game.state == TITLE) {
    copy_screen(sky, frame);
    jewel(103, 9, 9, 2);
    centered(81, version_label, 7);
    for (int i = 0; i < 10; i++)
      jewel(12 + 22 * i, 97 - (i == t % 10 ? 4 : 0), i, 1);
    sparkle(139, 14, 2 + t % 3);
    centered(122, "PRESS START", 3);
    centered(141, "SELECT  TUTORIAL", 6);
  } else if (game.state == TUTORIAL) {
    tutorial();
  } else if (game.state == LEVELS)
    picker();
  else if (game.state == UNLOCK)
    celebrate(t);
  else if (game.state == HELP) {
    for (int i = 0; i < 240 * 160; i++)
      frame[i] = 0;
    label(12, 8, "HOW TO PLAY", 4);
    label(12, 24, "ONE GEM PER ROW, COLUMN", 3);
    label(12, 35, "AND COLOR REGION.", 3);
    label(12, 46, "NO TOUCHING DIAGONALLY.", 3);
    label(12, 61, "A  PLACE GEM", 6);
    label(132, 61, "B  MARK / X", 6);
    label(12, 74, "A MISS COSTS ONE HEART.", 5);
    rect(12, 87, 216, 1, 2);
    rect(12, 90 + game.menu * 12, 112, 11, 2);
    label(16, 92 + game.menu * 12, ">", 4);
    label(29, 92, "RESUME", 3);
    label(29, 104, game.hint ? "USE HINT" : "HINT USED", game.hint ? 3 : 7);
    label(29, 116, "RESTART", 3);
    label(29, 128, "LEVELS", 3);
    label(29, 140, "TUTORIAL", 3);
    label(144, 110, "A  CHOOSE", 4);
    label(144, 124, "B  BACK", 7);
  } else
    board(game.seconds);
}
void tone(int pitch) {
  REG(0x68) = 0x7180;
  REG(0x6c) = 0x8000 | pitch;
}
void play(void) {
  REG(0) = 128;
  REG(0x204) = 0x4317;
  REG(0x84) = 128;
  REG(0x80) = 0x2277;
  REG(0x82) = 2;
  volatile uint16_t *pal = (volatile uint16_t *)0x05000000;
  for (unsigned i = 0; i < sizeof palette / 2; i++)
    pal[i] = palette[i];
  init();
  // Timer 0 runs at 16384 Hz, independent of rendering time.
  REG(0x102) = 0x83;
  int old = 0, page = 0, dirty = 1, anim = 0, phase = 0, motion = 0;
  int repeat = 0;
  uint16_t last = REG(0x100);
  for (;;) {
    if (dirty) {
      draw(phase);
      page ^= 1;
      copy_screen(frame, (void *)(0x06000000 + page * 0xa000));
      dirty = 0;
    }
    while (REG(6) >= 160) {
    }
    while (REG(6) < 160) {
    }
    REG(0) = 0x404 | (page << 4);
    uint16_t now = REG(0x100);
    int dt = (uint16_t)(now - last);
    last = now;
    anim += dt;
    if (anim >= 65536)
      anim -= 65536;
    pal[22] = palette[anim % 16384 < 4096 ? 23 : 22];
    pal[6] = palette[anim % 16384 < 4096 ? 22 : 6];
    if (game.state == PLAY) {
      game.ticks += dt;
      if (game.ticks >= 16384) {
        game.ticks -= 16384;
        if (game.seconds < 5999)
          game.seconds++;
        else
          game.ticks = 16383;
        dirty = 1;
      }
    }
    int frames = (dt + 137) / 274;
    if (game.flash > 0 &&
        (game.state == PLAY || game.state == WIN || game.state == LOST)) {
      int oldflash = game.flash;
      game.flash = game.flash > frames ? game.flash - frames : 0;
      if (!game.wrong && oldflash > 16 && game.flash <= 16)
        tone(1880);
      if (game.state == WIN && oldflash > 8 && game.flash <= 8)
        tone(1949);
      dirty = 1;
    }
    int keys = ~REG(0x130) & 1023, press = keys & ~old;
    old = keys;
    int cursor = game.cursor, previous = game.state;
    // Repeat only D-pad movement. A held button must never confirm a new
    // screen.
    int pad = keys & (LEFT | RIGHT | UP | DOWN);
    if (!pad || (pad & press))
      repeat = 16;
    else if ((game.state == PLAY || game.state == LEVELS ||
              game.state == HELP) &&
             (repeat -= frames) <= 0) {
      press |= pad;
      repeat = game.state == PLAY ? 5 : 8;
    }
    input(press);
    if (previous != game.state) {
      repeat = 16;
      phase = motion = 0;
    }
    if (game.state == TITLE || game.state == UNLOCK) {
      motion += dt;
      int interval = game.state == TITLE ? 3000 : 1250;
      if (motion >= interval) {
        motion -= interval;
        phase = (phase + 1) % 240;
        dirty = 1;
        if (game.state == UNLOCK && (phase == 3 || phase == 6))
          tone(phase == 3 ? 1880 : 1949);
      }
    }
    if (press || cursor != game.cursor)
      dirty = 1;
  }
}
