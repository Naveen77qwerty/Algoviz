#include <gtest/gtest.h>

#include <cstdio>
#include <cstdlib>
#include <random>
#include <sstream>
#include <string>
#include <vector>

#include "capture.hpp"
#include "core/input.hpp"
#include "fits.hpp"
#include "recorders/trees/bsp_tree.hpp"

// Your BSP tree file, renamed so it can be linked (see tests/CMakeLists.txt).
extern "C" {
struct CSegment {
  double x1, y1, x2, y2;
  char name;
};
struct CBspNode {
  CSegment seg;
  CBspNode* front;
  CBspNode* back;
};
CBspNode* bsp_build(CSegment*, int);
void bsp_backToFront(CBspNode*, double, double);
void bsp_freeTree(CBspNode*);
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

std::string Shape(const CBspNode* node) {
  if (!node) return "-";
  char line[96];
  const CSegment& s = node->seg;
  std::snprintf(line, sizeof line, "%c (%.1f,%.1f)->(%.1f,%.1f)", s.name, s.x1, s.y1, s.x2, s.y2);
  return "(" + std::string(line) + " " + Shape(node->front) + " " + Shape(node->back) + ")";
}

std::string Theirs(const BspScript& script) {
    std::vector<CSegment> segs;
    for (const BspWall& w : script.walls)
      segs.push_back({double(w.x1), double(w.y1), double(w.x2), double(w.y2), w.name});
    CBspNode* root = bsp_build(segs.data(), static_cast<int>(segs.size()));
    std::string theirs = Shape(root) + "\n";
    for (const auto& view : script.views) {  // not [x, y]: Clang 14 can't capture those in a lambda
      const int x = view.first, y = view.second;
      theirs += "Draw order viewed from (" + std::to_string(x) + ", " + std::to_string(y) + "):\n";
      theirs += Captured([&] { bsp_backToFront(root, x, y); });
    }
    bsp_freeTree(root);
    return theirs;
}

TEST(BspTree, MatchesYourCode) {
  for (const auto& input : Inputs()) {
    const BspScript script = MakeBspScript(input);
    std::string ours;
    FilmBsp(script, &ours);
    EXPECT_EQ(ours, Theirs(script));
  }
}

// Your own walls: anywhere on the map, touching, crossing, lying on one line or on top of each
// other; viewers anywhere, on a wall's line or on a wall too.
TEST(BspTree, MatchesYourCodeOnAnyWalls) {
  std::mt19937 rng(51);
  const auto pick = [&](int below) { return static_cast<int>(rng() % static_cast<unsigned>(below)); };
  for (int round = 0; round < 400; ++round) {
    BspScript script;
    for (int k = 1 + pick(7); k > 0; --k) {
      BspWall w;
      w.x1 = pick(8), w.y1 = pick(8);
      do {
        w.x2 = pick(2) ? w.x1 : pick(8);
        w.y2 = w.x2 == w.x1 ? pick(8) : w.y1;
      } while (w.x2 == w.x1 && w.y2 == w.y1);
      w.name = static_cast<char>('A' + script.walls.size());
      script.walls.push_back(w);
    }
    for (int k = 1 + pick(3); k > 0; --k) script.views.emplace_back(pick(8), pick(8));
    std::string ours;
    EXPECT_EQ(BadCaption(FilmBsp(script, &ours)), "") << "round " << round;
    EXPECT_EQ(ours, Theirs(script)) << "round " << round;
  }
}

// Each map has a wall cut in two, and is looked at from in front of the first wall and from behind it.
TEST(BspTree, ScriptsCutAWallAndLookFromBothSides) {
  for (const auto& input : Inputs()) {
    const BspScript script = MakeBspScript(input);
    ASSERT_GE(script.walls.size(), 3u);
    ASSERT_EQ(script.views.size(), 2u);
    std::string printed;
    FilmBsp(script, &printed);
    std::vector<std::size_t> painted;  // how many lines backToFront() printed from each place
    std::istringstream lines(printed);
    for (std::string line; std::getline(lines, line);) {
      if (line.starts_with("Draw order")) painted.push_back(0);
      else if (!painted.empty()) ++painted.back();
    }
    ASSERT_EQ(painted.size(), 2u);
    EXPECT_EQ(painted[0], painted[1]);            // every piece is painted once from each place
    EXPECT_GT(painted[0], script.walls.size());  // so a wall was cut
    const BspWall& a = script.walls[0];
    const auto side = [&](std::pair<int, int> v) {
      return (a.x2 - a.x1) * (v.second - a.y1) - (a.y2 - a.y1) * (v.first - a.x1);
    };
    EXPECT_GT(side(script.views[0]), 0);
    EXPECT_LT(side(script.views[1]), 0);
  }
}

}  // namespace
}  // namespace algoviz
