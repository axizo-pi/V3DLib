#ifndef _INCLUDE_RNN_ABC_DATA
#define _INCLUDE_RNN_ABC_DATA
#include <vector>

typedef std::vector<float>    Sequence;
typedef std::vector<Sequence> Sequences;

namespace abc {

const int NumInputs  = 3;

Sequences inputs();
Sequences expected();

}  // namespace abc

#endif  //  _INCLUDE_RNN_ABC_DATA
