#ifndef _TETRIS_GAME_H
#define _TETRIS_GAME_H
#include "Block.h"
#include "Support.h"

extern bool gameover;

struct Game : public State {

  void init();
  void step();
  void block_draw() { block.draw(x, y); }
  void action(Action in_action);

private:	
  Block block;
  int m_full_rows = 0;

	int next_full_row();
  void remove_full_rows();
  void spawnBlock();
  void makeBlocks();
  int score() const;
  int full_rows() const { return m_full_rows; }
  void display_field() const;
  void display();

	bool move(int rel_x, int rel_y) { return block.move(rel_x, rel_y, *this); }
	void rotate() { block.rotate(*this); }
};


#endif //  _TETRIS_GAME_H
