#include "recorders/searching/searches.hpp"

#include <algorithm>
#include <cmath>
#include <functional>
#include <numeric>
#include <utility>

namespace algoviz {
namespace {

// Records what a search does to the array: nothing is moved, it only looks.
struct Searcher {
  std::vector<int> a;
  int target;
  Trace trace;
  int mark = -1;
  int first = -1;
  int last = -1;

  Searcher(std::vector<int> input, int wanted) : a(input), target(wanted), trace{std::move(input), {}} {
    trace.steps.push_back({Op::Target, -1, -1, target, kEmpty});
  }
  int Size() const { return static_cast<int>(a.size()); }
  // look at slot i and compare it with the target
  void Look(int i) { trace.steps.push_back({Op::CompareValues, i, -1, a[i], target}); }
  void Mark(int i) {
    trace.steps.push_back({Op::Mark, i, -1, 0, mark});
    mark = i;
  }
  void Range(int lo, int hi) {
    trace.steps.push_back({Op::Range, lo, hi, first, last});
    first = lo;
    last = hi;
  }
  // the search is over: slot `index`, or -1 if the target is not there
  Trace Done(int index) {
    if (mark != -1) Mark(-1);
    if (first != -1) Range(-1, -1);
    trace.steps.push_back({Op::Found, index, -1, 0, kNotYet});
    return trace;
  }

  // SearchBinary / the order-agnostic one: halve [low, high] until the target is hit
  Trace Halving(bool ascending, bool detect) {
    if (detect && Size() > 0) ascending = a.front() <= a.back();
    int low = 0, high = Size() - 1;
    while (low <= high) {
      Range(low, high);
      const int mid = low + (high - low) / 2;
      Mark(mid);
      Look(mid);
      if (a[mid] == target) return Done(mid);
      if (ascending == (a[mid] < target)) low = mid + 1;  // the target is on the right
      else high = mid - 1;
    }
    return Done(-1);
  }

  // DivideAndConquer/BinarySearch.c and RecursiveSearch.c: one call per halving
  Trace Recursive(int low, int high) {
    if (low > high) return Done(-1);
    Range(low, high);
    const int mid = low + (high - low) / 2;
    Mark(mid);
    Look(mid);
    if (a[mid] == target) return Done(mid);
    return a[mid] > target ? Recursive(low, mid - 1) : Recursive(mid + 1, high);
  }
};

// A value of the array, or (one time in five) a nearby one that is not in it.
int PickTarget(const std::vector<int>& a) {
  if (a.empty()) return 0;
  int target = a[a.size() * 3 / 5];
  if (std::accumulate(a.begin(), a.end(), 0) % 5 == 0) {
    while (std::find(a.begin(), a.end(), target) != a.end()) ++target;
  }
  return target;
}

std::vector<int> Ascending(std::vector<int> v) {
  std::ranges::sort(v);
  return v;
}

}  // namespace

Trace LinearSearchFor(std::vector<int> array, int target) {
  Searcher s(std::move(array), target);
  for (int i = 0; i < s.Size(); ++i) {
    s.Look(i);
    if (s.a[i] == target) return s.Done(i);
  }
  return s.Done(-1);
}

Trace BinarySearchFor(std::vector<int> sorted, int target) {
  return Searcher(std::move(sorted), target).Halving(true, false);
}

Trace OrderAgnosticSearchFor(std::vector<int> sorted, int target) {
  return Searcher(std::move(sorted), target).Halving(true, true);
}

Trace RecursiveBinarySearchFor(std::vector<int> sorted, int target) {
  Searcher s(std::move(sorted), target);
  return s.Recursive(0, s.Size() - 1);
}

Trace JumpSearchFor(std::vector<int> sorted, int target) {
  Searcher s(std::move(sorted), target);
  const int size = s.Size();
  const int step = static_cast<int>(std::sqrt(static_cast<double>(size)));
  int prev = 0;
  // jump a block at a time while the last value of the block is still too small
  while (prev < size) {
    const int blockEnd = std::min(prev + step, size) - 1;
    s.Range(prev, blockEnd);
    s.Mark(blockEnd);
    s.Look(blockEnd);
    if (s.a[blockEnd] >= target) break;
    prev += step;
    if (prev >= size) return s.Done(-1);
  }
  // then scan that block
  for (int i = prev; i < prev + step && i < size; ++i) {
    s.Mark(i);
    s.Look(i);
    if (s.a[i] == target) return s.Done(i);
    if (s.a[i] > target) break;
  }
  return s.Done(-1);
}

SearchProblem AsItIs(std::vector<int> input) {
  const int target = PickTarget(input);
  return {std::move(input), target};
}

SearchProblem SortedUp(std::vector<int> input) { return AsItIs(Ascending(std::move(input))); }

SearchProblem SortedEitherWay(std::vector<int> input) {
  const bool down = input.size() > 1 && input.front() > input.back();
  auto sorted = Ascending(std::move(input));
  if (down) std::ranges::reverse(sorted);
  return AsItIs(std::move(sorted));
}

Trace RecordLinearSearch(std::vector<int> input) {
  auto [array, target] = AsItIs(std::move(input));
  return LinearSearchFor(std::move(array), target);
}

Trace RecordBinarySearch(std::vector<int> input) {
  auto [array, target] = SortedUp(std::move(input));
  return BinarySearchFor(std::move(array), target);
}

Trace RecordJumpSearch(std::vector<int> input) {
  auto [array, target] = SortedUp(std::move(input));
  return JumpSearchFor(std::move(array), target);
}

Trace RecordOrderAgnosticSearch(std::vector<int> input) {
  // sorted up or down, whichever way the generated array already leans
  auto [array, target] = SortedEitherWay(std::move(input));
  return OrderAgnosticSearchFor(std::move(array), target);
}

Trace RecordRecursiveBinarySearch(std::vector<int> input) {
  auto [array, target] = SortedUp(std::move(input));
  return RecursiveBinarySearchFor(std::move(array), target);
}

}  // namespace algoviz
