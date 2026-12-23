#include <gtest/gtest.h>

#include <cstdlib>
#include <vector>

#include "core/input.hpp"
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
    all.push_back(MakeInput(seed % 3 ? InputKind::Random : InputKind::FewUnique, 4 + static_cast<int>(seed % 12) * 4, seed));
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

}  // namespace
}  // namespace algoviz
