#ifndef _NN_LSTM2_QMATRIX_H_
#define _NN_LSTM2_QMATRIX_H_
#include "amatrix.h"
#include "Source/Float.h"


class QPUBuffer {
public:
  void resize(int in_size, double init);
  bool has_buffer() const { return m_arr != nullptr; }
  inline V3DLib::Float::Array const &arr() const { assert(m_arr != nullptr); return *m_arr; }
  inline V3DLib::Float::Array &arr() { assert(m_arr != nullptr); return *m_arr; }
  float get(int i) const { return (*m_arr)[i]; }
  inline void set_add(int i, float val) { (*m_arr)[i] += val; }

private:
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

  int size() const override { return m_size; }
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

private:
  int m_size = 0;
  QPUBuffer m_buffer;

  inline V3DLib::Float::Array &arr() { return m_buffer.arr(); }
  inline V3DLib::Float::Array const &arr() const { return m_buffer.arr(); }
};


class qmatrix : public amatrix {
public:
  qmatrix() = default;
  qmatrix(int in_rows, int in_columns);

  int rows() const override { return m_rows; };
  int cols() const override { return m_cols; };
  double get(int row, int col) const override;

  qvec mul(avec const &v) const;

protected:
  void set(int row, int col, double val) override;

private:
  int m_rows = 0;
  int m_cols = 0;
  QPUBuffer m_buffer;

  inline V3DLib::Float::Array &arr() { return m_buffer.arr(); }
  inline V3DLib::Float::Array const &arr() const { return m_buffer.arr(); }
};

#endif  // _NN_LSTM2_QMATRIX_H_
