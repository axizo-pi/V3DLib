#ifndef _INCLUDE_RNN_ABC_DATA
#define _INCLUDE_RNN_ABC_DATA
#include <vector>

namespace abc {

const int NumInputs  = 3;

typedef std::vector<std::vector<float>> Inputs;  // TODO: Misnomer, also used for expected values

Inputs inputs();
Inputs expected();

}  // namespace abc

#endif  //  _INCLUDE_RNN_ABC_DATA
