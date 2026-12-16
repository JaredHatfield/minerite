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
// Lift the gem out of its socket, then sweep a glint across its facets.
static void reveal(int x, int y, int group, int compact, int phase) {
  static const uint8_t lift[] = {0, 2, 4, 5, 5, 4, 3, 1, 0, 1, 0, 0};
  int dy = phase == 24 ? 0 : lift[phase / 2];
  if (dy)
    rect(x - 5, y + (compact ? 4 : 6), 11, 2, 1);
  int w = compact ? 13 : 17, h = compact ? 11 : 15;
  const uint8_t *art = compact ? small + group * 143 : gem + group * 255;
  for (int j = 0; j < h; j++)
    for (int k = 0; k < w; k++) {
      int v = art[j * w + k];
      if (v) {
        int band = k + j / 2 - (phase - 3) * 2;
        int color = v == 24 ? 0 : (band >= 0 && band < 3) ? 23 : v;
        rect(x + k - w / 2, y + j - h / 2 - dy, 1, 1, color);
      }
    }
  // Stagger the sparks and keep them clear of nearby cell centers.
  for (int i = 0; i < 4; i++) {
    int t = phase - 2 * i;
    if (t < 0 || t >= 16)
      continue;
    int dx = 6 + t / 3, rise = 5 + t / 3;
    int size = 1 + (t < 8 ? t : 15 - t) / 3;
    sparkle(x + (i == 1 || i == 2 ? dx : -dx),
            y + (i & 1 ? rise : -rise), size);
  }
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
      if (phase == 24 || game.wrong || i != game.origin)
        reveal(x, y, group, n >= 8, 24);
    } else if (game.cells[i] == MARK) {
      for (int k = -4; k <= 4; k++) {
        rect(x + k, y + k, 2, 2, 1);
        rect(x - k, y + k, 2, 2, 1);
      }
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
  if (game.flash && !game.wrong)
    reveal(7 + game.origin % n * s + s / 2, 7 + game.origin / n * s + s / 2,
           group, n >= 8, phase);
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
          win ? (game.celebration ? (game.finale ? "FINALE >" : "UNLOCK >")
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

static void slots(void) {
  copy_screen(night, frame);
  centered(10, "SELECT SAVE", 4);
  sparkle(58, 13, 3);
  sparkle(181, 13, 3);
  for (int i = 0; i < SLOT_COUNT; i++) {
    const Profile *p = &game.profiles[i];
    int y = 26 + i * 37, selected = game.slot == i;
    rect(9, y, 222, 32, selected ? 4 : 0);
    rect(11, y + 2, 218, 28, selected ? 2 : 1);
    char digit[] = {'1' + i, 0};
    label(20, y + 12, digit, selected ? 4 : 7);
    rect(36, y + 6, 2, 20, p->used ? 8 + p->color : 7);
    if (p->used) {
      jewel(47, y + 8, p->group, 1);
      label(73, y + 12, p->name, 8 + p->color);
      stage(161, y + 12, p->total, 3);
      label(185, y + 12, "/100", 7);
    } else
      label(73, y + 12, "NEW GAME", selected ? 3 : 7);
  }
  rect(9, 138, 222, 18, 0);
  centered(144, game.profiles[game.slot].used ? "A PLAY    SELECT EDIT"
                                             : "A CREATE SAVE", 3);
}

static void editor(void) {
  copy_screen(night, frame);
  int accent = 8 + game.edit.color;
  rect(7, 5, 226, 36, 0);
  label(16, 11, "NAME", 7);
  label(16, 24, game.edit.name, accent);
  for (int i = 0; i < NAME_LEN; i++)
    rect(16 + i * 8, 34, 6, 2, i == game.length ? 4 : 2);
  label(125, 11, "L/R COLOR", 7);
  for (int i = 0; i < COLORS; i++) {
    int x = 125 + i * 16;
    if (i == game.edit.color)
      rect(x - 2, 22, 14, 14, 3);
    rect(x, 24, 10, 10, 8 + i);
  }
  for (int i = 0; i < 36; i++) {
    int x = 8 + 25 * (i % 9), y = 45 + 19 * (i / 9);
    char key[] = {keyboard[i], 0};
    rect(x, y, 23, 17, i == game.letter ? accent : 1);
    label(x + 8, y + 5, key, i == game.letter ? 0 : 3);
  }
  rect(7, 123, 226, 33, 0);
  centered(129, "A TYPE    B ERASE", 7);
  centered(143, "START SAVE   SELECT CANCEL", 4);
}

static void draw(int t) {
  if (game.state == SLOTS)
    slots();
  else if (game.state == EDITOR)
    editor();
  else if (game.state == TITLE) {
    copy_screen(sky, frame);
    jewel(103, 9, 9, 2);
    centered(81, version_label, 7);
    for (int i = 0; i < 10; i++)
      jewel(12 + 22 * i, 97 - (i == t % 10 ? 4 : 0), i, 1);
    sparkle(139, 14, 2 + t % 3);
    centered(122, "PRESS START", 3);
    centered(141, "SELECT TUTORIAL   B SAVES", 6);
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
    label(136, 92, "HOLD B AND", 6);
    label(136, 104, "MOVE TO MARK", 6);
    label(144, 126, "A  CHOOSE", 4);
    label(144, 140, "B  BACK", 7);
  } else
    board(game.seconds);
}
void tone(int pitch) {
  REG(0x68) = 0x7180;
  REG(0x6c) = 0x8000 | pitch;
}
void discovery_sound(void) {
  // A short noise-channel strike under a rising C major chime.
  REG(0x78) = 0x4100;
  REG(0x7c) = 0x8043;
  tone(1798);
}
void play(void) {
  REG(0) = 128;
  REG(0x204) = 0x4317;
  REG(0x84) = 128;
  REG(0x80) = 0xaa77;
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
      if (!game.wrong && oldflash > 18 && game.flash <= 18)
        tone(1849);
      if (!game.wrong && oldflash > 12 && game.flash <= 12)
        tone(1881);
      if (game.state == WIN && oldflash > 6 && game.flash <= 6)
        tone(1923);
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
              game.state == HELP || game.state == EDITOR) &&
             (repeat -= frames) <= 0) {
      press |= pad;
      repeat = game.state == PLAY ? 5 : 8;
    }
    input(press, keys);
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
