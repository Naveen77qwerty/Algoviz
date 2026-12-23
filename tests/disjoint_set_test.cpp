#include <gtest/gtest.h>

#include <random>
#include <vector>

#include "core/input.hpp"
#include "fits.hpp"
#include "recorders/graphs/disjoint_set.hpp"

// Your DisjointSet.c, renamed (see tests/CMakeLists.txt).
extern "C" {
struct DisjointSet {
  int* parent;
  int* rank;
  int count;
};
DisjointSet* dsu_createSet(int n);
int dsu_find(DisjointSet* ds, int x);
int dsu_unionSets(DisjointSet* ds, int x, int y);
int dsu_connected(DisjointSet* ds, int x, int y);
void dsu_freeSet(DisjointSet* ds);
}

namespace algoviz {
namespace {

TEST(DisjointSets, EveryCallAndTheArraysMatchYourCode) {
  int merges = 0, refusals = 0, yes = 0, no = 0;
  for (std::uint32_t seed = 1; seed <= 60; ++seed) {
    const auto input =
        MakeInput(seed % 3 ? InputKind::Random : InputKind::FewUnique, 4 + static_cast<int>(seed % 12) * 4, seed);
    const Unions unions = MakeUnions(input);
    std::vector<int> shown;
    FilmDisjointSet(unions, &shown);

    DisjointSet* ds = dsu_createSet(unions.n);
    std::vector<int> theirs;
    for (const auto& op : unions.ops) {
      const bool join = op.call == Unions::Call::Union;
      const int result = join ? dsu_unionSets(ds, op.a, op.b) : dsu_connected(ds, op.a, op.b);
      theirs.push_back(result);
      if (join) (result ? merges : refusals)++;
      else (result ? yes : no)++;
    }
    theirs.insert(theirs.end(), ds->parent, ds->parent + unions.n);
    theirs.insert(theirs.end(), ds->rank, ds->rank + unions.n);
    theirs.push_back(ds->count);
    dsu_freeSet(ds);
    EXPECT_EQ(shown, theirs);
  }
  // every ending of a call comes up somewhere
  EXPECT_GT(merges, 0);
  EXPECT_GT(refusals, 0);
  EXPECT_GT(yes, 0);
  EXPECT_GT(no, 0);
}

// Any script you could type: any number of sets, any calls in any order, finds too, a call that
// names one element twice.
TEST(DisjointSets, AnyScriptMatchesYourCode) {
  std::mt19937 rng(17);
  for (int round = 0; round < 300; ++round) {
    Unions unions;
    unions.n = 1 + static_cast<int>(rng() % 10);
    for (int k = static_cast<int>(rng() % 25); k > 0; --k) {
      const auto call = static_cast<Unions::Call>(rng() % 3);
      unions.ops.push_back({call, static_cast<int>(rng() % static_cast<unsigned>(unions.n)),
                            static_cast<int>(rng() % static_cast<unsigned>(unions.n))});
    }
    std::vector<int> shown;
    const Trace trace = FilmDisjointSet(unions, &shown);
    EXPECT_EQ(BadCaption(trace), "") << "round " << round;

    DisjointSet* ds = dsu_createSet(unions.n);
    std::vector<int> theirs;
    for (const auto& op : unions.ops)
      theirs.push_back(op.call == Unions::Call::Find      ? dsu_find(ds, op.a)
                       : op.call == Unions::Call::Union ? dsu_unionSets(ds, op.a, op.b)
                                                        : dsu_connected(ds, op.a, op.b));
    theirs.insert(theirs.end(), ds->parent, ds->parent + unions.n);
    theirs.insert(theirs.end(), ds->rank, ds->rank + unions.n);
    theirs.push_back(ds->count);
    dsu_freeSet(ds);
    EXPECT_EQ(shown, theirs) << "round " << round;
  }
}

}  // namespace
}  // namespace algoviz
