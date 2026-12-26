#include "qpu.h"
#include "V3DLib.h"
#include "kernels.h"
#include "helpers.h"  // settings()

using namespace V3DLib;

namespace {

bool done_init = false;

std::unique_ptr<BaseKernel> s_mult_vec;
std::unique_ptr<BaseKernel> s_matrix_add;
std::unique_ptr<BaseKernel> s_sigmoid;

std::unique_ptr<BaseKernel> s_forward_gate_update;


/**
 * =================================================
 * Notes
 * =====
 *
 * 1. **Insight:** Writing to a Float ptr and then using same ptr as input _in the same kernel_
 *    leads to inacurracies. This has most likely to do with the TMU L2 cache.
 */
void forward_gate_update(
  Float::Ptr input,
  Float::Ptr mat,
  Float::Ptr b,
  Float::Ptr result,
  Int row_blocks,
  Int rows 
) {
  Float bias = 0; // Always 0 for this case

  For (Int r = 0, r < (rows >> 4), r++)
    Int first_row = r*16;
    Float rows_16;
    partial::mult_vec_rows(rows_16, mat, input, row_blocks, first_row); 

    Float tmp = rows_16 + *b;
    partial::sigmoid_var(tmp, bias);

    *result = tmp;
    result.inc();
    b.inc();
  End
}

} // anon namespace

namespace qpu {

void init_load() {
  if (done_init) return;

  s_mult_vec           .reset(new BaseKernel(compile(kernel::mult_vec       , settings())));
  s_matrix_add         .reset(new BaseKernel(compile(kernel::matrix_add     , settings())));
  s_sigmoid            .reset(new BaseKernel(compile(kernel::sigmoid        , settings())));
  s_forward_gate_update.reset(new BaseKernel(compile(::forward_gate_update, settings())));

  done_init = true;
}


BaseKernel &mult_vec()            { init_load(); return *s_mult_vec; }  
BaseKernel &matrix_add()          { init_load(); return *s_matrix_add; }  
BaseKernel &sigmoid()             { init_load(); return *s_sigmoid; }  
BaseKernel &forward_gate_update() { init_load(); return *s_forward_gate_update; }  

} // namespace qpu
