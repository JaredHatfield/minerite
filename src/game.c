#include "game.h"
#include "art.h"

Game game;
static volatile uint8_t *const save = (volatile uint8_t *)0x0e000000;

// SRAM is byte-wide. Keep the first 104 bytes compatible with v1 saves.
enum { TIMES = 104, SEEN = TIMES + 400, SAVE_END = SEEN + 1 };
int cleared(int group) {
  int total = 0;
  for (int i = 0; i < 10; i++)
    total += game.medal[group * 10 + i] != 0;
  return total;
}

static void update_unlocks(void) {
  game.unlocked = 0;
  while (game.unlocked < 9 && cleared(game.unlocked) == 10)
    game.unlocked++;
}
void init(void) {
  game.state = TITLE;
  game.flash = 0;
  int version = save[0] == 'P' && save[1] == 'L' ? save[2] : 0;
  if (version != 2) {
    for (int i = version == 1 ? TIMES : 3; i < SAVE_END; i++)
      save[i] = 0;
    save[0] = 'P';
    save[1] = 'L';
    save[2] = 2;
  }
  for (int i = 0; i < 100; i++) {
    game.medal[i] = save[i + 4] <= 3 ? save[i + 4] : 0;
    unsigned value = 0;
    for (int b = 0; b < 4; b++)
      value |= (unsigned)save[TIMES + 4 * i + b] << (8 * b);
    game.best[i] = value <= 599999 ? value : 0;
  }
  update_unlocks();
  game.level = save[3] / 10 <= game.unlocked ? save[3] : game.unlocked * 10;
}
static void finish(void) {
  int level = game.level;
  int group = level / 10;
  int medal = game.lives == 3 && game.hint ? 3 : game.lives >= 2 ? 2 : 1;
  game.celebration = !game.medal[level] && cleared(group) == 9;
  if (game.medal[level] < medal)
    save[level + 4] = game.medal[level] = medal;
  unsigned elapsed = game.seconds * 100 + game.ticks * 100 / 16384;
  if (!elapsed)
    elapsed = 1;
  game.record = !game.best[level] || elapsed < game.best[level];
  if (game.record) {
    game.best[level] = elapsed;
    for (int b = 0; b < 4; b++)
      save[TIMES + 4 * level + b] = elapsed >> (8 * b);
  }
  update_unlocks();
  game.state = WIN;
  save[3] = game.celebration && group < 9 ? (group + 1) * 10 : level;
}

static void start(void) {
  game.p = &puzzles[game.level];
  game.state = PLAY;
  game.seconds = game.ticks = game.celebration = 0;
  game.lives = 3;
  game.hint = 1;
  game.count = game.cursor = game.flash = 0;
  for (int i = 0; i < 81; i++)
    game.cells[i] = EMPTY;
  save[3] = game.level;
  tone(1798);
}
static void place(int pos) {
  const Puzzle *p = game.p;
  int n = p->n, r = pos / n, c = pos % n;
  if (game.cells[pos] == GEM)
    return;
  game.origin = pos;
  game.wrong = p->answer[r] != c;
  game.flash = game.wrong ? 16 : 24;
  if (game.wrong) {
    game.cells[pos] = MARK;
    tone(890);
    if (!--game.lives)
      game.state = LOST;
    return;
  }
  game.cells[pos] = GEM;
  tone(1810);
  if (++game.count == n)
    finish();
}

static void select_level(int press) {
  int group = game.level / 10, pos = game.level % 10;
  if (press & B) {
    game.state = TITLE;
    return;
  }
  if (press & (L | R)) {
    group = (group + ((press & R) ? 1 : 9)) % 10;
  } else if (press & (UP | DOWN))
    pos = (pos + 5) % 10;
  else if (press & (LEFT | RIGHT))
    pos = pos / 5 * 5 + (pos + ((press & RIGHT) ? 1 : 4)) % 5;
  game.level = group * 10 + pos;
  if (press & (A | START)) {
    if (group <= game.unlocked)
      start();
    else
      tone(890);
  } else if (press)
    tone(1600);
}

void input(int press) {
  if (game.state == TUTORIAL) {
    if ((press & B) && !game.lesson) {
      game.state = game.after_lesson == LEVELS ? TITLE : game.after_lesson;
    } else if ((press & START) || ((press & (A | RIGHT)) && game.lesson == 3)) {
      save[SEEN] = 1;
      game.state = game.after_lesson;
    } else if (press & (A | RIGHT))
      game.lesson++;
    else if ((press & (B | LEFT)) && game.lesson)
      game.lesson--;
    return;
  }
  if (game.state == TITLE) {
    if (press & (A | START | SELECT)) {
      game.lesson = 0;
      game.after_lesson = (press & SELECT) ? TITLE : LEVELS;
      game.state = (press & SELECT) || save[SEEN] != 1 ? TUTORIAL : LEVELS;
      tone(1798);
    }
    return;
  }
  if (game.state == LEVELS) {
    select_level(press);
    return;
  }
  if (game.state == UNLOCK) {
    if (press & (A | B | START))
      game.state = LEVELS;
    return;
  }
  if (game.state == WIN || game.state == LOST) {
    if (!(press & (A | B | START)))
      return;
    if (press & B) {
      game.state = LEVELS;
    } else if (game.celebration) {
      game.state = UNLOCK;
      game.flash = 0;
      game.celebration = 0;
      game.finale = game.level >= 90;
      if (!game.finale)
        game.level = (game.level / 10 + 1) * 10;
      tone(1810);
    } else if (game.state == LOST)
      start();
    else {
      int base = game.level / 10 * 10;
      for (int i = 1; i <= 10; i++) {
        int next = base + (game.level + i) % 10;
        if (!game.medal[next]) {
          game.level = next;
          start();
          return;
        }
      }
      game.state = LEVELS;
    }
    return;
  }
  int n = game.p->n;
  if (press & (START | SELECT | L | R)) {
    game.menu = 0;
    game.state = game.state == PLAY ? HELP : PLAY;
    return;
  }
  if (game.state == HELP) {
    if (press & B) {
      game.state = PLAY;
    } else if (press & UP) {
      game.menu = (game.menu + 4) % 5;
    } else if (press & DOWN) {
      game.menu = (game.menu + 1) % 5;
    } else if (press & A) {
      if (game.menu == 4) {
        game.lesson = 0;
        game.after_lesson = HELP;
        game.state = TUTORIAL;
      } else if (game.menu == 0)
        game.state = PLAY;
      else if (game.menu == 2)
        start();
      else if (game.menu == 3)
        game.state = LEVELS;
      else if (game.hint) {
        game.state = PLAY;
        for (int r = 0; r < n; r++) {
          int pos = r * n + game.p->answer[r];
          if (game.cells[pos] != GEM) {
            game.hint = 0;
            game.cursor = pos;
            place(pos);
            break;
          }
        }
      }
    }
    return;
  }
  if (press & (UP | DOWN | LEFT | RIGHT)) {
    int x = game.cursor % n + !!(press & RIGHT) - !!(press & LEFT);
    int y = game.cursor / n + !!(press & DOWN) - !!(press & UP);
    if (x >= 0 && x < n && y >= 0 && y < n)
      game.cursor = y * n + x;
  }
  if (press & A)
    place(game.cursor);
  else if ((press & B) && game.cells[game.cursor] <= MARK) {
    game.cells[game.cursor] ^= 1;
    tone(1530);
  }
}
