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
 *   20261218 pi5: 100.497194s - :`(, in all fairness, the timers influence the profiling
 */
#include "lstm.h"
#include "Support/Platform.h"
#include "Timer.h"
#include <iostream>

using namespace V3DLib;

int main(int argc, char **argv) {
	Platform::use_main_memory(true);

  Timer r("lstm");
  r.start();
  int ret = lstm_main();
  r.stop();

	std::cout << timers.dump() << std::endl;

  std::cout << "\n"  << Platform::pi_version() << ": " << r.dump() << std::endl;
  return ret;
}
