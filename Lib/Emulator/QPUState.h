#ifndef _V3DLIB_EMULATOR_QPUSTATE_H_
#define _V3DLIB_EMULATOR_QPUSTATE_H_
#include "EmuSupport.h"
#include "DMAAddr.h"
#include "Target/instr/Instr.h"

namespace V3DLib {

class State;

/**
 * @brief Very simple queue containing N elements of type T
 */
template <int N, typename T> struct Queue {
  const int size = N;

  T elems[N+1];
  int front;
  int back;
  Queue() { front = back = 0; }
  bool isEmpty() const { return front == back; }
  bool isFull() const { return ((back+1) % size) == front; }
  void enq(T elem) { elems[back] = elem; back = (back+1) % size; }
  T* first() { return &elems[front]; }
  void deq() { front = (front+1) % size; }
};


class SFU {
public:
  bool writeReg(Reg dest, Vec v);
  void upkeep(Vec &r4);

private:
  Vec value;       // Last result of SFU unit call
  int timer = -1;  // Number of cycles to wait for SFU result.
};


/**
 * @brief State of a single QPU.
 */
struct QPUState {
private:
  int  m_qpu_id  = 0;
  int  m_pc = 0;               // Program counter
  bool m_running = false;      // True if QPU active, false if halted (stopped running)
  bool m_dma_waiting = false;  // True if DMA store/load waits
  int  m_sema_wait   = -1;     // if >= 0, the semaphore that the qpu is waiting upon

public:  
  QPUState();
  ~QPUState();

  void init(int maxReg);
  void upkeep(State &state);

  void qpu_id(int id)         { m_qpu_id = id; }
  int  qpu_id() const         { return m_qpu_id; }
  int  pc() const             { return m_pc; }
  void pc_inc()               { m_pc++; }
  bool running() const        { return m_running; }
  void halt()                 { m_running = false; }
  void dma_waiting(bool val)  { m_dma_waiting = val; }
  void sema_wait(bool stalls, int sema_id);
  bool sema_waiting(int sema_id) const { return m_sema_wait == sema_id; }
  bool waiting() const        { return m_dma_waiting || m_sema_wait >= 0; }
  bool run_waiting() const;

  std::string dump(Reg const &reg) const;
  std::string dump(int index = -1) const;
  std::string dump_runstate() const;

// TODO combine in structs
//private:
  int nextUniform = -2;                // Pointer to next uniform to read
  Seq<Vec> loadBuffer = 8;             // Load buffer for loads via TMU, 8 is initial size

  Vec* regFileA = nullptr;             // Register file A
  int sizeRegFileA = 0;                // (and size)
  Vec* regFileB = nullptr;             // Register file B
  int sizeRegFileB = 0;                // (and size)

  Vec accum[6];                        // Accumulator registers
  bool negFlags[NUM_LANES];            // Negative flags
  bool zeroFlags[NUM_LANES];           // Zero flags

  int readPitch = 0;                   // Read pitch
  int writeStride = 0;                 // Write stride

  DMAAddr dmaLoad;                     // DMA load address
  DMAAddr dmaStore;                    // DMA store address
  DMALoadReq dmaLoadSetup;             // DMA load setup register
  DMAStoreReq dmaStoreSetup;           // DMA store setup register
  Queue<2, VPMLoadReq> vpmLoadQueue;   // VPM load queue
  VPMStoreReq vpmStoreSetup;           // VPM store setup

  SFU sfu;

  // Delayed branch support
  const int MAX_JUMP_COUNT = 4;
  bool      m_take_jump    = false;
  int       m_jump_count   = 0;
  int       m_jump_offset  = 0;
};

} // namespace V3DLib

#endif  // _V3DLIB_EMULATOR_QPUSTATE_H_
