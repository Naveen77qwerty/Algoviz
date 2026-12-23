#include <gtest/gtest.h>

#include <cstdlib>
#include <regex>
#include <string>
#include <vector>

#include "capture.hpp"
#include "core/input.hpp"
#include "recorders/trees/search_trees.hpp"

#if defined(__SANITIZE_ADDRESS__)
#define ALGOVIZ_LSAN 1
#elif defined(__has_feature)
#if __has_feature(address_sanitizer)
#define ALGOVIZ_LSAN 1
#endif
#endif
#ifdef ALGOVIZ_LSAN
#include <sanitizer/lsan_interface.h>
#endif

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

struct ANode {
  int data;
  int height;
  ANode* left;
  ANode* right;
};
ANode* avl_insert(ANode*, int);
ANode* avl_deleteNode(ANode*, int);
void avl_preorder(ANode*);

struct CRbTree {
  void* root;
  void* nil;
};
CRbTree* rb_createTree();
void rb_insert(CRbTree*, int);
void rb_deleteKey(CRbTree*, int);
void rb_inorder(CRbTree*, void*);

BNode* pt_buildTree(int*, int, int*);
BNode* pt_findCommonAncestor(BNode*, int, int);
int pt_checkCompleteTree(BNode*);
BNode* pt_deleteNode(BNode*, int);
void pt_preOrder(BNode*);
int pt_height(BNode*);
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

template <class Node>
void Free(Node* node) {
  if (!node) return;
  Free(node->left);
  Free(node->right);
  std::free(node);
}

TEST(SearchTrees, BstMatchesYourCode) {
  for (const auto& input : Inputs()) {
    const TreeScript script = MakeTreeScript(input);
    std::vector<int> ours;
    FilmBst(script, &ours);
    BNode* root = nullptr;
    for (int key : script.keys) root = bst_insert(root, key);
    const int present = bst_search(root, script.present), absent = bst_search(root, script.absent);
    for (int key : script.removed) root = bst_delete(root, key);
    std::vector<int> theirs = Numbers(Captured([&] { bst_preOrder(root); }));
    theirs.insert(theirs.end(), {present, absent, bst_findMin(root), bst_findMax(root), bst_height(root)});
    Free(root);
    EXPECT_EQ(ours, theirs);
  }
}

TEST(SearchTrees, AvlMatchesYourCode) {
  int rotated = 0;
  for (const auto& input : Inputs()) {
    const TreeScript script = MakeTreeScript(input);
    std::vector<int> ours;
    const Trace trace = FilmAvl(script, &ours);
    ANode* root = nullptr;
    for (int key : script.keys) root = avl_insert(root, key);
    for (int key : script.removed) root = avl_deleteNode(root, key);
    EXPECT_EQ(ours, Numbers(Captured([&] { avl_preorder(root); })));
    Free(root);
    rotated += trace.scenes.back().tally.find("rotations") != std::string::npos;
  }
  EXPECT_EQ(rotated, 60);  // the three rising keys at the start always need one
}

TEST(SearchTrees, RedBlackMatchesYourCode) {
  for (const auto& input : Inputs()) {
    const TreeScript script = MakeTreeScript(input);
    std::string ours;
    FilmRedBlack(script, &ours);
#ifdef ALGOVIZ_LSAN
    __lsan_disable();  // RedBlackTree.c has no way to free a tree
#endif
    CRbTree* tree = rb_createTree();
    for (int key : script.keys) rb_insert(tree, key);
    const std::string theirs = Captured([&] {
      for (int key : script.removed) rb_deleteKey(tree, key);
      rb_inorder(tree, tree->root);
    });
#ifdef ALGOVIZ_LSAN
    __lsan_enable();
#endif
    EXPECT_EQ(ours, theirs);
  }
}

TEST(SearchTrees, BinaryTreeMatchesYourCode) {
  int complete = 0;
  for (const auto& input : Inputs()) {
    const PlainTree tree = MakePlainTree(input);
    std::vector<int> ours;
    FilmPlainTree(tree, &ours);
    std::vector<int> array = tree.preorder;
    int idx = -1;
    BNode* root = pt_buildTree(array.data(), static_cast<int>(array.size()), &idx);
    std::vector<int> theirs = Numbers(Captured([&] { pt_preOrder(root); }));
    theirs.push_back(pt_findCommonAncestor(root, tree.a, tree.b)->data);
#ifdef ALGOVIZ_LSAN
    __lsan_disable();  // checkCompleteTree leaves its queue behind when it stops early
#endif
    theirs.push_back(pt_checkCompleteTree(root));
#ifdef ALGOVIZ_LSAN
    __lsan_enable();
#endif
    complete += theirs.back();
    root = pt_deleteNode(root, tree.removed);
    for (int v : Numbers(Captured([&] { pt_preOrder(root); }))) theirs.push_back(v);
    theirs.push_back(pt_height(root));
    Free(root);
    EXPECT_EQ(ours, theirs);
  }
  EXPECT_GT(complete, 0);  // both answers turn up
  EXPECT_LT(complete, 60);
}

}  // namespace
}  // namespace algoviz
