#ifndef _NN_LSTM2_LSTMCELL_H_
#define _NN_LSTM2_LSTMCELL_H_
#include "matrix.h"
#include "qmatrix.h"
#include <tuple>

/**
 * @brief LSTM Cell implementation
 */
class LSTMCell {
private:
  int input_size;
  int hidden_size;
    
  // Weights and biases
  qmatrix Wf;     // Forget gate weights
  qvec    bf;     // Forget gate bias
  qmatrix Wi;     // Input gate weights
  qvec    bi;     // Input gate bias

  qmatrix Wc;     // Cell state candidate weights
  qvec    bc;     // Cell state candidate bias
  qmatrix Wo;     // Output gate weights
  qvec    bo;     // Output gate bias
    
  // For backpropagation
  qvec x_t;       // Input at time t
  qvec h_prev;    // Previous hidden state
  qvec c_prev;    // Previous cell state
  qvec f_t;       // Forget gate activation

  qvec i_t;       // Input gate activation
  qvec c_tilde;   // Cell state candidate
  qvec c_t;       // Current cell state
  qvec o_t;       // Output gate activation
  qvec h_t;       // Current hidden state

public:
  LSTMCell(int input_size, int hidden_size);

	std::pair<qvec, qvec> forward(qvec const &in_x, qvec const &h_prev, qvec const &c_prev);
  //void forward(qvec const &in_x, qvec &h, qvec &c);

	std::tuple<qvec, qvec, qvec> backward(
    qvec const &dh_next, 
    qvec const &dc_next, 
    double learning_rate, 
    double clip_value = 5.0);
};

#endif // _NN_LSTM2_LSTMCELL_H_
