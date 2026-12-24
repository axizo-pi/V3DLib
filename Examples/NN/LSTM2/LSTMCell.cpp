#include "LSTMCell.h"

using namespace std;

LSTMCell::LSTMCell(int input_size, int hidden_size) : input_size(input_size), hidden_size(hidden_size) {
  //	
  // Initialize weights with small random values
  // unused double scale = 0.1;
  //	
  Wf = qmatrix(hidden_size, input_size + hidden_size);
  bf = qvec(hidden_size, 1.0); // Initialize biases for the forget gate to 1.0 (common practice)
  Wi = qmatrix(hidden_size, input_size + hidden_size);

  bi = qvec(hidden_size, 0.0);
        
  Wc = qmatrix(hidden_size, input_size + hidden_size);
  bc = qvec(hidden_size, 0.0);
        
  Wo = qmatrix(hidden_size, input_size + hidden_size);
  bo = qvec(hidden_size, 0.0);

  // Initialize with random values
  Wf.init_random();
  Wi.init_random();
  Wc.init_random();
  Wo.init_random();
}


/**
 * @brief Forward pass implementation
 */
std::pair<qvec, qvec> LSTMCell::forward(qvec const &in_x, qvec const &in_h_prev, qvec const &c_prev) {
//void LSTMCell::forward(qvec const &in_x, qvec &h, qvec &c) {
	timers.start("forward");
  //qvec const &h_prev = h;
	//qvec const &c_prev = c;

  // Store for backpropagation
  this->x_t    = in_x;
  this->h_prev = in_h_prev;
  this->c_prev = c_prev;

  // Concatenate input and previous hidden state
	//warn << "bf: " << bf.dump();       // All elements 1
	//warn << "in_x: " << in_x.dump();     // 1 element
	//warn << "h_prev: " << h_prev.dump(); // All elements 0
	//warn << "in_h_prev: " << in_h_prev.dump(); // Idem
  qvec x_h = in_x.concat(h_prev);
	//std::cout << "x_h: " << x_h.dump() << endl;

  f_t     = (Wf.mul(x_h) + bf).sigmoid();            // Forget gate
	//forward_gate_update(f_t, Wf, x_h, bf);
	//warn << "f_t post: " << f_t.dump();

  i_t     = (Wi.mul(x_h) + bi).sigmoid();            // Input gate
  c_tilde = (Wc.mul(x_h) + bc).tanh_custom();        // Cell state candidate
  c_t     = (f_t.mult(c_prev) + i_t.mult(c_tilde));  // Cell state update
  o_t     = (Wo.mul(x_h) + bo).sigmoid();            // Output gate
  h_t     = o_t.mult(c_t.tanh_custom());             // Hidden state

	timers.stop("forward");
	//h = h_t;
	//c = c_t;
  return {h_t, c_t};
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
        
  // Gradient of the output gate
  vec do_t = dh_next.mult(c_t.tanh_custom().mult(o_t.dsigmoid()));
        
  // Gradient of the cell state
  vec dc_t = dc_next + dh_next.mult(o_t.mult(c_t.tanh_custom().dtanh()));
        
  // Gradient of the input gate
  vec di_t = dc_t.mult(c_tilde.mult(i_t.dsigmoid()));
        
  // Gradient of the cell state candidate
  vec dc_tilde = dc_t.mult(i_t).mult(c_tilde.dtanh());
        
  // Gradient of the forget gate
  vec df_t = dc_t.mult(c_prev).mult(f_t.dsigmoid());
        
  // Concatenate x and h_prev for weight gradient computation
  vec x_h = x_t.concat(h_prev);
        
  // Gradient clipping to prevent exploding gradients
  do_t.clip(-clip_value, clip_value);
  di_t.clip(-clip_value, clip_value);
  dc_tilde.clip(-clip_value, clip_value);
  df_t.clip(-clip_value, clip_value);
        
  // Update weights using gradients
  // This is a simple implementation of gradient descent
        
  // Update forget gate weights and biases
  Wf.update_weights(learning_rate, df_t, x_h);
  bf -= learning_rate * df_t;

  // Update input gate weights and biases
  Wi.update_weights(learning_rate, di_t, x_h);
  bi -= learning_rate * di_t;
        
  // Update cell state candidate weights and biases
  Wc.update_weights(learning_rate, dc_tilde, x_h);
  bc -= learning_rate * dc_tilde;

  // Update output gate weights and biases
  Wo.update_weights(learning_rate, do_t, x_h);
  bo -= learning_rate * do_t;
        
  // Compute gradients with respect to inputs for backpropagation to earlier layers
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
    //? for (int j = 0; j < input_size; j++) {
      dh_prev[j] += Wf.get(i, j + input_size) * df_t[i] + 
                    Wi.get(i, j + input_size) * di_t[i] + 
                    Wc.get(i, j + input_size) * dc_tilde[i] + 
                    Wo.get(i, j + input_size) * do_t[i];
    }
  }
        
	timers.stop("backward");
	//warn << "dx_t: " << dx_t.dump();
	//warn << "dc_prev: " << dc_prev.dump();
  return {dx_t, dh_prev, dc_prev};
}


