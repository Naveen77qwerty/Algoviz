#pragma once
#include <array>
#include <vector>

#include "core/step.hpp"
#include "recorders/greedy/greedy.hpp"

// The branch and bound programs in third_party/dsa/C/Algorithms/BranchAndBound, at the sizes the C
// files fix: a 5 by 5 grid for A*, 4 workers, 4 cities, up to 8 queens.
namespace algoviz {

using Maze = std::array<std::array<int, 5>, 5>;  // 1 is a wall; the way runs from (0,0) to (4,4)
Maze MakeMaze(const std::vector<int>& input);
// `path` receives row, column of each cell from start to goal, then the cost; empty if there is none.
Trace FilmAStar(const Maze& maze, std::vector<int>* path = nullptr);

using Costs = std::array<std::array<int, 4>, 4>;
Costs MakeJobCosts(const std::vector<int>& input);
Trace FilmJobAssignment(const Costs& cost, std::vector<int>* answer = nullptr);  // cost, then each job

Bag MakeBranchBag(const std::vector<int>& input);
Trace FilmKnapsackBranchAndBound(const Bag& bag, int* profit = nullptr);

Trace FilmNQueensBranchAndBound(int n, std::vector<int>* columns = nullptr);

Costs MakeDistances(const std::vector<int>& input);  // symmetric, every pair joined
Trace FilmTravelingSalesman(const Costs& cost, std::vector<int>* answer = nullptr);  // cost, then the tour

Trace RecordAStar(std::vector<int> input);
Trace RecordJobAssignment(std::vector<int> input);
Trace RecordKnapsackBranchAndBound(std::vector<int> input);
Trace RecordNQueensBranchAndBound(std::vector<int> input);
Trace RecordTravelingSalesman(std::vector<int> input);

}  // namespace algoviz
