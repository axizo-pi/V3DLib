#include "matrix.h"
#include "helpers.h"
#include "basics.h"
#include "Timer.h"
#include "debug.h"

using namespace std;

namespace {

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

vector<double> sigmoid_vec(const vector<double>& v) {
  vector<double> result(v.size());

  for (size_t i = 0; i < v.size(); i++) {
    result[i] = ::sigmoid(v[i]);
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


vector<double> dsigmoid_vec(const vector<double>& v) {
    vector<double> result(v.size());
    for (size_t i = 0; i < v.size(); i++) {
        result[i] = ::dsigmoid(v[i]);
    }
    return result;
}


vector<double> dtanh_vec(const vector<double>& v) {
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
// Class vec
//////////////////////////////////////////////////////////////

/**
 * Timing inconsequential, even if called often
 */
vec::vec(avec const &v) : m_buffer(v.size(), 0.0) {
  //warn << "ctor vec(avec)";
  copy(v);
}


/**
 * @brief Per-element multiplication of vectors
 */
vec vec::mult(vec const &v) const {
  assert(size() == v.size());
  vec ret((int) size(), 0.0);

  for (int i = 0; i < (int) size(); i++) {
    ret.set(i, m_buffer[i] * v[i]);
  }

  return ret;
}


vec vec::tanh_custom() const {
  vec ret = ::tanh_custom(m_buffer);
  return ret;
}


vec vec::dtanh() const {
  vec ret = dtanh_vec(m_buffer);
  return ret;
}


vec vec::sigmoid() const {
  vec ret = sigmoid_vec(m_buffer);
  return ret;
}


vec vec::dsigmoid() const {
  vec ret = dsigmoid_vec(m_buffer);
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
    double tmp = ret[i] * val; // *=
    ret.set(i, tmp);
  }

  return ret;
}


void vec::clip(double min_value, double max_value) {
  m_buffer = ::clip(m_buffer, min_value, max_value);
}


vec vec::concat(vec const &b) const {
  return ::concat(m_buffer, b.m_buffer);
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
    ret.set(i, (float) (2.0 * error)); // Derivative of MSE
  }

  return {ret, loss};
}


vec operator*(double val, vec const &v) {
  return v * val;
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
      double tmp = ret[j] +  m_buffer[i][j] * v[i]; // +=
      ret.set(j, tmp);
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
      double tmp = ret[i] + m_buffer[i][j] * v[j];  // +=
      ret.set(i, tmp);
    }
  }

  return ret;
}


void matrix::set(int row, int col, double val) {
  m_buffer[row][col] = val;
}
