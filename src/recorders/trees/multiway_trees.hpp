#pragma once
#include <string>
#include <vector>

#include "core/step.hpp"

// B-Tree.c (minimum degree 3) and B+Tree.c (order 4), from
// third_party/dsa/C/data_structures/non-linear/Trees. Each node is drawn as its keys in a row.
namespace algoviz {

struct BTreeScript {
  std::vector<int> keys;     // inserted in this order
  std::vector<int> removed;  // then deleted in this order
};
BTreeScript MakeBTreeScript(const std::vector<int>& input);
// `out` receives the tree after the script, node by node in preorder: how many keys, then the keys
// (nothing for an empty tree). `printed` receives what deleteKey prints: "Key k not found" for a key
// that is not there, "Tree is empty" when there is no tree. A key may be inserted twice, as in the C.
Trace FilmBTree(const BTreeScript& script, std::vector<int>* out = nullptr, std::string* printed = nullptr);

struct BPlusScript {
  std::vector<int> keys;      // inserted in this order, at least one
  std::vector<int> searched;  // search() of each
  int low = 0, high = 0;      // rangeQuery(low, high)
};
BPlusScript MakeBPlusScript(const std::vector<int>& input);
// `out` receives the tree as FilmBTree gives it, then each search() as 1 or 0,
// then the keys along the leaf chain, then what rangeQuery prints.
Trace FilmBPlusTree(const BPlusScript& script, std::vector<int>* out = nullptr);

Trace RecordBTree(std::vector<int> input);
Trace RecordBPlusTree(std::vector<int> input);

}  // namespace algoviz
