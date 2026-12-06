#include "Functions.h"
#include "Source/Lang.h"
#include "Source/Stmt.h"
#include "Source/StmtStack.h"
#include "DMA/Operations.h"
#include "Support/Platform.h"

/**
 * @file
 *
 * The goal of this file is to collect functions related to `vc4` instruction generation on all levels.
 */

namespace V3DLib {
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
    Int n = numQPUs() - 1;       comment("Start vc4 barrier");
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
 *
 * Source: https://stackoverflow.com/a/6332417/1223531
 * Couldn't resist downloading the semaphores book as well. Will actually read it.
 *
 * =====================================================================
 * Notes
 * -----
 *
 * 1.Variable 'count' in main mem, pointed to by param `p_count`, should be initialized to 0.
 */
void barrier(Int::Ptr p_count) {
  assert(Platform::compile::for_vc7());

  Int n = numQPUs();     // the number of 'threads'
  // Note 1: count = 0
  int id_mutex   = 1;    // Semaphore(1); semaphore 1 needs to be init'ed to 1 beforehand
  int id_barrier = 0;    // Semaphore(0)

  vc4::semaDec(id_mutex);     // mutex.wait()
  Int count = *p_count;  //count = count + 1
  count++;
  *p_count = count;
  vc4::semaInc(id_mutex);     // mutex.signal()

  If (count == n)
    vc4::semaInc(id_barrier); // barrier.signal() # unblock ONE thread
  End

  vc4::semaDec(id_barrier);     // barrier.wait()
  vc4::semaInc(id_barrier);     // barrier.signal() # once we are unblocked, it's our duty to unblock the next thread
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
