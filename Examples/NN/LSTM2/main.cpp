/**
 * /file
 *
 * # Redo of LSTM
 *
 * Evolutionary rewrite of `lstmcpp` to `QPU`.
 *
 * Previous version has become convoluted and barely converges.
 *
 * The goals here are
 * - Make small evolutionary steps
 * - Test convergence often, after every step
 *
 * ## Good runs
 *
 * Only runs with decent outputs registered here.
 * I honestly don't care that the timing is increasing; it is more important
 * that the output is convergent. This is the thing that I squandered in the
 * previous LSTM. Eventually, the QPU calc will squah the vector calc (I sincerely hope).
 *
 * - 20261215 pi5:   4.804397s - initial, pure vector
 *            pi5:   9.435546s
 *   20261216 pi5:  11.163556s
 *            pi5:  10.197845s - embedded vector, final
 *            pi5:  12.462951s - started with QPU buffers
 *   20261217 pi5:  41.681583s - ugh!
 *   20261218 pi5: 100.497194s - :`( (in all fairness, the timers influence the profiling)
 *   20261219 pi5: 138.454957s - started qpu conversion
 *            pi5: 143.555408s - interim, includes result tests
 *   20261225 pi5: 129.515110s - first single usage of forward_gate_update() combined kernel
 *   20261226 pi5: 121.303858  - forward_gate_update() combined kernel working, fully used
 */
#include "lstm.h"
#include "qmatrix.h"
#include "Support/Platform.h"
#include "Timer.h"
#include "Log.h"
#include <iostream>

using namespace V3DLib;

void tests() {
	Log::warn << "Running tests";

	//
	// Test to check erratic behavioud of qvec+qvec.
	//
	// Issue: First 16 values of return vector were not filled in.
	//        Touching qmatrix.cpp made it work again.
	//
	// Works perfectly after reset of pi5-2.
	// The only explanation I have is that this was a hardware issue.
	//
	// Hypothesis:
	//
	// If an error occurs _during_ QPU execution, the hardware is in a funky state.
	// E.g. strong assumption is that doind CTRL-C during QPU execution triggers this.
	//
	bool passed = true;
	int count = 0;

	for (int i = 0; i < 7; ++i) {
	  for (int j = 0; j < 9; ++j) {
			float a = 2* (float) i + 1;
			float b = 2* (float) j + 1;

	    qvec v1(32, b);
	    qvec v2(32, a);
	    qvec ret = v1 + v2;

			if (ret[0] == a + b) {
				count++;
			} else {
				passed = false;

				Log::cerr << "test fail "
					        << "(i,j): (" << i << ", " << j << "), "
					        << "(a,b): (" << a << ", " << b << ")\n"
	                //<< "v1: " << v1.dump() << "\n"
	                //<< "v2: " << v2.dump() << "\n"
	                << "ret: " << ret.dump();
			}
		}
	}

	Log::warn << "test " << (passed?"passed":"failed") << ", " << count << " steps.";
}


int main(int argc, char **argv) {
	//Platform::use_main_memory(true);
	int ret = 0;

	//tests();

  Timer r("lstm");
  r.start();
  ret = lstm_main();

  r.stop();
  std::cout << "\n"  << Platform::pi_version() << ": " << r.dump() << "\n" << std::endl;

	std::cout << timers.dump() << std::endl;
  return ret;
}
