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
 */
#include "lstm.h"
#include "Support/Platform.h"
#include "Timer.h"
#include <iostream>

using namespace V3DLib;

/**
 * ## Good runs
 *
 * - 20261215 pi5:  4.804397s - initial
 *            pi5:  9.435546s - post
 */
int main(int argc, char **argv) {
  Timer r("lstm");
  r.start();
  int ret = lstm_main();
  r.stop();

  std::cout << "\n"  << Platform::pi_version() << ": " << r.dump() << std::endl;
  return ret;
}
