/**
 * /file
 * Support for Reverse Neural Networks.
 *
 * For a RNN, this example is tiny. It is in fact below the granularity of the QPU's.
 *
 * Size (input x hidden x output): (30 x 5 x 3) all bits.
 *
 * The goal is to put the basic calculation in place.
 *
 * Adapted from: https://www.geeksforgeeks.org/numpy/implementation-of-neural-network-from-scratch-using-numpy/
 */
#include "model.h"
#include "test.h"
#include "Support/basics.h"
#include "Source/Functions.h"  // rotate
#include "random.h"
#include "abc_data.h"
#include "CmdParameters.h"

const int NumEpochs = 1000;


CmdParameters params = {
  "RNN demo program\n",

  // Actions
  {
    {
      "abc",
      "Initial training demo with letters ABC",
      "TODO",
      {}
    },{
      "calc",
      "Calculator demo",
      "TODO",
      {}
    },{
      "test",
      "Run the internal tests",
      "Which tests are run depends on which tests are enabled in the code (see 'do_tests()')",
      {}
    }
  },

  // Global options
  {}
};


class RNNSettings {
public:
  RNNSettings(CmdParameters const &params) : m_params(params) {}

  bool handle(int argc, const char *argv[]) {
    auto ret = m_params.handle_commandline(argc, argv, false);
    if (ret == CmdParameters::ALL_IS_WELL) {
      //warn << "action: " << m_params.action().name;
      return 0; 
    }
    exit(ret);
  }

  std::string action() { return m_params.action().name; }

private:  
  CmdParameters m_params;
};

RNNSettings rnn_settings(params);


void train(vector const *inputs, vector const *desired, model &k_model, int num_inputs) {
  int   epoch = 0;
  float loss[num_inputs];

  int epoch_step = 1;
  if (NumEpochs >= 1000) {
    epoch_step = 50;
  } else if (NumEpochs >= 400) {
    epoch_step = 10;
  }

  while (epoch < NumEpochs) {
    for (int i = 0; i < num_inputs; ++i) {
      auto result = k_model.forward(inputs[i]);

      loss[i] = scalar::loss(result.arr(), desired[i].arr());

      k_model.back_prop(inputs[i], desired[i]);
    }

    float sum = 0;
    for (int i = 0; i < num_inputs; ++i) {
      sum += loss[i];
    }

    sum /= ((float) num_inputs);  // Take average

    if (epoch % epoch_step == 0) {
      warn << "epoch: " << epoch << " ======== acc: " << fixed << (1 - sum)*100;
    }
    epoch++;
  }
}


void predict(vector const &input, model &k_model, int num_inputs) {
  auto  result = k_model.forward(input);
  float maxm   = 0;
  int   k      = 0;

  for (int i = 0; i < num_inputs; ++i) {
    float n = result[i];

    if (maxm < n) {
      maxm = n;
      k = i;
    }
  }

  switch (k) {
    case 0: warn << "Image is of letter A."; break;
    case 1: warn << "Image is of letter B."; break;
    case 2: warn << "Image is of letter C."; break;

    default: assert(false); break;
  }
}


/**
 * @brief Perform internal tests
 */
void do_tests() {
  // To compare pseudo-random values with ruby   
  if (false) {
    std::cout.precision(6);

    std::string buf;
    for (int x = 0; x < 1000; ++x) {
      buf << frrand() << ", ";

      if (x % 32 == 0) {
        buf << "\n";
      }
    }

    std::cout << buf << "\n";
    return;
  }

  if (true) {
    //test_back_propagation(vector::op_kernel());
    //test_outer_product(vector::op_kernel(), true);
    test_vector();
    return;
  }
}


void run_abc() {
  auto rnn_inputs    = abc::inputs();
  const int rnn_size = (int) rnn_inputs.size();

  vector inputs[rnn_size] = {32, 32, 32};
  for (int i = 0; i < rnn_size; ++i) {
    inputs[i].set(rnn_inputs[i]);
  }

  auto rnn_expected   = abc::expected();
  const int rnn_size2 = (int) rnn_expected.size();

  vector desired[rnn_size2] = {16, 16, 16};
  for (int i = 0; i < rnn_size2; ++i) {
    desired[i].set(rnn_expected[i]);
  }

  // Using this as a global var leads to segmentation fault
  model k_model(N*16, M);

  train(inputs, desired, k_model, abc::NumInputs);

  predict(inputs[0], k_model, abc::NumInputs);
  predict(inputs[1], k_model, abc::NumInputs);
  predict(inputs[2], k_model, abc::NumInputs);
}


void run_calc() {
  warn << "Running calc";
}


int main(int argc, const char *argv[]) {
  rnn_settings.handle(argc, argv);

  auto a = rnn_settings.action();
  if      (a == "abc")  run_abc();
  else if (a == "calc") run_calc();
  else if (a == "test") do_tests();
  else {
    assert(false);
  }

  std::cout << std::endl;
  timers.end();
  return 0;
}
