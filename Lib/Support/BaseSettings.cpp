#include "BaseSettings.h"
#include "Kernel.h"
#include "Helpers.h"
#include "vc4/PerformanceCounters.h"
#include "v3d/PerformanceCounters.h"

namespace V3DLib {

void BaseSettings::dump_code(BaseKernel &k) {
  //cdebug << "Called BaseSettings::dump_code()";
  if (!output_code) return; 

  //
  // For multiple calls here (entirely possible, HeatMap does this),
  // this test prevents dumping code on every call.
  //
  // NOTE: Code dump now called on compile(); not expecting multiple calls to occur.
  //       TODO consider removing and moving this method to `BaseKernel`.
  //
  if (output_count == 0) {
    cdebug << "BaseSettings::dump_code() outputting code";

    assert(!name.empty());
    std::string code_filename = name + "_code.txt";
    //warn << "BaseSettings::process() code_filename: " << code_filename;

    to_file(code_filename.c_str(), k.dump());
  } else if (output_count == 1) {
    warn << "Not outputting code more than once";
  }

  output_count++;
}


/**
 * @brief Performance Counters: Enable the counters we are interested in
 */
void BaseSettings::startPerfCounters() {
  if (!show_perf_counters) return;

  using PC = V3DLib::vc4::PerformanceCounters;
 
  if (Platform::hw::vc4()) {
    PC::enable({
      PC::QPU_INSTRUCTIONS,
      PC::QPU_STALLED_TMU,
      PC::L2C_CACHE_HITS,
      PC::L2C_CACHE_MISSES,
      PC::QPU_INSTRUCTION_CACHE_HITS,
      PC::QPU_INSTRUCTION_CACHE_MISSES,
      PC::QPU_CACHE_HITS,
      PC::QPU_CACHE_MISSES,
      PC::QPU_IDLE,
    });
  } else {
    using PC3 = V3DLib::v3d::PerformanceCounters;
    using pc = V3DLib::v3d::PerformanceCounters::vc6pc;

    PC3::enter({
      pc::V3D_PERFCNT_QPU_CYCLES_VALID_INSTR,
      pc::V3D_PERFCNT_QPU_CYCLES_TMU_STALL,
      pc::V3D_PERFCNT_L2T_HITS,
      pc::V3D_PERFCNT_L2T_MISSES,
      pc::V3D_PERFCNT_QPU_IC_HIT,
      pc::V3D_PERFCNT_QPU_IC_MISS,
      pc::V3D_PERFCNT_QPU_UC_HIT,
      pc::V3D_PERFCNT_QPU_UC_MISS,
      pc::V3D_PERFCNT_CYCLE_COUNT,
      pc::V3D_PERFCNT_QPU_IDLE_CYCLES,
    });
  }
}


void BaseSettings::stopPerfCounters() {
  if (!show_perf_counters) return;
 
  std::string output;

  printf("TODO Settings::stopPerfCounters: add vc7\n");

  if (Platform::hw::vc4()) {
    // Show values current counters
    using PC = V3DLib::vc4::PerformanceCounters;

    output = PC::showEnabled();
  } else {
    using PC = V3DLib::v3d::PerformanceCounters;
    output = PC::showEnabled();
  }

  printf("%s\n", output.c_str());
}


void BaseSettings::setMaxQPUs() {
  if (run_type != 0 || Platform::hw::vc4()) {
    num_qpus = 12;
  } else if (Platform::hw::vc7()) {
    num_qpus = 16;
  } else {  // vc6
    num_qpus = 8;
  }
}

} // namespace V3DLib
