#include "matrix.h"
#include "basics.h"
#include "debug.h"
#include <random>

using namespace std;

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


// Gradient clipping as mentioned in the blog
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

} // anon namespace


/**
 * @brief Vector concatenation
 *
 * TODO: Remove the need for this
 */
vector<double> concat(const vector<double>& a, const vector<double>& b) {
  vector<double> result = a;
  result.insert(result.end(), b.begin(), b.end());
  return result;
}


vec concat_vec(const vec &a, const vec &b) {
  vec result(a.size() + b.size(), 0.0);
  int i = 0;

  for (int j = 0; j < (int) a.size(); ++j ) {
    result[i++] = a[j];
  }

  for (int j = 0; j < (int) b.size(); ++j ) {
    result[i++] = b[j];
  }

  return result;
}  


/**
 * @brief Per-element multiplication of vectors
 */
vec vec::mult(vec const &v) const {
  assert(size() == v.size());
  vec ret((int) size(), 0.0);

  for (int i = 0; i < (int) size(); i++) {
    ret[i] = (*this)[i] * v[i];
  }

  return ret;
}


vec vec::tanh_custom() const {
  vec ret = ::tanh_custom(v());
  return ret;
}


vec vec::dtanh() const {
  vec ret = ::dtanh(v());
  return ret;
}


vec vec::sigmoid() const {
  vec ret = ::sigmoid(v());
  return ret;
}


vec vec::dsigmoid() const {
  vec ret = ::dsigmoid(v());
  return ret;
}


vec &vec::operator+=(vec const &v) {
  assert(size() == v.size());

  for (int i = 0; i < (int) size(); i++) {
    (*this)[i] += v[i];
  }

  return *this;
}


vec vec::operator+(vec const &v) const {
  assert(size() == v.size());
  vec ret((int) size(), 0.0);

  for (int i = 0; i < (int) size(); i++) {
    ret[i] = (*this)[i] + v[i];
  }

  return ret;
}


void vec::clip(double min_value, double max_value) {
  v() = ::clip(v(), min_value, max_value);
}


vec vec::operator=(vec const &v) {
  resize(v.size());

  for (int i = 0; i < (int) size(); i++) {
    (*this)[i] += v[i];
  }

  return *this;
}


void vec::concat(vec const & b) {
  v() = ::concat(v(), b.v());
}


std::string vec::dump() const {
  assert(!empty());
  std::string ret;
  ret << "{ ";

  for (auto const &e: *this) {
    ret << e << ", ";
  }
  ret << "}";

  return ret;
}


double matrix::get(int row, int col) const {
  Parent &p = (Parent &) *this;
  return p[row][col];
}


void matrix::update_weights(double learning_rate, vec const &df_t, vec const &x_h) {
  Parent &p = (Parent &) *this;

  for (int i = 0; i < rows(); i++) {
    for (int j = 0; j < cols(); j++) {
      p[i][j] -= learning_rate * df_t[i] * x_h[j];
    }
  }
}


int matrix::cols() const {
  Parent const &p = (Parent const &) *this;
  return (int) p[0].size();
}


std::string matrix::dump_dim() const {
  assert(!empty());
  std::string ret;
  ret << "rows: " << rows() << ", cols: " << cols();
  return ret;
}


std::string matrix::dump() const {
  Parent &p = (Parent &) *this;

  std::string ret;

  for (int i = 0; i < rows(); i++) {
    for (int j = 0; j < cols(); j++) {
      ret << p[i][j] << ", ";
    }

    ret << "\n";
  }

  return ret;
}


/**
 * @brief Initialize with random values
 */
void matrix::init_random() {
  Parent &p = (Parent &) *this;

  for (int i = 0; i < rows(); i++) {
    for (int j = 0; j < cols(); j++) {
      p[i][j] = dist(gen);
    }
  }
}


/**
 * @brief Matrix-vector multiplication
 */
vec matrix::mul(vec const &v) const {
  //Parent &p = (Parent &) *this;
  //vec ret = ::matmul(p, v.v());

  vec ret(rows(), 0.0);

  for (int i = 0; i < rows(); i++) {
    for (int j = 0; j < v.size(); j++) {
      ret[i] += get(i, j) * v[j];
    }
  }

  return ret;
}
