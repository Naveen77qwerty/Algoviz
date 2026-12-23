#pragma once
#include <vector>

#include "core/step.hpp"

// Union-find, from third_party/dsa/C/data_structures/non-linear/DisjointSet.
namespace algoviz {

struct Unions {
  struct Op {
    bool join = true;  // unionSets, or else connected
    int a = 0;
    int b = 0;
  };
  int n = 0;
  std::vector<Op> ops;
};

Unions MakeUnions(const std::vector<int>& input);

// `out` receives what each call returns, then parent[], rank[] and the number of sets at the end.
Trace FilmDisjointSet(const Unions& unions, std::vector<int>* out = nullptr);
Trace RecordDisjointSet(std::vector<int> input);

}  // namespace algoviz
