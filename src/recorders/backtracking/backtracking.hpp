#pragma once
#include <array>
#include <vector>

#include "core/step.hpp"
#include "recorders/graphs/net.hpp"

// The backtracking programs in third_party/dsa/C/Algorithms/Backtracking, at the sizes the C files
// fix: graph colouring on 4 vertices, Hamiltonian cycles on 5, queens on up to 8 by 8, sudoku 9 by 9.
namespace algoviz {

struct Coloring {
  Net net;
  int colors = 3;
};
Coloring MakeColoring(const std::vector<int>& input);  // 4 vertices; 2 or 3 colours, not always enough
Trace FilmGraphColoring(const Coloring& problem, std::vector<int>* colors = nullptr);  // empty if none

Net MakeHamiltonian(const std::vector<int>& input);  // 5 vertices
Trace FilmHamiltonianCycle(const Net& net, std::vector<int>* cycle = nullptr);  // 0 ... 0, or empty

int QueensFor(const std::vector<int>& input);  // 4 to 8
Trace FilmNQueens(int n, std::vector<int>* columns = nullptr);  // the queen's column in each row
int BitmaskQueensFor(const std::vector<int>& input);  // 4 to 6, since it finds every answer
Trace FilmNQueensBitmask(int n, int* solutions = nullptr);

using Sudoku = std::array<std::array<int, 9>, 9>;  // 0 for an empty cell
Sudoku MakeSudoku(const std::vector<int>& input);
Trace FilmSudoku(const Sudoku& puzzle, Sudoku* solved = nullptr);

Trace RecordGraphColoring(std::vector<int> input);
Trace RecordHamiltonianCycle(std::vector<int> input);
Trace RecordNQueens(std::vector<int> input);
Trace RecordNQueensBitmask(std::vector<int> input);
Trace RecordSudoku(std::vector<int> input);

}  // namespace algoviz
