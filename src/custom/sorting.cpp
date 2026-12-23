// Your own numbers for the sorts: one line, `values: 5 3 8 1`.
#include <algorithm>
#include <set>

#include "custom/form.hpp"
#include "custom/registry.hpp"
#include "recorders/sorting/sorts.hpp"

namespace algoviz {
namespace {

constexpr int kMostBars = 48;  // what fits across the screen at 80 columns (kMaxBars)

enum class Order { Mixed, Up, Down, Same };

Order OrderOf(const std::vector<int>& v) {
  const bool up = std::is_sorted(v.begin(), v.end());
  const bool down = std::is_sorted(v.rbegin(), v.rend());
  return up && down ? Order::Same : up ? Order::Up : down ? Order::Down : Order::Mixed;
}

using Notes = void (*)(Form&, const std::vector<int>&);

void NoNotes(Form&, const std::vector<int>&) {}

void BubbleNotes(Form& f, const std::vector<int>& v) {
  const Order o = OrderOf(v);
  if (o == Order::Up || o == Order::Same)
    f.Note(0, "Nothing is out of order: one pass swaps nothing, and bubble sort stops there.");
  if (o == Order::Down) f.Note(0, "Reversed: every compare is a swap. This is bubble sort's worst case.");
}

void InsertionNotes(Form& f, const std::vector<int>& v) {
  const Order o = OrderOf(v);
  if (o == Order::Up || o == Order::Same)
    f.Note(0, "Already in order: each value is compared once and stays put, the best case.");
  if (o == Order::Down) f.Note(0, "Reversed: each value walks all the way to the front, the worst case.");
}

void SelectionNotes(Form& f, const std::vector<int>& v) {
  if (OrderOf(v) != Order::Mixed)
    f.Note(0, "Already in order, but selection sort still compares every pair: it never stops early.");
}

void QuickNotes(Form& f, const std::vector<int>& v) {
  switch (OrderOf(v)) {
    case Order::Up:
      f.Note(0, "In order: the pivot (the last value) is always the largest, so each split takes off one "
                "value. This is quick sort's worst case.");
      break;
    case Order::Down:
      f.Note(0, "Reversed: the pivot (the last value) is always the smallest, so each split takes off one "
                "value. This is the worst case.");
      break;
    case Order::Same:
      f.Note(0, "All equal: no value is smaller than the pivot, so each split takes off one value. This is "
                "the worst case.");
      break;
    case Order::Mixed: break;
  }
}

void CountingNotes(Form& f, const std::vector<int>& v) {
  const auto [low, high] = std::minmax_element(v.begin(), v.end());
  const int span = *high - *low + 1;
  if (span > 2 * static_cast<int>(v.size()))
    f.Note(0, "The values span " + std::to_string(span) + " (" + std::to_string(*low) + " to " +
                  std::to_string(*high) + ") for only " + std::to_string(v.size()) +
                  " of them, so most of the count array stays empty.");
}

void RadixNotes(Form& f, const std::vector<int>& v) {
  const int high = *std::max_element(v.begin(), v.end());
  if (high == 0) f.Note(0, "All zero: the largest value has no digits, so radix sort makes no passes.");
  else if (high < 10) f.Note(0, "Every value has one digit, so one pass over the ones is enough.");
}

void BucketNotes(Form& f, const std::vector<int>& v) {
  const int n = static_cast<int>(v.size());
  std::set<int> used;
  for (int x : v) used.insert(std::min(x * n / 100, n - 1));  // as the recorder places them
  if (n > 1 && used.size() == 1)
    f.Note(0, "Every value fell into bucket " + std::to_string(*used.begin()) +
                  ", so this is one insertion sort: bucket sort's worst case.");
}

void TreeNotes(Form& f, const std::vector<int>& v) {
  const Order o = OrderOf(v);
  if (o == Order::Up || o == Order::Same)
    f.Note(0, "In order: each value goes right of the one before, so the tree is one long chain. "
              "Inserting costs n²/2 compares.");
  if (o == Order::Down)
    f.Note(0, "Reversed: each value goes left of the one before, so the tree is one long chain. "
              "Inserting costs n²/2 compares.");
}

std::string Text(const std::vector<int>& input) { return "values: " + Join(input); }

template <Trace (*Record)(std::vector<int>), Notes Notes>
Outcome Run(const std::string& text) {
  Form f(text, {{"values", "the numbers to sort"}});
  const auto values = f.Ints("values", 0, 99, "bars are drawn 0 to 99 tall", 1, kMostBars,
                             "48 bars fill the screen at 80 columns");
  if (!values) return f.Refused();
  if (values->size() == 1) f.Note(0, "One value is already sorted: there is nothing to compare.");
  Notes(f, *values);
  return f.Run(Record(*values));
}

const char* kHelp = "values: 1 to 48 numbers, each 0 to 99";

std::vector<Example> Common() {
  return {{"already sorted", "values: 3 8 15 22 40 57 61 79"},
          {"reversed", "values: 79 61 57 40 22 15 8 3"},
          {"all the same", "values: 42 42 42 42 42 42"},
          {"ties: do equal values keep their order?", "values: 5 3 5 1 3 5"},
          {"one value", "values: 7"},
          {"a negative number (refused)", "values: 4 -2 9"}};
}

template <Trace (*Record)(std::vector<int>), Notes Notes = NoNotes>
Custom Sort(std::vector<Example> extra = {}) {
  std::vector<Example> examples = Common();
  examples.insert(examples.end(), extra.begin(), extra.end());
  return {kHelp, Text, Run<Record, Notes>, std::move(examples)};
}

}  // namespace

void AddSorting(Customs& all) {
  const std::string l = "sorting_algorithms/linear/", n = "sorting_algorithms/non-linear/";
  all[l + "Bubble_sort"] = Sort<RecordBubbleSort, BubbleNotes>();
  all[l + "InsertionSort"] = Sort<RecordInsertionSort, InsertionNotes>();
  all[l + "SelectionSort"] = Sort<RecordSelectionSort, SelectionNotes>();
  all[l + "RecursiveSimpleSorts"] = Sort<RecordRecursiveSimpleSorts, InsertionNotes>();
  all[n + "Merge_sort"] = Sort<RecordMergeSort>();
  all[n + "BottomUpMergeSort"] = Sort<RecordBottomUpMergeSort>();
  all[n + "MultithreadedMergeSort"] = Sort<RecordMultithreadedMergeSort>();
  all[n + "Quick_sort"] = Sort<RecordQuickSort, QuickNotes>();
  all[n + "IterativeQuickSort"] = Sort<RecordIterativeQuickSort, QuickNotes>();
  all[n + "Heap_sort"] = Sort<RecordHeapSort>();
  all[n + "TreeSort"] = Sort<RecordTreeSort, TreeNotes>();
  all[n + "Counting_sort"] = Sort<RecordCountingSort, CountingNotes>(
      {{"a wide range: mostly empty counts", "values: 1 99 50"},
       {"a narrow range", "values: 4 5 4 6 5 4 6 5"}});
  all[n + "Radix_sort"] = Sort<RecordRadixSort, RadixNotes>(
      {{"one digit: one pass", "values: 7 3 9 1 5"},
       {"two digits: two passes", "values: 70 3 91 15 5 42"},
       {"all zero: no passes", "values: 0 0 0"}});
  all[n + "Bucket_sort"] = Sort<RecordBucketSort, BucketNotes>(
      {{"all in one bucket", "values: 10 11 12 13 14 15"},
       {"one value per bucket", "values: 5 25 45 65 85 95"}});
}

}  // namespace algoviz
