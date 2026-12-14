#include "State.h"

namespace V3DLib {

/**
 *
 */
State::State(int in_num_qpus, IntList const &in_uniforms) :
  EmuState(in_num_qpus, in_uniforms, false, true)
{}

} // namespace V3DLib
