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

int main(int argc, char **argv) {
  return lstm_main();
}
