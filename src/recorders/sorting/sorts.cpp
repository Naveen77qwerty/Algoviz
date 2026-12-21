#include <utility>

#include "recorders/sorting/sorts.hpp"

namespace algoviz {
namespace {

// Applies each action to a working copy while recording it.
struct Recorder {
  std::vector<int> a;
  Trace trace;
  int mark = -1;
  int first = -1;
  int last = -1;

  explicit Recorder(std::vector<int> input) : a(input), trace{std::move(input), {}} {}
  int Size() const { return static_cast<int>(a.size()); }
  void Compare(int i, int j) { trace.steps.push_back({Op::Compare, i, j}); }
  void CompareValues(int slot, int x, int y) {
    trace.steps.push_back({Op::CompareValues, slot, -1, x, y});
  }
  void Swap(int i, int j) {
    std::swap(a[i], a[j]);
    trace.steps.push_back({Op::Swap, i, j});
  }
  void Write(int i, int value) {
    trace.steps.push_back({Op::Write, i, -1, value, a[i]});
    a[i] = value;
  }
  void Mark(int i) {
    trace.steps.push_back({Op::Mark, i, -1, 0, mark});
    mark = i;
  }
  void Range(int lo, int hi) {
    trace.steps.push_back({Op::Range, lo, hi, first, last});
    first = lo;
    last = hi;
  }
  void Sorted(int i) { trace.steps.push_back({Op::Sorted, i}); }
  void AllSorted() {
    Range(-1, -1);
    for (int i = 0; i < Size(); ++i) Sorted(i);
  }

  // merge_sort works on copies of each half; `lo` is where the copy sits on screen.
  void Merge(int lo, int size) {
    if (size <= 1) return;
    const int mid = size / 2;
    Merge(lo, mid);
    Merge(lo + mid, size - mid);
    Range(lo, lo + size - 1);
    const std::vector<int> left(a.begin() + lo, a.begin() + lo + mid);
    const std::vector<int> right(a.begin() + lo + mid, a.begin() + lo + size);
    std::size_t i = 0, j = 0;
    int k = lo;
    while (i < left.size() && j < right.size()) {
      CompareValues(k, left[i], right[j]);
      Write(k++, left[i] <= right[j] ? left[i++] : right[j++]);
    }
    while (i < left.size()) Write(k++, left[i++]);
    while (j < right.size()) Write(k++, right[j++]);
  }

  void Quick(int start, int end) {
    if (start >= end) {
      if (start == end) Sorted(start);
      return;
    }
    Range(start, end);
    Mark(end);
    int i = start - 1;
    for (int j = start; j < end; ++j) {
      Compare(j, end);
      if (a[j] < a[end]) Swap(++i, j);
    }
    ++i;
    Swap(i, end);
    Mark(-1);
    Sorted(i);
    Quick(start, i - 1);
    Quick(i + 1, end);
  }

  void Heapify(int size, int root) {
    int largest = root;
    for (int child : {2 * root + 1, 2 * root + 2}) {
      if (child >= size) continue;
      Compare(child, largest);
      if (a[child] > a[largest]) largest = child;
    }
    if (largest != root) {
      Swap(root, largest);
      Heapify(size, largest);
    }
  }
};

}  // namespace

Trace RecordInsertionSort(std::vector<int> input) {
  Recorder r(std::move(input));
  for (int i = 1; i < r.Size(); ++i) {
    const int key = r.a[i];
    int j = i - 1;
    while (j >= 0) {
      r.CompareValues(j, r.a[j], key);
      if (r.a[j] <= key) break;
      r.Write(j + 1, r.a[j]);
      --j;
    }
    if (j + 1 != i) r.Write(j + 1, key);
  }
  r.AllSorted();
  return r.trace;
}

Trace RecordSelectionSort(std::vector<int> input) {
  Recorder r(std::move(input));
  for (int i = 0; i < r.Size(); ++i) {
    int smallest = i;
    r.Mark(smallest);
    for (int j = i + 1; j < r.Size(); ++j) {
      r.Compare(j, smallest);
      if (r.a[j] < r.a[smallest]) r.Mark(smallest = j);
    }
    r.Mark(-1);
    if (smallest != i) r.Swap(i, smallest);
    r.Sorted(i);
  }
  return r.trace;
}

Trace RecordMergeSort(std::vector<int> input) {
  Recorder r(std::move(input));
  r.Merge(0, r.Size());
  r.AllSorted();
  return r.trace;
}

Trace RecordQuickSort(std::vector<int> input) {
  Recorder r(std::move(input));
  r.Quick(0, r.Size() - 1);
  r.Range(-1, -1);
  return r.trace;
}

Trace RecordHeapSort(std::vector<int> input) {
  Recorder r(std::move(input));
  for (int i = r.Size() / 2 - 1; i >= 0; --i) r.Heapify(r.Size(), i);
  for (int end = r.Size() - 1; end > 0; --end) {
    r.Swap(0, end);
    r.Sorted(end);
    r.Heapify(end, 0);
  }
  if (r.Size() > 0) r.Sorted(0);
  return r.trace;
}

}  // namespace algoviz
