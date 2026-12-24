#pragma once
#include <utility>
#include <vector>

#include "core/step.hpp"
#include "recorders/greedy/greedy.hpp"

// The branch and bound programs in third_party/dsa/C/Algorithms/BranchAndBound. The problems made up
// here are at the sizes the C files fix: a 5 by 5 grid for A*, 4 workers, 4 cities, up to 8 queens.
// The films take other sizes too.
namespace algoviz {

struct Maze {
  std::vector<std::vector<int>> cells;          // 1 is a wall
  std::pair<int, int> start{0, 0}, goal{4, 4};  // row, column
};
Maze MakeMaze(const std::vector<int>& input);  // 5 by 5, from (0,0) to (4,4), as AStar.c's main
// `path` receives row, column of each cell from start to goal, then the cost; empty if there is none.
Trace FilmAStar(const Maze& maze, std::vector<int>* path = nullptr);

using Costs = std::vector<std::vector<int>>;  // square
Costs MakeJobCosts(const std::vector<int>& input);  // 4 by 4
Trace FilmJobAssignment(const Costs& cost, std::vector<int>* answer = nullptr);  // cost, then each job

Bag MakeBranchBag(const std::vector<int>& input);
Trace FilmKnapsackBranchAndBound(const Bag& bag, int* profit = nullptr);

int BranchQueensFor(const std::vector<int>& input);  // 4 to 8
Trace FilmNQueensBranchAndBound(int n, std::vector<int>* columns = nullptr);

Costs MakeDistances(const std::vector<int>& input);  // 4 cities, symmetric, every pair joined
// A cost of 0 is no road. `answer` receives the cost, then the tour; only INT_MAX if there is none.
Trace FilmTravelingSalesman(const Costs& cost, std::vector<int>* answer = nullptr);

Trace RecordAStar(std::vector<int> input);
Trace RecordJobAssignment(std::vector<int> input);
Trace RecordKnapsackBranchAndBound(std::vector<int> input);
Trace RecordNQueensBranchAndBound(std::vector<int> input);
Trace RecordTravelingSalesman(std::vector<int> input);

}  // namespace algoviz
