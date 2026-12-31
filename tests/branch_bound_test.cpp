#include <gtest/gtest.h>

#include <algorithm>
#include <climits>
#include <cstring>
#include <numeric>
#include <random>
#include <regex>
#include <string>
#include <vector>

#include "capture.hpp"
#include "core/input.hpp"
#include "fits.hpp"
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
      for (int c = 0; c < 5; ++c) grid[r][c] = maze.cells[static_cast<std::size_t>(r)][static_cast<std::size_t>(c)];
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

// ---- any problem, against the C where it is that size and against every answer where it is not ----

// The fewest steps from the start to each cell over open cells, the start itself counted as open,
// as aStar() never checks it; -1 where there is no way.
std::vector<std::vector<int>> Steps(const Maze& maze) {
  const int rows = static_cast<int>(maze.cells.size()), cols = static_cast<int>(maze.cells[0].size());
  std::vector<std::vector<int>> dist(maze.cells.size(), std::vector<int>(maze.cells[0].size(), -1));
  std::vector<std::pair<int, int>> queue{maze.start};
  dist[static_cast<std::size_t>(maze.start.first)][static_cast<std::size_t>(maze.start.second)] = 0;
  for (std::size_t k = 0; k < queue.size(); ++k) {
    const auto [r, c] = queue[k];
    for (const auto& [dr, dc] : {std::pair{-1, 0}, {1, 0}, {0, -1}, {0, 1}}) {
      const int nr = r + dr, nc = c + dc;
      if (nr < 0 || nr >= rows || nc < 0 || nc >= cols) continue;
      const auto ur = static_cast<std::size_t>(nr), uc = static_cast<std::size_t>(nc);
      if (maze.cells[ur][uc] || dist[ur][uc] >= 0) continue;
      dist[ur][uc] = dist[static_cast<std::size_t>(r)][static_cast<std::size_t>(c)] + 1;
      queue.emplace_back(nr, nc);
    }
  }
  return dist;
}

TEST(BranchAndBound, AStarMatchesYourCodeOnAnyGrid) {
  std::mt19937 rng(21);
  int blocked = 0, from_a_wall = 0;
  for (int round = 0; round < 400; ++round) {
    const bool c_size = round % 2 == 0;  // AStar.c's 5 by 5, else any size the input takes
    const int rows = c_size ? 5 : 1 + static_cast<int>(rng() % 14),
              cols = c_size ? 5 : 1 + static_cast<int>(rng() % 12);
    const int percent = static_cast<int>(rng() % 50);
    Maze maze;
    maze.cells.assign(static_cast<std::size_t>(rows), std::vector<int>(static_cast<std::size_t>(cols)));
    for (auto& row : maze.cells)
      for (int& v : row) v = static_cast<int>(rng() % 100) < percent;
    maze.start = {static_cast<int>(rng() % rows), static_cast<int>(rng() % cols)};
    maze.goal = {static_cast<int>(rng() % rows), static_cast<int>(rng() % cols)};
    std::vector<int> ours;
    const Trace trace = FilmAStar(maze, &ours);
    EXPECT_EQ(BadCaption(trace), "");
    const int best = Steps(maze)[static_cast<std::size_t>(maze.goal.first)][static_cast<std::size_t>(maze.goal.second)];
    blocked += best < 0;
    from_a_wall += maze.cells[static_cast<std::size_t>(maze.start.first)][static_cast<std::size_t>(maze.start.second)];
    if (best < 0 ||
        (maze.start != maze.goal &&
         maze.cells[static_cast<std::size_t>(maze.goal.first)][static_cast<std::size_t>(maze.goal.second)])) {
      EXPECT_TRUE(ours.empty());
    } else {
      ASSERT_FALSE(ours.empty());
      EXPECT_EQ(ours.back(), best);  // A* with the distance left as h finds a shortest way
      EXPECT_EQ(static_cast<int>(ours.size()), 2 * (best + 1) + 1);
      for (std::size_t k = 2; k + 1 < ours.size(); k += 2)  // each step to a neighbour
        EXPECT_EQ(std::abs(ours[k] - ours[k - 2]) + std::abs(ours[k + 1] - ours[k - 1]), 1);
    }
    if (!c_size) continue;
    int grid[5][5];
    for (int r = 0; r < 5; ++r)
      for (int c = 0; c < 5; ++c) grid[r][c] = maze.cells[static_cast<std::size_t>(r)][static_cast<std::size_t>(c)];
    const std::string printed =
        Captured([&] { astar_aStar(grid, maze.start.first, maze.start.second, maze.goal.first, maze.goal.second); });
    if (printed.find("No path") != std::string::npos)
      EXPECT_TRUE(ours.empty()) << printed;
    else
      EXPECT_EQ(ours, Numbers(printed)) << printed;
  }
  EXPECT_GT(blocked, 0);
  EXPECT_GT(from_a_wall, 0);
}

TEST(BranchAndBound, JobAssignmentMatchesYourCodeOnAnyCosts) {
  std::mt19937 rng(22);
  for (int round = 0; round < 300; ++round) {
    const int n = round % 2 == 0 ? 4 : 1 + static_cast<int>(rng() % 5);
    const int top = round % 3 == 0 ? 3 : 100;  // few values: many ties
    Costs cost(static_cast<std::size_t>(n), std::vector<int>(static_cast<std::size_t>(n)));
    for (auto& row : cost)
      for (int& v : row) v = static_cast<int>(rng() % static_cast<unsigned>(top));
    std::vector<int> ours;
    EXPECT_EQ(BadCaption(FilmJobAssignment(cost, &ours)), "");
    // the cheapest of every assignment
    std::vector<int> jobs(static_cast<std::size_t>(n));
    std::iota(jobs.begin(), jobs.end(), 0);
    int best = INT_MAX;
    do {
      int sum = 0;
      for (int w = 0; w < n; ++w)
        sum += cost[static_cast<std::size_t>(w)][static_cast<std::size_t>(jobs[static_cast<std::size_t>(w)])];
      best = std::min(best, sum);
    } while (std::next_permutation(jobs.begin(), jobs.end()));
    ASSERT_EQ(static_cast<int>(ours.size()), n + 1);
    EXPECT_EQ(ours[0], best);
    std::vector<int> given(ours.begin() + 1, ours.end());
    int sum = 0;
    for (int w = 0; w < n; ++w)
      sum += cost[static_cast<std::size_t>(w)][static_cast<std::size_t>(given[static_cast<std::size_t>(w)])];
    EXPECT_EQ(sum, best);
    std::sort(given.begin(), given.end());
    EXPECT_EQ(given, jobs);  // each job once
    if (n != 4) continue;
    int matrix[4][4];
    for (int r = 0; r < 4; ++r)
      for (int c = 0; c < 4; ++c) matrix[r][c] = cost[static_cast<std::size_t>(r)][static_cast<std::size_t>(c)];
    const std::vector<int> printed = Numbers(Captured([&] { job_jobAssignment(matrix); }));
    std::vector<int> theirs{printed.at(0)};
    for (std::size_t k = 2; k < printed.size(); k += 2) theirs.push_back(printed[k]);
    EXPECT_EQ(ours, theirs);
  }
}

TEST(BranchAndBound, KnapsackMatchesYourCodeOnAnyItems) {
  std::mt19937 rng(23);
  int missed = 0;
  for (int round = 0; round < 600; ++round) {
    Bag bag;
    const int n = static_cast<int>(rng() % 8);
    const bool negative = round % 2;
    for (int k = 0; k < n; ++k)
      bag.items.push_back({1 + static_cast<int>(rng() % 99), (negative ? -99 : 0) + static_cast<int>(rng() % 1000)});
    bag.capacity = static_cast<int>(rng() % 1000) % (round % 3 == 0 ? 1000 : 60);
    int ours = 0;
    EXPECT_EQ(BadCaption(FilmKnapsackBranchAndBound(bag, &ours)), "");
    kbb_n = n;
    for (int k = 0; k < n; ++k)
      kbb_items[k] = {bag.items[static_cast<std::size_t>(k)].weight, bag.items[static_cast<std::size_t>(k)].value};
    EXPECT_EQ(ours, kbb_knapsack(bag.capacity));
    int best = 0;
    for (int set = 0; set < 1 << n; ++set) {
      int weight = 0, value = 0;
      for (int k = 0; k < n; ++k)
        if (set >> k & 1)
          weight += bag.items[static_cast<std::size_t>(k)].weight,
              value += bag.items[static_cast<std::size_t>(k)].value;
      if (weight <= bag.capacity) best = std::max(best, value);
    }
    const bool all_worth_something =
        std::all_of(bag.items.begin(), bag.items.end(), [](const Item& it) { return it.value >= 0; });
    if (all_worth_something) EXPECT_EQ(ours, best);
    else EXPECT_LE(ours, best);
    missed += ours < best;
  }
  EXPECT_GT(missed, 0);  // a value below 0 can pull a bound under the best
}

TEST(BranchAndBound, NQueensMatchesYourCodeOnEveryBoard) {
  for (int n = 1; n <= 8; ++n) {
    std::vector<int> ours;
    EXPECT_EQ(BadCaption(FilmNQueensBranchAndBound(n, &ours)), "");
    std::memset(nqbb_board, 0, sizeof nqbb_board);
    std::memset(nqbb_colUsed, 0, sizeof nqbb_colUsed);
    std::memset(nqbb_diag1Used, 0, sizeof nqbb_diag1Used);
    std::memset(nqbb_diag2Used, 0, sizeof nqbb_diag2Used);
    std::vector<int> theirs;
    if (nqbb_solveNQueens(0, n))
      for (int r = 0; r < n; ++r)
        for (int c = 0; c < n; ++c)
          if (nqbb_board[r][c]) theirs.push_back(c);
    EXPECT_EQ(ours, theirs) << "n = " << n;
  }
}

TEST(BranchAndBound, TravelingSalesmanMatchesYourCodeOnAnyMap) {
  std::mt19937 rng(24);
  int no_tour = 0;
  for (int round = 0; round < 400; ++round) {
    const int n = round % 2 == 0 ? 4 : 3 + static_cast<int>(rng() % 3);
    Costs cost(static_cast<std::size_t>(n), std::vector<int>(static_cast<std::size_t>(n), 0));
    for (int i = 0; i < n; ++i)
      for (int j = i + 1; j < n; ++j)
        cost[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)] =
            cost[static_cast<std::size_t>(j)][static_cast<std::size_t>(i)] =
                round % 3 && rng() % 4 == 0 ? 0 : 1 + static_cast<int>(rng() % 99);
    bool enough = true;  // the input refuses a city with fewer than 2 roads
    for (const auto& row : cost) enough &= std::count_if(row.begin(), row.end(), [](int v) { return v != 0; }) >= 2;
    if (!enough) continue;
    std::vector<int> ours;
    EXPECT_EQ(BadCaption(FilmTravelingSalesman(cost, &ours)), "");
    std::vector<int> order(static_cast<std::size_t>(n - 1));
    std::iota(order.begin(), order.end(), 1);
    int best = INT_MAX;
    do {
      int sum = 0, at = 0;
      bool roads = true;
      for (int v : order)
        roads &= cost[static_cast<std::size_t>(at)][static_cast<std::size_t>(v)] != 0,
            sum += cost[static_cast<std::size_t>(at)][static_cast<std::size_t>(v)], at = v;
      roads &= cost[static_cast<std::size_t>(at)][0] != 0;
      if (roads) best = std::min(best, sum + cost[static_cast<std::size_t>(at)][0]);
    } while (std::next_permutation(order.begin(), order.end()));
    ASSERT_FALSE(ours.empty());
    EXPECT_EQ(ours[0], best);
    no_tour += best == INT_MAX;
    if (best == INT_MAX) {
      EXPECT_EQ(ours.size(), 1u);
    } else {
      ASSERT_EQ(static_cast<int>(ours.size()), n + 2);
      int sum = 0;
      for (int k = 2; k <= n + 1; ++k) {
        const int road = cost[static_cast<std::size_t>(ours[static_cast<std::size_t>(k - 1)])]
                             [static_cast<std::size_t>(ours[static_cast<std::size_t>(k)])];
        EXPECT_NE(road, 0);
        sum += road;
      }
      EXPECT_EQ(sum, best);
    }
    if (n != 4) continue;
    int matrix[4][4];
    for (int r = 0; r < 4; ++r)
      for (int c = 0; c < 4; ++c) matrix[r][c] = cost[static_cast<std::size_t>(r)][static_cast<std::size_t>(c)];
    tsp_finalRes = INT_MAX;
    tsp_tsp(matrix);
    std::vector<int> theirs{tsp_finalRes};
    theirs.insert(theirs.end(), tsp_finalPath, tsp_finalPath + 5);
    EXPECT_EQ(ours, theirs);
  }
  EXPECT_GT(no_tour, 0);
}

}  // namespace
}  // namespace algoviz
