#include <gtest/gtest.h>

#include <algorithm>
#include <random>
#include <regex>
#include <string>
#include <vector>

#include "capture.hpp"
#include "core/input.hpp"
#include "fits.hpp"
#include "recorders/trees/search_trees.hpp"

// Your binary tree files, renamed per file so they can all be linked (see tests/CMakeLists.txt).
extern "C" {
struct BNode {  // BinarySearchTree.c and BinaryTree.c
  int data;
  BNode* left;
  BNode* right;
};
BNode* bst_insert(BNode*, int);
BNode* bst_delete(BNode*, int);
int bst_search(BNode*, int);
int bst_findMin(BNode*);
int bst_findMax(BNode*);
int bst_height(BNode*);
void bst_preOrder(BNode*);
void bst_freeTree(BNode*);

struct ANode {
  int data;
  int height;
  ANode* left;
  ANode* right;
};
ANode* avl_insert(ANode*, int);
ANode* avl_deleteNode(ANode*, int);
void avl_preorder(ANode*);
void avl_freeTree(ANode*);

struct CRbTree {
  void* root;
  void* nil;
};
CRbTree* rb_createTree();
void rb_insert(CRbTree*, int);
void rb_deleteKey(CRbTree*, int);
void rb_inorder(CRbTree*, void*);
void rb_freeTree(CRbTree*);

BNode* pt_buildTree(int*, int, int*);
BNode* pt_findCommonAncestor(BNode*, int, int);
int pt_checkCompleteTree(BNode*);
BNode* pt_deleteNode(BNode*, int);
void pt_preOrder(BNode*);
int pt_height(BNode*);
void pt_freeTree(BNode*);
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

std::vector<int> Numbers(const std::string& text) {
  std::vector<int> out;
  const std::regex number("-?[0-9]+");
  for (auto it = std::sregex_iterator(text.begin(), text.end(), number); it != std::sregex_iterator(); ++it)
    out.push_back(std::stoi(it->str()));
  return out;
}

std::vector<int> TheirsBst(const TreeScript& script) {
  BNode* root = nullptr;
  for (int key : script.keys) root = bst_insert(root, key);
  std::vector<int> found;
  for (int key : script.searched) found.push_back(bst_search(root, key));
  for (int key : script.removed) root = bst_delete(root, key);
  std::vector<int> theirs = Numbers(Captured([&] { bst_preOrder(root); }));
  theirs.insert(theirs.end(), found.begin(), found.end());
  int low = 0, high = 0;
  Captured([&] { low = bst_findMin(root), high = bst_findMax(root); });  // "Tree is empty" if it is
  theirs.insert(theirs.end(), {low, high, bst_height(root)});
  bst_freeTree(root);
  return theirs;
}

std::vector<int> TheirsAvl(const TreeScript& script) {
  ANode* root = nullptr;
  for (int key : script.keys) root = avl_insert(root, key);
  for (int key : script.removed) root = avl_deleteNode(root, key);
  std::vector<int> theirs = Numbers(Captured([&] { avl_preorder(root); }));
  avl_freeTree(root);
  return theirs;
}

std::string TheirsRedBlack(const TreeScript& script) {
  CRbTree* tree = rb_createTree();
  for (int key : script.keys) rb_insert(tree, key);
  const std::string theirs = Captured([&] {
    for (int key : script.removed) rb_deleteKey(tree, key);
    rb_inorder(tree, tree->root);
  });
  rb_freeTree(tree);
  return theirs;
}

// The same values made as wide as typed input allows, for the captions: keys 84 to 99, and a
// value not among the keys three digits wide.
std::vector<int> Wide(const std::vector<int>& values, const std::vector<int>& keys) {
  std::vector<int> out;
  for (int v : values) out.push_back(std::find(keys.begin(), keys.end(), v) != keys.end() ? 84 + v : 984 + v);
  return out;
}

// Your own input can insert a key twice, delete one that is not there, or empty the tree, and the
// animations must still end as your C does. Keys come from a small range so that all of it happens.
TEST(SearchTrees, TheyMatchYourCodeOnAnyScript) {
  std::mt19937 rng(11);
  for (int k = 0; k < 300; ++k) {
    TreeScript script;
    for (std::size_t n = rng() % 14; n > 0; --n) script.keys.push_back(static_cast<int>(rng() % 16));
    for (std::size_t n = rng() % 4; n > 0; --n) script.searched.push_back(static_cast<int>(rng() % 16));
    for (std::size_t n = rng() % 14; n > 0; --n) script.removed.push_back(static_cast<int>(rng() % 16));
    std::vector<int> bst, avl;
    std::string red_black;
    FilmBst(script, &bst);
    FilmAvl(script, &avl);
    FilmRedBlack(script, &red_black);
    ASSERT_EQ(bst, TheirsBst(script)) << "script " << k;
    ASSERT_EQ(avl, TheirsAvl(script)) << "script " << k;
    ASSERT_EQ(red_black, TheirsRedBlack(script)) << "script " << k;
    const TreeScript wide{Wide(script.keys, script.keys), Wide(script.searched, script.keys),
                          Wide(script.removed, script.keys)};
    EXPECT_EQ(BadCaption(FilmBst(wide)), "") << "script " << k;
    EXPECT_EQ(BadCaption(FilmAvl(wide)), "") << "script " << k;
    EXPECT_EQ(BadCaption(FilmRedBlack(wide)), "") << "script " << k;
  }
}

TEST(SearchTrees, BstMatchesYourCode) {
  for (const auto& input : Inputs()) {
    const TreeScript script = MakeTreeScript(input);
    std::vector<int> ours;
    FilmBst(script, &ours);
    EXPECT_EQ(ours, TheirsBst(script));
  }
}

TEST(SearchTrees, AvlMatchesYourCode) {
  int rotated = 0;
  for (const auto& input : Inputs()) {
    const TreeScript script = MakeTreeScript(input);
    std::vector<int> ours;
    const Trace trace = FilmAvl(script, &ours);
    EXPECT_EQ(ours, TheirsAvl(script));
    rotated += trace.scenes.back().tally.find("rotations") != std::string::npos;
  }
  EXPECT_EQ(rotated, 60);  // the three rising keys at the start always need one
}

TEST(SearchTrees, RedBlackMatchesYourCode) {
  for (const auto& input : Inputs()) {
    const TreeScript script = MakeTreeScript(input);
    std::string ours;
    FilmRedBlack(script, &ours);
    EXPECT_EQ(ours, TheirsRedBlack(script));
  }
}

std::vector<int> TheirsPlain(const PlainTree& tree) {
  std::vector<int> array = tree.preorder;
  int idx = -1;
  BNode* root = pt_buildTree(array.data(), static_cast<int>(array.size()), &idx);
  std::vector<int> theirs = Numbers(Captured([&] { pt_preOrder(root); }));
  const BNode* ancestor = pt_findCommonAncestor(root, tree.a, tree.b);
  theirs.push_back(ancestor ? ancestor->data : -1);
  theirs.push_back(pt_checkCompleteTree(root));
  Captured([&] { root = pt_deleteNode(root, tree.removed); });  // "Value not found in tree"
  for (int v : Numbers(Captured([&] { pt_preOrder(root); }))) theirs.push_back(v);
  theirs.push_back(pt_height(root));
  pt_freeTree(root);
  return theirs;
}

TEST(SearchTrees, BinaryTreeMatchesYourCode) {
  int complete = 0;
  for (const auto& input : Inputs()) {
    const PlainTree tree = MakePlainTree(input);
    std::vector<int> ours;
    FilmPlainTree(tree, &ours);
    const std::vector<int> theirs = TheirsPlain(tree);
    EXPECT_EQ(ours, theirs);
    // after the preorder (every node, since a made-up array is read to the end) and the ancestor
    const auto nodes = std::count_if(tree.preorder.begin(), tree.preorder.end(), [](int v) { return v != -1; });
    complete += theirs[static_cast<std::size_t>(nodes) + 1];
  }
  EXPECT_GT(complete, 0);  // both answers turn up
  EXPECT_LT(complete, 60);
}

// Any array buildTree can be handed: one that runs out early, one with numbers left over, one that
// starts with -1; values repeat, and the two for the common ancestor or the one deleted may not
// be there.
TEST(SearchTrees, BinaryTreeMatchesYourCodeOnAnyArray) {
  std::mt19937 rng(13);
  for (int k = 0; k < 400; ++k) {
    PlainTree tree;
    for (std::size_t n = rng() % 20; n > 0; --n)
      tree.preorder.push_back(rng() % 5 < 2 ? -1 : static_cast<int>(rng() % 10));
    tree.a = static_cast<int>(rng() % 12);
    tree.b = static_cast<int>(rng() % 12);
    tree.removed = static_cast<int>(rng() % 12);
    std::vector<int> ours;
    FilmPlainTree(tree, &ours);
    ASSERT_EQ(ours, TheirsPlain(tree)) << "array " << k;
    std::vector<int> wide = tree.preorder;
    for (int& v : wide) v = v < 0 ? v : 90 + v;
    const std::vector<int> asked = Wide({tree.a, tree.b, tree.removed}, tree.preorder);
    EXPECT_EQ(BadCaption(FilmPlainTree({wide, asked[0], asked[1], asked[2]})), "") << "array " << k;
  }
}

}  // namespace
}  // namespace algoviz
