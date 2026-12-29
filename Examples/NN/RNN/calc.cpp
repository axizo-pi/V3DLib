#include "calc.h"
#include "random.h"
#include <iostream>
#include <iomanip>

namespace {

/**
 * Input values are 8-bit 2's complement.
 * Output value is 16-bit 2's complement.
 */
struct Sum {
	int a;
	int b;

	int result() const { return a + b; }
	Bits a_bits() const { return int_to_bits(a, 8); }
	Bits b_bits() const { return int_to_bits(b, 8); }
	Bits result_bits() const { return int_to_bits(a + b, 16); }
};

std::vector<Sum> list;
Sequences _inputs;
Sequences _expected;

void init() {
	static bool inited = false;
	if (inited) return;
	inited = true;

	Sum s;
	for (int i = 0; i < 10; ++i) {
	  s.a = -128 + rrand() % 256;
	  s.b = -128 + rrand() % 256;
	  list.push_back(s);
	}

	for (int i = 0; i < (int) list.size(); ++i) {
		auto const &s = list[i];
		std::cout << std::setw(4) << s.a 
			        << " + " << std::setw(4) << s.b
			        << " = " << std::setw(4) << s.result() << "  "
							<< dump(s.a_bits() + s.b_bits()) << ", " << dump(s.result_bits())
							<< std::endl;
	}

	for (int i = 0; i < (int) list.size(); ++i) {
		auto const &s = list[i];
		_inputs.add(s.a_bits() + s.b_bits());
		_expected.add(s.result_bits());
	}

}

}  // anon namespace


namespace calc  {

Sequences inputs() {
	init();
	return _inputs;
}


Sequences expected() {
	init();
	return _expected;
}

}  // namespace calc
