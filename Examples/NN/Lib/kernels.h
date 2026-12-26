#ifndef _INCLUDE_RNN_KERNELS
#define _INCLUDE_RNN_KERNELS
#include "Kernel.h"
#include "Source/Float.h"

namespace partial {

using namespace V3DLib;

void matrix_add(Float::Ptr &ret, Float::Ptr &lhs, Float::Ptr &rhs, Int &N);

void mult_vec_rows(
	Float      &result,
	Float::Ptr &in_mat,
	Float::Ptr &in_vec,
	Int &block_cols,
	Int &first_row
);

void mult_vec_2(Float::Ptr &input, Float::Ptr &mat, Float::Ptr &result, Int &M, Int &N);

void mult_vec(Float::Ptr &input, Float::Ptr &mat, Float::Ptr &result, Int &M, Int &N);
void sigmoid_var(Float &x, Float &bias);
void sigmoid(Float::Ptr &in, Float::Ptr &bias, Float::Ptr &out, Int &N);

}  // namespace partial

namespace kernel {

using namespace V3DLib;

void mult_vec_partial(Float::Ptr &input, Float::Ptr &mat, Float::Ptr &result, Int &M, Int &N);
void clip_partial(Float &val, Float &clip_min, Float &clip_max);
void max_partial(Float::Ptr &rhs, Float &result, Int &col_size);
void softmax_partial(Float::Ptr &lhs, Float &max, Int &col_size);

void sigmoid(Float::Ptr in, Float::Ptr bias, Float::Ptr out, Int N);
void dsigmoid(Float::Ptr in, Float::Ptr out, Int N);
void tanh(Float::Ptr in, Float::Ptr out, Int N);
void dtanh(Float::Ptr in, Float::Ptr out, Int N);
void ln(Float::Ptr in, Float::Ptr out, Int N);
void mul_element(Float::Ptr out, Float::Ptr lhs, Float::Ptr rhs, Int N);
void matrix_add(Float::Ptr ret, Float::Ptr lhs, Float::Ptr rhs, Int N);
void matrix_sub(Float::Ptr ret, Float::Ptr lhs, Float::Ptr rhs, Int N);
void mul_float(Float::Ptr ret, Float::Ptr lhs, Float val, Int N);
void mul_float_self(Float::Ptr lhs, Float val, Int N);
void matrix_add_self(Float::Ptr lhs, Float::Ptr rhs, Int N);
void matrix_sub_self(Float::Ptr lhs, Float::Ptr rhs, Int N);
void mult_vec(Float::Ptr input, Float::Ptr mat, Float::Ptr result, Int M, Int N);
void mult_matrix(Float::Ptr ret, Float::Ptr lhs, Float::Ptr rhs, Int lhs_rows, Int inner, Int rhs_cols);
void mult_matrix_col(Float::Ptr ret, Float::Ptr lhs, Float::Ptr rhs, Int lhs_rows, Int inner, Int rhs_cols);
void mult_matrix_t(Float::Ptr in_ret, Float::Ptr lhs, Float::Ptr rhs, Int lhs_rows, Int inner, Int rhs_rows);
void mult_vec_transposed(Float::Ptr input, Float::Ptr mat, Float::Ptr result, Int M, Int N);
void outer_product(Float::Ptr ret, Float::Ptr left, Float::Ptr right, Int N, Int M);
void outer_add(Float::Ptr ret, Float::Ptr left, Float::Ptr right, Int N, Int M);
void outer_add_rows(Float::Ptr ret, Float::Ptr lhs, Float::Ptr rhs, Int lhs_rows, Int lhs_cols, Int rhs_cols);
void vector_sub(Float::Ptr left, Float::Ptr right, Float::Ptr out, Int N);
void vector_add(Float::Ptr left, Float::Ptr right, Float::Ptr out, Int N);
void max_row(Float::Ptr ret, Float::Ptr in_rhs, Int rows, Int cols);
void softmax(Float::Ptr lhs, Float max, Int cols);
void softmax_rows(Float::Ptr in_lhs, Float::Ptr in_max, Int rows, Int cols);
void clip(Float::Ptr in, Float::Ptr out, Int N, Float clip_value);

} // namespace kernel

#endif //  _INCLUDE_RNN_KERNELS
