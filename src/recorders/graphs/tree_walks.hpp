#pragma once
#include <vector>

#include "core/step.hpp"

// Binary tree traversals, from third_party/dsa/C/Algorithms/Traversal.
namespace algoviz {

// A binary tree: node k holds value[k] and has children left[k] and right[k] (-1 for none).
struct BinaryTree {
  std::vector<int> value;
  std::vector<int> left;
  std::vector<int> right;
  int root = -1;
};

// The first few distinct values of the input, put in a binary search tree one by one.
BinaryTree MakeBinaryTree(const std::vector<int>& input);
BinaryTree TreeOf(const std::vector<int>& values);
// The level the last of `values` lands on in TreeOf(values), the root being level 1. Values are distinct.
int LastLevel(const std::vector<int>& values);
// A tree written level by level, left to right, -1 for an empty spot, as "1 2 3 -1 5": each node
// takes the next two values as its children. Values after the tree is whole are not read; spots
// past the end are empty. A first value of -1 is the empty tree.
BinaryTree FromLevelOrder(const std::vector<int>& values);
// The same, written back, with no -1 after the last node.
std::vector<int> LevelOrder(const BinaryTree& tree);

// `out` receives everything printed, one traversal after another, as the C files print them.
Trace FilmRecursiveTraversals(const BinaryTree& tree, std::vector<int>* out = nullptr);  // pre, in, post, level
Trace FilmIterativeTraversals(const BinaryTree& tree, std::vector<int>* out = nullptr);  // pre, in, post x2, level
Trace FilmMorrisTraversal(const BinaryTree& tree, std::vector<int>* out = nullptr);      // in, pre

Trace RecordRecursiveTraversals(std::vector<int> input);
Trace RecordIterativeTraversals(std::vector<int> input);
Trace RecordMorrisTraversal(std::vector<int> input);

}  // namespace algoviz
