#ifndef _RNN_ABC_DATA_H_
#define _RNN_ABC_DATA_H_
#include "Sequences.h"
#include "matrix.h"
#include "model.h"

namespace abc {

const int NumInputs  = 3;

Sequences inputs();
Sequences expected();
void predict(qpu::vector const &input, model &k_model, int num_inputs);

}  // namespace abc

#endif  // _RNN_ABC_DATA_H_
