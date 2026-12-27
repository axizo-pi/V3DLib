#include "LSTMCell.h"

using namespace std;

LSTMCell::LSTMCell(int input_size, int hidden_size) :
  input_size(input_size),
  hidden_size(hidden_size),
  Wf(hidden_size, input_size + hidden_size),
  bf(hidden_size, 1.0), // Initialize biases for the forget gate to 1.0 (common practice)
  Wi(hidden_size, input_size + hidden_size),
  bi(hidden_size, 0.0),
  Wc(hidden_size, input_size + hidden_size),
  bc(hidden_size, 0.0),
  Wo(hidden_size, input_size + hidden_size),
  bo(hidden_size, 0.0),
  // Required to be init'd for combined forward kernel
  f_t(hidden_size, 0.0),
  i_t(hidden_size, 0.0),
  o_t(hidden_size, 0.0)
{
  // unused double scale = 0.1;

  //  
  // Initialize weights with small random values
  //  
  Wf.init_random();
  Wi.init_random();
  Wc.init_random();
  Wo.init_random();
}


/**
 * @brief Forward pass implementation
 */
void LSTMCell::forward(qvec const &in_x, qvec &h, qvec &c) {
  timers.start("forward");
  qvec const &h_prev = h;
  qvec const &c_prev = c;

  // Store for backpropagation
  this->x_t    = in_x;
  this->h_prev = h_prev;
  this->c_prev = c_prev;

  qvec x_h = in_x.concat(h_prev);                    // Concatenate input and previous hidden state

  forward_gate_update(f_t, Wf, x_h, bf);             // Forget gate
  forward_gate_update(i_t, Wi, x_h, bi);             // Input gate

  c_tilde = (Wc.mul(x_h) + bc).tanh_custom();        // Cell state candidate
  c_t     = (f_t.mult(c_prev) + i_t.mult(c_tilde));  // Cell state update

  forward_gate_update(o_t, Wo, x_h, bo);             // Output gate

  h_t     = o_t.mult(c_t.tanh_custom());             // Hidden state

  timers.stop("forward");
  h = h_t;
  c = c_t;
}


/**
 * @brief Backward pass implementation
 */
tuple<qvec, qvec, qvec> LSTMCell::backward(
  qvec const &dh_next, 
  qvec const &dc_next, 
  double learning_rate, 
  double clip_value
) {
  timers.start("backward");
  // Backpropagation through time (BPTT)

  qvec c_tanh = c_t.tanh_custom();
        
  // Gradient of the output gate
  qvec do_t = dh_next.mult(c_tanh.mult(o_t.dsigmoid()));
        
  // Gradient of the cell state
  qvec dc_t = dc_next + dh_next.mult(o_t.mult(c_tanh.dtanh()));
        
  // Gradient of the input gate
  qvec di_t = dc_t.mult(c_tilde.mult(i_t.dsigmoid()));
        
  // Gradient of the cell state candidate
  qvec dc_tilde = dc_t.mult(i_t).mult(c_tilde.dtanh());
        
  // Gradient of the forget gate
  qvec df_t = dc_t.mult(c_prev).mult(f_t.dsigmoid());
        
  // Concatenate x and h_prev for weight gradient computation
  qvec x_h = x_t.concat(h_prev);
        
  // Gradient clipping to prevent exploding gradients
  do_t.clip(-clip_value, clip_value);
  di_t.clip(-clip_value, clip_value);
  dc_tilde.clip(-clip_value, clip_value);
  df_t.clip(-clip_value, clip_value);
       
  //  
  // Update weights using gradients
  // This is a simple implementation of gradient descent
  //
  timers.start("backward update");
        
  // Update forget gate weights and biases
  //Wf.update_weights(learning_rate, df_t, x_h);
  update_weights(Wf, learning_rate, df_t, x_h);

  bf -= learning_rate * df_t;

  // Update input gate weights and biases
  //Wi.update_weights(learning_rate, di_t, x_h);
  update_weights(Wi, learning_rate, di_t, x_h);

  bi -= learning_rate * di_t;
        
  // Update cell state candidate weights and biases
  //Wc.update_weights(learning_rate, dc_tilde, x_h);
  update_weights(Wc, learning_rate, dc_tilde, x_h);

  bc -= learning_rate * dc_tilde;

  // Update output gate weights and biases
  //Wo.update_weights(learning_rate, do_t, x_h);
  update_weights(Wo, learning_rate, do_t, x_h);

  bo -= learning_rate * do_t;

  timers.stop("backward update");
  
  //  
  // Compute gradients with respect to inputs for backpropagation to earlier layers
  //
  timers.start("backward compute");

  vec dx_t(input_size, 0.0);
  vec dh_prev(hidden_size, 0.0);
  vec dc_prev = dc_t.mult(f_t); // Gradient of previous cell state
        
  // Gradient with respect to previous hidden state and input
  for (int i = 0; i < hidden_size; i++) {
    for (int j = 0; j < input_size; j++) {
      dx_t[j] += Wf.get(i, j) * df_t[i]     + Wi.get(i, j) * di_t[i] + 
                 Wc.get(i, j) * dc_tilde[i] + Wo.get(i, j) * do_t[i];
    }

    for (int j = 0; j < hidden_size; j++) {
      dh_prev[j] += Wf.get(i, j + input_size) * df_t[i] + 
                    Wi.get(i, j + input_size) * di_t[i] + 
                    Wc.get(i, j + input_size) * dc_tilde[i] + 
                    Wo.get(i, j + input_size) * do_t[i];
    }
  }
        
  timers.stop("backward compute");
  timers.stop("backward");
  return {dx_t, dh_prev, dc_prev};
}
