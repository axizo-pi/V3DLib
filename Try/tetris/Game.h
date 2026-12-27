#ifndef _TETRIS_GAME_H
#define _TETRIS_GAME_H
#include "Block.h"
#include "Support.h"

extern bool gameover;

struct Game : public State {
	Game() = default;
	//Game(Game const &rhs);

  void init();
  void step();
  void action(Action in_action);
  void best();

	std::string block_dump() const { return block.arr.dump(); }  // Debug

private:  
  Block block;
  int   m_full_rows = 0;

  int next_full_row();
  void remove_full_rows();
  void spawnBlock();
  void makeBlocks();
  int score() const;
  int full_rows() const { return m_full_rows; }
  void display_field() const;
  void display();

  void block_draw() { block.draw(x, y); }
  bool move(int rel_x, int rel_y) { return block.move(rel_x, rel_y, *this); }
  void rotate(int count = 1);
  void drop() { while (move(0, 1)); }
	void fix_block();
};


#endif //  _TETRIS_GAME_H
