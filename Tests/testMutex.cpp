#include "doctest.h"
#include <V3DLib.h>
#include "vc4/RegisterMap.h"
#include "LibSettings.h"
#include "Support/Helpers.h"
#include "support/support.h"

using namespace Log;
using namespace V3DLib;

namespace {

void mutex_kernel(Int::Ptr ret) {
  using namespace V3DLib;

  Int val      = me();
  Int::Ptr dst = ret + (me()*16);

  vc4::mutex_acquire();  comment("mutex_acquire");
  *dst = val;
  vc4::mutex_release();  comment("mutex_release");
}


void barrier_vpm_kernel(Int::Ptr ret) {
  assert(Platform::compile::for_vc4());

  Int val      = me();
  Int::Ptr dst = ret + (me()*16);

  vc4::barrier_vpm();              comment("barrier_vpm");
  *dst = val;
}

namespace {
  const int barrier_loop_count = 2;
}  // anon namespace


void barrier_kernel(Int::Ptr ret, Int::Ptr sema_count) {
  assert(Platform::compile::for_vc4());

  nop();                                  header("Start barrier_kernel");
  Int::Ptr dst = ret + (me()*16);

  vc4::barrier_init(sema_count);

  For (Int count = 0, count < barrier_loop_count, count++)
    Int val = (count + 1) * me();
    *dst = val;     

    vc4::barrier(sema_count);             comment("barrier");
    nop();                                comment("End loop");
  End

  vc4::barrier_done();

  nop();                                  footer("Done barrier_kernel");
}


/**
 * @brief add waiting NOP sequences if necessary.
 *
 * Revelation: DMA on Zero takes longer than on Pi3. Same applies to Pi1.
 * Following adjusts wait time for these cases.
 */
void add_nop() {
  if (Platform::use_main_memory()) return; // Compiling for emulator, don't bother

  switch (Platform::tag()) {
    case Platform::pi1:     nop(10); break;
    case Platform::pi2:              break;
    case Platform::pi_zero: nop(20); break;
    default: /* Don't bother */      break;
  }
}


/**
 * Assumption: While-loop not working properly
 *
 * This kernel investigates the While-loop.
 */
void while_kernel(Int::Ptr ret) {
  Int count = 0;
  Int condition = 0;

  While (condition == 0)
    // write/read before setting condition
    *ret = count;

    add_nop();

    Int tmp = *ret;

    If (tmp == 4)
      condition = 1;  comment("Set condition");
    Else
      condition = 0;
    End

    count++;
  End
}


/**
 * @brief Test consecutive store/load under various circumstances.
 *
 * =====================================================================
 *
 * Notes
 * -----
 *
 * 1. This kernel does *NOT* work for `vc4` with TMU load enabled.
 *    Unclear why, I gave up examining.
 *    The hypothesis is that the TMU load does not get the most recent value.
 *
 * 2. The issue here is that the store and load follow very closely.
 *    It is possible (and actually happens here) that the store is not done
 *    when the load is executed. Call to `add_nop()` works but is a stopgap measure.
 */
void for_kernel(Int::Ptr ret) {
  Int count = 0;
  Int condition = 0;

  For (count = 0, (count < 10 && condition == 0), count++)
    *ret = count;  // See Note2
    add_nop();
    Int tmp = *ret;

    If (tmp == 4)
      condition = 1;  comment("Set condition");
    Else
      condition = 0;
    End
  End
}


/**
 * Set QPU num to each 16-vector of the passed array
 */
void init_vector(Int::Array &arr, int mult = 1) {
  for (int i = 0; i < (int) arr.size(); ++i) {
    arr[i] = i / 16 * mult;
  }
}


void init_arrays(Int::Array &result, Int::Array &expected, int numQPUs, int mult = 1) {
  result.alloc(numQPUs*16);
  result.fill(-1);

  expected.alloc(numQPUs*16);
  init_vector(expected, mult);
}

} // anon namespace


/**
 * @brief Unit tests for mutexes
 *
 * Emulator should work fine on v3d, no need to block.
 */
TEST_CASE("Test mutexes emulator[mutex]") {
  int numQPUs = 1;

  SUBCASE("Test emulator") {
    Platform::main_mem mem(true);

    INFO("Unit test [mutex] using main memory");
    Int::Array result(16);          // Needs to be here because main memory used
    Int::Array expected(16);        // idem

    auto k = compile(mutex_kernel); // idem

    INFO("Single QPU");
    numQPUs = 1;
    init_arrays(result, expected, numQPUs);
    k.load(&result);
    k.setNumQPUs(numQPUs);
    k.run();
    REQUIRE(result == expected);

    INFO("Multiple QPU's");
    numQPUs = 8;
    init_arrays(result, expected, numQPUs);
    k.load(&result);
    k.setNumQPUs(numQPUs);
    k.run();
    REQUIRE(result == expected);
  }

  SUBCASE("Test QPU") {
    if (!Platform::hw::vc4()) {
      warn << "Doing mutexes only for vc4";
      return;
    }

    Int::Array result(16);
    Int::Array expected(16);

    auto k = compile(mutex_kernel);

    INFO("Single QPU");
    init_arrays(result, expected, numQPUs);
    k.load(&result);
    k.setNumQPUs(numQPUs);
    k.run();
    REQUIRE(result == expected);

    INFO("Multiple QPU's");
    numQPUs = 8;
    init_arrays(result, expected, numQPUs);
    k.load(&result);
    k.setNumQPUs(numQPUs);
    k.run();
    REQUIRE(result == expected);
  }
}


/**
 * @brief Unit test for barrier VPM
 *
 * This is specifically meant for the `vc4` implementation of `barrier` using VPM.
 */
TEST_CASE("Test barrier VPM [mutex][barrier]") {
  if (!Platform::hw::vc4()) return;  // vc4 only
  LibSettings::tmu_load tmu(false);

  auto k = compile(barrier_vpm_kernel);
  int numQPUs = 1;

  SUBCASE("Test barrier VPM emulator") {
    Platform::main_mem mem(true);  // Selecting main mem forces emulator

    Int::Array result(16);
    Int::Array expected(16);

    INFO("Single QPU");
    numQPUs = 1;
    init_arrays(result, expected, numQPUs);
    k.load(&result);
    k.setNumQPUs(numQPUs);
    k.run();
    //k.emu(true);
    REQUIRE(result == expected);

    INFO("Multiple QPU's");
    numQPUs = 8;
    init_arrays(result, expected, numQPUs);
    k.load(&result);
    k.setNumQPUs(numQPUs);
    k.run();
    REQUIRE(result == expected);
  }

  SUBCASE("Test barrier QPU") {
    Int::Array result(16);
    Int::Array expected(16);

    INFO("Single QPU");
    numQPUs = 1;
    init_arrays(result, expected, numQPUs);
    k.load(&result);
    k.setNumQPUs(numQPUs);
    k.run();
    REQUIRE(result == expected);

    INFO("Multiple QPU's");
    numQPUs = 8;
    init_arrays(result, expected, numQPUs);
    k.load(&result);
    k.setNumQPUs(numQPUs);
    k.run();
    REQUIRE(result == expected);
  }
}


/**
 * @brief Unit test for barrier using semaphores
 *
 * This is specifically meant for the `vc4` implementation of `barrier` using semaphores.
 *
 * ======================================================================================
 *
 * Works multiple times for:
 *  - barrier_loop_count = 1
 *  - numQPUs = 4
 *
 *  With numQPUs = 8, fails on mail call for `run_qpu`.
 *  Eventually, The QPU hangs entirely.
 *
 * Working hypothesis: semaphores should be reset to 0 on exit.
 * This does not appear to be sufficient.
 */
TEST_CASE("Test barrier semaphore [mutex][barrier][sema]") {
  //if (!Platform::hw::vc4()) return;  // vc4 only
  LibSettings::tmu_load tmu(false);

  int numQPUs = 1;

	// Emulator unit test runs on v3d as well
  SUBCASE("Test barrier semaphore emulator") {
    Platform::main_mem mem(true);  // Selecting main mem forces emulator

    Int::Array result(16);
    Int::Array expected(16);
    Int::Array sema_count(16);
    sema_count.fill(0);

    auto k = compile(barrier_kernel);
    to_file("barrier_kernel.txt", k.dump());

    //INFO("Single QPU");
    numQPUs = 2;
    init_arrays(result, expected, numQPUs, barrier_loop_count);
    k.load(&result, &sema_count);
    k.setNumQPUs(numQPUs);
    //k.run();
    k.emu(true);

    warn << "result: "     << dump_array(result, 16);
    warn << "sema_count: " << dump_array(sema_count, 16);

    REQUIRE(result == expected);
  }
}


TEST_CASE("Test While-loop emulator[mutex][while]") {
  LibSettings::tmu_load tmu(false);

  SUBCASE("Test Emulator") {
    Platform::use_main_memory(true);

    int numQPUs = 1;
    Int::Array result(16);
    result.fill(-1);

    Int::Array expected(16);
    expected.fill(4);

    auto k = compile(while_kernel);
    k.setNumQPUs(numQPUs);
    k.load(&result);
    k.run();

    REQUIRE(result == expected);

    Platform::use_main_memory(false);
  }

  // Fails with mailbox error with TMU load, 
  // Works fine with DMA load.
  SUBCASE("Test QPU") {
    int numQPUs = 1;
    Int::Array result(16);
    result.fill(-1);

    Int::Array expected(16);
    expected.fill(4);

    auto k = compile(while_kernel);
    k.setNumQPUs(numQPUs);
    k.load(&result);
    k.run();

    REQUIRE(result == expected);
  }
}


/**
 * This tests issues with load/store timing.
 * The trigger was an off-by-one error in the emulator.
 *
 * Result contained 5 instead of 4. Problem fixed, these tests are for regression.  
 * Not bothering with testing TMU load, doesn't work for for QPU and is off-by-1 one for emulator.
 */
TEST_CASE("Test For-loop[mutex][for]") {
  LibSettings::tmu_load tmu(false);

  SUBCASE("Emulator with DMA load") {
    Platform::main_mem mem(true);

    int numQPUs = 1;
    Int::Array result(16);
    result.fill(-1);

    Int::Array expected(16);
    expected.fill(4);

    auto k = compile(for_kernel);
    k.load(&result);
    k.setNumQPUs(numQPUs);
    k.emu();

    INFO("result: "   << result.dump());
    INFO("expected: " << expected.dump());
    REQUIRE(result == expected);
  }

  SUBCASE("QPU with DMA load") {
    int numQPUs = 1;
    Int::Array result(16);
    result.fill(-1);

    Int::Array expected(16);
    expected.fill(4);

    auto k = compile(for_kernel);
    k.setNumQPUs(numQPUs);
    k.load(&result);
    k.run();

    REQUIRE(result == expected);
  }
}
