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

void forward_gate_update(
	Float::Ptr input,
	Float::Ptr mat,
	Float::Ptr in_b,
	Float::Ptr in_result,
	Int row_blocks,
	Int N
) {
	Float::Ptr result = in_result;
  partial::mult_vec(input, mat, result, row_blocks, N);

	result = in_result;
	Float::Ptr b = in_b;
/*
	partial::matrix_add(tmp, result, b, M);
	result = in_result;
	tmp = in_tmp;
  partial::sigmoid(tmp, bias, result, M);
*/
	Float bias = 0; // Always 0 for this case
	Float tmp = 0;

  For (Int h = 0, h < row_blocks, h++)
		tmp = *result + *b;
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
