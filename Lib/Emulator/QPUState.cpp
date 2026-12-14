#include "QPUState.h"
#include "Mutex.h"
#include "DMA.h"

namespace V3DLib {

/**
 * @return true if input handled, false otherwise
 */
bool SFU::writeReg(Reg dest, Vec v) {
  if (dest.tag != SPECIAL) return false;
  bool handled = true;

  switch (dest.regId) {
    case SPECIAL_SFU_RECIP:     value = v.recip();      break;
    case SPECIAL_SFU_RECIPSQRT: value = v.recip_sqrt(); break;
    case SPECIAL_SFU_EXP:       value = v.exp();        break;
    case SPECIAL_SFU_LOG:       value = v.log();        break;
    default:
      handled = false;
      break;
  }

  if (handled) {
    assertq(timer == -1, "SFU is running on SFU function call");
    timer = 3;
  }

  return handled;
}


void SFU::upkeep(Vec &r4) {
  if (timer > 0) {
    timer--;
  }

  if (timer == 0) {
    // finish pending SFU function
    for (int i = 0; i < NUM_LANES; i++) {
      r4[i].floatVal = value[i].floatVal;
    }
    timer = -1;
  }
}  


/////////////////////////////////////////////////////
// Class QPUState
/////////////////////////////////////////////////////

QPUState::QPUState() {
  for (int i = 0; i < NUM_LANES; i++) negFlags[i] = false;
  for (int i = 0; i < NUM_LANES; i++) zeroFlags[i] = false;
}


QPUState::~QPUState() {
  delete [] regFileA;
  delete [] regFileB;
}


void QPUState::init(int maxReg) {
  m_running    = true;
  regFileA     = new Vec [maxReg+1];
  sizeRegFileA = maxReg+1;
  regFileB     = new Vec [maxReg+1];
  sizeRegFileB = maxReg+1;
}


void QPUState::upkeep(State &state) {
  sfu.upkeep(accum[4]);

  dmaLoad.upkeep();
  if (dmaLoad.done_waiting()) {
    DMA::load(this, &state);
    dmaLoad.active(false);
    m_dma_waiting = false;
  }

  dmaStore.upkeep();
  if (dmaStore.done_waiting()) {
    DMA::store(this, &state);
    dmaStore.active(false);
    m_dma_waiting = false;
  }

  if (m_take_jump) {
    m_jump_count++;

    if (m_jump_count >= MAX_JUMP_COUNT) {  // >= paranoia
      m_take_jump = false;
      m_pc += m_jump_offset;
      m_jump_count  = 0;
      m_jump_offset = 0;
    }
  }
}


std::string QPUState::dump(Reg const &reg) const {
  std::string ret;

  switch(reg.tag) {
  case REG_A:
    ret << regFileA[reg.regId].dump();
    break;
  case REG_B:
    ret << regFileB[reg.regId].dump();
    break;
  case ACC:
    ret << accum[reg.regId].dump();
    break;
  default: assert(false); break;
  }

  return ret;
}


/**
 * @brief Dump state of QPU with given index.
 *
 * @param index index of QPU that is dumped; -1 if not passed.
 *
 * This is not intended to be complete; will fill it in as I go.
 */
MAYBE_UNUSED std::string QPUState::dump(int index) const {
  std::string ret;

  auto disp_bool_array = [] (bool const *arr) -> std::string {
    std::string ret;

    for (int i = 0; i < NUM_LANES; ++i) {
      ret << (arr[i]?"1":"0");
    }
    return ret;
  };

  ret << "\nPartial state QPU ";
  if (index != -1) {
    ret << index;
  }

  ret << "\n"
      << "--------------------\n"
      << "PC: " << m_pc << "\n"
      << "running: " << dump_runstate() << "\n";

  if (m_take_jump) {
    ret << "jump count: " << m_jump_count << ", offset: " << m_jump_offset  << "\n";
  }

  ret << "\n";

  if (dmaLoad.active())  ret << "dmaLoad: " << dmaLoad.dump() << "\n";
  if (dmaStore.active()) ret << "dmaStore: " << dmaStore.dump() << "\n";

  auto const &v = vpmLoadQueue;
  if (!v.isEmpty()) {
    ret << "vpmLoadQueue: ";
    for (int cur = v.front; cur != v.back; cur = (cur + 1)% v.size) {
       ret<< v.elems[cur].dump() << ", ";
    }
    ret << "\n";
  }

  ret << "negFlags : " << disp_bool_array(negFlags)  << "\n"
      << "zeroFlags: " << disp_bool_array(zeroFlags) << "\n";

  // Show content accumulators
  ret << "Accumulators:\n";
  for (int i = 0; i < 6; ++i) {
    ret << "  ACC" << i << ": " << accum[i].dump() << "\n";
  }

  int count = 6;
  ret << "Regfile A, first " << count << " values:\n";
  for (int i = 0; i < count; ++i) {
    ret << "  " << i << ": " << regFileA[i].dump() << "\n";
  }

  ret << "Regfile B, first " << count << " values:\n";
  for (int i = 0; i < count; ++i) {
    ret << "  " << i << ": " << regFileB[i].dump() << "\n";
  }

  return ret;
}


void QPUState::sema_wait(bool stalls, int sema_id) {
  //warn << "sema_wait() stalls: " << stalls << ", sema_id: " << sema_id;
  assert(0 <= sema_id && sema_id < 16);

  if (stalls) {
    if (m_sema_wait == sema_id) return;     // Already waiting for this semaphore
    assert(m_sema_wait == -1);              // One semaphore at a time
    m_sema_wait = sema_id;
  } else {
    if (m_sema_wait == -1) return;          // Already active for this semaphore
    assert(m_sema_wait == sema_id);
    m_sema_wait = -1;
  }
}


/**
 * @brief Detemine if qpu is running
 *
 * @return Return true if qpu is running, false otherwise
 */
bool QPUState::run_waiting() const {
  if (!m_running)              return false;
  if (Mutex::blocks(m_qpu_id)) return false;

  // DMA and semaphore need to be handled in regular flow
  return true;
}


std::string QPUState::dump_runstate() const {
  if (!m_running)              return "halted";
  if (Mutex::blocks(m_qpu_id)) return "waiting mutex";
  if (m_dma_waiting)           return "waiting DMA";

  if (m_sema_wait != -1) {
    std::string ret;
    ret << "stalling semaphore " << m_sema_wait ;
    return ret;
  }

  return "active";
}

} // namespace V3DLib

