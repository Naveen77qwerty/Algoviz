#include <gtest/gtest.h>

#include <regex>
#include <string>
#include <vector>

#include "capture.hpp"
#include "core/input.hpp"
#include "recorders/trees/multiway_trees.hpp"

// Your B-tree and B+ tree files, renamed per file so they can be linked (see tests/CMakeLists.txt).
extern "C" {
struct CBTreeNode {
  int keys[5];
  CBTreeNode* children[6];
  int numKeys;
  bool isLeaf;
};
CBTreeNode* btree_insert(CBTreeNode*, int);
CBTreeNode* btree_deleteKey(CBTreeNode*, int);
void btree_freeTree(CBTreeNode*);

struct CBPlusNode {
  int keys[4];  // ORDER keys and ORDER + 1 children: one spare, filled just before a split
  CBPlusNode* children[5];
  CBPlusNode* next;
  int numKeys;
  bool isLeaf;
};
CBPlusNode* bplus_insert(CBPlusNode*, int);
bool bplus_search(CBPlusNode*, int);
void bplus_traverseLeaves(CBPlusNode*);
void bplus_rangeQuery(CBPlusNode*, int, int);
void bplus_freeTree(CBPlusNode*);
}

namespace algoviz {
namespace {

std::vector<std::vector<int>> Inputs() {
  std::vector<std::vector<int>> all;
  for (std::uint32_t seed = 1; seed <= 60; ++seed)
    all.push_back(MakeInput(seed % 3 ? InputKind::Random : InputKind::FewUnique, 4 + static_cast<int>(seed % 12) * 4, seed));
  return all;
}

std::vector<int> Numbers(const std::string& text) {
  std::vector<int> out;
  const std::regex number("-?[0-9]+");
  for (auto it = std::sregex_iterator(text.begin(), text.end(), number); it != std::sregex_iterator(); ++it)
    out.push_back(std::stoi(it->str()));
  return out;
}

// node by node in preorder: how many keys, then the keys
template <class Node>
void Write(const Node* node, std::vector<int>& out) {
  out.push_back(node->numKeys);
  out.insert(out.end(), node->keys, node->keys + node->numKeys);
  if (!node->isLeaf)
    for (int k = 0; k <= node->numKeys; ++k) Write(node->children[k], out);
}

TEST(MultiwayTrees, BTreeMatchesYourCode) {
  for (const auto& input : Inputs()) {
    const BTreeScript script = MakeBTreeScript(input);
    std::vector<int> ours;
    FilmBTree(script, &ours);
    CBTreeNode* root = nullptr;
    for (int key : script.keys) root = btree_insert(root, key);
    for (int key : script.removed) root = btree_deleteKey(root, key);
    std::vector<int> theirs;
    Write(root, theirs);
    btree_freeTree(root);
    EXPECT_EQ(ours, theirs);
  }
}

TEST(MultiwayTrees, BPlusTreeMatchesYourCode) {
  for (const auto& input : Inputs()) {
    const BPlusScript script = MakeBPlusScript(input);
    std::vector<int> ours;
    FilmBPlusTree(script, &ours);
    CBPlusNode* root = nullptr;
    for (int key : script.keys) root = bplus_insert(root, key);
    std::vector<int> theirs = {bplus_search(root, script.present), bplus_search(root, script.absent)};
    for (int v : Numbers(Captured([&] { bplus_traverseLeaves(root); }))) theirs.push_back(v);
    for (int v : Numbers(Captured([&] { bplus_rangeQuery(root, script.low, script.high); }))) theirs.push_back(v);
    std::vector<int> tree;
    Write(root, tree);
    bplus_freeTree(root);
    theirs.insert(theirs.begin(), tree.begin(), tree.end());
    EXPECT_EQ(ours, theirs);
  }
}

}  // namespace
}  // namespace algoviz
