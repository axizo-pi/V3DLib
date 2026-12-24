#ifndef _GRU_COMMON_H
#define _GRU_COMMON_H
#include "../Lib/matrix.h"
#include "Support/dump.h"

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wfloat-conversion"
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#pragma GCC diagnostic ignored "-Wint-in-bool-context"
#pragma GCC diagnostic ignored "-Wmisleading-indentation"
#pragma GCC diagnostic ignored "-Wfloat-conversion"
#pragma GCC diagnostic ignored "-Wconversion"

#include "../../../sub/eigen3/Eigen/Dense"

#pragma GCC diagnostic pop

#include <string>
#include <fstream>

using namespace Eigen;
using namespace V3DLib;


float sigmoid(float x);
float sigmoid_grad(float x);
float relu(float x);
float relu_grad(float x);
float tanh_activation(float x);
float tanh_grad(float x);
float log_matrix(float x);

void read_input(MatrixXf& X, std::ifstream& inputFile, int time_steps);
void read_output(MatrixXf& Y, std::ifstream& outputFile, int time_steps);

qpu::vector copy(MatrixXf const &rhs);


/**
 * ====================================================
 * Notes
 * -----
 *
 * 1. Eigen `VectorXf` is not derived from `MatrixXf`, as I expected.
 *    Hence, this class will not work for `VectorXf`.
 *
 *    Both are derived from a common template:
 *
 *     typedef Matrix<float, Dynamic, Dynamic> MatrixXf;
 *     typedef Matrix<float, Dynamic, 1>       VectorXf;
 *
 *    Source: https://libeigen.gitlab.io/eigen/docs-nightly/group__TutorialMatrixClass.html#TutorialMatrixDynamic
 */
class MatrixXfAdapter: public MatrixAdapter {
public:

  MatrixXfAdapter(MatrixXf const &m) : m_m(m) {}

  int height() const override { return (int) m_m.rows(); }
  int width()  const override { return (int) m_m.cols(); }

  float at(int r, int c) const override { return m_m(r, c); }

private:  
  MatrixXf const &m_m;
};


std::string dump_dim(MatrixXf const &m);
std::string dump(MatrixXf const &m);
bool        is_zero(MatrixXf const &m);

#endif // _GRU_COMMON_H
