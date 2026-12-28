#ifndef _NN_LSTM2_AMATRIX_H_
#define _NN_LSTM2_AMATRIX_H_
#include <string>

/**
 * @brief Abstract interface for `vec`
 */
class avec {
public:
  virtual int size() const = 0;
  virtual int buf_cols() const { return -1; }

  virtual float operator[](int index) const = 0;
  virtual void set(int index, double val) = 0;
  void operator+=(avec const &v);
  void operator-=(avec const &v);
  float operator*(avec const &v);

  std::string dump_dim() const;
  std::string dump() const;

  void clip(double min_value, double max_value);

protected:
  void copy(avec const &v);
};


class amatrix {
public:
  virtual int rows() const = 0;
  virtual int cols() const = 0;
  virtual int buf_cols() const { return -1; }
  virtual float get(int row, int col) const = 0;

  void init_random();
  void update_weights(double learning_rate, avec const &df_t, avec const &x_h);

  std::string dump_dim() const;
  std::string dump() const;
  bool same(amatrix const &m) const;

protected:
  void copy(amatrix const &m);

  virtual void set(int row, int col, double val) = 0;
};

void update_layout_gradients(avec &ret, amatrix const &W, avec const &v);

#endif  //  _NN_LSTM2_AMATRIX_H_
