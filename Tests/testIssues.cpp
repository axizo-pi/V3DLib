#include "doctest.h"
#include "V3DLib.h"
#include "LibSettings.h"
#include "Support/Helpers.h"         // resize_16()
#include "support/check.h"
#include "Source/GlobalConstants.h"  // MaxFloat()
#include <vector>

using namespace V3DLib;

namespace {

void valid_kernel(
  Int::Ptr ret_valid,
  Int      N_spheres // Blocks of 16
) {
  Float ray_t_min = 0.001f;
  //Float ray_t_max = MaxFloat();
  Float ray_t_max = 4;

  For (Int i = 0, i < N_spheres, i++)
    Int valid = 1;                                                 comment("init valid");

    Float h      = toFloat(index() - 8);
    Float a      = 1.0f;
    Float sqrtd  = 2.0f;
    Float root   = 0.0f;
    Float root_2 = 0.0f; sub_header("Start test root");

    Where (valid == 1)
      root = (h - sqrtd) / a;
      root_2 = (h + sqrtd) / a;

      Where (!(ray_t_min < root && root < ray_t_max))
        root = root_2;

        //valid = 0;

        Where (!(ray_t_min < root && root < ray_t_max))
          valid = 0;
        End
      End
    End

    *ret_valid = valid;
    ret_valid.inc();
  End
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

} // anon namespace


/**
 * This tests isolates an issue in RayTracing.
 *
 * valid fields sometimes incorrect, even if the
 * discriminant values are exact.
 *
 * TODO: This looks useless, remove?
 */
TEST_CASE("Test valid [issues][raytracing]") {
  Int::Array ret_valid(16);

  auto k = compile(valid_kernel);
  k.load(&ret_valid, 1).run();

  warn << "test_valid: " << showResult(ret_valid, 0, 16);
}


TEST_CASE("Test While-loop [issues][while]") {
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
TEST_CASE("Test For-loop[issues][for]") {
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
