#include <gtest/gtest.h>

#include <vector>

#include "core/input.hpp"
#include "recorders/backtracking/backtracking.hpp"

// Your backtracking files, renamed per file so they can all be linked (see tests/CMakeLists.txt).
extern "C" {
int gcol_graphColoring(int graph[][4], int m, int color[], int v);
int ham_hamCycle(int graph[][5], int path[], int pos);
int nq_solveNQueens(int board[][8], int row, int n);
int nqb_solve(int n, int row, int cols, int diag1, int diag2);
int sud_solveSudoku(int grid[9][9]);
}

namespace algoviz {
namespace {

std::vector<std::vector<int>> Inputs() {
  std::vector<std::vector<int>> all;
  for (std::uint32_t seed = 1; seed <= 60; ++seed)
    all.push_back(
        MakeInput(seed % 3 ? InputKind::Random : InputKind::FewUnique, 4 + static_cast<int>(seed % 12) * 4, seed));
  return all;
}

TEST(Backtracking, GraphColoringMatchesYourCode) {
  int failed = 0;
  for (const auto& input : Inputs()) {
    const Coloring problem = MakeColoring(input);
    std::vector<int> ours;
    FilmGraphColoring(problem, &ours);
    int graph[4][4] = {};
    for (const auto& arc : problem.net.arcs) graph[arc.from][arc.to] = graph[arc.to][arc.from] = 1;
    int color[4] = {};
    const bool found = gcol_graphColoring(graph, problem.colors, color, 0);
    EXPECT_EQ(ours, found ? std::vector<int>(color, color + 4) : std::vector<int>{});
    failed += !found;
  }
  EXPECT_GT(failed, 0);  // "not enough colours" comes up too
}

TEST(Backtracking, HamiltonianCycleMatchesYourCode) {
  int found_any = 0, none = 0;
  for (const auto& input : Inputs()) {
    const Net net = MakeHamiltonian(input);
    std::vector<int> ours;
    FilmHamiltonianCycle(net, &ours);
    int graph[5][5] = {};
    for (const auto& arc : net.arcs) graph[arc.from][arc.to] = graph[arc.to][arc.from] = 1;
    int path[5] = {0, -1, -1, -1, -1};
    std::vector<int> theirs;
    if (ham_hamCycle(graph, path, 1)) {
      theirs.assign(path, path + 5);
      theirs.push_back(path[0]);
      ++found_any;
    } else {
      ++none;
    }
    EXPECT_EQ(ours, theirs);
  }
  EXPECT_GT(found_any, 0);
  EXPECT_GT(none, 0);
}

TEST(Backtracking, NQueensMatchesYourCode) {
  for (int n = 4; n <= 8; ++n) {
    std::vector<int> ours;
    FilmNQueens(n, &ours);
    int board[8][8] = {};
    ASSERT_TRUE(nq_solveNQueens(board, 0, n));
    std::vector<int> theirs;
    for (int r = 0; r < n; ++r)
      for (int c = 0; c < n; ++c)
        if (board[r][c]) theirs.push_back(c);
    EXPECT_EQ(ours, theirs) << "n = " << n;
  }
}

TEST(Backtracking, NQueensBitmaskMatchesYourCode) {
  for (int n = 4; n <= 6; ++n) {
    int ours = 0;
    FilmNQueensBitmask(n, &ours);
    EXPECT_EQ(ours, nqb_solve(n, 0, 0, 0, 0)) << "n = " << n;
  }
}

TEST(Backtracking, SudokuMatchesYourCode) {
  for (const auto& input : Inputs()) {
    const Sudoku puzzle = MakeSudoku(input);
    Sudoku ours{};
    FilmSudoku(puzzle, &ours);
    int grid[9][9];
    for (int r = 0; r < 9; ++r)
      for (int c = 0; c < 9; ++c) grid[r][c] = puzzle[static_cast<std::size_t>(r)][static_cast<std::size_t>(c)];
    ASSERT_TRUE(sud_solveSudoku(grid));
    for (int r = 0; r < 9; ++r)
      for (int c = 0; c < 9; ++c) EXPECT_EQ(ours[static_cast<std::size_t>(r)][static_cast<std::size_t>(c)], grid[r][c]);
  }
}

}  // namespace
}  // namespace algoviz
