#ifndef _RNN_QPUVECTORS_H_
#define _RNN_QPUVECTORS_H_
#include "Sequences.h"
#include "matrix.h"
#include <vector>

struct QPUVectors: public std::vector<qpu::vector> {
  using Parent = std::vector<qpu::vector>;

  QPUVectors(int size, int vec_size);
  QPUVectors(Sequences const &seqs);

private:
	void set(Sequences const &seq);
};

#endif  // _RNN_QPUVECTORS_H_
