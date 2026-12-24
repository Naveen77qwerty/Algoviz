#pragma once
#include <map>
#include <string>

#include "custom/custom.hpp"

namespace algoviz {

// The custom input of the program at this path under third_party/dsa/C, without ".c"
// ("sorting_algorithms/linear/Bubble_sort"), or null if it has none.
const Custom* CustomFor(const std::string& path);

// Each family adds its programs, by the same paths.
using Customs = std::map<std::string, Custom>;
void AddSorting(Customs& all);
void AddSearching(Customs& all);
void AddStructures(Customs& all);
void AddLists(Customs& all);
void AddTrees(Customs& all);
void AddHashing(Customs& all);
void AddTraversals(Customs& all);
void AddGraphs(Customs& all);
void AddWeightedGraphs(Customs& all);
void AddMatching(Customs& all);
void AddGreedy(Customs& all);
void AddDynamicProgramming(Customs& all);
void AddBacktracking(Customs& all);
void AddBranchAndBound(Customs& all);
void AddDivideAndConquer(Customs& all);

}  // namespace algoviz
