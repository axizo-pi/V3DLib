#include "model.h"

model::model(int input_size, int hidden_size, int output_size) :
	w1(input_size, hidden_size),
  z1(hidden_size),
  bias1(hidden_size),
  a1(hidden_size),
  w2(hidden_size, output_size),
  z2(output_size),
  bias2(output_size),
  a2(output_size)
{
  w1.frand();
  w2.frand();
  bias1.frand();
  bias2.frand();
}


/**
 * @brief Do a forward step given the input.
 */
vector model::forward(vector const &input) {
  timers.start("forward transpose");
  z1 = w1.mul_t(input);  // Input from layer 1
  timers.stop("forward transpose");

  timers.start("forward sigmoid");
  a1 = z1.sigmoid(bias1);         // Output of layer 2
  timers.stop("forward sigmoid");

  timers.start("forward transpose");
  z2 = w2.mul_t(a1);
  timers.stop("forward transpose");

  timers.start("forward sigmoid");
  a2 = z2.sigmoid(bias2);         // Output of out layer
  timers.stop("forward sigmoid");

  return a2;
}


/**
 * ================================================================
 * Notes
 * =====
 *
 * 1. Reversed param's to avoid warning "ISO C++ says that these are ambiguous..."
 */
void model::back_prop(vector const &input, vector const &desired) {
  timers.start("back_prop forward");
  auto la2 = forward(input);  // Same as member a2; expected
  timers.stop("back_prop forward");

  //
  // Output layer to hidden layer
  //
  timers.start("back_prop Output Layer to hidden layer");
  auto d2     = la2 - desired;             // error in output layer

  auto w2_adj = a1.outer(d2);              // gradient, outer product
  auto w2_tmp = w2 - alpha*w2_adj;
  bias2      -= d2 * alpha;                // Note 1
  timers.stop("back_prop Output Layer to hidden layer");

  //  
  // Hidden layer adjusting w1
  //
  timers.start("back_prop Hidden layer adjusting w1");
  auto tmp1   = w2 * d2;
  auto d1     = a1.sigmoid_derivative(tmp1);

  auto w1_adj = input.outer(d1);           // gradient, outer product;
  w1         -= alpha*w1_adj;
  bias1      -= alpha * d1;

  w2          = w2_tmp;
  timers.stop("back_prop Hidden layer adjusting w1");

//   warn << "w2: " << w2.dump();
}
