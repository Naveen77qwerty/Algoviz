#pragma once
#include <string>
#include <vector>

#include "core/step.hpp"

// The binary trees in third_party/dsa/C/data_structures/non-linear/Trees: a plain binary search
// tree, AVL, red-black, and a binary tree with no order at all.
namespace algoviz {

// A key inserted twice is dropped, as the C files drop it, and deleting a key that is not there
// changes nothing.
struct TreeScript {
  std::vector<int> keys;      // inserted in this order
  std::vector<int> searched;  // looked for (the binary search tree only)
  std::vector<int> removed;   // deleted in this order, after the searches
};
// Distinct keys, then one that is there and one that is not searched for, then two deleted.
TreeScript MakeTreeScript(const std::vector<int>& input);

// `out` receives the preorder after the script, then search() of each key searched for, the
// smallest and largest keys (-1 each for an empty tree), and the height.
Trace FilmBst(const TreeScript& script, std::vector<int>* out = nullptr);
// `out` receives the preorder after the script.
Trace FilmAvl(const TreeScript& script, std::vector<int>* out = nullptr);
// `printed` receives what inorder() prints after the script: "12(B) 30(R) ".
Trace FilmRedBlack(const TreeScript& script, std::string* printed = nullptr);

// A binary tree written in preorder, -1 for each missing child, as buildTree() reads it.
struct PlainTree {
  std::vector<int> preorder;
  int a = 0, b = 0;  // two values whose lowest common ancestor is found
  int removed = 0;   // deleted
};
PlainTree MakePlainTree(const std::vector<int>& input);
// `out` receives the preorder once built, the common ancestor of a and b, whether the tree is
// complete (1 or 0), the preorder after the delete, and the height after it.
Trace FilmPlainTree(const PlainTree& tree, std::vector<int>* out = nullptr);

Trace RecordBst(std::vector<int> input);
Trace RecordAvl(std::vector<int> input);
Trace RecordRedBlack(std::vector<int> input);
Trace RecordPlainTree(std::vector<int> input);

}  // namespace algoviz
