#pragma once
#include <vector>

#include "core/step.hpp"

// Searches in a matrix, from third_party/dsa/C/Searching_algorithms/RowColMatrixSearch.c, which
// MatrixBinarySearch.c includes.
namespace algoviz {

struct Matrix {
  int rows = 0;
  int cols = 0;
  std::vector<int> cells;  // row by row
  int target = 0;
  int at(int r, int c) const { return cells[static_cast<std::size_t>(r * cols + c)]; }
};

// Each row and each column goes up. About one target in five is not in it.
Matrix MakeRowColSorted(const std::vector<int>& input);
// Goes up row by row, as one long sorted array.
Matrix MakeStrictlySorted(const std::vector<int>& input);

// `found` receives {row, col}, or {-1, -1}, as the C functions return it.
Trace FilmStaircaseSearch(const Matrix& m, std::vector<int>* found = nullptr);
Trace FilmMatrixBinarySearch(const Matrix& m, std::vector<int>* found = nullptr);

Trace RecordRowColMatrixSearch(std::vector<int> input);
Trace RecordMatrixBinarySearch(std::vector<int> input);

}  // namespace algoviz
