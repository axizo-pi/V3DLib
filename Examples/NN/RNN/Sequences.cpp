#include "Sequences.h"

void Sequences::set(float *arr, int num_seqs, int seq_size) {
  resize(num_seqs);

  for (int i = 0; i < num_seqs; ++i) {
    (*this)[i].resize(seq_size);

    for (int j = 0; j < seq_size; ++j) {
      (*this)[i][j] = arr[i*seq_size + j];
    }
  }
}


void Sequences::add(std::vector<int> const &bits) {
	Sequence s(bits.size());

  for (int j = 0; j < (int) bits.size(); ++j) {
    s[j] = (float) bits[j];
  }

	push_back(s);
}
