#ifndef _V3DLIB_EMULATOR_DEBUGGER_H_
#define _V3DLIB_EMULATOR_DEBUGGER_H_
#include "Target/instr/Instr.h"
#include "QPUState.h"

namespace V3DLib {

class State;

class Debugger {
public:
  Debugger(State &state, Target::Instr::List const &instrs) : m_state(state), m_instrs(instrs) {}

  void step(int qpu_num, int numQPUs);
  void add_breakpoint(int line);

private:
  State &m_state;
  Target::Instr::List const &m_instrs;

  bool do_step         = false;
  bool disp_sema       = false;
  bool disp_vpm        = false;
  bool disp_qpu_state  = false;

  std::vector<int> m_breakpoint;
  bool breakpoint_present(int line) const;
  std::string show_breakpoints() const;

  std::vector<int> m_heap_view;
  void add_heapview(int addr);
  std::string show_heapviews() const;
  std::string show_heap(int addr) const;

  std::string show_help() const;

  // Support routines
  bool vector_present(std::vector<int> const &v, int val) const;
  bool vector_add(std::vector<int> &v, int val);
  void vector_remove(std::vector<int> &v, int val, const char *label);
  int read_int(std::stringstream &ss, bool show_error = true);

  // Display and Action routines
  std::string show_state() const;
  std::string cur_instr_block(int cur_pc, int lines_after = 2) const;
  void handle_input(QPUState const &s, int numQPUs, bool &do_step, bool &do_loop);
};

} // namespace V3DLib

#endif // _V3DLIB_EMULATOR_DEBUGGER_H_
