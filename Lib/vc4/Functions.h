#ifndef _V3DLIB_VC4_FUNCTIONS_H_
#define _V3DLIB_VC4_FUNCTIONS_H_
#include "Source/Int.h"
#include "Source/Float.h"

namespace V3DLib {
namespace vc4 {

FloatExpr ffloor(FloatExpr x);

void mutex_acquire();
void mutex_release();

void sema_signal(int sema_id);
void sema_wait(int sema_id);

void barrier_init(Int::Ptr p_count);
void barrier_reset(Int::Ptr p_count);
void barrier_done();
void barrier(Int::Ptr p_count);
void barrier_vpm();

void kernelFinish();

}  // namespace vc4
}  // namespace V3DLib

#endif //  _V3DLIB_VC4_FUNCTIONS_H_
