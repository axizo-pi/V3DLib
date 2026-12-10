#include "Functions.h"
#include "Source/Lang.h"
#include "Source/Stmt.h"
#include "Source/StmtStack.h"
#include "DMA/Operations.h"
#include "DMA/VPMArray.h"
#include "Support/Platform.h"
#include "Source/Functions.h"  // nop(), functions::float_fields()

/**
 * @file
 *
 * The goal of this file is to collect functions related to `vc4` instruction generation on all levels.
 */

namespace V3DLib {


/**
 * @namespace V3DLib::vc4
 *
 * Collects all operations and functions which are specific to `vc4`.
 *
 * Many operations, which are implemented in hardware on `v3d`, are missing on `vc4`.
 * Essential operations are implemented here as functions.
 *
 * Usually, these operations are not called directly.
 * Call the top-level functions instead in `Int.h` and `Float.h`.
 */
namespace vc4 {
namespace {

//=============================================================================
// Host IRQ
//=============================================================================

void hostIRQ() {
  stmtStack() << Stmt::create(Stmt::SEND_IRQ_TO_HOST);
}


//=============================================================================
// Semaphores
//=============================================================================

void semaInc(int semaId) {
  Stmt::Ptr s = Stmt::create(Stmt::SEMA_INC);
  s->semaId(semaId);
  stmtStack() << s;
}


void semaDec(int semaId) {
  Stmt::Ptr s = Stmt::create(Stmt::SEMA_DEC);
  s->semaId(semaId);
  stmtStack() << s;
}


/**
 * @brief Wait for all QPU's to complete; `vc4`-specific.
 *
 * QPU 0 waits for all other QPU's to complete and completes as last.
 *
 * This is used within the kernel termination. Uses semaphores.  
 * This is code for the Source level. It should be called within kernels.
 *
 * ---------------------------------
 *
 * Notes
 * -----
 *
 * - If this is left out, mbox errors pop up.
 * - Note that most semaphore stuff is under DMA.
 *   Strictly speaking, this is not necessary, because semaphore are not explicitly linked to DMA.
 *   But I see no reason to make semaphores more explicit.
 */
void wait_qpu() {
   // The issue here is that QPU 0 may not be the first QPU to reach this code.
  If (me() == 0)               
    Int n = numQPUs() - 1;       comment("Start vc4 wait_qpu");
                                 comment("QPU 0 wait for other QPUs to finish");
    For (Int i = 0, i < n, i++)
      semaDec(15);
    End

    hostIRQ();                   comment("Send host IRQ");
  Else
    semaInc(15);
  End
}

} // anon namespace


/**
 * @brief Implementation of ffloor() in source language for vc4.
 *
 * Also called explicitly in unit tests on `v3d`.
 *
 * Relies on IEEE 754 specs for 32-bit floats.
 * Special values (Nan's, Inf's) are ignored
 */
FloatExpr ffloor(FloatExpr in_x) {
  Float ret;

  Float x = in_x;
  Int sign;
  Int exp;
  Int significand;
  functions::float_fields(x, sign, exp, significand);

  Int frac = (significand >> exp);

  //
  // Clear the fractional part of the mantissa
  //
  // Helper for better readability.
  //
  // TODO: freaking ugly and prob not necessary; see if can be cleaned up
  //
  auto zap_mantissa  = [&exp] (Float &x) -> FloatExpr {
    int const SIZE_MANTISSA = 23;
    Int fraction_mask = (1 << (SIZE_MANTISSA - exp)) - 1;

    Float ret;
    ret.as_float(x.as_int() & ~(fraction_mask + 0));
    return ret;
  };

  ret = x;  // result same as input for exp > 23 bits and whole-integer negative values
  comment("Start ffloor()");

  Where (exp <= 23)
    Where (x >= 1)
      ret = zap_mantissa(x);
      //Int dummy = 1;
    Else Where (x >= 0)
      ret = 0.0f;
    Else Where (x >= -1.0f)
      ret = -1.0f;
    Else Where (x < -1.0f && (frac != 0))
      ret = zap_mantissa(x) - 1;
    End End End End
  End

  return ret;
}


/**
 * @brief Get a mutex for `vc4`.
 *
 * This operation is specific to `vc4`.
 * It is not used in the `V3DLib` code, but it does feature in the unit tests.
 */
void mutex_acquire() {
  assert(Platform::compile::for_vc4());

  Expr::Ptr dummy = mkVar(Var(DUMMY));
  Expr::Ptr mutex = mkVar(Var(MUTEX_ACQUIRE));  // Read A/B

  Stmt::Ptr ptr = Stmt::create_assign(dummy, mutex);
  stmtStack().push(ptr);
}


/**
 * @brief Release a mutex for `vc4`.
 *
 * This operation is specific to `vc4`.
 * It is not used in the `V3DLib` code, but it does feature in the unit tests.
 *
 * **NOTE:** Can't use DUMMY as src var. Fails on Target translation.
 */
void mutex_release() {
  assert(Platform::compile::for_vc4());

  Expr::Ptr mutex = mkVar(Var(MUTEX_RELEASE));  // Write A/B

  Stmt::Ptr ptr = Stmt::create_assign(mutex, IntExpr(0).expr());
  stmtStack().push(ptr);
}


void sema_signal(int sema_id) {
  semaInc(sema_id);
}


void sema_wait(int sema_id) {
  semaDec(sema_id);
}


namespace {
  //
  // Stuff for barrier
  //
  //const int sema_mutex   = 1;  // Semaphore(1); semaphore 1 needs to be init'ed to 1 beforehand
  const int sema_barrier = 0;  // Semaphore(0)

}  // anon namespace


/**
 * @brief Initialize vc4 barriers
 *
 * Must be done exactly once; for this reason, execution is limited to QPU 0.  
 * This is a gamble in a sense, because other QPU's can theoretically overtake QPU 0
 * And screw up the barrier state.
 * In practice, this appears to sort itself out (tested on debugger), so I guess
 * we're somewhat lucky.
 */
void barrier_init(Int::Ptr p_count) {
  assert(Platform::compile::for_vc4());

  nop();                           sub_header("Start barrier init");
/*
  If (me() == 0)
    vc4::sema_signal(sema_mutex);  sub_header("Init sema mutex");

    Int count = 0;                  comment("Reset sema count");
    *p_count  = count;
  End
*/
  nop();                            footer("End barrier init");
}


/**
 * @brief Reset barrier count and semaphores for next round
 * Pre:
 * - sema mutex = 1 already, no need to reset
 * - sema barrier == 1, needs to be zero
 * - *p_count != 0, must reset
 */
void barrier_reset(Int::Ptr p_count) {
  assert(Platform::compile::for_vc4());

  nop();  sub_header("Start barrier reset");

  If (me() == 0)
    vc4::sema_wait(sema_barrier);  sub_header("Reset sema barrier");

//    Int count = 0;                 comment("Reset count");
//    *p_count  = count;
  End

  nop();                           footer("End barrier reset");
}


void barrier_done() {
  assert(Platform::compile::for_vc4());

  nop();                           sub_header("Start barrier Done");
/*
  If (me() == 0)
    vc4::sema_wait(sema_mutex);    // Should be 1 on entering
  End
*/
  nop();                            footer("End barrier Done");
}


/**
 *
 * Source: https://stackoverflow.com/a/6332417/1223531
 * Couldn't resist downloading the semaphores book as well. Will actually read it.
 *
 * Pre:
 * - *p_count   = 0
 * - sema mutex = 1
 *
 * =====================================================================
 * Notes
 * -----
 *
 * 1. Variable 'count' in main mem, pointed to by param `p_count`, should be initialized to 0.
 *    using main mem is costly for the operation; hoping it is not excessive.
 */
void barrier(Int::Ptr p_count) {
  assert(Platform::compile::for_vc4());

  nop();                      header("vc4 barrier");

  Int n = numQPUs();          // the number of 'threads'
  Int count;                  // When filled in, this indicate the order in which the QPU's are handled
                              // So count == numQPUs will be for the final QPU

  //
  // Following block run by a single QPU at a time
  // This could be done by an actual mutex
  //
  //semaDec(sema_mutex);          // mutex.wait();
  vc4::mutex_acquire();         comment("mutex_acquire");

  count = *p_count;             comment("Increment count");
  count++;
  *p_count = count;

  //vc4::semaInc(sema_mutex);     // mutex.signal()
  vc4::mutex_release();         comment("mutex_release");

  // 'count == n' flags the final QPU.
  If (count == n)
    // Only the final QPU will enter here; safe to reset count here
    Int tmp  = 0;               comment("Reset count");
    *p_count = tmp;

    vc4::semaInc(sema_barrier); comment("Done count == n");  // unblock one thread
  End

  semaDec(sema_barrier);        // barrier.wait()

  // This can potentially go wrong if final QPU races ahead.
  // My strong feeling is that this will not happen (but theoretically it might! TODO test)
  If (count != n)
    semaInc(sema_barrier);      // barrier.signal() # unblock the next thread, except final QPU
  End
/*
  //barrier_reset(p_count);       sub_header("barrier_reset");
  If (count == n)
    // Final QPU resets the sema barrier
    semaDec(sema_barrier);
  End
*/  
}


/**
 * @brief barrier implementation for `vc4`, using VPM as shared memory
 *
 * You can't assume that `QPU 0` enters this routine first.
 *
 * ---------------------------------------------
 * Notes
 * -----
 *
 * - This code is for `vc4`. `v3d` has a hardware `barrier` operation, which
 *   is much more convenient.
 *
 * - **Not working properly**.  
 *   In `Gravity`: Appears to work most of the time, after many kernel calls it fails
 *   and QPU memory can not be allocated.  
 *   **TODO:** Need to rethink.
 */
void barrier_vpm() {
  assert(Platform::compile::for_vc4());

  //
  // 'I' refers to the QPU that grabbed the mutex.
  // 'We' refers to all other QPU's participating.
  //

  nop(1);   header("vc4 barrier_vpm");

  If (numQPUs() != 1)                     // Don't bother if only one QPU
    Int mask = (1 << numQPUs()) - 1;

    vpm.set(0, 0);
    mutex_acquire();   comment("mutex_acquire");

    Int tmp = vpm.get(0);
    While (tmp != mask)
      vpm.set(0, tmp | (1<< me()));

      mutex_release();
      mutex_acquire();

      tmp = vpm.get(0);
    End

    mutex_release();

    //
    // There is a nonzero possibility  here in that the first released QPU's
    // overwrite vpm(0) with DMA transfers.
    //
    // Not apparent yet if I have to deal with that.
    // For the time being, assume that the loop is fast enough before any
    // DMA transfers happen.  
    // Also, DMA transfers use vertical layout, perhaps this is enough
    // to prevent any overwrites.
    //
  End
}


/**
 * Add the postfix code to the vc kernel.
 *
 * This is code for the Source level. It should be called within kernels.
 */
void kernelFinish() {
  dmaWaitRead();                header("Kernel termination");
                                comment("Ensure outstanding DMAs have completed");
  dmaWaitWrite();
  wait_qpu();
}


}  // namespace vc4
}  // namespace V3DLib
