#ifndef _INCLUDE_RNN_MODEL
#define _INCLUDE_RNN_MODEL
#include "matrix.h"
#include "scalar.h"

using namespace V3DLib;
using namespace qpu;

/**
 * The layer sizes of the example models are:
 *
 * input : hidden : output = 30 : 5 : 3
 *
 * The kernel(s) however work with array sizes of multiples
 * of 16. We should use the smallest 16-item increments that
 * encompass the original size.
 */
struct model {
  model(int input_size, int hidden_size, int output_size);

  float alpha = 1.0f;  // ruby version works fine with value 1

  matrix w1;
  vector z1;
  vector bias1;
  vector a1;

  matrix w2;
  vector z2;
  vector bias2;
  vector a2;

  vector forward(vector const &input);
  void back_prop(vector const &input, vector const &desired);
};

#endif // _INCLUDE_RNN_MODEL
