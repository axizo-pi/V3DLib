#include "Buffer.h"
#include <sstream>
#include <cassert>

Buffer::Buffer(int rows, int cols) : m_rows(rows) {
  for (int i = 0; i < (int) m_rows.size(); ++i) {
    m_rows[i] = std::vector<int>(cols, 0);
  }
}


Buffer::Buffer(Buffer const &rhs) {
	for (auto const &r : rhs.m_rows) {
		m_rows.push_back(r);
	}
}


void Buffer::clear() {
  for (int i = 0; i < rows(); i++) {
    for (int j = 0; j < cols(); j++) {
      (*this)[i][j] = 0;
    }
  }
}


std::string Buffer::dump_dim() const {
  std::ostringstream s;
  s << "rows: " << m_rows.size() << ", cols: " << m_rows[0].size();

  return s.str();
}


std::string Buffer::dump() const {
  std::ostringstream s;

  for (int i = 0; i < rows(); i++) {
    for (int j = 0; j < cols(); j++) {
      s << (*this)[i][j];
    }
    s << "\n";
  }

  return s.str();
}


Buffer & Buffer::copy_from(Buffer const &rhs, int x, int y) {
  for (int i = 0; i < rhs.rows(); i++) {
    for (int j = 0; j < rhs.cols(); j++) {
      (*this)[y + i][x + j] = rhs[i][j];
    }
  }

  return *this;
}


Buffer &Buffer::operator=(Buffer const &rhs) {
  assert(rows() == rhs.rows());
  assert(cols() == rhs.cols());
  return copy_from(rhs);
}
