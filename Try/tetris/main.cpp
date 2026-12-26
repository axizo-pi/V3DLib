// Source - https://codereview.stackexchange.com/q/74293
// Posted by MORTAL, modified by community. See post 'Timeline' for change history
// Retrieved 2026-12-19, License - CC BY-SA 3.0
//
// Source linux_conio: https://github.com/Flawww/linux_conio/tree/main
//
#include "linux_conio.h"
#include "Game.h"
#include <iostream>
#include <sstream>
#include <cassert>
#include <chrono>
#include <thread>

using namespace std;

void clear() {
	//cout << CLS << flush;
	system("clear");        // This clears the entire screen
}

Game g;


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


int main() {
	// Init
	enable_conio_mode();
	clear();
	cout << HIDE_CURSOR;
	g.init();

	// Game Loop
  while (!gameover) { 
		input();
		g.step();
	  std::this_thread::sleep_for(std::chrono::milliseconds(800));
  }

	// Cleanup
	disable_conio_mode();
	cout << SHOW_CURSOR;
  return 0;
}
