#include "Block.h"
#include <random>
#include <sstream>
#include <iostream>

using namespace std;

namespace {

struct Random {
  Random(int min, int max) : mUniformDistribution(min, max) {}

  int operator()() {
    return mUniformDistribution(mEngine);
  }

  std::default_random_engine mEngine{ std::random_device()() };
  std::uniform_int_distribution<int> mUniformDistribution;
};

Random getRandom{ 0, 6 };


std::vector<std::vector<std::vector<int>>> block_list = {
    { 
        { 0, 1, 0, 0 },
        { 0, 1, 0, 0 },
        { 0, 1, 0, 0 },
        { 0, 1, 0, 0 } 
    }, { 
        { 0, 0, 0, 0 },
        { 0, 1, 1, 0 },
        { 0, 1, 0, 0 },
        { 0, 1, 0, 0 } 
    }, { 
        { 0, 0, 1, 0 },
        { 0, 1, 1, 0 },
        { 0, 1, 0, 0 },
        { 0, 0, 0, 0 } 
    }, { 
        { 0, 1, 0, 0 },
        { 0, 1, 1, 0 },
        { 0, 0, 1, 0 },
        { 0, 0, 0, 0 } 
    }, { 
        { 0, 0, 0, 0 },
        { 0, 1, 0, 0 },
        { 1, 1, 1, 0 },
        { 0, 0, 0, 0 } 
    }, { 
        { 0, 0, 0, 0 },
        { 0, 1, 1, 0 },
        { 0, 1, 1, 0 },
        { 0, 0, 0, 0 } 
    }, { 
        { 0, 0, 0, 0 },
        { 0, 1, 1, 0 },
        { 0, 0, 1, 0 },
        { 0, 0, 1, 0 } 
    } 
};

const string CURSOR_RIGHT = {ESC, '[', '1', 'C' };

}  // anon namespace


void Block::fill() {
  int blockType = getRandom();

  for (size_t i = 0; i < DIM; i++) {
    for (size_t j = 0; j < DIM; j++) {
      arr[i][j] = block_list[blockType][i][j];
    }
  }
}


bool Block::hit_bottom(int rel_x, int rel_y, State const &s) const {
	int x2 = s.x + rel_x;
	int y2 = s.y + rel_y;

  for (int i = 0; i < DIM; i++) {
    for (int j = 0; j < DIM; j++) {

      if (arr[i][j] != 0) {
			  if ( 0 > (y2 + i) || (y2 + i) >= HEIGHT) {
					cout << "hit bottom" << endl;
					return true;
				}

				if (s.field[y2 + i][x2 + j]) return true;
      }
    }
  }
  return false;
}


bool Block::collides(int rel_x, int rel_y, State const &s) const {
  if (hit_bottom(rel_x, rel_y, s)) return true;

	int x2 = s.x + rel_x;
	int y2 = s.y + rel_y;

  for (int i = 0; i < DIM; i++) {
    for (int j = 0; j < DIM; j++) {

      if (arr[i][j] != 0) {
			  if ( 0 > (x2 + j) || (x2 + j) >= WIDTH) {
					cout << "collides width" << endl;
					return true;
				}
			 	if (s.field[y2 + i][x2 + j] != 0) {
					cout << "collides cell" << endl;
					return true;
				}
      }
    }
  }

	return false;
}


bool Block::move(int rel_x, int rel_y, State &s) {
  if (collides(rel_x, rel_y, s)) return false;

  //Update coordinates
  s.x += rel_x;
  s.y += rel_y;

	return true;
}


bool Block::rotate(State const &s) {
	Buffer tmp(4,4);

	//Save temporary block
	tmp = arr;

	// Rotate
  for (int i = 0; i < 4; i++) {
    for (int j = 0; j < 4; j++) {
      arr[i][j] = tmp[j][3 - i];
    }
  }

  if (collides(0, 0, s)) {
	  // Stop if it overlaps
	  arr = tmp;
    return true;
  }

  return false;
}


void Block::finalize(State &s) {
	cout << "finalizing" << endl;

  for (int i = 0; i < DIM; i++) {
    for (int j = 0; j < DIM; j++) {
			if (arr[i][j] != 0) {
        s.field[s.y + i][s.x + j] = 1;
			}
    }
  }
}


void Block::draw(int x, int y) const {
	std::ostringstream s;

  for (int i = 0; i < 4; i++) {
    s << move_to_str(x + 1, y + i);
    for (int j = 0; j < 4; j++) {
      if (arr[i][j]) {
        s << '#';
			} else {
				s << CURSOR_RIGHT;
			}
    }
  }

	cout << s.str() << flush;
}


std::string move_to_str(int x, int y) {
	std::ostringstream s;
  s << ESC << '[' << (y + 1) << ';' << (x + 1) << 'H';
	return s.str();
}
