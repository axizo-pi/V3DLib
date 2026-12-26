#ifndef _NN_LSTM2_LSTMNETWORK_H_
#define _NN_LSTM2_LSTMNETWORK_H_
#include "LSTMCell.h"
#include <vector>

/**
 * @brief Structure for data samples
 */
struct DataSample {
  vec features;
  double target;
};


/**
 * @brief The LSTM Network class
 */
class LSTMNetwork {
private:
    int input_size;
    int hidden_size;
    int output_size;
    LSTMCell lstm_cell;
    
    // Output layer weights and biases
    matrix Wy;
    vec by;
    
    // Learning parameters
    double learning_rate;
    int epochs;
    
    // For backpropagation
    vec y_pred;

public:
  LSTMNetwork(
    int input_size,
    int hidden_size,
    int output_size, 
    double learning_rate = 0.01, int epochs = 50);

  double train(const std::vector<DataSample>& training_data);
  double predict(const vec & features);
};

#endif // _NN_LSTM2_LSTMNETWORK_H_
