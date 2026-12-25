#include "amatrix.h"
#include "debug.h"
#include "basics.h"
#include <random>
#include <iomanip>  // setw()
#include <sstream>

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
  std::ostringstream ret;
  ret << "(" << size() << ") { ";

	bool multiline = (size() > 16);

	ret << std::defaultfloat;           // Selects shortest representation
  for (int i = 0; i < size(); ++i) {
		if (i > 0) ret << ", ";
		if (multiline && (i % 16 == 0)) ret << "\n    ";

    auto const &e = (*this)[i];
    ret << e;
  }

	if (multiline) ret << "\n  ";
  ret << "}";
  return ret.str();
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


std::string amatrix::dump() const {
	std::string tmp;
	tmp << rows();
	int width = (int) tmp.size();

  std::ostringstream ret;
  ret << "(" << dump_dim() << ") {\n    ";

	ret << std::defaultfloat;           // Selects shortest representation

  for (int r = 0; r < rows(); ++r) {
		ret << setw(width) << r << ": {";

    for (int c = 0; c < cols(); ++c) {
		  if (c > 0) ret << ", ";

      auto const &e = get(r, c);
      ret << e;
		}

	  ret << "}";
		if (r < rows() -1) {
		  ret << ",\n    ";
		}
	}


	ret << "\n  ";
  ret << "}";
  return ret.str();
}
