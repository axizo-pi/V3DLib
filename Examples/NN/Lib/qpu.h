#ifndef _INCLUDE_RNN_QPU_H
#define _INCLUDE_RNN_QPU_H
#include "Kernel.h"
#include "Source/Float.h"

namespace qpu {

using namespace V3DLib;

void init_load();

BaseKernel &mult_vec();
BaseKernel &matrix_add();
BaseKernel &sigmoid();

// Derived kernels
BaseKernel &forward_gate_update();
BaseKernel &update_weights();

} // namespace qpu

#endif  // _INCLUDE_RNN_QPU_H
