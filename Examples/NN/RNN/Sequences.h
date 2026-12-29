#ifndef _RNN_SEQUENCES_H_
#define _RNN_SEQUENCES_H_
#include <vector>
#include <string>

typedef std::vector<int>   Bits;
typedef std::vector<float> Sequence;

Bits operator+(Bits const &lhs, Bits const &rhs);
Bits int_to_bits(int val, int num_bits);
std::string dump(Bits const &bits);


struct Sequences : public std::vector<Sequence> {
  using Parent = std::vector<Sequence>;

	int rows() const { return (int) size(); }
	int cols() const;
	int rows_16() const;
	int cols_16() const;

	void set(float *arr, int num_seqs, int seq_size);
  void add(Bits const &bits);
};

#endif  // _RNN_SEQUENCES_H_
