#include "custom/registry.hpp"

namespace algoviz {

const Custom* CustomFor(const std::string& path) {
  static const Customs all = [] {
    Customs made;
    AddSorting(made);
    AddSearching(made);
    AddStructures(made);
    AddLists(made);
    AddTrees(made);
    AddHashing(made);
    AddTraversals(made);
    AddGraphs(made);
    AddWeightedGraphs(made);
    AddMatching(made);
    AddGreedy(made);
    AddDynamicProgramming(made);
    AddBacktracking(made);
    AddBranchAndBound(made);
    AddDivideAndConquer(made);
    return made;
  }();
  const auto found = all.find(path);
  return found == all.end() ? nullptr : &found->second;
}

}  // namespace algoviz
