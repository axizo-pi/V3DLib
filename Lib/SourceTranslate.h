#ifndef _V3DLIB_SOURCETRANSLATE_H_
#define _V3DLIB_SOURCETRANSLATE_H_
#include "Source/Stmt.h"
#include "Target/instr/Instr.h"

namespace V3DLib {

class ISourceTranslate {
public:
  virtual ~ISourceTranslate() {}

  virtual Instr::List load_var(Var &dst, Expr &e);
  virtual Instr::List store_var(Var dst_addr, Var src) = 0;
  virtual void regAlloc(Instr::List &instrs) = 0;

  /**
   * @brief Process statements which are specific for a platform (`vc4` or `v3d`).
   *
   * Default does nothing.
   *
   * @return true if statement handled, false otherwise
   */
  virtual bool stmt(Instr::List &seq, Stmt::Ptr s) { return false; } 
};

Instr::List add_uniform_pointer_offset(Instr::List &code);
ISourceTranslate &getSourceTranslate();

ISourceTranslate &vc4_SourceTranslate();
ISourceTranslate &v3d_SourceTranslate();

}  // namespace V3DLib

#endif  // _V3DLIB_SOURCETRANSLATE_H_
