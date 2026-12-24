#include <gtest/gtest.h>

#include <cstdlib>
#include <random>
#include <vector>

#include "core/input.hpp"
#include "fits.hpp"
#include "recorders/trees/range_trees.hpp"

// Your Fenwick and segment tree files, renamed so they can be linked (see tests/CMakeLists.txt).
extern "C" {
struct CArrayTree {  // both keep {n, tree}
  int n;
  int* tree;
};
CArrayTree* fen_createFenwick(int);
void fen_update(CArrayTree*, int, int);
int fen_prefixSum(CArrayTree*, int);
int fen_rangeSum(CArrayTree*, int, int);
CArrayTree* seg_createSegmentTree(int*, int);
int seg_query(CArrayTree*, int, int, int, int, int);
void seg_update(CArrayTree*, int, int, int, int, int);
}

namespace algoviz {
namespace {

std::vector<std::vector<int>> Inputs() {
  std::vector<std::vector<int>> all;
  for (std::uint32_t seed = 1; seed <= 60; ++seed)
    all.push_back(
        MakeInput(seed % 3 ? InputKind::Random : InputKind::FewUnique, 4 + static_cast<int>(seed % 12) * 4, seed));
  return all;
}

void Free(CArrayTree* tree) {
  std::free(tree->tree);
  std::free(tree);
}

TEST(RangeTrees, FenwickMatchesYourCode) {
  for (const auto& input : Inputs()) {
    const RangeScript script = MakeRangeScript(input);
    std::vector<int> ours;
    FilmFenwick(script, &ours);
    const int n = static_cast<int>(script.values.size());
    CArrayTree* f = fen_createFenwick(n);
    for (int i = 0; i < n; ++i) fen_update(f, i, script.values[static_cast<std::size_t>(i)]);
    std::vector<int> theirs{fen_prefixSum(f, script.first), fen_rangeSum(f, script.low, script.high)};
    fen_update(f, script.at, script.amount);
    theirs.push_back(fen_rangeSum(f, script.low, script.high));
    theirs.insert(theirs.end(), f->tree + 1, f->tree + n + 1);
    Free(f);
    EXPECT_EQ(ours, theirs);
  }
}

TEST(RangeTrees, SegmentTreeMatchesYourCode) {
  for (const auto& input : Inputs()) {
    const RangeScript script = MakeRangeScript(input);
    std::vector<int> ours;
    FilmSegmentTree(script, &ours);
    std::vector<int> values = script.values;
    const int n = static_cast<int>(values.size());
    CArrayTree* st = seg_createSegmentTree(values.data(), n);
    std::vector<int> theirs{seg_query(st, 0, 0, n - 1, script.low, script.high)};
    seg_update(st, 0, 0, n - 1, script.at, script.amount);
    theirs.push_back(seg_query(st, 0, 0, n - 1, script.low, script.high));
    theirs.insert(theirs.end(), st->tree, st->tree + 4 * n);
    Free(st);
    EXPECT_EQ(ours, theirs);
  }
}

// Your own input: values -99 to 99, any one value, a range given high first, and for the segment
// tree a range that runs past the end (its query takes only the overlap).
RangeScript AnyScript(std::mt19937& rng, bool past_the_end) {
  RangeScript script;
  const int n = 1 + static_cast<int>(rng() % 12);
  for (int k = 0; k < n; ++k) script.values.push_back(static_cast<int>(rng() % 199) - 99);
  const int reach = past_the_end ? n + 3 : n;
  script.first = static_cast<int>(rng() % static_cast<unsigned>(n));
  script.low = static_cast<int>(rng() % static_cast<unsigned>(reach));
  script.high = static_cast<int>(rng() % static_cast<unsigned>(reach));
  script.at = static_cast<int>(rng() % static_cast<unsigned>(n));
  script.amount = static_cast<int>(rng() % 199) - 99;
  return script;
}

TEST(RangeTrees, FenwickMatchesYourCodeOnAnyScript) {
  std::mt19937 rng(21);
  for (int round = 0; round < 400; ++round) {
    const RangeScript script = AnyScript(rng, false);
    std::vector<int> ours;
    EXPECT_EQ(BadCaption(FilmFenwick(script, &ours)), "") << "round " << round;
    const int n = static_cast<int>(script.values.size());
    CArrayTree* f = fen_createFenwick(n);
    for (int i = 0; i < n; ++i) fen_update(f, i, script.values[static_cast<std::size_t>(i)]);
    std::vector<int> theirs{fen_prefixSum(f, script.first), fen_rangeSum(f, script.low, script.high)};
    fen_update(f, script.at, script.amount);
    theirs.push_back(fen_rangeSum(f, script.low, script.high));
    theirs.insert(theirs.end(), f->tree + 1, f->tree + n + 1);
    Free(f);
    EXPECT_EQ(ours, theirs) << "round " << round;
  }
}

TEST(RangeTrees, SegmentTreeMatchesYourCodeOnAnyScript) {
  std::mt19937 rng(22);
  for (int round = 0; round < 400; ++round) {
    const RangeScript script = AnyScript(rng, true);
    std::vector<int> ours;
    EXPECT_EQ(BadCaption(FilmSegmentTree(script, &ours)), "") << "round " << round;
    std::vector<int> values = script.values;
    const int n = static_cast<int>(values.size());
    CArrayTree* st = seg_createSegmentTree(values.data(), n);
    std::vector<int> theirs{seg_query(st, 0, 0, n - 1, script.low, script.high)};
    seg_update(st, 0, 0, n - 1, script.at, script.amount);
    theirs.push_back(seg_query(st, 0, 0, n - 1, script.low, script.high));
    theirs.insert(theirs.end(), st->tree, st->tree + 4 * n);
    Free(st);
    EXPECT_EQ(ours, theirs) << "round " << round;
  }
}

}  // namespace
}  // namespace algoviz
