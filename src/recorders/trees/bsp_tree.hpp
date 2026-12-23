#pragma once
#include <string>
#include <utility>
#include <vector>

#include "core/step.hpp"

// BSPTree.c from third_party/dsa/C/data_structures/non-linear/Trees: walls on a small map are
// sorted into a binary space partitioning tree, then painted back to front from two places.
namespace algoviz {

// A wall from (x1, y1) to (x2, y2), level or upright. Its front is on its left.
struct BspWall {
  int x1 = 0, y1 = 0, x2 = 0, y2 = 0;
  char name = 'A';
};
// The walls in the order build() takes them (the first one splits first), and the places
// backToFront() is called from: one in front of the first wall and one behind it, if there is room.
struct BspScript {
  std::vector<BspWall> walls = {};
  std::vector<std::pair<int, int>> views = {};
};
BspScript MakeBspScript(const std::vector<int>& input);
// `printed` receives the tree as "(splitter front back)", with "-" for NULL and each splitter in
// backToFront()'s format, then for each view a header and what backToFront() prints.
Trace FilmBsp(const BspScript& script, std::string* printed = nullptr);

Trace RecordBsp(std::vector<int> input);

}  // namespace algoviz
