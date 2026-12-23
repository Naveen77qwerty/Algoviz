#pragma once
#include <vector>

#include "core/step.hpp"

// FenwickTree.c and SegmentTree.c: range sums with point updates, from
// third_party/dsa/C/data_structures/non-linear/Trees. Indices are 0-based, as in their APIs.
namespace algoviz {

// The calls each C main() makes, on values made from the input: a first query, a change at one
// index, then the first range again.
struct RangeScript {
  std::vector<int> values;
  int first = 0;          // Fenwick: prefixSum(first); segment tree: unused
  int low = 0, high = 0;  // the range asked for before and after the change
  int at = 0;             // the index changed
  int amount = 0;         // Fenwick: added to it; segment tree: its new value
};
RangeScript MakeRangeScript(const std::vector<int>& input);

// `out` receives prefixSum(first), rangeSum(low, high), rangeSum(low, high) after update(at,
// amount), then tree[1..n].
Trace FilmFenwick(const RangeScript& script, std::vector<int>* out = nullptr);
// `out` receives query(low, high), the same after update(at, amount), then all 4n slots of tree.
Trace FilmSegmentTree(const RangeScript& script, std::vector<int>* out = nullptr);

Trace RecordFenwick(std::vector<int> input);
Trace RecordSegmentTree(std::vector<int> input);

}  // namespace algoviz
