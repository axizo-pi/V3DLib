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
#include <iomanip>

const int NumEpochs = 1000;

struct QPUVectors: public std::vector<qpu::vector> {
  using Parent = std::vector<qpu::vector>;

  QPUVectors(int size, int vec_size) : Parent(size) {
    for (int i = 0; i < size; ++i) {
      (*this)[i].resize(vec_size, 1);
    }
	}

	void set(Sequences const &seq) {
		assert(size() == seq.size());
		assert(!seq.empty());
		int vec_size = (*this)[0].size();
		assert(vec_size % 16 == 0);
		assert(vec_size >= (int) (seq[0].size()));

    for (int i = 0; i < (int) size(); ++i) {
      (*this)[i].set(seq[i]);
    }
	}
};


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


void train(QPUVectors const &inputs, QPUVectors const &desired, model &k_model) {
	assert(inputs.size() == desired.size());
	int num_inputs = (int) inputs.size();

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


/**
 * @brief get index of input vector with highest value
 *
 * Only the first 'num_inputs' values are evaluated, the rest are ignored.
 */
int max_index(vector const &v, int num_inputs) {
  float maxm   = 0;
  int   k      = 0;

  for (int i = 0; i < num_inputs; ++i) {
    float n = v[i];

    if (maxm < n) {
      maxm = n;
      k = i;
    }
  }

	return k;
}


/**
 * @param num_inputs The number of input values to consider.
 *                   Only the first 'num_inputs' values are evaluated, the rest are ignored
 */
void predict(vector const &input, model &k_model, int num_inputs) {
  auto  result = k_model.forward(input);
  int k = max_index(result, num_inputs);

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

	//
	// Convert sequences to qpu vector
	//
  QPUVectors inputs(rnn_size, 32);
  inputs.set(rnn_inputs);

  auto rnn_expected   = abc::expected();
  const int rnn_size2 = (int) rnn_expected.size();

  QPUVectors desired(rnn_size2, 16);
  desired.set(rnn_expected);

	//
	// Run the model
	//
  model k_model(N*16, M);           // segfault when global
  train(inputs, desired, k_model);

	//
	// Check the results
	//
  predict(inputs[0], k_model, abc::NumInputs);
  predict(inputs[1], k_model, abc::NumInputs);
  predict(inputs[2], k_model, abc::NumInputs);
}


///////////////////////////////////////////////////
// Calc model
///////////////////////////////////////////////////


typedef std::vector<int> Bits;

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


/**
 * Input values are 8-bit 2's complement.
 * Output value is 16-bit 2's complement.
 */
struct Sum {
	int a;
	int b;

	int result() const { return a + b; }
	Bits a_bits() const { return int_to_bits(a, 8); }
	Bits b_bits() const { return int_to_bits(b, 8); }
	Bits result_bits() const { return int_to_bits(a + b, 16); }
};


void run_calc() {
  warn << "Running calc";

  std::vector<Sum> list;

	Sum s;
	for (int i = 0; i < 10; ++i) {
	  s.a = -128 + rrand() % 256;
	  s.b = -128 + rrand() % 256;
	  list.push_back(s);
	}

	for (int i = 0; i < (int) list.size(); ++i) {
		auto const &s = list[i];
		std::cout << std::setw(4) << s.a 
			        << " + " << std::setw(4) << s.b
			        << " = " << std::setw(4) << s.result() << "  "
							<< dump(s.a_bits() + s.b_bits()) << ", " << dump(s.result_bits())
							<< std::endl;
	}

	Sequences inputs;
	Sequences expected;

	for (int i = 0; i < (int) list.size(); ++i) {
		auto const &s = list[i];
		inputs.add(s.a_bits() + s.b_bits());
		expected.add(s.result_bits());
	}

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
