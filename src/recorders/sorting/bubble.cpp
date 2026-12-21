// Adapted from third_party/dsa/C/sorting_algorithms/linear/Bubble_sort.c:
// same loops and early exit, with each action recorded.
#include "recorders/sorting/sorts.hpp"

#include <utility>

namespace algoviz {

Trace RecordBubbleSort(std::vector<int> input) {
  Trace trace{input, {}};
  auto& a = input;
  const int size = static_cast<int>(a.size());
  int unsorted = size;
  for (int i = 0; i < size - 1; ++i) {
    bool swapped = false;
    for (int j = 0; j < size - i - 1; ++j) {
      trace.steps.push_back({Op::Compare, j, j + 1});
      if (a[j] > a[j + 1]) {
        std::swap(a[j], a[j + 1]);
        trace.steps.push_back({Op::Swap, j, j + 1});
        swapped = true;
      }
    }
    trace.steps.push_back({Op::Sorted, --unsorted});
    if (!swapped) break;
  }
  while (unsorted > 0) trace.steps.push_back({Op::Sorted, --unsorted});
  return trace;
}

}  // namespace algoviz
