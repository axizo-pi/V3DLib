#include "qmatrix.h"
#include "helpers.h"
#include "Support/Helpers.h"  // resize_16()

using namespace V3DLib;


//////////////////////////////////////////////////////////////
// Class QPUBuffer
//////////////////////////////////////////////////////////////

void QPUBuffer::resize(int in_size, double init) {
  assert(!has_buffer());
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

  m_buffer.resize(in_rows * in_columns, 0.0);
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
  timers.start("qmatrix::mul");
  qvec ret(rows(), 0.0);

  // Using local var's hardly makes a dent in profiling
  auto const &a = arr();
  int i_size    = rows();
  int j_size    = v.size();
  int width     = cols();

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



