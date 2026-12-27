#ifndef _TETRIS_BUFFER_H
#define _TETRIS_BUFFER_H
#include <string>
#include <vector>

class Buffer {
public:	

Buffer(int rows, int cols);
Buffer(Buffer const &rhs);
void clear();

std::string dump_dim() const;
std::string dump() const;
std::vector<int> &operator[](int i) { return m_rows[i]; }
std::vector<int> const &operator[](int i) const { return m_rows[i]; }

int rows() const { return (int) m_rows.size(); }
int cols() const { return (int) m_rows[0].size(); }

Buffer &copy_from(Buffer const &rhs, int x = 0, int y = 0);
Buffer &operator=(Buffer const &rhs);

private:
	std::vector<std::vector<int>> m_rows;
};

#endif  // _TETRIS_BUFFER_H
