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

  // Merges the sorted runs [left, mid) and [mid, right) of the array, working on copies of
  // both runs like the C code does.
  void MergeRuns(int left, int mid, int right) {
    Range(left, right - 1);
    const std::vector<int> l(a.begin() + left, a.begin() + mid);
    const std::vector<int> r(a.begin() + mid, a.begin() + right);
    std::size_t i = 0, j = 0;
    int k = left;
    while (i < l.size() && j < r.size()) {
      CompareValues(k, l[i], r[j]);
      Write(k++, l[i] <= r[j] ? l[i++] : r[j++]);
    }
    while (i < l.size()) Write(k++, l[i++]);
    while (j < r.size()) Write(k++, r[j++]);
  }

  // merge_sort works on copies of each half; `lo` is where the copy sits on screen.
  void Merge(int lo, int size) {
    if (size <= 1) return;
    const int mid = size / 2;
    Merge(lo, mid);
    Merge(lo + mid, size - mid);
    MergeRuns(lo, lo + mid, lo + size);
  }

  // MultithreadedMergeSort.c: the left half goes to a thread. Threads can't be drawn running
  // side by side, so the halves are shown one after the other.
  void ThreadedMerge(int left, int right) {
    if (left >= right) return;
    const int mid = left + (right - left) / 2;
    ThreadedMerge(left, mid);
    ThreadedMerge(mid + 1, right);
    MergeRuns(left, mid + 1, right + 1);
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

  // IterativeQuickSort.c: a stack of ranges instead of recursion, bigger half pushed first.
  void IterativeQuick() {
    std::vector<std::pair<int, int>> stack{{0, Size() - 1}};
    while (!stack.empty()) {
      const auto [low, high] = stack.back();
      stack.pop_back();
      if (low >= high) {
        if (low == high) Sorted(low);
        continue;
      }
      Range(low, high);
      Mark(high);
      int i = low - 1;
      for (int j = low; j < high; ++j) {
        Compare(j, high);
        if (a[j] < a[high]) Swap(++i, j);
      }
      const int p = ++i;
      Swap(p, high);
      Mark(-1);
      Sorted(p);
      if (p - low > high - p) {
        stack.push_back({low, p - 1});
        stack.push_back({p + 1, high});
      } else {
        stack.push_back({p + 1, high});
        stack.push_back({low, p - 1});
      }
    }
    Range(-1, -1);
  }

  // TreeSort.c: every element is a tree node that stays in its own slot; the tree is read
  // back in order into the second array.
  void TreeSort() {
    struct Node {
      int left = -1;
      int right = -1;
    };
    std::vector<Node> tree(a.size());
    for (int i = 1; i < Size(); ++i) {
      int at = 0;  // the first element is the root
      while (true) {
        Compare(i, at);
        int& next = a[i] < a[at] ? tree[at].left : tree[at].right;  // equal keys go right
        if (next == -1) {
          next = i;
          break;
        }
        at = next;
      }
    }
    int out = 0;
    const auto inorder = [&](const auto& self, int node) -> void {
      if (node == -1) return;
      self(self, tree[node].left);
      Put(out++, a[node], node);
      self(self, tree[node].right);
    };
    if (Size() > 0) inorder(inorder, 0);
    for (int i = 0; i < Size(); ++i) Take(i);
  }

  // RecursiveSimpleSorts.c, insertion_sort: sort the first n - 1 elements, then place the
  // last one. The sorted prefix is the active range.
  void RecursiveInsertion(int n) {
    if (n <= 1) return;
    RecursiveInsertion(n - 1);
    Range(0, n - 1);
    const int last = a[n - 1];
    int j = n - 2;
    while (j >= 0) {
      CompareValues(j, a[j], last);
      if (a[j] <= last) break;
      Write(j + 1, a[j]);
      --j;
    }
    if (j + 1 != n - 1) Write(j + 1, last);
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

Trace RecordBottomUpMergeSort(std::vector<int> input) {
  Recorder r(std::move(input));
  const int size = r.Size();
  for (int width = 1; width < size; width *= 2) {
    for (int left = 0; left < size - width; left += 2 * width) {
      r.MergeRuns(left, left + width, std::min(left + 2 * width, size));
    }
  }
  r.AllSorted();
  return r.trace;
}

Trace RecordIterativeQuickSort(std::vector<int> input) {
  Recorder r(std::move(input));
  r.IterativeQuick();
  return r.trace;
}

Trace RecordMultithreadedMergeSort(std::vector<int> input) {
  Recorder r(std::move(input));
  r.ThreadedMerge(0, r.Size() - 1);
  r.AllSorted();
  return r.trace;
}

Trace RecordTreeSort(std::vector<int> input) {
  Recorder r(std::move(input));
  r.TreeSort();
  r.AllSorted();
  return r.trace;
}

Trace RecordRecursiveSimpleSorts(std::vector<int> input) {
  Recorder r(std::move(input));
  r.RecursiveInsertion(r.Size());
  r.AllSorted();
  return r.trace;
}

}  // namespace algoviz
