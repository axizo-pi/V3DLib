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
 * Profiling disintegration (list back to front).
 *
 * 20261228 pi5: 150.726208s
 * 20261227 pi5: 146.307232s - update_weights to qpu
 * 20261226 pi5: 121.303858s - forward_gate_update() combined kernel working, fully used
 * 20261225 pi5: 129.515110s - first single usage of forward_gate_update() combined kernel
 *          pi5: 143.555408s - interim, includes result tests
 * 20261219 pi5: 138.454957s - started qpu conversion
 * 20261218 pi5: 100.497194s - :`( (in all fairness, the timers influence the profiling)
 * 20261217 pi5:  41.681583s - ugh!
 *          pi5:  12.462951s - started with QPU buffers
 *          pi5:  10.197845s - embedded vector, final
 * 20261216 pi5:  11.163556s
 *          pi5:   9.435546s
 * 20261215 pi5:   4.804397s - initial, pure vector
 */
#include "LSTMNetwork.h"
#include "qmatrix.h"
#include "Support/Platform.h"
#include "Timer.h"
#include "Log.h"
#include <iostream>
#include <iomanip>
#include <cmath>

using namespace V3DLib;
using namespace std;

void tests() {
  Log::warn << "Running tests";

  //
  // Test to check erratic behaviour of qvec+qvec.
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


/**
 * @brief Main function to demonstrate the LSTM network
 *
 * It is important to realize that the train step does not always converge properly.
 * Most of the time it does, but not always.
 */
int lstm_main() {
  // Example parameters
  int    input_size    = 1;
  int    hidden_size   = 32;
  int    output_size   = 1;
  double learning_rate = 0.01;
  int    epochs        = 50; //Original: 50; 300 gives decent approximate expected values
    
  // Create a simple sine wave dataset for demonstration
  vector<DataSample> training_data;
  for (int i = 0; i < 100; i++) {
    double x = i * 0.1;
    DataSample sample;
    sample.features = {x};
    sample.target = sin(x);
    training_data.push_back(sample);
  }
    
  // Create and train the LSTM network
  LSTMNetwork lstm(input_size, hidden_size, output_size, learning_rate, epochs);
  double final_loss = lstm.train(training_data);
    
  std::cout << "Training complete. Final loss: " << final_loss << endl;
    
  // Test predictions
  std::cout << "Testing predictions:" << endl;
  for (int i = 0; i < 10; i++) {
    double x = i * 0.1;
    double actual = sin(x);
    vec x2({x});
    double predicted = lstm.predict(x2);

    std::cout << std::fixed << setprecision(6) << setfill(' ');
    std::cout << "Input: "       << setw(3) << x 
              << ", Actual: "    << setw(9) << actual
              << ", Predicted: " << predicted << endl;
  }
    
  return 0;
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
