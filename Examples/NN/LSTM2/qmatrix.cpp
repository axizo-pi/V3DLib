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


qvec::qvec(avec const &v) : qvec(v.size(), 0.0) {
  copy(v);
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


/**
 * Profiling > 2x worse than avec
 */
qvec qvec::operator+(qvec const &v) const {
	//warn << "v: " << v.dump();
	//warn << "this: " << dump();
	//warn << "this buf_cols: " << buf_cols();
	assert(size() == v.size());
	assert(size() % 16 == 0);

	timers.start("qvec+qvec");

  qvec ret(size(), 0.0);
	//to_file("matrix_add.txt", qpu::matrix_add().dump());
	qpu::matrix_add().load(&ret.arr(), &arr(), &v.arr(), buf_cols() / 16).run();

	timers.stop("qvec+qvec");

	// TEST
	qvec vtest;
	if (true) {
    vtest = (*this) + ((avec const &) v);
		if (!same(src(vtest), src(ret), -1, false /*display*/)) {
		  warn << "vtest: " << vtest.dump();
      warn << "ret  : "   << ret.dump();
			assert(false);
		//} else {
		//	warn << "Test qvec+qvec checks out";
		}
	}

  return vtest; //ret;
}


/**
 * Hardly makes a dent in profiling
 */
qvec qvec::operator+(avec const &v) const {
	timers.start("qvec+avec");
  qvec ret(*this);
  (avec &) ret += v;
	timers.stop("qvec+avec");
  return ret;
}


/**
 * Hardly makes a dent in profiling
 */
qvec qvec::sigmoid() const {
	assert(size() % 16 == 0);
	timers.start("sigmoid");

  qvec ret(size(), 0.0);
  qvec bias(size(), 0.0);

  qpu::sigmoid().load(&arr(), &bias.arr(), &ret.arr(), size()/16).run();

	timers.stop("sigmoid");

	// TEST
	qvec vtest;
	if (true) {
    vtest = a_sigmoid();
		if (!same(src(vtest), src(ret), 3, false /*display*/)) {
			assert(false);
		//} else {
		//	warn << "Test qvec::sigmoid checks out";
		}
	}

  return vtest; //ret;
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
  //Log::warn << "using qvec::set(" << index << ", " << val << ")";
  arr()[index] = (float) val;
}


qvec qvec::tanh_custom() const {
  qvec ret(size(), 0.0);

  for (int i = 0; i < size(); i++) {
    ret.set(i, tanh((*this)[i]));
  }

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


double qmatrix::get(int row, int col) const {
  assert(0 <= row && row < m_rows);
  assert(0 <= col && col < m_cols);

  return arr()[row * m_cols + col];
}


void qmatrix::set(int row, int col, double val) {
  assert(0 <= row && row < m_rows);
  assert(0 <= col && col < m_cols);

  arr()[row * m_cols + col] = (float) val;
}


/**
 * @brief Matrix-vector multiplication
 */
qvec qmatrix::mul(avec const &v) const {
  timers.start("qmatrix::mul(avec)");
  qvec ret(rows(), 0.0);

  // Using local var's hardly makes a dent in profiling
  auto const &a = arr();
  int i_size    = rows();
  int j_size    = v.size();
  int width     = buf_cols();

  for (int i = 0; i < i_size; i++) {
    int index = i * width;

    for (int j = 0; j < j_size; j++) {
      ret.set_add(i, a[index] * v[j]);
      index++;
    }
  }

  timers.stop("qmatrix::mul(avec)");
  //warn << "qmatrix::mul(avec) ret: " << ret.dump();
  return ret;
}


qvec qmatrix::mul(qvec const &v) const {
  assert(m_rows > 0);
  assert(m_buf_cols > 0);
  assert((m_buf_cols % 16) == 0);      // Inner dimension must be multiple of 16
  //warn << "mul(qvec) arr: "   << arr().dump();

  timers.start("qmatrix::mul(qvec)");

  qvec v2(rows(), 1.0);
	qmatrix tmp(rows(), cols());
	tmp.arr().fill(0.0f);
  //warn << "mul(qvec) tmp: "   << tmp.arr().dump();

  qvec ret(rows(), 0.0f);
  qpu::mult_vec().load(&v2.arr(), &tmp.arr(), &ret.arr(), m_buf_cols/16, m_rows).run();

  timers.stop("qmatrix::mul(qvec)");

	// TEST
	qvec vtest;
	if (true) {
    vtest = tmp.mul((avec const &) v2);
		if (!same(src(vtest), src(ret), -1, false /*display*/)) {
	    warn << "mul(qvec) v: "   << v.dump();
			warn << "ret: "   << ret.dump();
			warn << "vtest 1: " << vtest.dump();
			assert(false);
		//} else {
		//	warn << "mul(qvec) test checks out";
		}
	}

  return vtest; //ret;
}


void forward_gate_update(qvec &ret, qmatrix const &W, qvec const &x, qvec const &b) {
	//warn << "forward_gate_update W: " << W.dump_dim() << ", x: " << x.dump_dim();
	//warn << "forward_gate_update b: " << b.dump_dim();

	qvec ret2(x.size(), 0.0);

	timers.start("forward_gate_update qpu");

	qpu::forward_gate_update().load(
	  &x.arr(), &W.arr(), &b.arr(), &ret2.arr(), W.buf_cols()/16, x.size()
	).run();

	timers.stop("forward_gate_update qpu");

	if (true) {
  	timers.start("forward_gate_update steps");
    ret = (W.mul(x) + b).sigmoid();
	  timers.stop("forward_gate_update steps");

	  //warn << "ret : " << ret.dump();
	  //warn << "ret2: " << ret2.dump();
		//assert(same(src(ret), src(ret2), -1, true /*display*/));
	}
}

