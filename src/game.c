#include "game.h"
#include "art.h"
#include "legacy_levels.h"

Game game;

// Each slot has the original byte-wide SRAM layout plus profile metadata.
enum {
  TIMES = 104,
  SEEN = 504,
  NAME,
  COLOR = NAME + NAME_LEN,
  FLOOR,
  STRIDE = 1024
};
static volatile uint8_t *save;
const char keyboard[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";

static volatile uint8_t *slot_data(int i) {
  return (volatile uint8_t *)(0x0e000000 + STRIDE * i);
}

static void write_profile(const Profile *p) {
  for (int i = 0; i < NAME_LEN; i++)
    save[NAME + i] = p->name[i];
  save[COLOR] = p->color;
}

static void default_name(Profile *p, int slot) {
  for (int i = 0; i < NAME_LEN - 1; i++)
    p->name[i] = "PLAYER "[i];
  p->name[NAME_LEN - 1] = '1' + slot;
  p->name[NAME_LEN] = 0;
}

static void migrate(int version) {
  // Keep the old records intact in scratch SRAM until the version byte
  // commits the permutation, so an interrupted migration can restart.
  volatile uint8_t *old = slot_data(SLOT_COUNT);
  // Earlier builds staged interrupted imports in what is now slot four.
  volatile uint8_t *scratch = slot_data(3);
  if (scratch[0] == 'P' && scratch[1] == 'L' && scratch[2] == version)
    old = scratch;
  if (old[0] != 'P' || old[1] != 'L' || old[2] != version) {
    for (int i = SEEN; i >= 0; i--)
      old[i] = save[i];
  }
  int floor = 0;
  while (floor < 90 && old[4 + floor] && old[4 + floor] <= 3)
    floor++;
  save[FLOOR] = floor / 10;
  save[3] = old[3] < 100 ? legacy_level[old[3]] : 0;
  for (int i = 0; i < 100; i++) {
    int j = legacy_level[i];
    save[4 + j] = old[4 + i];
    for (int b = 0; b < 4; b++)
      save[TIMES + 4 * j + b] = version == 1 ? 0 : old[TIMES + 4 * i + b];
  }
  save[SEEN] = version == 2 && old[SEEN] == 1;
  default_name(&game.edit, 0);
  game.edit.color = 0;
  write_profile(&game.edit);
  save[2] = 3;
  old[0] = 0;
}

int cleared(int group) {
  int total = 0;
  for (int i = 0; i < 10; i++)
    total += game.medal[group * 10 + i] != 0;
  return total;
}

static void update_unlocks(void) {
  game.unlocked = save[FLOOR] <= 9 ? save[FLOOR] : 0;
  while (game.unlocked < 9 && cleared(game.unlocked) == 10)
    game.unlocked++;
}

static void read_slot(int slot) {
  Profile *p = &game.profiles[slot];
  save = slot_data(slot);
  p->used = save[0] == 'P' && save[1] == 'L' && save[2] == 3;
  p->color = p->used && save[COLOR] < COLORS ? save[COLOR] : slot;
  p->total = p->group = 0;
  for (int i = 0; i <= NAME_LEN; i++)
    p->name[i] = 0;
  if (!p->used)
    return;
  for (int i = 0; i < NAME_LEN; i++) {
    char c = save[NAME + i];
    if (!(c >= 'A' && c <= 'Z') && !(c >= '0' && c <= '9') && c != ' ')
      break;
    p->name[i] = c;
  }
  if (!p->name[0])
    default_name(p, slot);
  for (int i = 0; i < 100; i++) {
    game.medal[i] = save[i + 4] <= 4 ? save[i + 4] : 0;
    p->total += game.medal[i] != 0;
    unsigned value = 0;
    for (int b = 0; b < 4; b++)
      value |= (unsigned)save[TIMES + 4 * i + b] << (8 * b);
    game.best[i] = value <= 599999 ? value : 0;
  }
  update_unlocks();
  p->group = game.unlocked;
  game.level = save[3] / 10 <= game.unlocked ? save[3] : game.unlocked * 10;
}

void init(void) {
  game.random = 1;
  game.state = SLOTS;
  game.slot = game.flash = 0;
  save = slot_data(0);
  if (save[0] == 'P' && save[1] == 'L' && (save[2] == 1 || save[2] == 2))
    migrate(save[2]);
  for (int i = 0; i < SLOT_COUNT; i++)
    read_slot(i);
}

static void choose_slot(int press) {
  if (press & (UP | DOWN))
    game.slot = (game.slot + (press & UP ? SLOT_COUNT - 1 : 1)) % SLOT_COUNT;
  if (!(press & (A | SELECT | START)))
    return;
  game.code = game.practice = 0;
  read_slot(game.slot);
  const Profile *p = &game.profiles[game.slot];
  if (p->used && !(press & SELECT))
    game.state = TITLE;
  else {
    game.state = EDITOR;
    game.letter = game.length = 0;
    for (int i = 0; i <= NAME_LEN; i++) {
      game.edit.name[i] = p->name[i];
      game.length += p->name[i] != 0;
    }
    game.edit.color = p->color;
  }
  tone(1798);
}

static void edit_profile(int press) {
  Profile *p = &game.edit;
  if (press & SELECT)
    game.state = SLOTS;
  else if (press & START) {
    if (!game.length)
      default_name(p, game.slot);
    if (!game.profiles[game.slot].used) {
      for (int i = 3; i <= FLOOR; i++)
        save[i] = 0;
    }
    write_profile(p);
    save[0] = 'P';
    save[1] = 'L';
    save[2] = 3;
    read_slot(game.slot);
    game.state = TITLE;
    tone(1798);
  } else if (press & (L | R))
    p->color = (p->color + (press & L ? COLORS - 1 : 1)) % COLORS;
  else if (press & (LEFT | RIGHT))
    game.letter =
        game.letter / 9 * 9 + (game.letter + (press & LEFT ? 8 : 1)) % 9;
  else if (press & (UP | DOWN))
    game.letter = (game.letter + (press & UP ? 27 : 9)) % 36;
  else if ((press & B) && game.length)
    p->name[--game.length] = 0;
  else if ((press & A) && game.length < NAME_LEN)
    p->name[game.length++] = keyboard[game.letter];
}

static void finish(void) {
  int level = game.level;
  int previous = game.unlocked;
  int medal = game.lives + (game.lives == 3 && !game.used_x && !game.used_question);
  game.award = medal;
  game.rivals = game.other_clear = 0;
  game.fastest = 0;
  for (int i = 0; i < SLOT_COUNT; i++) {
    if (i == game.slot || !game.profiles[i].used)
      continue;
    game.rivals++;
    volatile uint8_t *other = slot_data(i);
    if (other[4 + level] && other[4 + level] <= 4)
      game.other_clear = 1;
    unsigned time = 0;
    for (int b = 0; b < 4; b++)
      time |= (unsigned)other[TIMES + 4 * level + b] << (8 * b);
    if (time && time <= 599999 && (!game.fastest || time < game.fastest)) {
      game.fastest = time;
      game.leader = i;
    }
  }
  Profile *p = &game.profiles[game.slot];
  int first_clear = !game.medal[level];
  p->total += first_clear;
  game.finale = first_clear && p->total == 100;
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
  game.celebration = game.finale || game.unlocked > previous;
  if (!game.celebration && first_clear && cleared(level / 10) == 10)
    game.celebration = 2; // A group completed out of order.
  save[3] = game.unlocked > previous ? game.unlocked * 10 : level;
}

static void start(void) {
  game.p = &puzzles[game.level];
  game.state = PLAY;
  game.seconds = game.ticks = game.celebration = 0;
  game.lives = 3;
  game.used_x = game.used_question = 0;
  game.count = game.cursor = game.flash = 0;
  for (int i = 0; i < 81; i++)
    game.cells[i] = EMPTY;
  save[3] = game.level;
  tone(1798);
}
static void place(int pos) {
  const Puzzle *p = game.p;
  int n = p->n, r = pos / n, c = pos % n;
  if (game.cells[pos] == GEM || game.cells[pos] == HOLE)
    return;
  game.origin = pos;
  game.wrong = p->answer[r] != c;
  game.flash = game.wrong ? 16 : 24;
  if (game.wrong) {
    game.cells[pos] = HOLE;
    tone(890);
    if (!--game.lives)
      game.state = LOST;
    return;
  }
  game.cells[pos] = GEM;
  discovery_sound();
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
    if (game.practice || group <= game.unlocked)
      start();
    else
      tone(890);
  } else if (press)
    tone(1600);
}

void input(int press, int held) {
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
  if (game.state == SLOTS) {
    choose_slot(press);
    return;
  }
  if (game.state == EDITOR) {
    edit_profile(press);
    return;
  }
  if (game.state == TITLE) {
    static const int directions[] = {UP, UP, DOWN, DOWN, LEFT, RIGHT, LEFT, RIGHT};
    if (!press)
      return;
    if (game.code < 8) {
      int pad = press & (UP | DOWN | LEFT | RIGHT);
      if (pad == directions[game.code])
        game.code++;
      else
        game.code = pad == UP ? (game.code == 2 ? 2 : 1) : 0;
    }
    // Reserve both buttons once armed, including a B pressed with the last
    // Right. A premature A or a second B must never trigger title navigation.
    if (game.code >= 8) {
      if (press & SELECT) {
        game.code = 0;
        return;
      }
      if (game.code == 10 && (press & START)) {
        game.code = 0;
        game.practice = 1;
        game.state = LEVELS;
        game.flash = 90;
        tone(1798);
        return;
      }
      if (game.code == 8 && (press & B))
        game.code = 9;
      if (game.code == 9 && (press & A))
        game.code = 10;
      return;
    }
    if (press & (A | B | START | SELECT))
      game.code = 0;
    if (press & B) {
      read_slot(game.slot);
      game.state = SLOTS;
    } else if (press & (A | START | SELECT)) {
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
      if (!game.finale && game.celebration == 1)
        game.level = game.unlocked * 10;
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
  if (press & (START | SELECT)) {
    game.menu = 0;
    game.state = game.state == PLAY ? HELP : PLAY;
    return;
  }
  if (game.state == HELP) {
    if (press & B) {
      game.state = PLAY;
    } else if (press & UP) {
      game.menu = (game.menu + 3) % 4;
    } else if (press & DOWN) {
      game.menu = (game.menu + 1) % 4;
    } else if (press & A) {
      if (game.menu == 3) {
        game.lesson = 0;
        game.after_lesson = HELP;
        game.state = TUTORIAL;
      } else if (game.menu == 0)
        game.state = PLAY;
      else if (game.menu == 1)
        start();
      else if (game.menu == 2)
        game.state = LEVELS;
    }
    return;
  }
  int previous = game.cursor;
  if (press & (UP | DOWN | LEFT | RIGHT)) {
    int x = game.cursor % n + !!(press & RIGHT) - !!(press & LEFT);
    int y = game.cursor / n + !!(press & DOWN) - !!(press & UP);
    if (x >= 0 && x < n && y >= 0 && y < n)
      game.cursor = y * n + x;
  }
  uint8_t *cell = &game.cells[game.cursor];
  if (press & A)
    place(game.cursor);
  else if (press & L) {
    for (int i = 0; i < n * n; i++)
      if (game.cells[i] == MAYBE)
        game.cells[i] = EMPTY;
  } else if (*cell != GEM && *cell != HOLE) {
    if (press & R) {
      *cell = *cell == MAYBE ? EMPTY : MAYBE;
      game.used_question |= *cell == MAYBE;
      tone(1720);
    } else if ((held & B) && previous != game.cursor) {
      if (*cell == EMPTY) {
        *cell = MARK;
        game.used_x = 1;
        tone(1530);
      }
    } else if (press & B) {
      *cell = *cell == MARK ? EMPTY : MARK;
      game.used_x |= *cell == MARK;
      tone(1530);
    }
  }
}
