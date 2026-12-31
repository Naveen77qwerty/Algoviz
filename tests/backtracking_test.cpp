#include <gtest/gtest.h>

#include <algorithm>
#include <random>
#include <set>
#include <utility>
#include <vector>

#include "core/input.hpp"
#include "fits.hpp"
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

TEST(Backtracking, NQueensBitmaskRejectsInvalidBoardSizes) {
  EXPECT_EQ(nqb_solve(-1, 0, 0, 0, 0), 0);
  EXPECT_EQ(nqb_solve(31, 0, 0, 0, 0), 0);
  EXPECT_EQ(nqb_solve(0, 0, 0, 0, 0), 1);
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

// Every pair of `n` nodes, in order: 0-1 0-2 ... 1-2 ...
std::vector<std::pair<int, int>> Pairs(int n) {
  std::vector<std::pair<int, int>> all;
  for (int a = 0; a < n; ++a)
    for (int b = a + 1; b < n; ++b) all.emplace_back(a, b);
  return all;
}

TEST(Backtracking, GraphColoringMatchesYourCodeOnEveryGraphOfItsSize) {
  const auto pairs = Pairs(4);  // GraphColoring.c's #define V 4
  for (int set = 0; set < 1 << pairs.size(); ++set)
    for (int m = 0; m <= 6; ++m) {
      Coloring problem;
      problem.net.n = 4;
      problem.colors = m;
      int graph[4][4] = {};
      for (std::size_t k = 0; k < pairs.size(); ++k)
        if (set >> k & 1) {
          const auto [a, b] = pairs[k];
          problem.net.arcs.push_back({a, b});
          graph[a][b] = graph[b][a] = 1;
        }
      Place(problem.net);
      std::vector<int> ours;
      const Trace trace = FilmGraphColoring(problem, &ours);
      int color[4] = {};
      const bool found = gcol_graphColoring(graph, m, color, 0);
      EXPECT_EQ(ours, found ? std::vector<int>(color, color + 4) : std::vector<int>{}) << set << " " << m;
      EXPECT_EQ(BadCaption(trace), "");
    }
}

TEST(Backtracking, HamiltonianCycleMatchesYourCodeOnEveryGraphOfItsSize) {
  const auto pairs = Pairs(5);  // HamiltonianCycle.c's #define V 5
  int found_any = 0;
  for (int set = 0; set < 1 << pairs.size(); ++set) {
    Net net;
    net.n = 5;
    int graph[5][5] = {};
    for (std::size_t k = 0; k < pairs.size(); ++k)
      if (set >> k & 1) {
        const auto [a, b] = pairs[k];
        net.arcs.push_back({a, b});
        graph[a][b] = graph[b][a] = 1;
      }
    Ring(net);
    std::vector<int> ours;
    const Trace trace = FilmHamiltonianCycle(net, &ours);
    int path[5] = {0, -1, -1, -1, -1};
    std::vector<int> theirs;
    if (ham_hamCycle(graph, path, 1)) {
      theirs.assign(path, path + 5);
      theirs.push_back(0);
      ++found_any;
    }
    EXPECT_EQ(ours, theirs) << set;
    EXPECT_EQ(BadCaption(trace), "");
  }
  EXPECT_GT(found_any, 0);
}

// On any graph of 1 to 7 vertices, a cycle is found exactly when one exists (every order of the
// other vertices tried), and what is found is one: every vertex once, each step an edge, and
// back to 0. With fewer than 3 vertices there is none: 0 1 0 would cross one edge twice.
TEST(Backtracking, HamiltonianCycleIsFoundExactlyWhenThereIsOne) {
  std::mt19937 rng(61);
  int found = 0;
  for (int round = 0; round < 400; ++round) {
    const int n = 1 + round % 7;
    Net net;
    net.n = n;
    std::vector<std::vector<bool>> adj(static_cast<std::size_t>(n), std::vector<bool>(static_cast<std::size_t>(n)));
    for (const auto& [a, b] : Pairs(n))
      if (static_cast<int>(rng() % 100) < 30 + round % 5 * 15) {
        net.arcs.push_back({a, b});
        adj[static_cast<std::size_t>(a)][static_cast<std::size_t>(b)] = true;
        adj[static_cast<std::size_t>(b)][static_cast<std::size_t>(a)] = true;
      }
    Ring(net);
    std::vector<int> order(static_cast<std::size_t>(n));
    for (int k = 0; k < n; ++k) order[static_cast<std::size_t>(k)] = k;
    bool exists = false;
    if (n >= 3) do {
        bool ok = true;
        for (int k = 0; k < n && ok; ++k)
          ok = adj[static_cast<std::size_t>(order[static_cast<std::size_t>(k)])]
                  [static_cast<std::size_t>(order[static_cast<std::size_t>((k + 1) % n)])];
        exists |= ok;
      } while (!exists && std::next_permutation(order.begin() + 1, order.end()));
    std::vector<int> cycle;
    FilmHamiltonianCycle(net, &cycle);
    ASSERT_EQ(!cycle.empty(), exists) << "round " << round << ", " << n << " vertices";
    if (cycle.empty()) continue;
    ++found;
    ASSERT_EQ(cycle.size(), static_cast<std::size_t>(n) + 1);
    EXPECT_EQ(cycle.front(), 0);
    EXPECT_EQ(cycle.back(), 0);
    EXPECT_EQ(std::set<int>(cycle.begin(), cycle.end() - 1).size(), static_cast<std::size_t>(n));
    for (std::size_t k = 0; k + 1 < cycle.size(); ++k)
      EXPECT_TRUE(adj[static_cast<std::size_t>(cycle[k])][static_cast<std::size_t>(cycle[k + 1])]);
  }
  EXPECT_GT(found, 50);
}

// A graph's spots run from 0 to 100 each way: the ring reaches the top and the bottom, and its two
// sides mirror each other, so no node is drawn off the picture or out of place.
TEST(Backtracking, TheRingFillsThePictureAndNoMore) {
  for (int n = 2; n <= 14; ++n) {
    Net net;
    net.n = n;
    Ring(net);
    int top = 100, bottom = 0;
    for (int k = 0; k < n; ++k) {
      const auto [x, y] = net.spots[static_cast<std::size_t>(k)];
      EXPECT_TRUE(x >= 0 && x <= 100 && y >= 0 && y <= 100) << n << ": " << x << "," << y;
      top = std::min(top, y), bottom = std::max(bottom, y);
      const auto [mx, my] = net.spots[static_cast<std::size_t>((n - k) % n)];
      EXPECT_EQ(x + mx, 100) << n;
      EXPECT_EQ(y, my) << n;
    }
    EXPECT_EQ(top, 0) << n;
    EXPECT_EQ(bottom, 100) << n;
  }
}

// Other sizes run the same films; what is checked there is that the counts which turn a search away
// as too long agree with the films, step for step.
TEST(Backtracking, StepCountsAgreeWithTheFilmsOnAnyGraph) {
  std::mt19937 rng(5);
  for (int round = 0; round < 400; ++round) {
    const int n = 1 + round % 10;
    const int percent = static_cast<int>(rng() % 101);
    Net net;
    net.n = n;
    for (const auto& [a, b] : Pairs(n))
      if (static_cast<int>(rng() % 100) < percent) net.arcs.push_back({a, b});
    Place(net);
    const Coloring problem{net, static_cast<int>(rng() % 7)};
    const int coloring = ColoringSteps(problem, 4000);
    if (coloring <= 4000) {
      const Trace trace = FilmGraphColoring(problem);
      EXPECT_EQ(coloring, static_cast<int>(trace.steps.size()));
      EXPECT_EQ(BadCaption(trace), "");
    }
    Ring(net);
    const int hamiltonian = HamiltonianSteps(net, 4000);
    if (hamiltonian <= 4000) {
      const Trace trace = FilmHamiltonianCycle(net);
      EXPECT_EQ(hamiltonian, static_cast<int>(trace.steps.size()));
      EXPECT_EQ(BadCaption(trace), "");
    }
  }
}

TEST(Backtracking, QueensMatchYourCodeOnEveryBoardTheyTake) {
  for (int n = 1; n <= 8; ++n) {
    std::vector<int> ours;
    EXPECT_EQ(BadCaption(FilmNQueens(n, &ours)), "") << n;
    int board[8][8] = {};
    std::vector<int> theirs;
    if (nq_solveNQueens(board, 0, n))
      for (int r = 0; r < n; ++r)
        for (int c = 0; c < n; ++c)
          if (board[r][c]) theirs.push_back(c);
    EXPECT_EQ(ours, theirs) << "n = " << n;
    int count = 0;
    EXPECT_EQ(BadCaption(FilmNQueensBitmask(n, &count)), "") << n;
    EXPECT_EQ(count, nqb_solve(n, 0, 0, 0, 0)) << "n = " << n;
  }
}

// Made-up puzzles with cells changed at random: some clash in the digits given, which
// SudokuSolver.c now refuses, some have no answer, and some are full already.
TEST(Backtracking, SudokuMatchesYourCodeOnAnyGrid) {
  std::mt19937 rng(11);
  int given_twice = 0, unsolved = 0;
  for (std::uint32_t round = 0; round < 300; ++round) {
    Sudoku puzzle = MakeSudoku(MakeInput(InputKind::Random, 4 + static_cast<int>(round % 12) * 4, round + 1));
    const auto cell = [&]() -> int& { return puzzle[rng() % 9][rng() % 9]; };
    if (round % 3 == 0) {  // full, then a few cells emptied
      FilmSudoku(Sudoku(puzzle), &puzzle);
      for (int k = 0; k < static_cast<int>(rng() % 4); ++k) cell() = 0;
    }
    for (int k = 0; k < 1 + static_cast<int>(rng() % 3); ++k) cell() = static_cast<int>(rng() % 10);
    const int tries = SudokuTries(puzzle, 3999);
    if (tries > 3999) continue;
    Sudoku ours{};
    const Trace trace = FilmSudoku(puzzle, &ours);
    EXPECT_EQ(tries + 1, static_cast<int>(trace.steps.size()));
    int grid[9][9];
    for (std::size_t r = 0; r < 9; ++r)
      for (std::size_t c = 0; c < 9; ++c) grid[r][c] = puzzle[r][c];
    const bool found = sud_solveSudoku(grid);
    for (std::size_t r = 0; r < 9; ++r)
      for (std::size_t c = 0; c < 9; ++c) EXPECT_EQ(ours[r][c], grid[r][c]);
    EXPECT_EQ(BadCaption(trace), "");
    // what it fills breaks no rule, keeps every digit given, and has no dot left; given a digit
    // twice there is no answer to find
    const bool clash = !SudokuClash(puzzle).empty();
    if (found) {
      EXPECT_EQ(SudokuClash(ours), "") << "round " << round;
      for (std::size_t r = 0; r < 9; ++r)
        for (std::size_t c = 0; c < 9; ++c) {
          EXPECT_NE(ours[r][c], 0);
          if (puzzle[r][c]) {
            EXPECT_EQ(ours[r][c], puzzle[r][c]);
          }
        }
    }
    if (clash) {
      EXPECT_FALSE(found) << "round " << round;
    }
    EXPECT_EQ(trace.scenes.back().caption == "Done: every row, column and box has 1 to 9.", found);
    given_twice += clash;
    unsolved += !found && !clash;
  }
  EXPECT_GT(given_twice, 0);
  EXPECT_GT(unsolved, 0);
}

}  // namespace
}  // namespace algoviz
