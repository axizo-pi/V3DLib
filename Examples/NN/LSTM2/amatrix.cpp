#include "amatrix.h"
#include "debug.h"
#include "basics.h"
#include <random>

using namespace std;

namespace {

// Random number generator for weight initialization
random_device rd;
mt19937 gen(rd());
normal_distribution<double> dist(0.0, 0.1);

}  // anon namespace


//////////////////////////////////////////////////////////////
// Class avec
//////////////////////////////////////////////////////////////

void avec::operator+=(avec const &v) {
  assert(size() == v.size());

  for (int i = 0; i < (int) size(); i++) {
    set(i, (*this)[i] + v[i]);
  }
}


void avec::operator-=(avec const &v) {
  assert(size() == v.size());

  for (int i = 0; i < (int) size(); i++) {
    set(i, (*this)[i] - v[i]);
  }
}


void avec::copy(avec const &v) {
  assert(size() == v.size());

  for (int i = 0; i < (int) size(); i++) {
    set(i, v[i]);
  }
}


std::string avec::dump() const {
  std::string ret;
  ret << "(" << size() << ") { ";

  for (int i = 0; i < size(); ++i) {
    auto const &e = (*this)[i];
    ret << e << ", ";
  }

  ret << "}";
  return ret;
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


void amatrix::update_weights(double learning_rate, avec const &df_t, avec const &x_h) {
  for (int i = 0; i < rows(); i++) {
    for (int j = 0; j < cols(); j++) {
      double tmp = get(i, j) - learning_rate * df_t[i] * x_h[j]; // -=
      set(i, j, tmp);
    }
  }
}
