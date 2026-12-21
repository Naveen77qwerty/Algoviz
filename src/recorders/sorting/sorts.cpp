#include <algorithm>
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

  // the second array (output or buckets)
  std::vector<int> b = std::vector<int>(a.size(), kEmpty);
  void Count(int i, int key, int count, int place = 0) {
    trace.steps.push_back({Op::Count, i, place, key, count});
  }
  void Prefix(int key, int total, int place = 0) {
    trace.steps.push_back({Op::Prefix, -1, place, key, total});
  }
  void Put(int i, int value, int from = -1) {
    trace.steps.push_back({Op::Aux, i, from, value, b[i]});
    b[i] = value;
  }
  void CompareAux(int slot, int x, int y) {
    trace.steps.push_back({Op::CompareAux, slot, -1, x, y});
  }
  void Take(int i) {
    trace.steps.push_back({Op::Take, i, -1, b[i], a[i]});
    a[i] = b[i];
    b[i] = kEmpty;
  }

  // one stable counting pass over keys 0..keys-1, then copy the output back
  template <class Key>
  void CountingPass(int keys, int place, Key key) {
    std::vector<int> count(keys, 0);
    for (int i = 0; i < Size(); ++i) {
      const int k = key(a[i]);
      Count(i, key(a[i]) + (place ? 0 : lowest), ++count[k], place);
    }
    int total = 0;
    for (int k = 0; k < keys; ++k) {
      const bool used = count[k] > 0;
      count[k] = total += count[k];
      if (used) Prefix(k + (place ? 0 : lowest), total, place);
    }
    for (int i = Size() - 1; i >= 0; --i) Put(--count[key(a[i])], a[i], i);
    for (int i = 0; i < Size(); ++i) Take(i);
  }
  int lowest = 0;  // counting sort shifts values down by this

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

Trace RecordCountingSort(std::vector<int> input) {
  Recorder r(std::move(input));
  if (r.Size() == 0) return r.trace;
  // get_min, then get_max
  int low = 0, high = 0;
  r.Mark(low);
  for (int i = 1; i < r.Size(); ++i) {
    r.Compare(i, low);
    if (r.a[i] < r.a[low]) r.Mark(low = i);
  }
  r.lowest = r.a[low];
  r.Mark(high);
  for (int i = 1; i < r.Size(); ++i) {
    r.Compare(i, high);
    if (r.a[i] > r.a[high]) r.Mark(high = i);
  }
  r.Mark(-1);
  const int lowest = r.lowest;
  r.CountingPass(r.a[high] - lowest + 1, 0, [lowest](int v) { return v - lowest; });
  r.AllSorted();
  return r.trace;
}

Trace RecordRadixSort(std::vector<int> input) {
  Recorder r(std::move(input));
  if (r.Size() == 0) return r.trace;
  int high = 0;
  r.Mark(high);
  for (int i = 1; i < r.Size(); ++i) {
    r.Compare(i, high);
    if (r.a[i] > r.a[high]) r.Mark(high = i);
  }
  const int max = r.a[high];
  r.Mark(-1);
  for (int exp = 1; max / exp > 0; exp *= 10) {
    r.CountingPass(10, exp, [exp](int v) { return (v / exp) % 10; });
  }
  r.AllSorted();
  return r.trace;
}

Trace RecordBucketSort(std::vector<int> input) {
  Recorder r(std::move(input));
  const int size = r.Size();
  const auto index = [size](int v) { return std::min(v * size / 100, size - 1); };
  // the buckets are drawn side by side, so find where each one starts
  std::vector<int> start(size + 1, 0), filled(size, 0);
  for (int v : r.a) ++start[index(v) + 1];
  for (int k = 0; k < size; ++k) start[k + 1] += start[k];
  for (int i = 0; i < size; ++i) {
    const int k = index(r.a[i]);
    r.Count(i, k + 1, filled[k] + 1);
    r.Put(start[k] + filled[k]++, r.a[i], i);
  }
  for (int k = 0; k < size; ++k) {  // insertion sort inside each bucket
    for (int i = start[k] + 1; i < start[k + 1]; ++i) {
      const int key = r.b[i];
      int j = i - 1;
      while (j >= start[k]) {
        r.CompareAux(j, r.b[j], key);
        if (r.b[j] <= key) break;
        r.Put(j + 1, r.b[j]);
        --j;
      }
      if (j + 1 != i) r.Put(j + 1, key);
    }
  }
  for (int i = 0; i < size; ++i) r.Take(i);
  r.AllSorted();
  return r.trace;
}

}  // namespace algoviz
