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
 * 1. Usage of TMU r/w (v3d) within loop might be causing problems with cache.
 *    What happened, is that after read, ptr returned garbage.
 *    Sometimes it works perfectly.
 */
MAYBE_UNUSED void forward_gate_update(
	Float::Ptr input,
	Float::Ptr mat,
	Float::Ptr in_b,
	Float::Ptr in_result,
	Int row_blocks,
	Int N
) {
	Float::Ptr result  = in_result;

	// Note 1: Tried using a temp result here, to avoid result ptr r/w.
	//         Did not improve anything, convergence got worse.
  partial::mult_vec(input, mat, result, row_blocks, N);

	result = in_result;
	Float::Ptr b = in_b;

	Float bias = 0; // Always 0 for this case
	Float tmp = 0;

  For (Int h = 0, h < (N >> 4), h++)
		tmp = *result + *b;
	  partial::sigmoid_var(tmp, bias);

		*result = tmp;
	  result.inc();
	  b.inc();
	End
}


/**
 * =================================================
 * Notes
 * =====
 *
 * 1. **Insight:** Writing to a Float ptr and then using same ptr as input _in the same kernel_
 *    leads to inacurracies. This has most likely to do with the TMU L2 cache.
 */
void forward_gate_update_2(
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

  //s_forward_gate_update.reset(new BaseKernel(compile(::forward_gate_update, settings())));
  s_forward_gate_update.reset(new BaseKernel(compile(::forward_gate_update_2, settings())));

	done_init = true;
}


BaseKernel &mult_vec()            { init_load(); return *s_mult_vec; }	
BaseKernel &matrix_add()          { init_load(); return *s_matrix_add; }	
BaseKernel &sigmoid()             { init_load(); return *s_sigmoid; }	
BaseKernel &forward_gate_update() { init_load(); return *s_forward_gate_update; }	

} // namespace qpu
