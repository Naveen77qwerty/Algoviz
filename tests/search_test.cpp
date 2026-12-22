#include <gtest/gtest.h>

#include <algorithm>
#include <random>

#include "core/input.hpp"
#include "core/player.hpp"
#include "recorders/searching/searches.hpp"

extern "C" {  // your C files, renamed at compile time
int linear_search_c_fn(int*, int, int);
int binary_search_c_fn(int*, int, int);
int jump_search_c_fn(int*, int, int);
int order_agnostic_c_fn(int*, int, int);
int recursive_binary_c_fn(int*, int, int, int);
int recursive_linear_c_fn(int*, int, int, int);
int divide_binary_c_fn(int*, int, int, int);
}
int linear_search_cpp_fn(std::vector<int>&, int);
int binary_search_cpp_fn(std::vector<int>&, int);
int jump_search_cpp_fn(std::vector<int>&, int);
int order_agnostic_cpp_fn(const std::vector<int>&, int);
int recursive_binary_cpp_fn(const std::vector<int>&, int, int, int);
int recursive_linear_cpp_fn(const std::vector<int>&, std::size_t, int);
int divide_binary_cpp_fn(std::vector<int>&, int, int, int);

namespace algoviz {
namespace {

enum class Order { Any, Ascending, Either };

struct Search {
  const char* name;
  Trace (*record)(std::vector<int>, int);
  int (*c)(std::vector<int>&, int);
  int (*cpp)(std::vector<int>&, int);
  Order order;
};

#define C_REF(fn) [](std::vector<int>& v, int t) { return fn(v.data(), static_cast<int>(v.size()), t); }
#define C_RANGE(fn) \
  [](std::vector<int>& v, int t) { return fn(v.data(), 0, static_cast<int>(v.size()) - 1, t); }
#define CPP_RANGE(fn) \
  [](std::vector<int>& v, int t) { return fn(v, 0, static_cast<int>(v.size()) - 1, t); }

const Search kSearches[] = {
    {"Linear", LinearSearchFor, C_REF(linear_search_c_fn), linear_search_cpp_fn, Order::Any},
    {"Binary", BinarySearchFor, C_REF(binary_search_c_fn), binary_search_cpp_fn, Order::Ascending},
    {"Jump", JumpSearchFor, C_REF(jump_search_c_fn), jump_search_cpp_fn, Order::Ascending},
    {"OrderAgnostic", OrderAgnosticSearchFor, C_REF(order_agnostic_c_fn),
     [](std::vector<int>& v, int t) { return order_agnostic_cpp_fn(v, t); },
     Order::Either},
    {"RecursiveBinary", RecursiveBinarySearchFor, C_RANGE(recursive_binary_c_fn),
     CPP_RANGE(recursive_binary_cpp_fn), Order::Ascending},
    {"DivideAndConquer", RecursiveBinarySearchFor, C_RANGE(divide_binary_c_fn),
     CPP_RANGE(divide_binary_cpp_fn), Order::Ascending},
};

class Searches : public testing::TestWithParam<Search> {
 protected:
  void Check(const std::vector<int>& array, int target) {
    auto c = array;
    auto cpp = array;
    int expected_c = -1, expected_cpp = -1;
    if (!array.empty()) {  // some of your C files read arr[0] first
      testing::internal::CaptureStdout();
      expected_c = GetParam().c(c, target);
      testing::internal::GetCapturedStdout();
      expected_cpp = GetParam().cpp(cpp, target);
    }

    Player player;
    player.Load(GetParam().record(array, target));
    EXPECT_EQ(player.Found(), kNotYet);
    EXPECT_EQ(player.Target(), kEmpty);
    player.Forward();
    EXPECT_EQ(player.Target(), target);
    player.ToEnd();
    EXPECT_EQ(player.Found(), expected_c) << "target " << target;
    EXPECT_EQ(player.Found(), expected_cpp) << "target " << target;
    EXPECT_EQ(player.Values(), array);  // a search never moves anything
    EXPECT_EQ(player.Mark(), -1);
    EXPECT_EQ(player.RangeFirst(), -1);
    while (player.Back()) {}
    EXPECT_EQ(player.Found(), kNotYet);
    EXPECT_EQ(player.Target(), kEmpty);
    EXPECT_EQ(player.Compares(), 0);
  }
};

std::vector<int> Arrange(std::vector<int> v, Order order, bool down) {
  if (order != Order::Any) std::ranges::sort(v);
  if (order == Order::Either && down) std::ranges::reverse(v);
  return v;
}

TEST_P(Searches, MatchYourCodeOnEdgeCases) {
  for (bool down : {false, true}) {
    for (const auto& base : std::vector<std::vector<int>>{
             {}, {7}, {2, 1}, {3, 3, 3}, {1, 2, 3}, {0, 99, 0}, {5, 1, 5, 1, 5, 1, 5}}) {
      const auto array = Arrange(base, GetParam().order, down);
      for (int target : {-1, 0, 1, 2, 3, 5, 7, 99, 100}) Check(array, target);
    }
  }
}

TEST_P(Searches, MatchYourCodeOnRandomArrays) {
  std::mt19937 rng(7);
  for (int k = 0; k < 1000; ++k) {
    const auto array = Arrange(MakeInput(static_cast<InputKind>(k % 4), 1 + rng() % 48, rng()),
                               GetParam().order, k % 2);
    Check(array, array[rng() % array.size()]);  // there
    Check(array, 1 + static_cast<int>(rng() % 99));  // maybe there
  }
}

INSTANTIATE_TEST_SUITE_P(All, Searches, testing::ValuesIn(kSearches),
                         [](const auto& info) { return std::string(info.param.name); });

// The animations themselves: what they pick as the array and the target.
TEST(SearchAnimations, SortTheInputAndPickATarget) {
  for (auto record : {RecordBinarySearch, RecordJumpSearch, RecordRecursiveBinarySearch}) {
    for (std::uint32_t seed = 0; seed < 50; ++seed) {
      Player player;
      player.Load(record(MakeInput(InputKind::Random, 5 + seed % 40, seed)));
      player.ToEnd();
      EXPECT_TRUE(std::ranges::is_sorted(player.Values()));
      // the same search with the same array and target must end in the same place
      EXPECT_EQ(player.Found() >= 0, std::ranges::binary_search(player.Values(), player.Target()));
    }
  }
}

TEST(SearchAnimations, OrderAgnosticShowsBothDirections) {
  bool up = false, down = false;
  for (std::uint32_t seed = 0; seed < 50; ++seed) {
    Player player;
    player.Load(RecordOrderAgnosticSearch(MakeInput(InputKind::Random, 12, seed)));
    const auto& v = player.Values();
    EXPECT_TRUE(std::ranges::is_sorted(v) || std::ranges::is_sorted(v, std::greater<>()));
    (v.front() <= v.back() ? up : down) = true;
  }
  EXPECT_TRUE(up && down);
}

TEST(SearchAnimations, TargetIsSometimesMissing) {
  int missing = 0;
  for (std::uint32_t seed = 0; seed < 200; ++seed) {
    Player player;
    player.Load(RecordLinearSearch(MakeInput(InputKind::Random, 20, seed)));
    player.ToEnd();
    missing += player.Found() == -1;
  }
  EXPECT_GT(missing, 10);   // "not found" gets shown...
  EXPECT_LT(missing, 100);  // ...but most of the time the target is there
}

// Matching your result is not enough, so check the steps themselves.
TEST(SearchSteps, BinaryByHand) {
  const std::vector<Step> expected{
      {Op::Target, -1, -1, 7, kEmpty},
      {Op::Range, 0, 4, -1, -1},       {Op::Mark, 2, -1, 0, -1},      {Op::CompareValues, 2, -1, 5, 7},
      {Op::Range, 3, 4, 0, 4},         {Op::Mark, 3, -1, 0, 2},       {Op::CompareValues, 3, -1, 7, 7},
      {Op::Mark, -1, -1, 0, 3},        {Op::Range, -1, -1, 3, 4},     {Op::Found, 3, -1, 0, kNotYet}};
  EXPECT_EQ(BinarySearchFor({1, 3, 5, 7, 9}, 7).steps, expected);
}

TEST(SearchSteps, LinearStopsAtTheFirstMatch) {
  Player player;
  player.Load(LinearSearchFor({4, 8, 8, 1}, 8));
  player.ToEnd();
  EXPECT_EQ(player.Found(), 1);
  EXPECT_EQ(player.Compares(), 2);
}

TEST(SearchSteps, JumpSkipsWholeBlocks) {
  Player player;  // 16 values: blocks of 4, so 3 jumps then a scan, never all 16
  std::vector<int> v(16);
  for (int i = 0; i < 16; ++i) v[i] = 2 * i;
  player.Load(JumpSearchFor(v, 26));
  player.ToEnd();
  EXPECT_EQ(player.Found(), 13);
  EXPECT_EQ(player.Compares(), 4 + 2);  // jumps to 6, 14, 22, 30, then 24 and 26
}

TEST(SearchSteps, BinaryOfNothingIsNotFound) {
  Player player;
  player.Load(BinarySearchFor({}, 5));
  player.ToEnd();
  EXPECT_EQ(player.Found(), -1);
}

}  // namespace
}  // namespace algoviz
