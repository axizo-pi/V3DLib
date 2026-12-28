#ifndef _RNN_SEQUENCES_H_
#define _RNN_SEQUENCES_H_
#include <vector>

typedef std::vector<float>    Sequence;

struct Sequences : public std::vector<Sequence> {
  using Parent = std::vector<Sequence>;

	void set(float *arr, int num_seqs, int seq_size);
  void add(std::vector<int> const &bits);
};

#endif  // _RNN_SEQUENCES_H_
