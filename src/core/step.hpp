#pragma once
#include <climits>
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
  // for sorts that use a second array (output, buckets)
  Count,         // slot i is tallied under key `value`, now `old` of them; j = digit place
  Prefix,        // keys up to `value` fill the first `old` positions
  Aux,           // second array slot i goes from old to value; j = source slot, or -1
  CompareAux,    // two held values (value, old); i is the second array slot being decided
  Take,          // value leaves second array slot i and replaces old in the first
  // for searches
  Target,        // the value being looked for is now `value`; old = the previous one
  Found,         // the search ended: slot i, or -1 if the target is not there; old = previous
};

inline constexpr int kEmpty = INT_MIN;  // a slot of the second array with nothing in it
inline constexpr int kNotYet = -2;      // Player::Found() before a search has ended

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
