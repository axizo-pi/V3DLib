#include "Game.h"
#include <string>
#include <iostream>
#include <sstream>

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
  	if (block.hit_bottom(0, 1, *this)) {
			block.finalize(*this);
		}

    makeBlocks();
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
}

void Game::step() {
  remove_full_rows();
  spawnBlock();
	display();
}
