#ifndef _NN_LSTM2_MATRIX_H_
#define _NN_LSTM2_MATRIX_H_
#include "amatrix.h"
#include <vector>


/**
 * @brief Scalar implementation of `vec` using vectors
 */
class vec : public avec {
public:
  using Buffer = std::vector<double>;

  vec() = default;
  vec(vec const &v) = default;
  explicit vec(int in_size, double init) : m_buffer(in_size, init) {}
  vec(Buffer const &v) : m_buffer(v) {}
  vec(avec const &v);

  vec &operator=(Buffer const &v) { m_buffer = v; return *this; }
  int size() const override { return (int) m_buffer.size(); }

  double &operator[](int index) { return m_buffer[index]; }
  float operator[](int index) const { return (float) m_buffer[index]; }

  void set(int index, double val) override { m_buffer[index] = val; }
  vec &operator=(vec const &v) { m_buffer = v.m_buffer; return *this; }
  vec &operator+=(avec const &v);
  vec operator+(avec const &v) const;
  vec &operator-=(vec const &v);
  vec operator-(vec const &v) const;
  vec operator*(double val) const;

  vec sigmoid() const;
  vec dsigmoid() const;
  vec tanh_custom() const;
  vec dtanh() const;
  vec mult(vec const &v) const;
  void clip(double min_value, double max_value);

  vec concat(vec const &b) const;

  std::pair<vec, double> compute_loss(double target) const;


private:  
  Buffer m_buffer;
};

vec operator*(double val, vec const &v);


class matrix : public amatrix {
public:
  using Buffer = std::vector<std::vector<double>>;

  matrix() = default;
  matrix(int in_rows, int in_columns) : m_buffer(in_rows, std::vector<double>(in_columns)) {}

  int rows() const override { return (int) m_buffer.size(); }
  int cols() const override;
  double get(int row, int col) const { return m_buffer[row][col]; }

  vec mul(vec const &v) const;
  void update_weights(double learning_rate, vec const &df_t, vec const &x_h);
  vec  update_layout_gradients(vec const &v);

  std::string dump_dim() const;
  std::string dump() const;

protected:
  void set(int row, int col, double val) override;

private:
  Buffer m_buffer;  
};

#endif   // _NN_LSTM2_MATRIX_H_
