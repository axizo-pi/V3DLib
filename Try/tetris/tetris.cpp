// Source - https://codereview.stackexchange.com/q/74293
// Posted by MORTAL, modified by community. See post 'Timeline' for change history
// Retrieved 2026-12-19, License - CC BY-SA 3.0
//
// Source linux_conio: https://github.com/Flawww/linux_conio/tree/main
//
#include "linux_conio.h"
#include "Block.h"
#include <iomanip>
#include <iostream>
#include <chrono>
#include <thread>
#include <cassert>

using namespace std;

const string CLS          = {ESC, '[', '3', 'j' };
const string MOVE_TOPLEFT = {ESC, '[', '1', ';', '1', 'H' };
const string SHOW_CURSOR  = {ESC, '[', '?', '2', '5', 'h' };
const string HIDE_CURSOR  = {ESC, '[', '?', '2', '5', 'l' };
const string ARROW_LEFT   = {27, 91, 68};
const string ARROW_RIGHT  = {27, 91, 67};
const string ARROW_UP     = {27, 91, 65};
const string ARROW_DOWN   = {27, 91, 66};

enum Action {
	NONE,
	QUIT,
	LEFT,
	RIGHT,
	ROTATE,
	DROP,
	UNKNOWN
};


void clear() {
	//cout << CLS << flush;
	system("clear");        // This clears the entire screen
}


void topleft() {
	cout << MOVE_TOPLEFT << flush;
}


void move_to(int x, int y) {
	cout << move_to_str(x, y);
}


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
} g;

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
  while ((rows = g.next_full_row()) != -1) {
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


Action key_to_action(std::string &in) {
	if (in.empty()) return NONE;
	Action ret = UNKNOWN;
	int width = -1;

	auto disp_unknown = [] (std::string const &in) {
		if (in.empty()) return;

		std::ostringstream s;

		for (int i = 0; i < (int) in.size(); i++) {
			if (i > 0) s << ", ";
			int c = in[i];
			s << c;
		}

    std::cout << "Unknown(" << in.size() <<"): {" << s.str() << "}" << std::endl;
	};

	if (in == "q")                { ret = QUIT;   width = 1;
	} else if (in == "a")         { ret = LEFT;   width = 1;
	} else if (in == ARROW_LEFT)  { ret = LEFT;   width = 3;
	} else if (in == "d")         { ret = RIGHT;  width = 1;
	} else if (in == ARROW_RIGHT) { ret = RIGHT;  width = 3;
	} else if (in == "s")         { ret = ROTATE; width = 1;
	} else if (in == ARROW_UP)    { ret = ROTATE; width = 3;
	} else if (in == " ")         { ret = DROP;   width = 1;
	} else if (in == ARROW_DOWN)  { ret = DROP;   width = 3;
  }

  if (width != -1) {
		assert(ret != UNKNOWN);
		in = in.substr(width);
	} else {
		if (in[0] == ESC) {
		  // Skip unknown ANSI sequences
			//cout << "ANSI" << endl;

			// Find next ESC
			int pos = -1;
			for (int i = 1; i < (int) in.size(); ++i) {
				if (in[i] == ESC) {
					pos = i;
					break;
				}
			}

			if (pos != -1) {
				//cout << "next ESC at: " << pos << endl;
		    in = in.substr(pos);
			}
		} else {
			// Skip Unknown character
	    in = in.substr(1);
		  disp_unknown(in);
		}
	}

	return ret;
}


void userInput(Action action) {
	switch(action) {
	 case LEFT:   g.block.move(-1, 0, g);  break;
	 case RIGHT:  g.block.move( 1, 0, g);  break;
	 case ROTATE: g.block.rotate(g); break;
	 case DROP: {
     while (g.block.move(0, 1, g));
   }
	 break;
   default: assert(false);
  }
}


void input() {
	std::string in;

	while (_kbhit() || !in.empty()) {
		if (_kbhit()) {
      char key = _getch();
      in.push_back(key);
		}

    Action action = key_to_action(in);

		assert(action != NONE);
		if (action == QUIT) {
			gameover = true;
			break;
		}

		if (action != UNKNOWN) {
			userInput(action);
			g.block.draw(g.x, g.y);
	    move_to(1, 25);
		}
	}
}


void gameLoop() {
  while (!gameover) { 
		input();

		g.step();


	  std::this_thread::sleep_for(std::chrono::milliseconds(800));
  }
}


int main() {
	// Init
	enable_conio_mode();
	clear();
	cout << HIDE_CURSOR;
	g.init();

  gameLoop();

	// Cleanup
	disable_conio_mode();
	cout << SHOW_CURSOR;
  return 0;
}
