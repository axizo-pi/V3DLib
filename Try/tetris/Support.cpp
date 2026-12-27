#include "Support.h"
#include <iostream>
#include <sstream>

using namespace std;

namespace {

const string CLS          = {ESC, '[', '3', 'j' };
const string MOVE_TOPLEFT = {ESC, '[', '1', ';', '1', 'H' };

}  // anon namespace


const string SHOW_CURSOR  = {ESC, '[', '?', '2', '5', 'h' };
const string HIDE_CURSOR  = {ESC, '[', '?', '2', '5', 'l' };
const string ARROW_LEFT   = {27, 91, 68};
const string ARROW_RIGHT  = {27, 91, 67};
const string ARROW_UP     = {27, 91, 65};
const string ARROW_DOWN   = {27, 91, 66};


void topleft() {
  cout << MOVE_TOPLEFT << flush;
}

std::string move_to_str(int x, int y) {
  std::ostringstream s;
  s << ESC << '[' << (y + 1) << ';' << (x + 1) << 'H';
  return s.str();
}


void move_to(int x, int y) {
  cout << move_to_str(x, y);
}
