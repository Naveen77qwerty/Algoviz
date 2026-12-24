#include <gtest/gtest.h>

#include <climits>
#include <cstring>
#include <regex>
#include <string>
#include <vector>

#include "capture.hpp"
#include "core/input.hpp"
#include "recorders/branch_bound/branch_bound.hpp"

// Your branch and bound files, renamed per file so they can all be linked (see tests/CMakeLists.txt).
extern "C" {
void astar_aStar(int grid[5][5], int srcX, int srcY, int destX, int destY);
void job_jobAssignment(int costMatrix[4][4]);
struct KbbItem {
  int weight, value;
};
extern KbbItem kbb_items[100];
extern int kbb_n;
int kbb_knapsack(int capacity);
extern int nqbb_board[8][8], nqbb_colUsed[8], nqbb_diag1Used[15], nqbb_diag2Used[15];
int nqbb_solveNQueens(int row, int n);
extern int tsp_finalRes, tsp_finalPath[5];
void tsp_tsp(int cost[4][4]);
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

std::vector<int> Numbers(const std::string& text) {
  std::vector<int> out;
  const std::regex number("-?[0-9]+");
  for (auto it = std::sregex_iterator(text.begin(), text.end(), number); it != std::sregex_iterator(); ++it)
    out.push_back(std::stoi(it->str()));
  return out;
}

TEST(BranchAndBound, AStarMatchesYourCode) {
  int blocked = 0;
  for (const auto& input : Inputs()) {
    const Maze maze = MakeMaze(input);
    std::vector<int> ours;
    FilmAStar(maze, &ours);
    int grid[5][5];
    for (int r = 0; r < 5; ++r)
      for (int c = 0; c < 5; ++c) grid[r][c] = maze[static_cast<std::size_t>(r)][static_cast<std::size_t>(c)];
    const std::string printed = Captured([&] { astar_aStar(grid, 0, 0, 4, 4); });
    if (printed.find("No path") != std::string::npos) {
      EXPECT_TRUE(ours.empty());
      ++blocked;
    } else {
      EXPECT_EQ(ours, Numbers(printed)) << printed;
    }
  }
  EXPECT_GT(blocked, 0);
  EXPECT_LT(blocked, 30);
}

TEST(BranchAndBound, JobAssignmentMatchesYourCode) {
  for (const auto& input : Inputs()) {
    const Costs cost = MakeJobCosts(input);
    std::vector<int> ours;
    FilmJobAssignment(cost, &ours);
    int matrix[4][4];
    for (int r = 0; r < 4; ++r)
      for (int c = 0; c < 4; ++c) matrix[r][c] = cost[static_cast<std::size_t>(r)][static_cast<std::size_t>(c)];
    const std::vector<int> printed = Numbers(Captured([&] { job_jobAssignment(matrix); }));
    std::vector<int> theirs{printed.at(0)};
    for (std::size_t k = 2; k < printed.size(); k += 2) theirs.push_back(printed[k]);  // "Worker i -> Job j"
    EXPECT_EQ(ours, theirs);
  }
}

TEST(BranchAndBound, KnapsackMatchesYourCode) {
  for (const auto& input : Inputs()) {
    const Bag bag = MakeBranchBag(input);
    int ours = 0;
    FilmKnapsackBranchAndBound(bag, &ours);
    kbb_n = static_cast<int>(bag.items.size());
    for (int k = 0; k < kbb_n; ++k)
      kbb_items[k] = {bag.items[static_cast<std::size_t>(k)].weight, bag.items[static_cast<std::size_t>(k)].value};
    EXPECT_EQ(ours, kbb_knapsack(bag.capacity));
  }
}

TEST(BranchAndBound, NQueensMatchesYourCode) {
  for (int n = 4; n <= 8; ++n) {
    std::vector<int> ours;
    FilmNQueensBranchAndBound(n, &ours);
    std::memset(nqbb_board, 0, sizeof nqbb_board);
    std::memset(nqbb_colUsed, 0, sizeof nqbb_colUsed);
    std::memset(nqbb_diag1Used, 0, sizeof nqbb_diag1Used);
    std::memset(nqbb_diag2Used, 0, sizeof nqbb_diag2Used);
    ASSERT_TRUE(nqbb_solveNQueens(0, n));
    std::vector<int> theirs;
    for (int r = 0; r < n; ++r)
      for (int c = 0; c < n; ++c)
        if (nqbb_board[r][c]) theirs.push_back(c);
    EXPECT_EQ(ours, theirs) << "n = " << n;
  }
}

TEST(BranchAndBound, TravelingSalesmanMatchesYourCode) {
  for (const auto& input : Inputs()) {
    const Costs cost = MakeDistances(input);
    std::vector<int> ours;
    FilmTravelingSalesman(cost, &ours);
    int matrix[4][4];
    for (int r = 0; r < 4; ++r)
      for (int c = 0; c < 4; ++c) matrix[r][c] = cost[static_cast<std::size_t>(r)][static_cast<std::size_t>(c)];
    tsp_finalRes = INT_MAX;
    tsp_tsp(matrix);
    std::vector<int> theirs{tsp_finalRes};
    theirs.insert(theirs.end(), tsp_finalPath, tsp_finalPath + 5);
    EXPECT_EQ(ours, theirs);
  }
}

}  // namespace
}  // namespace algoviz
