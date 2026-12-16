#include "matrix.h"
#include "basics.h"
#include "debug.h"
#include <random>

using namespace std;
using namespace V3DLib;

namespace {

// Random number generator for weight initialization
random_device rd;
mt19937 gen(rd());
normal_distribution<double> dist(0.0, 0.1);


/**
 * @brief Matrix-vector multiplication
 */
MAYBE_UNUSED vector<double> matmul(const vector<vector<double>>& m, const vector<double>& v) {
    vector<double> result(m.size(), 0.0);
    for (size_t i = 0; i < m.size(); i++) {
        for (size_t j = 0; j < v.size(); j++) {
            result[i] += m[i][j] * v[j];
        }
    }
    return result;
}


//
// Helper functions
//

double sigmoid(double x) {
    return 1.0 / (1.0 + exp(-x));
}


vector<double> sigmoid(const vector<double>& v) {
  vector<double> result(v.size());
  for (size_t i = 0; i < v.size(); i++) {
    result[i] = sigmoid(v[i]);
  }
  return result;
}


vector<double> tanh_custom(const vector<double>& v) {
    vector<double> result(v.size());
    for (size_t i = 0; i < v.size(); i++) {
        result[i] = tanh(v[i]);
    }
    return result;
}


vector<double> dsigmoid(const vector<double>& v) {
    vector<double> result(v.size());
    for (size_t i = 0; i < v.size(); i++) {
        result[i] = v[i] * (1.0 - v[i]);
    }
    return result;
}


vector<double> dtanh(const vector<double>& v) {
    vector<double> result(v.size());
    for (size_t i = 0; i < v.size(); i++) {
        result[i] = 1.0 - v[i] * v[i];
    }
    return result;
}


/**
 * @brief Gradient clipping
 */
double clip(double value, double min_value, double max_value) {
  return max(min_value, min(value, max_value));
}


vector<double> clip(const vector<double>& v, double min_value, double max_value) {
  vector<double> result(v.size());

  for (size_t i = 0; i < v.size(); i++) {
    result[i] = clip(v[i], min_value, max_value);
  }

  return result;
}


/**
 * @brief Vector concatenation
 */
vector<double> concat(const vector<double>& a, const vector<double>& b) {
  vector<double> result = a;
  result.insert(result.end(), b.begin(), b.end());
  return result;
}

} // anon namespace



//////////////////////////////////////////////////////////////
// Class avec
//////////////////////////////////////////////////////////////

void avec::operator-=(avec const &v) {
  assert(size() == v.size());

  for (int i = 0; i < (int) size(); i++) {
    set(i, (*this)[i] - v[i]);
  }
}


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


Float::Array const &QPUBuffer::arr() const {
	assert(m_arr != nullptr);
	return *m_arr;
}


Float::Array &QPUBuffer::arr() {
	assert(m_arr != nullptr);
	return *m_arr;
}


//////////////////////////////////////////////////////////////
// Class qvec
//////////////////////////////////////////////////////////////

qvec::qvec(int in_size, double init) {
	Log::warn << "qvec ctor";
  assert(in_size > 0);
  assert(in_size % 16 == 0);

	m_size = in_size;
	m_buffer.resize(in_size, init);
}


double qvec::operator[](int index) const {
  return (double) arr()[index];
}	


void qvec::set(int index, double val) {
	//Log::warn << "using qvec::set(" << index << ", " << val << ")";
	arr()[index] = (float) val;
}


//////////////////////////////////////////////////////////////
// Class vec
//////////////////////////////////////////////////////////////

/**
 * @brief Per-element multiplication of vectors
 */
vec vec::mult(vec const &v) const {
  assert(size() == v.size());
  vec ret((int) size(), 0.0);

  for (int i = 0; i < (int) size(); i++) {
    ret[i] = m_buffer[i] * v[i];
  }

  return ret;
}


vec vec::tanh_custom() const {
  vec ret = ::tanh_custom(m_buffer);
  return ret;
}


vec vec::dtanh() const {
  vec ret = ::dtanh(m_buffer);
  return ret;
}


vec vec::sigmoid() const {
  vec ret = ::sigmoid(m_buffer);
  return ret;
}


vec vec::dsigmoid() const {
  vec ret = ::dsigmoid(m_buffer);
  return ret;
}


vec &vec::operator+=(avec const &v) {
  assert(size() == v.size());

  for (int i = 0; i < (int) size(); i++) {
    m_buffer[i] += v[i];
  }

  return *this;
}


vec vec::operator+(avec const &v) const {
  vec ret(*this);
  ret += v;
  return ret;
}


vec &vec::operator-=(vec const &v) {
  assert(size() == v.size());

  for (int i = 0; i < (int) size(); i++) {
    m_buffer[i] -= v[i];
  }

  return *this;
}


vec vec::operator-(vec const &v) const {
  vec ret(*this);
  ret -= v;
  return ret;
}


vec vec::operator*(double val) const {
  vec ret(*this);

  for (int i = 0; i < (int) size(); i++) {
    ret[i] *= val;
  }

  return ret;
}


void vec::clip(double min_value, double max_value) {
  m_buffer = ::clip(m_buffer, min_value, max_value);
}


vec vec::concat(vec const &b) const {
  return ::concat(m_buffer, b.m_buffer);
}


std::string vec::dump() const {
  assert(!m_buffer.empty());
  std::string ret;
  ret << "(" << (int) m_buffer.size() << ") { ";

  for (auto const &e: m_buffer) {
    ret << e << ", ";
  }
  ret << "}";

  return ret;
}


/**
 * @brief Compute loss (Mean squared error for simplicity)
 */
std::pair<vec, double> vec::compute_loss(double target) const {
  vec ret(size(), 0.0);
  double loss = 0.0;

  for (int i = 0; i < size(); i++) {
    double error = m_buffer[i] - target;
    loss += error * error;
    ret[i] = 2.0 * error; // Derivative of MSE
  }

  return {ret, loss};
}


vec operator*(double val, vec const &v) {
  return v * val;
}


//////////////////////////////////////////////////////////////
// Class amatrix
//////////////////////////////////////////////////////////////

/**
 * @brief Initialize with random values
 */
void amatrix::init_random() {
  for (int i = 0; i < rows(); i++) {
    for (int j = 0; j < cols(); j++) {
      set(i, j, dist(gen));
    }
  }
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


void qmatrix::set(int row, int col, double val) {
	assert(0 <= row && row < m_rows);
	assert(0 <= col && col < m_cols);

	arr()[row * m_cols + col] = (float) val;
}



//////////////////////////////////////////////////////////////
// Class matrix
//////////////////////////////////////////////////////////////

void matrix::update_weights(double learning_rate, vec const &df_t, vec const &x_h) {
  for (int i = 0; i < rows(); i++) {
    for (int j = 0; j < cols(); j++) {
      m_buffer[i][j] -= learning_rate * df_t[i] * x_h[j];
    }
  }
}


/**
 * @brief Update layer gradients.
 *
 * I currently don't see a way to reduce this to basic operations.
 * Moved here within `matrix` so that it can be substitured with QPU operations.
 */
vec matrix::update_layout_gradients(vec const &v) {
  vec ret(cols(), 0.0);

  for (int i = 0; i < rows(); i++) {
    for (int j = 0; j < cols(); j++) {
      ret[j] += m_buffer[i][j] * v[i];
    }
  }

  return ret;
}


int matrix::cols() const {
  assert(!m_buffer[0].empty());
  return (int) m_buffer[0].size();
}


std::string matrix::dump_dim() const {
  assert(!m_buffer.empty());
  std::string ret;
  ret << "rows: " << rows() << ", cols: " << cols();
  return ret;
}


std::string matrix::dump() const {
  std::string ret;

  for (int i = 0; i < rows(); i++) {
    for (int j = 0; j < cols(); j++) {
      ret << m_buffer[i][j] << ", ";
    }

    ret << "\n";
  }

  return ret;
}


/**
 * @brief Matrix-vector multiplication
 */
vec matrix::mul(vec const &v) const {
  vec ret(rows(), 0.0);

  for (int i = 0; i < rows(); i++) {
    for (int j = 0; j < v.size(); j++) {
      ret[i] += m_buffer[i][j] * v[j];
    }
  }

  return ret;
}


void matrix::set(int row, int col, double val) {
	m_buffer[row][col] = val;
}
