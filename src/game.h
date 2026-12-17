#pragma once
#include <stdint.h>
typedef struct {
  uint8_t n, step, region[81], answer[9];
} Puzzle;
enum { TITLE, LEVELS, PLAY, HELP, WIN, LOST, UNLOCK, TUTORIAL, SLOTS, EDITOR };
enum { EMPTY, MARK, GEM, MAYBE, HOLE };
enum {
  A = 1,
  B = 2,
  SELECT = 4,
  START = 8,
  RIGHT = 16,
  LEFT = 32,
  UP = 64,
  DOWN = 128,
  R = 256,
  L = 512
};
enum { NAME_LEN = 8, COLORS = 6, SLOT_COUNT = 4 };
typedef struct {
  char name[NAME_LEN + 1];
  int used, color, group, total;
} Profile;
extern const char keyboard[];
typedef struct {
  Profile profiles[SLOT_COUNT], edit;
  int slot, letter, length;
  int menu, state, level, lives, used_x, used_question, count, cursor, flash, origin, wrong;
  int lesson, after_lesson;
  int seconds, ticks, record, finale, unlocked, celebration;
  int code, practice, award, leader, rivals, other_clear;
  unsigned fastest, random;
  unsigned best[100];
  uint8_t cells[81], medal[100];
  const Puzzle *p;
} Game;
extern Game game;
int cleared(int group);
void init(void);
void input(int press, int held);
void tone(int pitch);
void discovery_sound(void);
