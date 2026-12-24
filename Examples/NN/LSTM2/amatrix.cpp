#include "amatrix.h"
#include "debug.h"
#include "basics.h"
#include <random>

using namespace std;

namespace {

//
// Random number generator for weight initialization
//

// For random start
random_device rd;
mt19937 gen(rd());

// For fixed seed
//default_random_engine gen{0ul};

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

std::string avec::dump_dim() const {
  std::string ret;
  ret << "size: " << size();

	if (buf_cols() != -1) {
		ret << ", buf size: " << buf_cols();
	}
  return ret;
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


std::string amatrix::dump_dim() const {
  std::string ret;
  ret << "rows: " << rows() << ", cols: " << cols();

	if (buf_cols() != cols()) {
    ret << ", buf_cols: " << buf_cols();
	}
  return ret;
}
