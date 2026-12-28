#ifndef _RNN_ABC_DATA_H_
#define _RNN_ABC_DATA_H_
#include "Sequences.h"

namespace abc {

const int NumInputs  = 3;

Sequences inputs();
Sequences expected();

}  // namespace abc

#endif  // _RNN_ABC_DATA_H_
