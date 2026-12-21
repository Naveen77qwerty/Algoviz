#pragma once
#include <vector>

namespace algoviz {

enum class Op {
  Compare,       // values at i and j
  CompareValues, // two held values (value, old); i is the slot being decided
  Swap,          // i <-> j
  Write,         // slot i goes from old to value
  Mark,          // highlight one slot (pivot, smallest so far); old = previous mark
  Range,         // work on i..j; value, old = previous range
  Sorted,        // slot i is final
};

struct Step {
  Op op;
  int i = -1;
  int j = -1;
  int value = 0;
  int old = 0;
  bool operator==(const Step&) const = default;
};

struct Trace {
  std::vector<int> input;
  std::vector<Step> steps;
};

}  // namespace algoviz
