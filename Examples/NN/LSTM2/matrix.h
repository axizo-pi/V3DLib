#ifndef _NN_LSTM2_MATRIX_H_
#define _NN_LSTM2_MATRIX_H_
#include <vector>
#include <string>

class vec : private std::vector<double> {
public:
  using Parent = std::vector<double>;

  vec() : Parent() {}
  vec(vec const &v) = default;
  explicit vec(int in_size, double init) : Parent(in_size, init) {}
  vec(Parent const &v) : Parent(v) {}

  vec &operator=(Parent const &v) { ((Parent &) *this) = v; return *this; }
  int size() const { return (int) Parent::size(); }

  double &operator[](int index) { return v()[index]; }
  double operator[](int index) const { return v()[index]; }
  vec operator=(vec const &v);
  vec &operator+=(vec const &v);
  vec operator+(vec const &v) const;
  vec sigmoid() const;
  vec dsigmoid() const;
  vec tanh_custom() const;
  vec dtanh() const;
  vec mult(vec const &v) const;
  void clip(double min_value, double max_value);

  void concat(vec const &b);
  std::string dump() const;

//private:  
public:
  // TODO Figure out how to get rid of this
  Parent const &v() const { return (Parent const &) *this; }
  Parent &v() { return (Parent &) *this; }
};


class matrix : private std::vector<std::vector<double>> {
public:
  using Parent = std::vector<std::vector<double>>;

  matrix() : Parent() {}
  matrix(int in_rows, int in_columns) : Parent(in_rows, std::vector<double>(in_columns)) {}

  int rows() const { return (int) Parent::size(); }
  int cols() const;
  double get(int row, int col) const;

  vec mul(vec const &v) const;
  void update_weights(double learning_rate, vec const &df_t, vec const &x_h);

  void init_random();
  std::string dump_dim() const;
  std::string dump() const;
};


std::vector<double> concat(const std::vector<double>& a, const std::vector<double>& b);
vec concat_vec(const vec &a, const vec &b);

#endif   // _NN_LSTM2_MATRIX_H_
