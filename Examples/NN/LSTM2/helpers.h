#ifndef _NN_LSTM2_HELPERS_H_
#define _NN_LSTM2_HELPERS_H_
#include <cmath>

inline double sigmoid(double x) { return 1.0 / (1.0 + std::exp(-x)); }
inline double dsigmoid(double v) { return v * (1.0 - v); }
inline double dtanh(double v) { return 1.0 - v * v; }

#endif  // _NN_LSTM2_HELPERS_H_
