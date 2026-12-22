#include <gtest/gtest.h>

#include <algorithm>
#include <random>

#include "core/input.hpp"
#include "core/player.hpp"
#include "recorders/sorting/sorts.hpp"

extern "C" {  // your C files
int bubble_sort(int*, int);
int insertion_sort(int*, int);
int selection_sort(int*, int);
void merge_sort(int*, int);
void quick_sort(int*, int, int);
void heap_sort(int*, int);
void counting_sort(int*, int);
void radix_sort(int*, int);
void bucket_sort(float*, int);
void treeSort(int*, int);
void bottomUpMergeSort(int*, int);
void iterativeQuickSort(int*, int);
void* threaded_c_merge_sort(void*);
void insertionSort(int*, int);
}
// your C++ files, renamed at compile time
void bubble_sort_cpp(int*, int);
void insertion_sort_cpp(int*, int);
void selection_sort_cpp(int*, int);
void merge_sort_cpp(int*, int);
void quick_sort_cpp(int*, int, int);
void heap_sort_cpp(int*, int);
void counting_sort_cpp(int*, int);
void radix_sort_cpp(int*, int);
void bucket_sort_cpp(std::vector<float>&);
void tree_sort_cpp(std::vector<int>&);
void bottom_up_merge_sort_cpp(std::vector<int>&);
void iterative_quick_sort_cpp(std::vector<int>&);
void threaded_merge_sort_cpp(std::vector<int>&, int, int, int);
void insertion_sort_rec_cpp(std::vector<int>&, int);

namespace algoviz {
namespace {

struct Sort {
  const char* name;
  Trace (*record)(std::vector<int>);
  void (*c)(std::vector<int>&);
  void (*cpp)(std::vector<int>&);
  bool negatives = true;  // whether your code accepts them
};

// your bucket sorts take floats in [0, 1), so 37 goes in as 0.37
void Bucketed(std::vector<int>& v, void (*sort)(std::vector<float>&)) {
  std::vector<float> f;
  for (int x : v) f.push_back(static_cast<float>(x) / 100);
  sort(f);
  for (std::size_t i = 0; i < v.size(); ++i) v[i] = static_cast<int>(f[i] * 100 + 0.5f);
}
void BucketC(std::vector<int>& v) {
  Bucketed(v, [](std::vector<float>& f) { bucket_sort(f.data(), static_cast<int>(f.size())); });
}
void BucketCpp(std::vector<int>& v) { Bucketed(v, bucket_sort_cpp); }

// MultithreadedMergeSort.c takes a task describing the range, and starts at depth 0
struct ThreadedTask {
  int* arr;
  int left, right, depth;
};
void ThreadedC(std::vector<int>& v) {
  ThreadedTask task{v.data(), 0, static_cast<int>(v.size()) - 1, 0};
  threaded_c_merge_sort(&task);
}
void ThreadedCpp(std::vector<int>& v) { threaded_merge_sort_cpp(v, 0, static_cast<int>(v.size()) - 1, 0); }

#define REF_VEC(fn) [](std::vector<int>& v) { fn(v); }
#define REF(fn) [](std::vector<int>& v) { fn(v.data(), static_cast<int>(v.size())); }
#define REF_RANGE(fn) [](std::vector<int>& v) { fn(v.data(), 0, static_cast<int>(v.size()) - 1); }
const Sort kSorts[] = {
    {"Bubble", RecordBubbleSort, REF(bubble_sort), REF(bubble_sort_cpp)},
    {"Insertion", RecordInsertionSort, REF(insertion_sort), REF(insertion_sort_cpp)},
    {"Selection", RecordSelectionSort, REF(selection_sort), REF(selection_sort_cpp)},
    {"Merge", RecordMergeSort, REF(merge_sort), REF(merge_sort_cpp)},
    {"Quick", RecordQuickSort, REF_RANGE(quick_sort), REF_RANGE(quick_sort_cpp)},
    {"Heap", RecordHeapSort, REF(heap_sort), REF(heap_sort_cpp)},
    {"Counting", RecordCountingSort, REF(counting_sort), REF(counting_sort_cpp)},
    {"Radix", RecordRadixSort, REF(radix_sort), REF(radix_sort_cpp), false},
    {"Bucket", RecordBucketSort, BucketC, BucketCpp, false},
    {"Tree", RecordTreeSort, REF(treeSort), REF_VEC(tree_sort_cpp)},
    {"BottomUpMerge", RecordBottomUpMergeSort, REF(bottomUpMergeSort), REF_VEC(bottom_up_merge_sort_cpp)},
    {"IterativeQuick", RecordIterativeQuickSort, REF(iterativeQuickSort), REF_VEC(iterative_quick_sort_cpp)},
    {"MultithreadedMerge", RecordMultithreadedMergeSort, ThreadedC, ThreadedCpp},
    {"RecursiveInsertion", RecordRecursiveSimpleSorts, REF(insertionSort),
     [](std::vector<int>& v) { insertion_sort_rec_cpp(v, static_cast<int>(v.size())); }},
};

class Sorts : public testing::TestWithParam<Sort> {
 protected:
  void Check(const std::vector<int>& input) {
    auto c = input;
    auto cpp = input;
    if (!input.empty()) {  // your counting, radix and bucket sorts need one value at least
      testing::internal::CaptureStdout();  // some of the C files print
      GetParam().c(c);
      testing::internal::GetCapturedStdout();
      GetParam().cpp(cpp);
    }

    Player player;
    player.Load(GetParam().record(input));
    player.ToEnd();
    EXPECT_EQ(player.Values(), c);
    EXPECT_EQ(player.Values(), cpp);
    EXPECT_EQ(player.Mark(), -1);
    EXPECT_EQ(player.RangeFirst(), -1);
    for (std::size_t i = 0; i < input.size(); ++i) EXPECT_TRUE(player.IsSorted(i));
    for (int held : player.Aux()) EXPECT_EQ(held, kEmpty);
    while (player.Back()) {}
    EXPECT_EQ(player.Values(), input);
    EXPECT_EQ(player.Compares() + player.Swaps() + player.Writes(), 0);
  }
};

TEST_P(Sorts, MatchesYourCodeOnEdgeCases) {
  for (const auto& input : std::vector<std::vector<int>>{
           {}, {7}, {2, 1}, {3, 3, 3}, {1, 2, 3}, {3, 2, 1}, {0, 99, 0}, {-5, 2, -5, 0}}) {
    if (GetParam().negatives || input.empty() || *std::ranges::min_element(input) >= 0) Check(input);
  }
}

TEST_P(Sorts, MatchesYourCodeOnRandomInputs) {
  std::mt19937 rng(1);
  for (int k = 0; k < 1000; ++k) {
    Check(MakeInput(static_cast<InputKind>(k % 4), 1 + rng() % 48, rng()));
  }
}

INSTANTIATE_TEST_SUITE_P(All, Sorts, testing::ValuesIn(kSorts),
                         [](const auto& info) { return std::string(info.param.name); });

Player Finished(Trace trace) {
  Player player;
  player.Load(std::move(trace));
  player.ToEnd();
  return player;
}

// Matching the sorted result is not enough, so check the steps themselves.
TEST(Steps, BubbleByHand) {
  const std::vector<Step> expected{
      {Op::Compare, 0, 1}, {Op::Swap, 0, 1},    {Op::Compare, 1, 2}, {Op::Compare, 2, 3},
      {Op::Swap, 2, 3},    {Op::Sorted, 3},     {Op::Compare, 0, 1}, {Op::Compare, 1, 2},
      {Op::Sorted, 2},     {Op::Sorted, 1},     {Op::Sorted, 0}};
  EXPECT_EQ(RecordBubbleSort({2, 1, 4, 3}).steps, expected);
}

TEST(Steps, InsertionByHand) {
  const auto steps = RecordInsertionSort({2, 1}).steps;
  ASSERT_GE(steps.size(), 3u);
  EXPECT_EQ(steps[0], (Step{Op::CompareValues, 0, -1, 2, 1}));
  EXPECT_EQ(steps[1], (Step{Op::Write, 1, -1, 2, 1}));
  EXPECT_EQ(steps[2], (Step{Op::Write, 0, -1, 1, 2}));
}

TEST(Steps, KnownCounts) {
  const std::vector<int> reversed{5, 4, 3, 2, 1};
  const std::vector<int> ordered{1, 2, 3, 4, 5};
  EXPECT_EQ(Finished(RecordBubbleSort(reversed)).Swaps(), 10);
  EXPECT_EQ(Finished(RecordBubbleSort(ordered)).Compares(), 4);  // early exit
  EXPECT_EQ(Finished(RecordInsertionSort(ordered)).Writes(), 0);
  EXPECT_EQ(Finished(RecordSelectionSort(ordered)).Compares(), 10);
  EXPECT_EQ(Finished(RecordQuickSort(ordered)).Compares(), 10);  // worst case
  EXPECT_EQ(Finished(RecordMergeSort(ordered)).Writes(), 12);
}

TEST(Steps, TreeSortWalksTheTreeThenReadsItInOrder) {
  const auto steps = RecordTreeSort({2, 1, 3}).steps;
  // 1 goes left of 2; 3 goes right of 2, so it is compared with the root only
  EXPECT_EQ(steps[0], (Step{Op::Compare, 1, 0}));
  EXPECT_EQ(steps[1], (Step{Op::Compare, 2, 0}));
  // in order: 1 (slot 1), 2 (slot 0), 3 (slot 2) go to output positions 0, 1, 2
  EXPECT_EQ(steps[2], (Step{Op::Aux, 0, 1, 1, kEmpty}));
  EXPECT_EQ(steps[3], (Step{Op::Aux, 1, 0, 2, kEmpty}));
  EXPECT_EQ(steps[4], (Step{Op::Aux, 2, 2, 3, kEmpty}));
}

TEST(Steps, NewSortsKnownCounts) {
  const std::vector<int> ordered{1, 2, 3, 4, 5};
  EXPECT_EQ(Finished(RecordTreeSort(ordered)).Compares(), 10);  // worst case: a list
  EXPECT_EQ(Finished(RecordIterativeQuickSort(ordered)).Compares(), 10);
  EXPECT_EQ(Finished(RecordBottomUpMergeSort(ordered)).Writes(), 13);  // 2 + 2 + 4 + 5, not top-down's 12
  EXPECT_EQ(Finished(RecordRecursiveSimpleSorts(ordered)).Writes(), 0);
}

TEST(Steps, BottomUpMergesNeighboursOfEqualWidth) {
  Player player;
  player.Load(RecordBottomUpMergeSort({4, 3, 2, 1}));
  std::vector<std::pair<int, int>> ranges;
  while (player.Forward())
    if (player.Current()->op == Op::Range && player.Current()->i >= 0)
      ranges.push_back({player.Current()->i, player.Current()->j});
  EXPECT_EQ(ranges, (std::vector<std::pair<int, int>>{{0, 1}, {2, 3}, {0, 3}}));
}

TEST(Steps, HeapSortBuildsAHeapFirst) {
  Player player;
  player.Load(RecordHeapSort(MakeInput(InputKind::Random, 31, 3)));
  // stop just before the first element is moved into its final slot
  while (player.Forward() && player.Current()->op != Op::Sorted) {}
  player.Back();
  player.Back();
  const auto& v = player.Values();
  for (std::size_t i = 1; i < v.size(); ++i) EXPECT_GE(v[(i - 1) / 2], v[i]);
}

}  // namespace
}  // namespace algoviz
