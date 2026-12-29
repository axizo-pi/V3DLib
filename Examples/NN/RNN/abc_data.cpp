/**
 * /file
 *
 * Inputs and outputs for original RNN example.
 */
#include "abc_data.h"

using namespace std;
using namespace qpu;

namespace abc {
namespace {

const int NumInputs  = 3;
const int InputSize  = 30;
const int label_size = 3;

/**
 * 3 inputs: Letters A, B and C (if you squint)
 */
float a[NumInputs][InputSize] = {
{  
  0, 0, 1, 1, 0, 0,
  0, 1, 0, 0, 1, 0,
  1, 1, 1, 1, 1, 1,
  1, 0, 0, 0, 0, 1,
  1, 0, 0, 0, 0, 1,
}, {
  0, 1, 1, 1, 1, 0,
  0, 1, 0, 0, 1, 0,
  0, 1, 1, 1, 1, 0,
  0, 1, 0, 0, 1, 0,
  0, 1, 1, 1, 1, 0
}, {        
  0, 1, 1, 1, 1, 0,
  0, 1, 0, 0, 0, 0,
  0, 1, 0, 0, 0, 0,
  0, 1, 0, 0, 0, 0,
  0, 1, 1, 1, 1, 0
}};


/**
 * Output of 3 bits, to determine A, B or C
 */
float labels[NumInputs][label_size] = {
  {1, 0, 0},
  {0, 1, 0},
  {0, 0, 1}
};


/**
 * @brief get index of input vector with highest value
 *
 * Only the first 'num_inputs' values are evaluated, the rest are ignored.
 */
int max_index(qpu::vector const &v, int num_inputs) {
  float maxm   = 0;
  int   k      = 0;

  for (int i = 0; i < num_inputs; ++i) {
    float n = v[i];

    if (maxm < n) {
      maxm = n;
      k = i;
    }
  }

	return k;
}

}  // anon namespace


Sequences inputs() {
  Sequences ret;
  ret.set((float *) a, NumInputs, InputSize);
  return ret;
}


Sequences expected() {
  Sequences ret;
  ret.set((float *) labels, NumInputs, label_size);
  return ret;
}


/**
 * @param num_inputs The number of input values to consider.
 *                   Only the first 'num_inputs' values are evaluated, the rest are ignored
 */
void predict(qpu::vector const &input, model &k_model) {
  auto  result = k_model.forward(input);
  int k = max_index(result, NumInputs);

  switch (k) {
    case 0: warn << "Image is of letter A."; break;
    case 1: warn << "Image is of letter B."; break;
    case 2: warn << "Image is of letter C."; break;

    default: assert(false); break;
  }
}

}  // namespace rnn
