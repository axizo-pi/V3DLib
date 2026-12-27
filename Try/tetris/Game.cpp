#include "Game.h"
#include <string>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <cassert>

using namespace std;

bool gameover = false;


int Game::next_full_row() {
  for (int i = 0; i < HEIGHT; i++) {
    bool is_full = true;

    for (int j = 0; j < WIDTH; j++) {
      if (field[i][j] == 0) {
        is_full = false; 
        break;
      }
    }

    if (is_full) {
      m_full_rows++;
      return i;
    }
  }

  return -1;
}


void Game::remove_full_rows() {
  int rows;
  while ((rows = next_full_row()) != -1) {
    cout << "remove_full_rows " << rows << endl;

    for (int i = rows; i > 0; i--) {
      for (int j = 0; j < WIDTH; j++) {
        field[i][j] = field[i - 1][j];
      }
    }

    for (int j = 0; j < WIDTH; j++) {
      field[0][j] = 0;
    }
  }
}


/**
 * Lower is better. 0 is perfect, which is an empty screen.
 * The higher a block, the worse the score.
 */
int Game::score() const {
  int ret;

  for (int i = HEIGHT - 1; i >= 0; i--) {
    int row_score = 0;

    for (int j = 0; j < WIDTH; j++) {
      if (field[i][j] != 0) {
        row_score += (HEIGHT - i);
      }
    }

    // Stop if an empty line encountered.
    // This is to skip count of the falling block.
    // Not perfect, will fail if the block is low.
    if (row_score == 0) {
      break;
    }

    ret += row_score;
  }

  return ret;
}


void Game::display_field() const {
  std::ostringstream s;

  for (int i = 0; i < HEIGHT; i++) {
    s << "|";
    for (int j = 0; j < WIDTH; j++) {
      s << ((field[i][j] == 0)?" ":"#");
    }
    s << "| " << i << "\n";
  }

  s << "+";
  for (int j = 0; j < WIDTH; j++) {
    s << "-";
  }
  s << "+\n";

  cout << s.str() << endl; //flush;
}


void Game::rotate(int count) {
	assert(0 <= count && count < 4);
	for (int c = 0; c < count; c++) {
	  block.rotate(*this);
	}
}


void Game::fix_block() {
  if (block.hit_bottom(0, 1, *this)) {
    block.finalize(*this);
  }
}


void Game::makeBlocks() {
  y = 0;
  x = 4;

  block.fill();

  for (int i = 0; i < block.DIM; i++) {
    for (int j = 0; j < block.DIM; j++) {
      if (field[i][j + 4] != 0) {
        gameover = true;
        return;
      }
    }
  }
}


void Game::spawnBlock() {
  if (!block.move(0, 1, *this)) {
		fix_block();
    makeBlocks();
		best();
  }
}


void Game::display() {
  topleft();
  display_field();

  std::ostringstream s;

  s << "Score    : " << score()   << "   \n"  // Extra spaces to delete previous large score
    << "Full rows: " << full_rows() << "\n"
    << "                                     ^               |\n"
    << "left: A, <-  right: D, -> rotate: S, |  drop: space, v  q: quit\n";

  cout << s.str() << endl; //flush;

  block.draw(x, y);
  move_to(1, 25);
}


void Game::init() {
  field.clear();
  makeBlocks();
  display();
	best();
}


void Game::step() {
  remove_full_rows();
  spawnBlock();
  display();
}


void Game::action(Action in_action) {
  assert(in_action != NONE);

  switch(in_action) {
   case UNKNOWN: /* Ignore */        return;
   case QUIT:    gameover = true;    return;
   case LEFT:    move(-1, 0);        break;
   case RIGHT:   move( 1, 0);        break;
   case ROTATE:  rotate();           break;
   case DROP:    drop();             break;
   default:      assert(false);
  }

  block_draw();
  move_to(1, 25);
}


void Game::best() {
	cout << "best"  << endl;
  std::vector<Game> list;

	//
	// Create all possible outcomes
	//
  for (int hor = -4; hor < 4; ++hor ) {
    for (int rot = 0; rot < 4; ++rot ) {
		  Game tmp(*this);
			tmp.rotate(rot);
		  tmp.move(hor, 0);
		  tmp.drop();
		  tmp.fix_block();
	    list.push_back(tmp);
		}
	}

	//
	// Display scores of all outcomes
	//
	cout << "list size: " << list.size() << endl;
  std::ostringstream buf;

	int half = (int) list.size()/2;

  for (int i = 0; i < half; ++i) {
		auto const &g  = list[i];
		auto const &g2 = list[i + half];

		buf << setw(2) << i << ": " << setw(4) << g.score();
		buf << "      ";
		buf << setw(2) << (i + half) << ": " << setw(4) << g2.score() << "\n";
	}

	cout << "Scores:\n" << buf.str() << endl;

	//
	// Determine best outcome
	//
	int best_index = -1;
	int best_score = -1;

  for (int i = 0; i < (int) list.size(); ++i) {
		int score = list[i].score();  // ??? Wierd values returned

		if (best_index == -1 || best_score > score) {
			best_index = i;
			best_score = score;
	    cout << "Best: " << best_index << ": " << score << endl;
		}
	}

	cout << "Best: " << best_index << ": " << best_score << endl;
}
