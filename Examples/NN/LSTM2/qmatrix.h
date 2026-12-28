#ifndef _NN_LSTM2_QMATRIX_H_
#define _NN_LSTM2_QMATRIX_H_
#include "amatrix.h"
#include "Source/Float.h"


class QPUBuffer {
public:
  void resize(int in_size, double init);

  bool has_buffer() const { return m_arr != nullptr; }
  int  size() const       { return m_size; }

  inline V3DLib::Float::Array const &arr() const { assert(m_arr != nullptr); return *m_arr; }
  inline V3DLib::Float::Array &arr() { assert(m_arr != nullptr); return *m_arr; }
  float get(int i) const { return (*m_arr)[i]; }
  inline void set_add(int i, float val) { (*m_arr)[i] += val; }

private:
  int m_size = -1;
  std::shared_ptr<V3DLib::Float::Array> m_arr;
};


/**
 * @brief Implementation of `vec` using QPU buffers
 */
class qvec : public avec {
public:
  qvec() = default;
  explicit qvec(int in_size, double init);
  qvec(avec const &v);
  qvec(qvec const &v);

  int size() const override { return m_size; }
  int buf_cols() const override { return m_buffer.size(); }
  float operator[](int index) const override;

  qvec &operator+=(qvec const &v);
  qvec operator+(qvec const &v) const;
  qvec operator+(avec const &v) const;
  qvec sigmoid() const;
  qvec dsigmoid() const;
  qvec tanh_custom() const;
  qvec dtanh() const;
  qvec mult(avec const &v) const;

  qvec concat(qvec const &v) const;
  void set(int index, double val) override;
  inline void set_add(int index, double val) { m_buffer.set_add(index, (float) val); }

  inline V3DLib::Float::Array &arr() { return m_buffer.arr(); }
  inline V3DLib::Float::Array const &arr() const { return m_buffer.arr(); }

private:
  int m_size = 0;
  QPUBuffer m_buffer;

  qvec a_sigmoid() const;
};


class qmatrix : public amatrix {
public:
  qmatrix() = default;
  qmatrix(int in_rows, int in_columns);

  int rows() const override { return m_rows; };
  int cols() const override { return m_cols; };
  int buf_cols() const override { return m_buf_cols; }
  float get(int row, int col) const override;
  qvec col(int i) const;

  qvec mul(avec const &v) const;
  qvec mul(qvec const &v) const;
  qvec mul_t(avec const &v) const;

  inline V3DLib::Float::Array &arr() { return m_buffer.arr(); }
  inline V3DLib::Float::Array const &arr() const { return m_buffer.arr(); }

protected:
  void set(int row, int col, double val) override;

private:
  int m_rows = 0;
  int m_cols = 0;
  int m_buf_cols = 0;
  QPUBuffer m_buffer;
};


void forward_gate_update(qvec &ret, qmatrix const &W, qvec const &x, qvec const &b);
void update_weights(qmatrix &W, double learning_rate, qvec const &df_t, qvec const &x_h);

void gradient_previous_hidden_state(
  qvec &dx_t,
  qvec &dh_prev,
  qmatrix const &Wf, qvec &df_t,
  qmatrix const &Wi, qvec &di_t,
  qmatrix const &Wc, qvec &dc_tilde,
  qmatrix const &Wo, qvec &do_t,
  int input_size
);

#endif  // _NN_LSTM2_QMATRIX_H_
