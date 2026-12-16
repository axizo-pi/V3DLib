#ifndef _NN_LSTM2_MATRIX_H_
#define _NN_LSTM2_MATRIX_H_
#include "Source/Float.h"
#include <vector>
#include <string>
#include <tuple>
#include <memory>

/**
 * @brief Abstract interfact for `vec`
 */
class avec {
public:
	virtual int size() const = 0;

  virtual double operator[](int index) const = 0;
  void operator-=(avec const &v);

protected:
  virtual void set(int index, double val) = 0;
};


class QPUBuffer {
public:
	void resize(int in_size, double init);
	bool has_buffer() const { return m_arr != nullptr; }
	V3DLib::Float::Array const &arr() const;
	V3DLib::Float::Array &arr();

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

	int size() const override { return m_size; }
  double operator[](int index) const override;
  void set(int index, double val) override;

private:
	int m_size = 0;
  QPUBuffer m_buffer;

	V3DLib::Float::Array &arr() { return m_buffer.arr(); }
	V3DLib::Float::Array const &arr() const { return m_buffer.arr(); }
};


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

  vec &operator=(Buffer const &v) { m_buffer = v; return *this; }
  int size() const { return (int) m_buffer.size(); }

  double &operator[](int index) { return m_buffer[index]; }
  double operator[](int index) const { return m_buffer[index]; }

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
  std::string dump() const;

  std::pair<vec, double> compute_loss(double target) const;

protected:
  void set(int index, double val) override {
		m_buffer[index] = val;
	}

private:  
  Buffer m_buffer;
};

vec operator*(double val, vec const &v);


class amatrix {
public:
	virtual int rows() const = 0;
	virtual int cols() const = 0;

	void init_random();

protected:
  virtual void set(int row, int col, double val) = 0;
};


class qmatrix : public amatrix {
public:
  qmatrix() = default;
  qmatrix(int in_rows, int in_columns);

	int rows() const override { return m_rows; };
	int cols() const override { return m_cols; };

protected:
  void set(int row, int col, double val) override;

private:
	int m_rows = 0;
	int m_cols = 0;
  QPUBuffer m_buffer;

	V3DLib::Float::Array &arr() { return m_buffer.arr(); }
	V3DLib::Float::Array const &arr() const { return m_buffer.arr(); }
};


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
