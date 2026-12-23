#pragma once
#include <vector>

#include "core/step.hpp"

// Union-find, from third_party/dsa/C/data_structures/non-linear/DisjointSet.
namespace algoviz {

struct Unions {
  enum class Call { Union, Connected, Find };  // unionSets(a, b), connected(a, b), find(a)
  struct Op {
    Call call = Call::Union;
    int a = 0;
    int b = 0;  // not used by find
  };
  int n = 0;
  std::vector<Op> ops;
};

Unions MakeUnions(const std::vector<int>& input);

// `out` receives what each call returns (find: the root), then parent[], rank[] and the number of sets
// at the end.
Trace FilmDisjointSet(const Unions& unions, std::vector<int>* out = nullptr);
Trace RecordDisjointSet(std::vector<int> input);

}  // namespace algoviz
