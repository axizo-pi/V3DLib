/**
 * /file
 * Support for Reverse Neural Networks.
 *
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
#include "QPUVectors.h"
#include "abc_data.h"
#include "calc.h"
#include "CmdParameters.h"

const int NumEpochs = 1000;

CmdParameters params = {
  "RNN demo program",

	// Actions
  {
    {
      "abc",
      "Initial training demo with letters ABC",
      "This is the original test for RNN.\n"
      "Given 3 input arrays, determine if an input array contains A, B or C.\n"
      "\n"
      "For an RNN, this example is tiny ((input x hidden x output): (30 x 5 x 3) bits).\n"
			"It is in fact below the granularity of the QPU's.",
      {}
    },{
      "calc",
      "Calculator demo",
      "Current initial version adds two 8-bit 2's complement values.\n"
      "The goal is to support +,-,* and /.\n",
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


void train(QPUVectors const &inputs, QPUVectors const &desired, model &k_model) {
	assert(inputs.size() == desired.size());
	int num_inputs = (int) inputs.size();

  int   epoch = 0;
  float loss[num_inputs];

  int epoch_step = 1;
  if (NumEpochs >= 1000) {
    epoch_step = 100;
  } else if (NumEpochs >= 400) {
    epoch_step = 50;
  } else if (NumEpochs >= 100) {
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
      warn << "epoch: " << string::pad(epoch, 4) << " ======== acc: " << fixed << (1 - sum)*100;
    }
    epoch++;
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
  QPUVectors inputs(abc::inputs());
  QPUVectors desired(abc::expected());

	//
	// Run the model
	//
  model k_model(2*16, 16, 16);           // segfault when global
  train(inputs, desired, k_model);

	//
	// Check the results
	//
	abc::predict(inputs[0], k_model, abc::NumInputs);
	abc::predict(inputs[1], k_model, abc::NumInputs);
	abc::predict(inputs[2], k_model, abc::NumInputs);
}


///////////////////////////////////////////////////
// Calc model
///////////////////////////////////////////////////

void run_calc() {
  warn << "Running calc";
  Sequences inputs   = calc::inputs();
  Sequences expected = calc::expected();

	std::cout << "inputs size  : " << inputs.size() << "\n"
	          << "expected size: " << expected.size() << std::endl;
}


///////////////////////////////////////////////////
// Main
///////////////////////////////////////////////////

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
