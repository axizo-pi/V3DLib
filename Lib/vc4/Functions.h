#ifndef _V3DLIB_VC4_FUNCTIONS_H_
#define _V3DLIB_VC4_FUNCTIONS_H_
#include "Source/Int.h"

namespace V3DLib {
namespace vc4 {

void barrier(Int::Ptr p_count);

void kernelFinish();

}  // namespace vc4
}  // namespace V3DLib

#endif //  _V3DLIB_VC4_FUNCTIONS_H_
