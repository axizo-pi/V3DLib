#ifndef _TETRIS_BLOCK_H
#define _TETRIS_BLOCK_H
#include "Buffer.h"

const int WIDTH  = 10;
const int HEIGHT = 19;

const char ESC = 27;

struct State {
  State(): field(HEIGHT, WIDTH) {}

  Buffer field;
  int y = 0; 
  int x = 4;
};


struct Block {
  const int DIM = 4;

  Buffer arr;

  Block() : arr(DIM, DIM) {}

  void fill();
  bool hit_bottom(int rel_x, int rel_y, State const &s) const;
  bool collides(int rel_x, int rel_y, State const &s) const;
  bool move(int rel_x, int rel_y, State &s);
  bool rotate(State const &s);
  void finalize(State &s);
  void draw(int x, int y) const;

};

std::string move_to_str(int x, int y);

#endif // _TETRIS_BLOCK_H
