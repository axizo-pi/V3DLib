#include "QPUVectors.h"


QPUVectors::QPUVectors(int size, int vec_size) : Parent(size) {
  for (int i = 0; i < size; ++i) {
    (*this)[i].resize(vec_size, 1);
  }
}


QPUVectors::QPUVectors(Sequences const &seqs) : QPUVectors(seqs.rows(), seqs.cols_16()) {
	set(seqs);
}


void QPUVectors::set(Sequences const &seq) {
	assert(size() == seq.size());
	assert(!seq.empty());
	int vec_size = (*this)[0].size();
	assert(vec_size % 16 == 0);
	assert(vec_size >= (int) (seq[0].size()));

  for (int i = 0; i < (int) size(); ++i) {
    (*this)[i].set(seq[i]);
  }
}
