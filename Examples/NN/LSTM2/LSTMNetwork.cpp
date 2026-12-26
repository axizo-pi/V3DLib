#include "LSTMNetwork.h"
#include <iostream>

using namespace std;

LSTMNetwork::LSTMNetwork(
  int input_size,
  int hidden_size,
  int output_size, 
  double learning_rate, int epochs
) :
  input_size(input_size), 
  hidden_size(hidden_size),
  output_size(output_size),
  lstm_cell(input_size, hidden_size),
  learning_rate(learning_rate),
  epochs(epochs)
{
  // Initialize output layer
  Wy = matrix(output_size, hidden_size);
  by = vec(output_size, 0.0);

  Wy.init_random();        
}


double LSTMNetwork::train(const vector<DataSample>& training_data) {
  timers.start("train");
  double total_loss = 0.0;

  auto do_print = [] (int epoch, int epochs) -> bool {
    if (epoch == 0) return true;

    if (epochs >= 200) {
      return  ((epoch + 1) % 50 == 0); 
    }

    return  ((epoch + 1) % 10 == 0); 
  };
        
  for (int epoch = 0; epoch < epochs; epoch++) {
    double epoch_loss = 0.0;
            
    timers.start("train inner");  // All of time here
    for (auto const &sample : training_data) {
      timers.start("train inner pre");

      // Initialize hidden state and cell state
      // Taking this out of the loops screws up the calculation
      qvec h(hidden_size, 0.0);
      qvec c(hidden_size, 0.0);
                
      // Forward pass through the LSTM cell
      lstm_cell.forward(sample.features, h, c);
                
      // Output layer
      y_pred = Wy.mul(h);
      assert(y_pred.size() == output_size);
      y_pred += by;

      // Compute loss (Mean squared error for simplicity)
      double loss = 0.0;
      vec dy;
      tie(dy, loss)  = y_pred.compute_loss(sample.target);

      loss /= output_size;
      epoch_loss += loss;

      timers.stop("train inner pre");
                
      // Backpropagation
      timers.start("train backprop");
                
      // Output layer gradients
      Wy.update_weights(learning_rate, dy, h);
      vec dh = Wy.update_layout_gradients(dy);
      by -= learning_rate * dy;
                
      // LSTM cell backpropagation
      vec dc(hidden_size, 0.0);
      lstm_cell.backward(dh, dc, learning_rate);

      timers.stop("train backprop");
    }
    timers.stop("train inner");
            
    epoch_loss /= (double) training_data.size();
    total_loss = epoch_loss;
            
    // Print progress
    if (do_print(epoch, epochs)) {
      std::cout << "Epoch " << (epoch + 1) << "/" << epochs 
                << ", Loss: " << epoch_loss << endl;
    }
  }
        
  timers.stop("train");
  return total_loss;
}


double LSTMNetwork::predict(const vec & features) {
  // Initialize hidden state and cell state
  qvec h(hidden_size, 0.0);
  qvec c(hidden_size, 0.0);
        
  // Forward pass
  lstm_cell.forward(features, h, c);
        
  // Output layer
  qvec output = Wy.mul(h) + by;
        
  // For simplicity, return the first output (assuming single output)
  return output[0];
}
