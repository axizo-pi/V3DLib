/**
 * Reference project for implementing LSTM
 *
 * Source: https://github.com/anudeepadi/lstmcpp
 */
#include "lstm.h"
#include "matrix.h"
#include <cmath>
#include <iostream>
#include <algorithm>
#include <tuple>

using namespace std;

// Structure for data samples as mentioned in the blog
struct DataSample {
    vec features;
    double target;
};


// Vector operations
vector<double> operator+(const vector<double>& a, const vector<double>& b) {
    vector<double> result(a.size());
    for (size_t i = 0; i < a.size(); i++) {
        result[i] = a[i] + b[i];
    }
    return result;
}

vector<double> operator*(const vector<double>& a, const vector<double>& b) {
    vector<double> result(a.size());
    for (size_t i = 0; i < a.size(); i++) {
        result[i] = a[i] * b[i];
    }
    return result;
}

vector<double> operator*(double scalar, const vector<double>& v) {
    vector<double> result(v.size());
    for (size_t i = 0; i < v.size(); i++) {
        result[i] = scalar * v[i];
    }
    return result;
}


/**
 * @brief LSTM Cell implementation as described in the blog
 */
class LSTMCell {
private:
    int input_size;
    int hidden_size;
    
    // Weights and biases
    matrix Wf;      // Forget gate weights
    vec    bf;      // Forget gate bias
    matrix Wi;      // Input gate weights
    vec    bi;      // Input gate bias

    matrix Wc;      // Cell state candidate weights
    vec    bc;      // Cell state candidate bias
    matrix Wo;      // Output gate weights
    vec    bo;      // Output gate bias
    
    // For backpropagation
    vec x_t;        // Input at time t
    vec h_prev;     // Previous hidden state
    vec c_prev;     // Previous cell state
    vec f_t;        // Forget gate activation

    vec i_t;        // Input gate activation
    vec c_tilde;    // Cell state candidate
    vec c_t;        // Current cell state
    vec o_t;        // Output gate activation
    vec h_t;        // Current hidden state

public:
  LSTMCell(int input_size, int hidden_size);

  pair<vector<double>, vector<double>> forward(
	  //	  vec const &x, 
    const vector<double>& x, 
    const vector<double>& h_prev, 
    vec const & c_prev
  );
    
    
    // Backward pass implementation based on the blog description
    tuple<vector<double>, vector<double>, vector<double>> backward(
        vec const &dh_next, 
        vec const &dc_next, 
        double learning_rate, 
        double clip_value = 5.0) {
        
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
        vec df_t = dc_t.mult(c_prev).mult(f_t.dsigmoid()).v();
        
        // Concatenate x and h_prev for weight gradient computation
        vec x_h = x_t;
				//cout << "x_h pre: " << x_h.dump() << endl;
				x_h.concat(h_prev);
				//cout << "x_h post: " << x_h.dump() << endl;
        
        // Gradient clipping to prevent exploding gradients
        do_t.clip(-clip_value, clip_value);
        di_t.clip(-clip_value, clip_value);
        dc_tilde.clip(-clip_value, clip_value);
        df_t.clip(-clip_value, clip_value);
        
        // Update weights using gradients
        // This is a simple implementation of gradient descent
        
        // Update forget gate weights and biases
				Wf.update_weights(learning_rate, df_t, x_h);
        for (int i = 0; i < hidden_size; i++) {
            bf[i] -= learning_rate * df_t[i];
        }
        
        // Update input gate weights and biases
				Wi.update_weights(learning_rate, di_t, x_h);
        for (int i = 0; i < hidden_size; i++) {
            bi[i] -= learning_rate * di_t[i];
        }
        
        // Update cell state candidate weights and biases
				Wc.update_weights(learning_rate, dc_tilde, x_h);
        for (int i = 0; i < hidden_size; i++) {
/*					
            for (int j = 0; j < input_size + hidden_size; j++) {
                Wc[i][j] -= learning_rate * dc_tilde[i] * x_h[j];
            }
*/						
            bc[i] -= learning_rate * dc_tilde[i];
        }
        
        // Update output gate weights and biases
				Wo.update_weights(learning_rate, do_t, x_h);
        for (int i = 0; i < hidden_size; i++) {
            bo[i] -= learning_rate * do_t[i];
        }
        
        // Compute gradients with respect to inputs for backpropagation to earlier layers
        vec dx_t(input_size, 0.0);
        vec dh_prev(hidden_size, 0.0);
        vec dc_prev = dc_t.mult(f_t); // Gradient of previous cell state
        
        // Gradient with respect to previous hidden state and input
        for (int i = 0; i < hidden_size; i++) {
            for (int j = 0; j < input_size; j++) {
                dx_t[j] += Wf.get(i, j) * df_t[i] + Wi.get(i, j) * di_t[i] + 
                           Wc.get(i, j) * dc_tilde[i] + Wo.get(i, j) * do_t[i];
            }
            for (int j = 0; j < hidden_size; j++) {
                dh_prev[j] += Wf.get(i, j + input_size) * df_t[i] + 
                             Wi.get(i, j + input_size) * di_t[i] + 
                             Wc.get(i, j + input_size) * dc_tilde[i] + 
                             Wo.get(i, j + input_size) * do_t[i];
            }
        }
        
        return {dx_t.v(), dh_prev.v(), dc_prev.v()};
    }
};


LSTMCell::LSTMCell(int input_size, int hidden_size) : input_size(input_size), hidden_size(hidden_size) {
        
  // Initialize weights with small random values as mentioned in the blog
  // unused double scale = 0.1;
        
  Wf = matrix(hidden_size, input_size + hidden_size);
  bf = vec(hidden_size, 0.0);
  Wi = matrix(hidden_size, input_size + hidden_size);
  //cout << "Dim Wi: " << Wi.dump_dim() << endl;

  bi = vec(hidden_size, 0.0);
  //cout << "bi: " << bi.dump() << endl;
        
  Wc = matrix(hidden_size, input_size + hidden_size);
  bc = vec(hidden_size, 0.0);
        
  Wo = matrix(hidden_size, input_size + hidden_size);
  bo = vec(hidden_size, 0.0);

	Wf.init_random();
	Wi.init_random();
	Wc.init_random();
	//cout << "Wo pre: " << Wo.dump() << endl;
	Wo.init_random();
	//cout << "Wo post: " << Wo.dump() << endl;
        
  // Initialize with random values
  for (int i = 0; i < hidden_size; i++) {
    // Initialize biases for the forget gate to 1.0 (common practice)
    bf[i] = 1.0;
  }
}


/**
 * @brief Forward pass implementation as described in the blog
 */
pair<vector<double>, vector<double>> LSTMCell::forward(
	//vec const &x, // First thing that failed during vec/matrix conversion 
  const vector<double>& x, 
  const vector<double>& h_prev, 
  vec const & c_prev)
{
  // Store for backpropagation
  this->x_t = x;
  this->h_prev = h_prev;
  this->c_prev = c_prev;
        
  // Concatenate input and previous hidden state
  vec x_h = concat(x, h_prev);
  //vec x_h = x;
  //x_h.concat(h_prev);
        
  // Forget gate
  f_t = (Wf.mul(x_h) + bf).sigmoid().v();
        
  // Input gate
  i_t = (Wi.mul(x_h) + bi).sigmoid().v();
        
  // Cell state candidate
  c_tilde = (Wc.mul(x_h) + bc).tanh_custom().v();
        
  // Cell state update
  //c_t = f_t * c_prev + i_t.v() * c_tilde;
  c_t = (f_t.mult(c_prev) + i_t.mult(c_tilde)).v();
        
  // Output gate
  o_t = (Wo.mul(x_h) + bo).sigmoid().v();
        
  // Hidden state
  h_t = o_t.mult(c_t.tanh_custom()).v();
        
  return {h_t.v(), c_t.v()};
}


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
    LSTMNetwork(int input_size, int hidden_size, int output_size, 
               double learning_rate = 0.01, int epochs = 50) :
        input_size(input_size), 
        hidden_size(hidden_size),
        output_size(output_size),
        lstm_cell(input_size, hidden_size),
        learning_rate(learning_rate),
        epochs(epochs) {
        
        // Initialize output layer
        Wy = matrix(output_size, hidden_size);
        by = vec(output_size, 0.0);

				Wy.init_random();				
    }
    
    double train(const vector<DataSample>& training_data) {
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
            
            for (const auto& sample : training_data) {
                // Initialize hidden state and cell state
                vec h(hidden_size, 0.0);
                vec c(hidden_size, 0.0);
                
                // Forward pass through the LSTM cell
                tie(h, c) = lstm_cell.forward(sample.features.v(), h.v(), c.v());
                
                // Output layer
                y_pred = Wy.mul(h).v();
                for (int i = 0; i < output_size; i++) {
                    y_pred[i] += by[i];
                }
                
                // Compute loss (Mean squared error for simplicity)
                double loss = 0.0;
                vec dy(output_size, 0.0);
                for (int i = 0; i < output_size; i++) {
                    double error = y_pred[i] - sample.target;
                    loss += error * error;
                    dy[i] = 2.0 * error; // Derivative of MSE
                }
                loss /= output_size;
                epoch_loss += loss;
                
                // Backpropagation
                
                // Output layer gradients
                Wy.update_weights(learning_rate, dy, h);
                vec dh(hidden_size, 0.0);
                for (int i = 0; i < output_size; i++) {
                    for (int j = 0; j < hidden_size; j++) {
                        //Wy[i][j] -= learning_rate * dy[i] * h[j];
                        dh[j] += Wy.get(i, j) * dy[i];
                    }
                    by[i] -= learning_rate * dy[i];
                }
                
                // LSTM cell backpropagation
                vec dc(hidden_size, 0.0);
                lstm_cell.backward(dh, dc, learning_rate);
            }
            
            epoch_loss /= (double) training_data.size();
            total_loss = epoch_loss;
            
            // Print progress
            if (do_print(epoch, epochs)) {
                cout << "Epoch " << (epoch + 1) << "/" << epochs 
                     << ", Loss: " << epoch_loss << endl;
            }
        }
        
        return total_loss;
    }


  double predict(const vector<double>& features);
};


double LSTMNetwork::predict(const vector<double>& features) {
  // Initialize hidden state and cell state
  vec h(hidden_size, 0.0);
  vec c(hidden_size, 0.0);
        
  // Forward pass
  tie(h, c) = lstm_cell.forward(features, h.v(), c.v());
        
  // Output layer
  vec output = Wy.mul(h);
  for (int i = 0; i < output_size; i++) {
    output[i] += by[i];
  }
        
  // For simplicity, return the first output (assuming single output)
  return output[0];
}


// Main function to demonstrate the LSTM network
int lstm_main() {
    // Example parameters based on the blog post
    int input_size = 1;
    int hidden_size = 32; // As mentioned in the blog
    int output_size = 1;
    double learning_rate = 0.01; // As mentioned in the blog
    int epochs = 300; //50; // As mentioned in the blog
    
    // Create a simple sine wave dataset for demonstration
    vector<DataSample> training_data;
    for (int i = 0; i < 100; i++) {
        double x = i * 0.1;
        DataSample sample;
        sample.features = {x};
        sample.target = sin(x);
        training_data.push_back(sample);
    }
    
    // Create and train the LSTM network
    LSTMNetwork lstm(input_size, hidden_size, output_size, learning_rate, epochs);
    double final_loss = lstm.train(training_data);
    
    cout << "Training complete. Final loss: " << final_loss << endl;
    
    // Test predictions
    cout << "Testing predictions:" << endl;
    for (int i = 0; i < 10; i++) {
        double x = i * 0.1;
        double actual = sin(x);
        double predicted = lstm.predict({x});
        cout << "Input: " << x << ", Actual: " << actual
             << ", Predicted: " << predicted << endl;
    }
    
    return 0;
}
