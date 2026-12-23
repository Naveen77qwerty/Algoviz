// Your own keys for the trees.
#include <algorithm>
#include <functional>
#include <set>

#include "custom/calls.hpp"
#include "custom/registry.hpp"
#include "recorders/trees/search_trees.hpp"

namespace algoviz {
namespace {

// The screen's picture pane: a tree standing up takes two lines a level, and four columns for
// each node and each missing child, so 8 levels and 12 nodes are what always fit.
constexpr int kMostLevels = 8;
constexpr int kMostNodes = 12;

const char* kTwoDigits = "a node is drawn two digits wide";
const char* kThreeDigits = "the caption has room for three digits";

// A field that may be left out, read as no values.
std::optional<std::vector<int>> Optional(Form& f, const char* key, int lo, int hi, const char* why, int most,
                                         const char* why_count) {
  if (!f.Find(key)) return std::vector<int>{};
  return f.Ints(key, lo, hi, why, 0, most, why_count);
}

int LineOf(const Form& f, const char* key) {
  const Form::Field* field = f.Find(key);
  return field ? field->line : 0;
}

// ---- binary search tree, AVL, red-black ----

enum class Kind { Bst, Avl, RedBlack };

struct Search {
  Kind kind;
  const char* file;
  const char* remove;  // the name of its delete
  Trace (*film)(const TreeScript&, std::vector<int>*);
};

Trace FilmRb(const TreeScript& script, std::vector<int>*) { return FilmRedBlack(script); }

const Search kBst{Kind::Bst, "BinarySearchTree.c", "delete", FilmBst};
const Search kAvl{Kind::Avl, "AVLTree.c", "deleteNode", FilmAvl};
const Search kRb{Kind::RedBlack, "RedBlackTree.c", "deleteKey", FilmRb};

template <const Search& T>
std::string SearchText(const std::vector<int>& input) {
  const TreeScript script = MakeTreeScript(input);
  std::string out = "insert: " + Join(script.keys);
  if (T.kind == Kind::Bst) out += "\nsearch: " + Join(script.searched);
  return out + "\ndelete: " + Join(script.removed);
}

// How deep each key lands in a plain binary search tree, in the order inserted: 1 is the root.
std::vector<int> Depths(const std::vector<int>& keys) {
  struct Node {
    int key, left = -1, right = -1;
  };
  std::vector<Node> nodes;
  std::vector<int> depth;
  for (int key : keys) {
    int at = nodes.empty() ? -1 : 0, d = 1;
    bool there = false;
    while (at >= 0) {
      Node& n = nodes[static_cast<std::size_t>(at)];
      if (key == n.key) {
        there = true;
        break;
      }
      int& next = key < n.key ? n.left : n.right;
      ++d;
      if (next < 0) {
        next = static_cast<int>(nodes.size());
        break;
      }
      at = next;
    }
    depth.push_back(there ? 0 : d);
    if (!there) nodes.push_back({key});
  }
  return depth;
}

template <const Search& T>
Outcome RunSearch(const std::string& text) {
  Form f(text, {{"insert", "the keys, in the order inserted"},
                {"search", "keys to look for", false},
                {"delete", "keys to delete, in order", false}});
  if (T.kind != Kind::Bst && f.Find("search"))
    f.Refuse(LineOf(f, "search"), std::string(T.file) + " has a search too, but it walks down just as "
                                  "BinarySearchTree.c does: watch it there. This one shows insert and delete.");
  const auto inserted = f.Ints("insert", 0, 99, kTwoDigits, 1, 40, "that is more than the screen can hold");
  const auto searched = T.kind == Kind::Bst ? Optional(f, "search", 0, 999, kThreeDigits, 8, "eight is plenty")
                                            : std::optional<std::vector<int>>(std::vector<int>{});
  const auto removed = Optional(f, "delete", 0, 999, kThreeDigits, 40, "that is more than were inserted");
  if (!inserted || !searched || !removed) return f.Refused();

  const int insert_line = LineOf(f, "insert"), delete_line = LineOf(f, "delete");
  std::set<int> in;
  std::vector<int> twice;
  for (int key : *inserted) {
    if (!in.insert(key).second) twice.push_back(key);
    if (static_cast<int>(in.size()) > kMostNodes) {
      f.Refuse(insert_line, "That is 13 different keys: 12 fill the width of the screen.");
      return f.Refused();
    }
  }
  if (T.kind == Kind::Bst) {  // never rebalanced, so the order decides how deep it goes
    const auto depth = Depths(*inserted);
    const auto deepest = std::ranges::max_element(depth);
    if (*deepest > kMostLevels) {
      const int key = (*inserted)[static_cast<std::size_t>(deepest - depth.begin())];
      f.Refuse(insert_line, std::to_string(key) + " lands " + std::to_string(*deepest) +
                                " levels down; 8 fit on the screen. A search tree takes the shape of the order "
                                "keys come in: mix them up.");
      return f.Refused();
    }
  }
  if (!twice.empty())
    f.Note(insert_line, std::to_string(twice[0]) + " is inserted twice" +
                            (twice.size() > 1 ? " (and " + std::to_string(twice.size() - 1) + " more)" : "") +
                            ": there is no place for an equal key, so " + T.file + " drops it.");
  std::vector<int> distinct;  // first time each key is inserted
  for (int key : *inserted)
    if (std::ranges::find(distinct, key) == distinct.end()) distinct.push_back(key);
  if (distinct.size() >= 4 && (std::ranges::is_sorted(distinct) || std::ranges::is_sorted(distinct, std::greater<>()))) {
    const bool up = std::ranges::is_sorted(distinct);
    f.Note(insert_line, std::string(up ? "In increasing order" : "In decreasing order") +
                            (T.kind == Kind::Bst ? ": every key goes " + std::string(up ? "right" : "left") +
                                                       ", so the tree is one chain and searching it is O(n)."
                                                 : ": a plain search tree would be one chain. Watch this one rotate "
                                                   "to stay about log n tall."));
  }
  std::vector<int> missing;
  for (int key : *removed)
    if (!in.erase(key)) missing.push_back(key);
  if (!missing.empty()) {
    const bool again = std::ranges::find(distinct, missing[0]) != distinct.end();  // inserted, then deleted before
    f.Note(delete_line, std::string("`") + T.remove + " " + std::to_string(missing[0]) + "`" +
                            (missing.size() > 1 ? " (and " + std::to_string(missing.size() - 1) + " more)" : "") +
                            (again ? ": already deleted" : ": not in the tree") + ", so nothing changes" +
                            (T.kind == Kind::RedBlack ? "; it prints \"Key " + std::to_string(missing[0]) + " not found\"."
                                                      : "."));
  }
  if (in.empty() && !removed->empty())
    f.Note(delete_line, std::string("Every key is deleted, so the tree ends empty") +
                            (T.kind == Kind::Bst ? ": findMin and findMax print \"Tree is empty\" and return -1." : "."));
  return f.Run(T.film(TreeScript{*inserted, *searched, *removed}, nullptr));
}

// ---- a binary tree with no order, from its preorder ----

std::string PlainText(const std::vector<int>& input) {
  const PlainTree tree = MakePlainTree(input);
  return "preorder: " + Join(tree.preorder) + "\nancestor: " + std::to_string(tree.a) + " " + std::to_string(tree.b) +
         "\ndelete: " + std::to_string(tree.removed);
}

Outcome RunPlain(const std::string& text) {
  Form f(text, {{"preorder", "the tree in preorder, -1 for each missing child"},
                {"ancestor", "the two values to find the common ancestor of"},
                {"delete", "the value to delete"}});
  const auto preorder = f.Ints("preorder", -1, 99, "-1 is a missing child, and a node is drawn two digits wide", 1, 40,
                               "40 is more than a tree that fits can use");
  const Form::Field* pair = f.Find("ancestor");
  const auto ancestor = f.Ints("ancestor", 0, 999, kThreeDigits, 2, 2, "findCommonAncestor takes two values");
  const auto removed = f.Int("delete", 0, 999, kThreeDigits);
  if (!preorder || !ancestor || !removed) return f.Refused();

  // read it as buildTree does: a value, then its left, then its right; the end of the array is NULL
  const int n = static_cast<int>(preorder->size());
  int idx = -1, nodes = 0, deepest = 0;
  bool ran_out = false;
  std::multiset<int> values;
  const std::function<void(int)> build = [&](int depth) {
    ++idx;
    if (idx >= n) ran_out = true;
    if (idx >= n || (*preorder)[static_cast<std::size_t>(idx)] == -1) return;
    ++nodes;
    deepest = std::max(deepest, depth);
    values.insert((*preorder)[static_cast<std::size_t>(idx)]);
    if (nodes > kMostNodes || deepest > kMostLevels) return;  // refused below; stop reading
    build(depth + 1);
    build(depth + 1);
  };
  build(1);
  const int line = LineOf(f, "preorder");
  if (nodes > kMostNodes) {
    f.Refuse(line, "That is more than 12 nodes: 12 fill the width of the screen.");
    return f.Refused();
  }
  if (deepest > kMostLevels) {
    f.Refuse(line, "That tree is more than 8 levels deep; 8 fit on the screen.");
    return f.Refused();
  }
  if (nodes == 0)
    f.Note(line, "It starts with -1, so the tree is empty. checkCompleteTree returns 0 for it, though an empty tree "
                 "is usually called complete.");
  if (ran_out)
    f.Note(line, "The array ends before every child is given. buildTree checks for the end and takes what is "
                 "missing as -1.");
  if (idx + 1 < n)
    f.Note(line, "The tree is whole after " + std::to_string(idx + 1) + " numbers, so buildTree never reads the last " +
                     std::to_string(n - idx - 1) + ".");
  for (int v : values) {
    if (values.count(v) > 1) {
      f.Note(line, std::to_string(v) + " is in more than one node. findCommonAncestor stops at the first it meets, "
                                       "and deleteNode takes the last in level order.");
      break;
    }
  }
  const int a = (*ancestor)[0], b = (*ancestor)[1];
  const bool has_a = values.count(a) > 0, has_b = values.count(b) > 0;
  if (nodes > 0 && (!has_a || !has_b))
    f.Note(pair->line, has_a || has_b
                           ? "findCommonAncestor expects both to be in the tree. Only " + std::to_string(has_a ? a : b) +
                                 " is, so it returns that node."
                           : std::string("Neither is in the tree, so findCommonAncestor returns NULL."));
  if (nodes > 0 && !values.count(*removed))
    f.Note(LineOf(f, "delete"), nodes == 1 ? "The only node does not hold " + std::to_string(*removed) +
                                                 ", so deleteNode returns it as it is."
                                           : std::to_string(*removed) + " is not in the tree: deleteNode prints "
                                                                        "\"Value not found in tree\".");
  return f.Run(FilmPlainTree({*preorder, a, b, *removed}));
}

}  // namespace

void AddTrees(Customs& all) {
  const std::string t = "data_structures/non-linear/Trees/";
  all[t + "BinarySearchTree"] = {
      "insert: up to 12 keys, 0 to 99, in order; search: keys to look for; delete: keys to delete",
      SearchText<kBst>, RunSearch<kBst>,
      {{"a mixed order: a bushy tree", "insert: 50 30 70 20 40 60 80\nsearch: 60 65\ndelete: 30"},
       {"in increasing order: a chain", "insert: 10 20 30 40 50 60 70 80\nsearch: 80"},
       {"delete the root, which has two children", "insert: 50 30 70 60 80\ndelete: 50"},
       {"a key inserted twice", "insert: 40 20 40 60"},
       {"delete every key", "insert: 2 1 3\ndelete: 2 1 3"},
       {"the most: 12 keys", "insert: 48 24 72 12 36 60 84 6 18 30 54 66\nsearch: 30 31"},
       {"9 levels deep (refused)", "insert: 1 2 3 4 5 6 7 8 9"}}};
  all[t + "AVLTree"] = {
      "insert: up to 12 keys, 0 to 99, in order; delete: keys to delete",
      SearchText<kAvl>, RunSearch<kAvl>,
      {{"in increasing order: it rotates", "insert: 10 20 30 40 50 60 70"},
       {"a zig-zag: a double rotation", "insert: 30 10 20"},
       {"delete until it leans", "insert: 40 20 60 10 30 50 70 5\ndelete: 50 60 70"},
       {"the most: 12 keys", "insert: 1 2 3 4 5 6 7 8 9 10 11 12"},
       {"a key not there", "insert: 5 3 8\ndelete: 4"},
       {"a key of 100 (refused)", "insert: 100"}}};
  all[t + "RedBlackTree"] = {
      "insert: up to 12 keys, 0 to 99, in order; delete: keys to delete",
      SearchText<kRb>, RunSearch<kRb>,
      {{"in increasing order: recolour and rotate", "insert: 10 20 30 40 50 60 70"},
       {"a red uncle: recolour only", "insert: 20 10 30 5"},
       {"delete a black node", "insert: 20 10 30 5 15 25 35\ndelete: 10 20"},
       {"a key not there", "insert: 5 3 8\ndelete: 4"},
       {"the most: 12 keys", "insert: 12 11 10 9 8 7 6 5 4 3 2 1"},
       {"13 keys (refused)", "insert: 1 2 3 4 5 6 7 8 9 10 11 12 13"}}};
  all[t + "BinaryTree"] = {
      "preorder: the tree, -1 for each missing child; ancestor: two values; delete: one value",
      PlainText, RunPlain,
      {{"complete: every level filled from the left", "preorder: 1 2 4 -1 -1 5 -1 -1 3 -1 -1\nancestor: 4 5\ndelete: 1"},
       {"not complete: a gap, then a child", "preorder: 1 2 -1 4 -1 -1 3 -1 -1\nancestor: 4 3\ndelete: 4"},
       {"the array runs out", "preorder: 1 2 3\nancestor: 2 3\ndelete: 3"},
       {"numbers left over", "preorder: 1 -1 -1 7 8 9\nancestor: 1 1\ndelete: 1"},
       {"an empty tree", "preorder: -1\nancestor: 1 2\ndelete: 1"},
       {"only one of the two is there", "preorder: 1 2 -1 -1 3 -1 -1\nancestor: 2 9\ndelete: 9"},
       {"a value of -2 (refused)", "preorder: 1 -2 -1\nancestor: 1 1\ndelete: 1"}}};
}

}  // namespace algoviz
