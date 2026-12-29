#include "Sequences.h"
#include "Support/Helpers.h"   // resize_16()
#include "Log.h"
#include <cassert>

using namespace Log;

Bits operator+(Bits const &lhs, Bits const &rhs) {
	Bits ret(lhs);
	ret.insert( ret.end(), rhs.begin(), rhs.end() );
	return ret;
}


Bits int_to_bits(int val, int num_bits) {
	assert(num_bits > 0);
	Bits ret;

	for (int i = 0; i < num_bits; i++) {
		ret.push_back((val & (1 << i))?1:0);
  }

	return ret;
}	


std::string dump(Bits const &bits) {
	std::string ret;
	for (int i = (int) (bits.size() - 1); i >= 0; i--) {
		ret << (bits[i]?"1":"0");
  }
	return ret;
}


int Sequences::cols() const {
	assert(!empty());
	return (int) (*this)[0].size();
}


int Sequences::rows_16() const {
	int ret = V3DLib::resize_16(rows());
	//warn << "rows: " << rows() << ", rows_16: " << ret;
	return ret;
}


int Sequences::cols_16() const {
	int ret = V3DLib::resize_16(cols());
	//warn << "rows: " << cols() << ", cols_16: " << ret;
	return ret;
}


void Sequences::set(float *arr, int num_seqs, int seq_size) {
  resize(num_seqs);

  for (int i = 0; i < num_seqs; ++i) {
    (*this)[i].resize(seq_size);

    for (int j = 0; j < seq_size; ++j) {
      (*this)[i][j] = arr[i*seq_size + j];
    }
  }
}


void Sequences::add(Bits const &bits) {
	Sequence s(bits.size());

  for (int j = 0; j < (int) bits.size(); ++j) {
    s[j] = (float) bits[j];
  }

	push_back(s);
}
