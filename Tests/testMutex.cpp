#include "doctest.h"
#include <V3DLib.h>
#include "vc4/RegisterMap.h"
#include "LibSettings.h"
#include "Support/Helpers.h"
#include "support/support.h"

using namespace Log;
using namespace V3DLib;

namespace {

/*

## Examination mutex_kernel

Goal: Determine under which circumstances it fails.

Single run unless otherwise specified.

Error: "execute_qpu(): mbox_property call failed".
After it happens a single time, it fails on every subsequent kernel call.

|------------|------|------|--------|------------------|----------|
| outer_loop | loop | #QPU | result | QPU avg time (s) | Comments |
|------------|------|------|--------|------------------|----------|
|          1 |    1 |    4 |     ok |         0.000282 | |
|          1 |    8 |    4 |     ok |         0.000325 | |
|          1 |   32 |    4 |     ok |         0.000371 | |
|          1 |  128 |    4 |     ok |         0.000580 | |
|          1 |    1 |    8 |     ok |         0.000291 | |
|          1 |    4 |    8 |     ok |         0.000325 | |
|          1 |    4 |   12 |     ok |         0.000315 | |
|          1 |    8 |   12 |   FAIL |                  | |
|          4 |    1 |    4 |     ok |         0.000269 | |
|          4 |    4 |    4 |     ok |         0.000272 | |
|          4 |    4 |    6 |     ok |         0.000281 | |
|          4 |   16 |    6 |   FAIL |                  | |
|         16 |    1 |    4 |     ok |         0.000254 | |
|         64 |    1 |    4 |     ok |         0.000239 | |
|        256 |    1 |    4 |     ok |         0.000240 | |
|         16 |    4 |    4 |     ok |         0.000250 | |
|         64 |    4 |    4 |   FAIL |                  | fails after first restart, succeeds after next restart |
|------------|------|------|--------|------------------|----------|

*/

const int kernel_outer_loop = 4;
const int kernel_loop       = 4;
const int num_multi_qpus    = 4;

void mutex_kernel(Int::Ptr ret) {
  Int val      = me();
  Int::Ptr dst = ret + (me()*16);

  //
  // Loop to stress-test mutexes
  //
  For (Int i =0, i < kernel_loop, i++)
    vc4::mutex_acquire();  comment("mutex_acquire");
    //nop(10); // 5 fails

    *dst = val;
    //nop(6); // 6

    vc4::mutex_release();  comment("mutex_release");
    //nop(10); // 5 fails
  End
}


void barrier_vpm_kernel(Int::Ptr ret) {
  assert(Platform::compile::for_vc4());

  Int val      = me();
  Int::Ptr dst = ret + (me()*16);

  vc4::barrier_vpm();              comment("barrier_vpm");
  *dst = val;
}


////////////////////////////////////////////////////////////////
// Barrier kernels
////////////////////////////////////////////////////////////////

const int barrier_loop_count = 1;


void barrier_kernel(Int::Ptr ret, Int::Ptr sema_count) {
  assert(Platform::compile::for_vc4());

  nop();                                  header("Start barrier_kernel");
  Int::Ptr dst = ret + (me()*16);

  For (Int count = 0, count < barrier_loop_count, count++)
    Int val = (count + 1) * me();
    *dst = val;     

    vc4::barrier(sema_count);             comment("barrier");
    nop();                                comment("End loop");
  End

  nop();                                  footer("Done barrier_kernel");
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
 * @brief Unit tests for mutexes on the emulator
 *
 * Mutexes are vc4-only.
 * Emulator should work fine on v3d, no need to block.
 */
TEST_CASE("Test mutexes on emulator [mutex_emu]") {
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

    INFO("Multiple QPU's");
    numQPUs = 8;
    init_arrays(result, expected, numQPUs);
    k.load(&result);
    k.setNumQPUs(numQPUs);
    k.run();
    //k.emu(true);

    warn << "result: "     << dump_array(result, 16);
    REQUIRE(result == expected);
  }
}


/**
 * @brief Unit tests for mutexes
 *
 * Mutexes are vc4-only.
 * Emulator should work fine on v3d, no need to block.
 */
TEST_CASE("Test mutexes [mutex]") {
  int numQPUs = 1;

  SUBCASE("Test QPU") {
    if (!Platform::hw::vc4()) {
      warn << "Doing mutexes only for vc4";
      return;
    }

    Int::Array result(16);
    Int::Array expected(16);

    auto k = compile(mutex_kernel);
    to_file("mutex_kernel.txt", k.dump());

    auto do_run = [&] (int in_numQPUs) {
      numQPUs = in_numQPUs;
      init_arrays(result, expected, numQPUs);
      k.load(&result);
      k.setNumQPUs(numQPUs);

      //
      // Loop to stress-test mutexes
      //
      for (int i = 0; i < kernel_outer_loop; i++) {
        result.fill(-1);
        k.run();
        REQUIRE(result == expected);
      }
    };

    INFO("Single QPU");
    do_run(1);

    INFO("Multiple QPU's");
    do_run(num_multi_qpus);
    warn << "result: "     << dump_array(result, 16);
    warn << "QPU timer: " << k.qpu_timer();
  }
}


/**
 * @brief Unit test for barrier VPM
 *
 * This is specifically meant for the `vc4` implementation of `barrier` using VPM.
 */
TEST_CASE("Test barrier VPM [barrier]") {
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
 * @brief Unit test for barrier using semaphores on the emulator.
 *
 * This is specifically meant for the `vc4` implementation of `barrier` using semaphores.
 * Emulator unit test runs on v3d.
 */
TEST_CASE("Test barrier semaphore on emulator [barrier][sema_emu]") {
  return; // Blocking vc4 barrier, can't get it to work
  LibSettings::tmu_load tmu(false);

  SUBCASE("Test barrier semaphore emulator") {
    Platform::main_mem mem(true);  // Selecting main mem forces emulator

    Int::Array result(16);
    Int::Array expected(16);
    Int::Array sema_count(16);
    sema_count.fill(0);

    auto k = compile(barrier_kernel);

    int numQPUs = 2;
    init_arrays(result, expected, numQPUs, barrier_loop_count);
    k.load(&result, &sema_count);
    k.setNumQPUs(numQPUs);
    k.run();
    //k.emu(true);

    REQUIRE(result == expected);
  }
}


/**
 * @brief Unit test for barrier using semaphores
 *
 * This is specifically meant for the `vc4` implementation of `barrier` using semaphores.
 * Don't run on v3d.
 */
TEST_CASE("Test barrier semaphore on QPU [barrier][sema]") {
  return; // Blocking vc4 barrier, can't get it to work
  if (!Platform::hw::vc4()) return;
  LibSettings::tmu_load tmu(false);
  //LibSettings::L2Cache_enable(false);

  SUBCASE("Test barrier semaphore") {
    Int::Array result(16);
    Int::Array expected(16);
    Int::Array sema_count(16);
    sema_count.fill(0);

    auto k = compile(barrier_kernel);
    to_file("barrier_kernel.txt", k.dump());

    int numQPUs = 4;
    init_arrays(result, expected, numQPUs, barrier_loop_count);
    k.load(&result, &sema_count);
    k.setNumQPUs(numQPUs);
    k.run();

    warn << "result: "     << dump_array(result, 16);
    warn << "sema_count: " << dump_array(sema_count, 16);

    REQUIRE(result == expected);
  }

  //LibSettings::L2Cache_enable(true);
}
