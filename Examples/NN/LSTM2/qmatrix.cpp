#include "qmatrix.h"
#include "helpers.h"
#include "qpu.h"
#include "Support/Helpers.h"  // resize_16()
#include "Support/dump.h"     // same()

using namespace V3DLib;

namespace {

FloatArrayAdapter src(qvec const &a) {
  return FloatArrayAdapter(a.arr(), 1, a.size());
}

FloatArrayAdapter src(qmatrix const &m) {
  return FloatArrayAdapter(m.arr(), m.rows(), m.cols());
}

}  // anon namespace


//////////////////////////////////////////////////////////////
// Class QPUBuffer
//////////////////////////////////////////////////////////////

void QPUBuffer::resize(int in_size, double init) {
  assert(!has_buffer());
  m_size = in_size;
  m_arr.reset(new Float::Array(in_size));

  auto &p = *m_arr;
  for (int i = 0; i < in_size; ++i) {
    p[i] = (float) init;
  }
}


//////////////////////////////////////////////////////////////
// Class qvec
//////////////////////////////////////////////////////////////

qvec::qvec(int in_size, double init) {
  //Log::warn << "qvec ctor";
  assert(in_size > 0);

  m_size = in_size;

  int buf_size = resize_16(in_size);
  m_buffer.resize(buf_size, init);
}


/**
 * Timing insignificant.
 */
qvec::qvec(avec const &v) : qvec(v.size(), 0.0) {
  copy(v);
}


/**
 * 14x faster than ctor(avec). Timing insignificant anyway
 */
qvec::qvec(qvec const &v) : qvec(v.size(), 0.0) {
  arr().copyFrom(v.arr());
}


float qvec::operator[](int index) const {
  return m_buffer.get(index);
}  


qvec &qvec::operator+=(qvec const &v) {
  assert(size() == v.size());

  for (int i = 0; i < (int) size(); i++) {
    arr()[i] += (float) v[i];
  }

  return *this;
}


qvec qvec::operator+(qvec const &v) const {
  qvec ret(*this);
  ret += v;
  return ret;
}


/**
 * Hardly makes a dent in profiling
 */
qvec qvec::operator+(avec const &v) const {
  qvec ret(*this);
  (avec &) ret += v;
  return ret;
}


/**
 * Hardly makes a dent in profiling
 */
qvec qvec::sigmoid() const {
  qvec result(size(), 0.0);

  for (int i = 0; i < size(); i++) {
    result.set(i, ::sigmoid((*this)[i]));
  }

  return result;
}


/**
 * Hardly makes a dent in profiling
 */
qvec qvec::a_sigmoid() const {
  timers.start("a_sigmoid");
  qvec result(size(), 0.0);

  for (int i = 0; i < size(); i++) {
    result.set(i, ::sigmoid((*this)[i]));
  }

  timers.stop("a_sigmoid");

  return result;
}


qvec qvec::dsigmoid() const {
  qvec result(size(), 0.0);

  for (int i = 0; i < size(); i++) {
    result.set(i, ::dsigmoid((*this)[i]));
  }

  return result;
}


/**
 * @brief Per-element multiplication of vectors
 */
qvec qvec::mult(avec const &v) const {
  assert(size() == v.size());
  qvec ret((int) size(), 0.0);

  for (int i = 0; i < (int) size(); i++) {
    ret.set(i, arr()[i] * v[i]);
  }

  return ret;
}


void qvec::set(int index, double val) {
  arr()[index] = (float) val;
}


qvec qvec::tanh_custom() const {
  timers.start("qvec::tanh");
  qvec ret(size(), 0.0);

  for (int i = 0; i < size(); i++) {
    ret.set(i, tanh((*this)[i]));
  }

  timers.stop("qvec::tanh");
  return ret;
}


qvec qvec::dtanh() const {
  qvec ret(size(), 0.0);

  for (int i = 0; i < size(); i++) {
    ret.set(i, ::dtanh((*this)[i]));
  }

  return ret;
}


qvec qvec::concat(qvec const &v) const {
  qvec ret(size() + v.size(), 0.0);
  int index = 0;

  for (int i = 0; i < size(); i++) {
    ret.set(index++, (*this)[i]);
  }

  for (int i = 0; i < v.size(); i++) {
    ret.set(index++, v[i]);
  }

  return ret;
}


//////////////////////////////////////////////////////////////
// Class qmatrix
//////////////////////////////////////////////////////////////

qmatrix::qmatrix(int in_rows, int in_columns) {
  assert(in_rows * in_columns % 16 ==0);
  m_rows = in_rows;
  m_cols = in_columns;
  m_buf_cols = resize_16(in_columns);

  m_buffer.resize(in_rows * m_buf_cols, 0.0);
}


float qmatrix::get(int row, int col) const {
  assert(0 <= row && row < m_rows);
  assert(0 <= col && col < m_cols);
  assert(m_buf_cols != -1);

  return arr()[row * m_buf_cols + col];
}


void qmatrix::set(int row, int col, double val) {
  assert(0 <= row && row < m_rows);
  assert(0 <= col && col < m_cols);

  arr()[row * m_cols + col] = (float) val;
}


/**
 * @brief Retrieve the i-th column as a vector
 */
qvec qmatrix::col(int i) const {
  assert(0 <= i && i < cols());
  qvec ret(rows(), 0.0);

  for (int r = 0; r < rows(); r++) {
    ret.set(r, get(r, i));
  }

  return ret;
}


/**
 * @brief natrix-vec multiplication, with matrix transposed inline
 *        
 */
qvec qmatrix::mul_t(avec const &v) const {
  assert(rows() == v.size());
  qvec ret(rows(), 0.0);
  int hidden_size = rows();

  for (int r = 0; r < hidden_size; r++) {
    float tmp = 0;

    for (int c = 0; c < hidden_size; c++) {
      tmp += get(c, r) * v[c];
    }

    ret.set(r, tmp);
  }

  return ret;
}


/**
 * @brief Matrix-vector multiplication
 */
qvec qmatrix::mul(avec const &v) const {
  timers.start("qmatrix::mul");
  qvec ret(rows(), 0.0);

  // Using local var's hardly makes a dent in profiling
  auto const &a = arr();
  int i_size    = rows();
  int j_size    = v.size();
  int width     = buf_cols(); // IDIOT! was cols(). What a waste of my life

  for (int i = 0; i < i_size; i++) {
    int index = i * width;

    for (int j = 0; j < j_size; j++) {
      ret.set_add(i, a[index] * v[j]);
      index++;
    }
  }

  timers.stop("qmatrix::mul");
  return ret;
}


qvec qmatrix::mul(qvec const &v) const {
  assert(m_rows > 0);
  assert(m_buf_cols > 0);
  assert((m_buf_cols % 16) == 0);      // Inner dimension must be multiple of 16

  timers.start("qmatrix::mul(qvec)");

  qvec ret(rows(), 0.0f);
  qpu::mult_vec().load(&v.arr(), &arr(), &ret.arr(), m_buf_cols/16, m_rows).run();

  timers.stop("qmatrix::mul(qvec)");

  // TEST
  qvec vtest;
  if (false) {
    // Adds 80 seconds to runtime for 300 epochs

    vtest = mul((avec const &) v);
    if (!::same(src(vtest), src(ret), -1, false /*display*/)) {
      //warn << "mul(qvec) v: "   << v.dump();
      //warn << "v:    "   << v.dump_dim();
      //warn << "this: "   << dump_dim();
      warn << "ret: "   << ret.dump();
      warn << "vtest: " << vtest.dump();
      assert(false);
    //} else {
    //  warn << "mul(qvec) test checks out";
    }
  }

  return ret;
}


/**
 * @brief Calculates a forward gate step within a single kernel.
 *
 * The calculation in constituent steps is:
 *
 *    qvec ret = (W.mul(x) + b).sigmoid();
 */
void forward_gate_update(qvec &ret, qmatrix const &W, qvec const &x, qvec const &b) {
  assert(W.cols() == x.size());
  assert(W.rows() % 16 == 0);
  timers.start("forward_gate_update qpu");

  qpu::forward_gate_update().load(
    &x.arr(), &W.arr(), &b.arr(), &ret.arr(), W.buf_cols()/16, x.size()
  ).run();

  timers.stop("forward_gate_update qpu");

  if (false) {  // Working!
    timers.start("forward_gate_update steps");
    qvec vtest = (W.mul(x) + b).sigmoid();
    timers.stop("forward_gate_update steps");

    if (!same(src(ret), src(vtest), /* 23 */ 2, false)) {
      warn << "forward_gate_update:\n"
           //<< "  W    : " << W.dump_dim() << "\n"
           << "  x    : " << x.dump()     << "\n"
           << "  b    : " << b.dump()     << "\n"
           << "  vtest: " << vtest.dump() << "\n"
           << "  ret  : " << ret.dump();
      assert(false);
    //} else {
    //  warn << "forward_gate_update checks out";
    }
  }
}


void update_weights(qmatrix &W, double learning_rate, qvec const &df_t, qvec const &x_h) {
  qmatrix W_test(W);
  timers.start("qmatrix::update_weights");

  // Paranoia: Worked on first go, something must be wrong
  qpu::update_weights().load(
    &W.arr(),
    &df_t.arr(),
    &x_h.arr(),
    (float) learning_rate,
    W.buf_cols(),
    W.rows()
  ).run(); 

  timers.stop("qmatrix::update_weights");

  // TEST
  if (false) { // Working
    W_test.update_weights(learning_rate, (avec &) df_t, (avec &) x_h);
    assert(same(src(W), src(W_test), -1, false));
  }
}

namespace {

#if 0
/**
 * Original loop, kept for reference for when input_size becomes > 1
 */
void a_gradient_previous_hidden_state(
  qvec &dx_t,
  qvec &dh_prev,
  qmatrix const &Wf, qvec &df_t,
  qmatrix const &Wi, qvec &di_t,
  qmatrix const &Wc, qvec &dc_tilde,
  qmatrix const &Wo, qvec &do_t,
  int input_size
) {
  int hidden_size = Wf.rows();

  for (int i = 0; i < hidden_size; i++) {
    for (int j = 0; j < input_size; j++) {
      //dx_t[j] +=
      float tmp =  Wf.get(i, j) * df_t[i]     + Wi.get(i, j) * di_t[i] + 
                  Wc.get(i, j) * dc_tilde[i] + Wo.get(i, j) * do_t[i];

      dx_t.set_add(j, tmp);
    }

    for (int j = 0; j < hidden_size /*sic*/; j++) {
      //dh_prev[j] +=
      float tmp  = Wf.get(i, j + input_size) * df_t[i] + 
                  Wi.get(i, j + input_size) * di_t[i] + 
                  Wc.get(i, j + input_size) * dc_tilde[i] + 
                  Wo.get(i, j + input_size) * do_t[i];

      dh_prev.set_add(j, tmp);
    }
  }
}
#endif


MAYBE_UNUSED bool same(float a, float b, int in_bit = -1) {
  int bit = bit_diff(a, b, in_bit);
  if (bit == -1) return true;

    cerr << "same float diff in bit: " << bit << ", "
         << "a: " << a << ", " << "b: " << b;

    return false;
}


void a_gradient_previous_hidden_state(
  qvec &dx_t,
  qvec &dh_prev,
  qmatrix const &Wf, qvec &df_t,
  qmatrix const &Wi, qvec &di_t,
  qmatrix const &Wc, qvec &dc_tilde,
  qmatrix const &Wo, qvec &do_t
) {
/*
  static bool showed = false;
  if (!showed) {
    warn << "hidden_size: "   << hidden_size 
         << ", Wf dim: "      << Wf.dump_dim()
         << ", df_t dim: "    << df_t.dump_dim()
         << ", dh_prev dim: " << dh_prev.dump_dim();

    showed = true;
  }
*/
  //timers.start("a_gradient_previous_hidden_state dot");

  // Approximately 60% slower than cumulative inner loop
  float tmp2 = Wf.col(0) * df_t
             + Wi.col(0) * di_t
             + Wc.col(0) * dc_tilde
             + Wo.col(0) * do_t;

  dx_t.set(0, tmp2);

  // Comparison dot-product calc with inner loop, now defunct.
  // Values diverged with increasing epochs
  //assert(same(tmp2, dx_t[0], 17));

  //timers.stop("a_gradient_previous_hidden_state dot");

  timers.start("a_gradient_previous_hidden_state mult");

  // About 8% better than loop (now defunct)
  dh_prev = Wf.mul_t(df_t)
          + Wi.mul_t(di_t)
          + Wc.mul_t(dc_tilde)
          + Wo.mul_t(do_t);

  timers.stop("a_gradient_previous_hidden_state mult");

  // bit_diff == 17 still looked OK, 20 is significantly diverging
  //assert(same(src(tmp3), src(dh_prev), 20, false));
/*
  warn << "dh_prev: " << dh_prev.dump() << "\n"
       << "tmp3   : " << tmp3.dump();
*/
}

} // anon namespace


/**
 * @brief Gradient with respect to previous hidden state and input
 */
void gradient_previous_hidden_state(
  qvec &dx_t,
  qvec &dh_prev,
  qmatrix const &Wf, qvec &df_t,
  qmatrix const &Wi, qvec &di_t,
  qmatrix const &Wc, qvec &dc_tilde,
  qmatrix const &Wo, qvec &do_t,
  int input_size
) {
  assert(input_size == 1);  // Warn me when this changes

  a_gradient_previous_hidden_state(
    dx_t,
    dh_prev,
    Wf, df_t,
    Wi, di_t,
    Wc, dc_tilde,
    Wo, do_t
  );
}  
