#ifndef _TETRIS_SUPPORT_H
#define _TETRIS_SUPPORT_H
#include <string>

const char ESC = 27;

extern const std::string SHOW_CURSOR;
extern const std::string HIDE_CURSOR;
extern const std::string ARROW_LEFT;
extern const std::string ARROW_RIGHT;
extern const std::string ARROW_UP;
extern const std::string ARROW_DOWN;

enum Action {
  NONE,
  QUIT,
  LEFT,
  RIGHT,
  ROTATE,
  DROP,
  UNKNOWN
};

void topleft();
std::string move_to_str(int x, int y);
void move_to(int x, int y);

#endif // _TETRIS_SUPPORT_H
