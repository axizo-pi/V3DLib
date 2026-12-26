#ifndef _TETRIS_GAME_H
#define _TETRIS_GAME_H
#include "Block.h"
#include "Support.h"

extern bool gameover;

struct Game : public State {
  Block block;

  void init();
  void step();

private:	
  int m_full_rows = 0;

	int next_full_row();
  void remove_full_rows();
  void spawnBlock();
  void makeBlocks();
  int score() const;
  int full_rows() const { return m_full_rows; }
  void display_field() const;
  void display();
};


#endif //  _TETRIS_GAME_H
