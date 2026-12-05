#include "LibSettings.h"
#include "Support/basics.h"
#include "Support/Platform.h"
#include "Common/BufferObject.h"
#include "vc4/RegisterMap.h"

namespace V3DLib {
namespace {

int const DEFAULT_HEAP_SIZE = 8*1024*1024;
int const QPU_TIMEOUT = 10;

int  _heap_size                 = -1;     // bytes, size of shared (CPU-GPU) memory
int  _qpu_timeout               = -1;     // seconds, time to wait for response from QPU
bool _use_tmu_for_load          = true;   // vc4 only, ignored for v3d. If false, use DMA
bool _use_high_precision_sincos = false;  // If true, add extra precision to sin/cos calculation for function version
bool _dump_line_numbers         = true;  // output line numbers for dump()

}  // anon namespace

namespace LibSettings {

/**
 * Get qpu timeout in seconds
 */
int qpu_timeout() {
  if (_qpu_timeout == -1) {
    _qpu_timeout = QPU_TIMEOUT;
  }

  return _qpu_timeout;
}


void qpu_timeout(int val) {
  assert(val > 0);
  assert(_qpu_timeout == -1); // For now, allow setting it only once
  _qpu_timeout = val;
}


/**
 * Get heap size in bytes
 */
int heap_size() {
  if (_heap_size == -1) {
    _heap_size = DEFAULT_HEAP_SIZE;
  }

  return _heap_size;
}


/**
 * @brief Set heap size
 *
 * Calling this only has effect if the heap is not initialzed.
 * The logical place to set it is in Settings.
 *
 * In theory, if the heap has been cleared, the size can be reset.
 * This is not the regular flow.
 *
 * @param size_in_bytes  size of heap in bytes
 */
void heap_size(int val) {
  assert(val > 0);                  // also to guard against overflow

  BufferObject &bo = getBufferObject();

  if (bo.empty()) {
    _heap_size = val;
  } else {
    // _heap_size can be potentially != -1, if heap has been cleared.
    // In that case, the heap size can be changed
    cerr << "LibSettings::heap_size(): heap is initialized, can not change heap size.";
  }
}


/**
 * @brief Enable/disable TMU for loading data from main memory.
 *
 * If `true` (default) passed, use TMU; otherwise use DMA.
 *
 * This is relevant only for `vc4`. `v3d` always uses TMU.
 **/
void use_tmu_for_load(bool val) {
  //info << "Called tmu_load(" << val << ").";
  _use_tmu_for_load = val;
}

bool use_tmu_for_load()         { return _use_tmu_for_load; }


/**
 * @brief enable high precision for QPU cos function.
 *
 * This is only for `cos_1()`, which is not in use right now.
 * The current `cos()` is based on a Taylor approximation.
 */
void use_high_precision_sincos(bool val) { _use_high_precision_sincos = val; }
bool use_high_precision_sincos()         { return _use_high_precision_sincos; }

bool dump_line_numbers() { return _dump_line_numbers; }
void dump_line_numbers(bool val) { _dump_line_numbers = val; }


/**
 * @brief Enable or disable L2 Cache
 *
 * This ensures that DMA and TMU can work together; if the L2-cache is enabled,
 * there will be a discrepancy between the data from main memory with DMA,
 * and the cached data with TMU.
 *
 * This is only meant for `vc4`. `v3d` has no DMA.
 *
 * This is just a pass-through for the actual function in `RegisterMap`.
 * Added here because this is a logical place for a library setting;
 * I kept on looking for it here.
 */
void L2Cache_enable(bool enable) {
  if (!Platform::hw::vc4()) {
    warn << "L2Cache_enable() for vc4 QPU mode only, ignoring call.";
    return;
  }

  //info << "Called L2Cache_enable(" << enable << ").";
  RegisterMap::L2Cache_enable(enable);
}


/**
 * @brief Select between TMU and DMA load
 *
 * If set to `false`, DMA load is used.
 *
 * This call is `vc4`-specific - does nothing for `v3d`.
 */
tmu_load::tmu_load(bool val) {
  m_prev = use_tmu_for_load();
  use_tmu_for_load(val);
}


tmu_load::~tmu_load() {
  use_tmu_for_load(m_prev);
}

} // namespace LibSettings
}  // namespace V3DLib
