// Your own keys for the trees.
#include <algorithm>
#include <functional>
#include <set>

#include "custom/calls.hpp"
#include "ui/canvas.hpp"
#include "custom/registry.hpp"
#include "recorders/hashing/hashes.hpp"
#include "recorders/trees/bsp_tree.hpp"
#include "recorders/trees/multiway_trees.hpp"
#include "recorders/trees/range_trees.hpp"
#include "recorders/trees/search_trees.hpp"
#include "recorders/trees/text_trees.hpp"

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
  if (distinct.size() >= 4 &&
      (std::ranges::is_sorted(distinct) || std::ranges::is_sorted(distinct, std::greater<>()))) {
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
                            (T.kind == Kind::RedBlack
                                 ? "; it prints \"Key " + std::to_string(missing[0]) + " not found\"."
                                 : "."));
  }
  if (in.empty() && !removed->empty())
    f.Note(delete_line, std::string("Every key is deleted, so the tree ends empty") +
                            (T.kind == Kind::Bst ? ": findMin and findMax print \"Tree is empty\" and return -1."
                                                 : "."));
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
                           ? "findCommonAncestor expects both to be in the tree. Only " +
                                 std::to_string(has_a ? a : b) + " is, so it returns that node."
                           : std::string("Neither is in the tree, so findCommonAncestor returns NULL."));
  if (nodes > 0 && !values.count(*removed))
    f.Note(LineOf(f, "delete"), nodes == 1 ? "The only node does not hold " + std::to_string(*removed) +
                                                 ", so deleteNode returns it as it is."
                                           : std::to_string(*removed) + " is not in the tree: deleteNode prints "
                                                                        "\"Value not found in tree\".");
  return f.Run(FilmPlainTree({*preorder, a, b, *removed}));
}

// ---- B-tree and B+ tree: several keys a node ----

// Measured at 50 by 15: a B-tree of 38 increasing keys is 16 nodes, drawn one a line; 34 still fit.
constexpr int kMostBKeys = 24;
// A B+ tree of 13 keys no longer stands up beside its chain of leaves.
constexpr int kMostBPlusKeys = 12;

std::string BTreeText(const std::vector<int>& input) {
  const BTreeScript script = MakeBTreeScript(input);
  return "insert: " + Join(script.keys) + "\ndelete: " + Join(script.removed);
}

// Notes for keys in one order, and for keys given twice; both B-trees keep a key given twice.
void OrderNotes(Form& f, int line, const std::vector<int>& keys, const char* file) {
  std::set<int> seen;
  for (int key : keys) {
    if (!seen.insert(key).second) {
      f.Note(line, std::to_string(key) + " is inserted more than once: " + file + " keeps every copy, side by side.");
      break;
    }
  }
  // strictly, so that the same key over and over is not called an order
  const bool up = std::ranges::adjacent_find(keys, std::greater_equal<>()) == keys.end();
  const bool down = std::ranges::adjacent_find(keys, std::less_equal<>()) == keys.end();
  if (keys.size() >= 6 && (up || down))
    f.Note(line, std::string(up ? "In increasing order, each split leaves the node on the left"
                                : "In decreasing order, each split leaves the node on the right") +
                     " with 2 keys, and no later key goes there: more nodes than a mixed order makes.");
}

Outcome RunBTree(const std::string& text) {
  Form f(text, {{"insert", "the keys, in the order inserted"}, {"delete", "keys to delete, in order", false}});
  const auto inserted = f.Ints("insert", 0, 99, kTwoDigits, 1, kMostBKeys,
                               "24 keys always fit on the screen, whatever their order");
  const auto removed = Optional(f, "delete", 0, 999, kThreeDigits, 40, "that is more than were inserted");
  if (!inserted || !removed) return f.Refused();
  const int insert_line = LineOf(f, "insert"), delete_line = LineOf(f, "delete");
  OrderNotes(f, insert_line, *inserted, "BTree.c");
  std::multiset<int> in(inserted->begin(), inserted->end());
  std::vector<int> missing;
  int after_empty = 0;
  for (int key : *removed) {
    if (in.empty()) {
      ++after_empty;
    } else if (const auto at = in.find(key); at != in.end()) {
      in.erase(at);
    } else {
      missing.push_back(key);
    }
  }
  if (!missing.empty())
    f.Note(delete_line, "`deleteKey " + std::to_string(missing[0]) + "`" +
                            (missing.size() > 1 ? " (and " + std::to_string(missing.size() - 1) + " more)" : "") +
                            ": not in the tree, so it prints \"Key " + std::to_string(missing[0]) +
                            " not found\". It fills thin nodes on the way down first, so the shape can change.");
  if (after_empty > 0)
    f.Note(delete_line, "The tree is empty after " + std::to_string(removed->size() - after_empty) +
                            " deletes; each one after prints \"Tree is empty\".");
  return f.Run(FilmBTree({*inserted, *removed}));
}

std::string BPlusText(const std::vector<int>& input) {
  const BPlusScript script = MakeBPlusScript(input);
  return "insert: " + Join(script.keys) + "\nsearch: " + Join(script.searched) + "\nrange: " +
         std::to_string(script.low) + " " + std::to_string(script.high);
}

Outcome RunBPlus(const std::string& text) {
  Form f(text, {{"insert", "the keys, in the order inserted"},
                {"search", "keys to look for", false},
                {"range", "low and high: rangeQuery prints every key from low to high"}});
  const auto inserted = f.Ints("insert", 0, 99, kTwoDigits, 1, kMostBPlusKeys,
                               "with 12 the tree still stands up beside its chain of leaves");
  const auto searched = Optional(f, "search", 0, 999, kThreeDigits, 8, "eight is plenty");
  const auto range = f.Ints("range", 0, 999, kThreeDigits, 2, 2, "rangeQuery takes a low and a high");
  if (!inserted || !searched || !range) return f.Refused();
  const int low = (*range)[0], high = (*range)[1];
  OrderNotes(f, LineOf(f, "insert"), *inserted, "B+Tree.c");
  const int range_line = LineOf(f, "range");
  if (low > high) {
    f.Note(range_line, "low is above high, so no key is in range. rangeQuery still goes down to low's leaf and walks "
                       "the chain to its end, printing nothing.");
  } else if (high < *std::ranges::max_element(*inserted)) {
    f.Note(range_line, "rangeQuery walks the chain to its very end, past the last key in range: it could stop at the "
                       "first key above " + std::to_string(high) + ".");
  }
  return f.Run(FilmBPlusTree({*inserted, *searched, low, high}));
}

// ---- Fenwick tree and segment tree: range sums with point updates ----

// The trees are drawn as a table: a row name, then one column per value, as wide as the widest
// number in the table and a space. 50 columns are what the screen has.
constexpr int kPictureWidth = 50;  // the picture pane at 80x24
constexpr int kMostFenwick = 15;  // 16 one-digit columns are 52 wide
constexpr int kMostSegment = 12;  // the tree of 13 no longer fits 15 lines
const char* kValueWhy = "a number is drawn at most three cells wide";

int Cells(int v) { return static_cast<int>(std::to_string(v).size()); }

// A field of two numbers, each from its own range.
std::optional<std::pair<int, int>> Two(Form& f, const char* key, const char* what, int lo1, int hi1,
                                       const std::string& why1, int lo2, int hi2, const std::string& why2) {
  const Form::Field* field = f.Need(key);
  if (!field) return std::nullopt;
  if (field->tokens.size() != 2) {
    f.Refuse(field->line, "`" + std::string(key) + "` takes two numbers: " + what + ".");
    return std::nullopt;
  }
  const auto a = f.Number(field->tokens[0], lo1, hi1, why1);
  const auto b = f.Number(field->tokens[1], lo2, hi2, why2);
  if (!a || !b) return std::nullopt;
  return std::pair{*a, *b};
}

// Refuses a table too wide for the screen, naming the number that makes it so.
bool Narrow(Form& f, int line, int name, int columns, int widest, const std::string& widest_shown) {
  const int width = name + columns * (widest + 1);
  if (width <= kPictureWidth) return true;
  f.Refuse(line, std::to_string(columns) + " columns as wide as " + widest_shown + " make a table " +
                     std::to_string(width) + " cells wide; the screen has " + std::to_string(kPictureWidth) +
                     ". Give fewer, or narrower ones.");
  return false;
}

// Notes for a range given high first.
void BackwardsNote(Form& f, int line, int low, int high, bool fenwick, const std::vector<int>& values) {
  if (low <= high) return;
  if (!fenwick) {
    f.Note(line, "query(" + std::to_string(low) + ", " + std::to_string(high) +
                     ") has l above r, so no slice is inside it and it returns 0, after a walk down the tree to "
                     "find that out.");
    return;
  }
  int between = 0;
  for (int k = high + 1; k < low; ++k) between += values[static_cast<std::size_t>(k)];
  f.Note(line, "rangeSum(" + std::to_string(low) + ", " + std::to_string(high) + ") does not check the order: it is "
               "prefixSum(" + std::to_string(high) + ") - prefixSum(" + std::to_string(low - 1) + "), " +
               (low == high + 1 ? std::string("which is 0") :
                "minus arr[" + std::to_string(high + 1) + ".." + std::to_string(low - 1) + "], so " +
                std::to_string(-between)) + ".");
}

template <bool kFenwick>
std::string RangeText(const std::vector<int>& input) {
  const RangeScript s = MakeRangeScript(input);
  return "values: " + Join(s.values) + (kFenwick ? "\nprefix: " + std::to_string(s.first) : "") + "\nrange: " +
         std::to_string(s.low) + " " + std::to_string(s.high) + "\nupdate: " + std::to_string(s.at) + " " +
         std::to_string(s.amount);
}

template <bool kFenwick>
Outcome RunRange(const std::string& text) {
  std::vector<Form::Key> keys{{"values", "the numbers, index 0 first"}};
  if (kFenwick) keys.push_back({"prefix", "i: prefixSum(i) adds arr[0..i]"});
  keys.push_back({"range", "l and r: the sum of arr[l..r]"});
  keys.push_back({"update", kFenwick ? "i and an amount added to arr[i]" : "i and the new value of arr[i]"});
  Form f(text, keys);
  const int most = kFenwick ? kMostFenwick : kMostSegment;
  const auto values = f.Ints("values", -99, 99, kValueWhy, 1, most,
                             kFenwick ? "16 columns are wider than the screen"
                                      : "a tree of 13 is taller than the screen");
  if (!values) return f.Refused();
  const int n = static_cast<int>(values->size()), last = n - 1;
  const std::string indices = "0 to " + std::to_string(last) + " are the indices of " + std::to_string(n) +
                              (n == 1 ? " value" : " values");
  std::optional<int> prefix = 0;
  if (kFenwick)
    prefix = f.Int("prefix", 0, last, indices + "; FenwickTree.c does not check, and past the end it reads past "
                                      "its array");
  const auto range = kFenwick ? Two(f, "range", "l and r", 0, last, indices + "; past the end rangeSum reads past "
                                                                     "its array", 0, last, indices)
                              : Two(f, "range", "l and r", 0, 99, "two digits is plenty", 0, 99,
                                    "two digits is plenty");
  const auto update = Two(f, "update", kFenwick ? "an index and an amount" : "an index and a value", 0, last,
                          indices + (kFenwick ? "; FenwickTree.c does not check, and update(-1) never ends: "
                                                "0 & -0 is 0, so i never moves"
                                              : "; SegmentTree.c does not check, and walks to the first or last "
                                                "leaf and overwrites it"),
                          -99, 99, kValueWhy);
  if (!prefix || !range || !update) return f.Refused();
  const auto [low, high] = *range;
  const auto [at, amount] = *update;

  // the widest number the table will hold: values, and for Fenwick each slot's sum, before and after
  std::vector<int> after = *values;
  after[static_cast<std::size_t>(at)] = kFenwick ? after[static_cast<std::size_t>(at)] + amount : amount;
  int widest = Cells(n - 1 + (kFenwick ? 1 : 0)), widest_value = n - 1;  // the column headers
  const auto consider = [&](int v) {
    if (Cells(v) > widest) widest = Cells(v), widest_value = v;
  };
  for (const std::vector<int>* arr : {&*values, static_cast<const std::vector<int>*>(&after)}) {
    for (int v : *arr) consider(v);
    if (kFenwick)
      for (int slot = 1; slot <= n; ++slot) {
        int sum = 0;
        for (int k = slot - (slot & -slot); k < slot; ++k) sum += (*arr)[static_cast<std::size_t>(k)];
        consider(sum);
      }
  }
  if (!Narrow(f, LineOf(f, "values"), kFenwick ? 4 : 3, n, widest, std::to_string(widest_value))) return f.Refused();
  const int range_line = LineOf(f, "range");
  BackwardsNote(f, range_line, low, high, kFenwick, *values);
  if (!kFenwick && std::max(low, high) > last)
    f.Note(range_line, "The range runs past the last index, " + std::to_string(last) +
                           ": query adds only the part that overlaps.");
  return f.Run(kFenwick ? FilmFenwick({*values, *prefix, low, high, at, amount})
                        : FilmSegmentTree({*values, 0, low, high, at, amount}));
}

// ---- Patricia tree: words; rope: text ----

constexpr std::size_t kLongestWord = 10;  // "insert(rubicundus): ..." still fits a caption
constexpr int kMostEdges = 14;            // drawn one a line, under the root
constexpr int kMostRope = 18;             // letters in the pieces and the insert together
constexpr int kMostInserted = 6;

// The words of a field: a to z only, as PatriciaTree.c indexes child[letter - 'a'].
std::optional<std::vector<std::string>> Words(Form& f, const char* key, bool needed) {
  const Form::Field* field = needed ? f.Need(key) : f.Find(key);
  if (!field) return needed ? std::nullopt : std::optional<std::vector<std::string>>(std::vector<std::string>{});
  if (field->tokens.empty()) {
    f.Refuse(field->line, "`" + std::string(key) + "` is empty: give at least one word.");
    return std::nullopt;
  }
  std::vector<std::string> out;
  bool all = true;
  for (const Form::Token& t : field->tokens) {
    const auto bad = std::ranges::find_if(t.text, [](char c) { return c < 'a' || c > 'z'; });
    if (bad != t.text.end()) {
      const int slot = static_cast<unsigned char>(*bad) - 'a';
      f.Refuse(t.line, "`" + Shown(t.text) + "`: PatriciaTree.c keeps child[26], one per letter, at letter - 'a'. '" +
                           std::string(1, *bad) + "' would be child[" + std::to_string(slot) +
                           "], outside it, so use small letters a to z.");
      all = false;
    } else if (t.text.size() > kLongestWord) {
      f.Refuse(t.line, "`" + Shown(t.text) + "` is " + std::to_string(t.text.size()) +
                           " letters; 10 fit in the captions.");
      all = false;
    } else {
      out.push_back(t.text);
    }
  }
  if (!all) return std::nullopt;
  return out;
}

// The edges of the Patricia tree of these words: one for each prefix that is a word or where words
// part ways.
int Edges(const std::vector<std::string>& words) {
  std::set<std::string> prefixes;
  for (const auto& w : words)
    for (std::size_t n = 1; n <= w.size(); ++n) prefixes.insert(w.substr(0, n));
  int edges = 0;
  for (const auto& p : prefixes) {
    std::set<char> next;
    for (const auto& w : words)
      if (w.size() > p.size() && w.compare(0, p.size(), p) == 0) next.insert(w[p.size()]);
    if (std::ranges::find(words, p) != words.end() || next.size() >= 2) ++edges;
  }
  return edges;
}

std::string PatriciaText(const std::vector<int>& input) {
  const WordScript s = MakeWordScript(input);
  std::string out = "insert:", search = "search:";
  for (const auto& w : s.words) out += " " + w;
  for (const auto& w : s.queries) search += " " + w;
  return out + "\n" + search;
}

Outcome RunPatricia(const std::string& text) {
  Form f(text, {{"insert", "the words, in the order inserted"}, {"search", "words to look for", false}});
  const auto words = Words(f, "insert", true);
  const auto queries = Words(f, "search", false);
  if (!words || !queries) return f.Refused();
  const int line = LineOf(f, "insert"), search_line = LineOf(f, "search");
  if (const int edges = Edges(*words); edges > kMostEdges) {
    f.Refuse(line, "These words make " + std::to_string(edges) + " edges; drawn one a line, 14 fit on the screen. "
                   "Words that share their starts make fewer.");
    return f.Refused();
  }
  for (std::size_t k = 0; k < words->size(); ++k) {
    const std::string& w = (*words)[k];
    if (std::find(words->begin(), words->begin() + static_cast<long>(k), w) != words->begin() + static_cast<long>(k)) {
      f.Note(line, "`" + w + "` is inserted again: it is already a word, so nothing changes.");
      break;
    }
  }
  for (const auto& a : *words) {  // a word that ends inside another
    const auto longer = std::ranges::find_if(*words, [&](const std::string& b) {
      return b.size() > a.size() && b.compare(0, a.size(), a) == 0;
    });
    if (longer != words->end()) {
      f.Note(line, "`" + a + "` is the start of `" + *longer + "`: the node where it ends is marked a word (*), "
                   "and the rest hangs below it.");
      break;
    }
  }
  for (const auto& q : *queries) {
    if (std::ranges::find(*words, q) != words->end()) continue;
    const auto longer = std::ranges::find_if(*words, [&](const std::string& w) {
      return w.size() > q.size() && w.compare(0, q.size(), q) == 0;
    });
    if (longer != words->end()) {
      f.Note(search_line, "`" + q + "` is on the way to `" + *longer + "` but was never inserted: its letters are "
                          "there, but no *, so search returns 0.");
      break;
    }
  }
  return f.Run(FilmPatricia({*words, *queries}));
}

std::string Quote(const std::string& s) { return "\"" + s + "\""; }

std::string RopeText(const std::vector<int>& input) {
  const RopeScript s = MakeRopeScript(input);
  std::string pieces = "pieces:";
  for (const auto& p : s.pieces) pieces += " " + Quote(p);
  return pieces + "\nchar: " + std::to_string(s.at) + "\ninsert: " + std::to_string(s.insert_at) + " " +
         Quote(s.inserted) + "\nerase: " + std::to_string(s.erase_at) + " " + std::to_string(s.erase_length);
}

Outcome RunRope(const std::string& text) {
  Form f(text, {{"pieces", "the leaves, joined left to right; quote any with spaces, like \"Hello, \""},
                {"char", "i: charAt(i)"},
                {"insert", "a place and the text put there, like 5 \" there\""},
                {"erase", "a place and how many letters to take out"}});
  const auto pieces = f.Texts("pieces", "Rope.c");
  const auto inserting = f.Texts("insert", "Rope.c");
  const auto erase = Two(f, "erase", "a place and a length", 0, 99, "two digits is plenty", 0, 99,
                         "two digits is plenty");
  if (!pieces || !inserting || !erase) return f.Refused();
  const int line = LineOf(f, "pieces"), insert_line = LineOf(f, "insert");
  if (pieces->empty() || pieces->size() > 4) {
    f.Refuse(line, std::to_string(pieces->size()) + " pieces given; give 1 to 4, so the tree and the pieces insert and "
                   "erase cut it into stay on the screen.");
    return f.Refused();
  }
  int length = 0;
  for (const auto& p : *pieces) length += static_cast<int>(p.size());
  if (length == 0) {
    f.Refuse(line, "The pieces have no letters, and charAt needs one to find.");
    return f.Refused();
  }
  const auto at = f.Int("char", 0, length - 1, "the text is " + std::to_string(length) + " letters, 0 to " +
                                                   std::to_string(length - 1) + "; charAt does not check, and past "
                                                   "the end it reads past its leaf");
  if (inserting->size() != 2) {
    f.Refuse(insert_line, "`insert` takes a place and a text, like `insert: 5 \" there\"`.");
    return f.Refused();
  }
  const auto place = f.Number({(*inserting)[0], insert_line}, 0, 99, "two digits is plenty");
  const std::string& inserted = (*inserting)[1];
  if (!at || !place) return f.Refused();
  if (static_cast<int>(inserted.size()) > kMostInserted) {
    f.Refuse(insert_line, Quote(inserted) + " is " + std::to_string(inserted.size()) + " letters; 6 fit in the "
                          "caption that names it.");
    return f.Refused();
  }
  if (length + static_cast<int>(inserted.size()) > kMostRope) {
    f.Refuse(line, "The pieces and the insert are " + std::to_string(length + inserted.size()) + " letters; 18 fit: "
                   "each letter is a cell under the tree.");
    return f.Refused();
  }
  if (std::ranges::find(*pieces, std::string()) != pieces->end() || inserted.empty())
    f.Note(inserted.empty() ? insert_line : line,
           "An empty string still becomes a leaf: concat only skips NULL, so it gets a node like any other.");
  if (*place > length)
    f.Note(insert_line, "The text is " + std::to_string(length) + " letters, so place " + std::to_string(*place) +
                            " is past its end. split does not mind: all of it goes before, and the insert lands at "
                            "the end.");
  const auto [from, count] = *erase;
  const int after = length + static_cast<int>(inserted.size());
  if (count == 0 || from >= after)
    f.Note(LineOf(f, "erase"), "Nothing is in that stretch, so erase drops nothing: after the insert the text is " +
                                   std::to_string(after) + " letters, 0 to " + std::to_string(after - 1) + ".");
  else if (from + count > after)
    f.Note(LineOf(f, "erase"), "The stretch runs past the end of the " + std::to_string(after) +
                                   " letters: erase takes what is there.");
  return f.Run(FilmRope({*pieces, *at, *place, inserted, from, count}));
}

// ---- Merkle tree: blocks of text, hashed in pairs up to one root ----

constexpr int kMostBlocks = 10;          // "level 0" and 4 cells a hash: 11 are 51 wide
constexpr std::size_t kLongestBlock = 8;  // "verify(...): ends at 1a5, not 0c3: INVALID." fits

std::string MerkleText(const std::vector<int>& input) {
  const MerkleScript s = MakeMerkleScript(input);
  std::string blocks = "blocks:";
  for (const auto& b : s.blocks) blocks += " " + Quote(b);
  return blocks + "\nprove: " + std::to_string(s.proven) + "\nforge: " + Quote(s.forged) + "\ntamper: " +
         std::to_string(s.tampered) + " " + Quote(s.changed);
}

// One text of at most kLongestBlock letters, from a field or one of its values.
bool Short(Form& f, int line, const std::string& text) {
  if (text.size() <= kLongestBlock) return true;
  f.Refuse(line, Quote(text) + " is " + std::to_string(text.size()) + " letters; 8 fit in the captions that name it.");
  return false;
}

Outcome RunMerkle(const std::string& text) {
  Form f(text, {{"blocks", "the data, one text a leaf; quote any with spaces"},
                {"prove", "i: getProof for block i"},
                {"forge", "a text verify() is tried with, using block i's proof"},
                {"tamper", "j and a new text for block j; the tree is built again"}});
  const auto blocks = f.Texts("blocks");
  const auto forge = f.Texts("forge");
  const auto tamper = f.Texts("tamper");
  if (!blocks || !forge || !tamper) return f.Refused();
  const int line = LineOf(f, "blocks"), n = static_cast<int>(blocks->size());
  if (n == 0 || n > kMostBlocks) {
    f.Refuse(line, std::to_string(n) + " blocks given; give 1 to 10. MerkleTree.c takes up to MAX_LEAVES = 16 (more "
                   "would write past its arrays), but 11 hashes in a row are wider than the screen.");
    return f.Refused();
  }
  const std::string indices = "0 to " + std::to_string(n - 1) + " are the blocks";
  const auto proven = f.Int("prove", 0, n - 1, indices + "; getProof does not check, and past the end it reads "
                                                         "hashes never written");
  if (forge->size() != 1)
    f.Refuse(LineOf(f, "forge"), "`forge` takes one text, like `forge: tx-x`.");
  if (tamper->size() != 2)
    f.Refuse(LineOf(f, "tamper"), "`tamper` takes a block and its new text, like `tamper: 3 tx-D`.");
  if (!proven || !f.Ok()) return f.Refused();
  const auto changed_at = f.Number({(*tamper)[0], LineOf(f, "tamper")}, 0, n - 1, indices);
  if (!changed_at) return f.Refused();
  const std::string &forged = (*forge)[0], &changed = (*tamper)[1];
  bool short_enough = Short(f, LineOf(f, "forge"), forged) && Short(f, LineOf(f, "tamper"), changed);
  for (const auto& b : *blocks) short_enough = short_enough && Short(f, line, b);
  if (!short_enough) return f.Refused();
  int widest = 0;
  std::string widest_text;
  for (const std::string* b : {&changed, &forged})
    if (Glyphs(*b) > widest) widest = Glyphs(*b), widest_text = *b;
  for (const auto& b : *blocks)
    if (Glyphs(b) > widest) widest = Glyphs(b), widest_text = b;
  if (!Narrow(f, line, 6, n, std::max(widest, 3), Quote(widest_text))) return f.Refused();

  const MerkleScript script{*blocks, *proven, forged, *changed_at, changed};
  std::vector<std::uint64_t> out;  // root, proof length, verify real, verify forged, root after
  Trace trace = FilmMerkle(script, &out);
  if (n == 1)
    f.Note(line, "One block: its hash is the root, so the proof is empty and verify only hashes the block.");
  else if (n % 2 == 1)
    f.Note(line, std::to_string(n) + " blocks: on a level with an odd count, the last hash has no partner, so build() "
                 "hashes it with itself.");
  for (int k = 0; k < n; ++k)
    if (std::find(blocks->begin(), blocks->begin() + k, (*blocks)[static_cast<std::size_t>(k)]) !=
        blocks->begin() + k) {
      f.Note(line, Quote((*blocks)[static_cast<std::size_t>(k)]) + " is in two blocks, so their leaves have the same "
                   "hash.");
      break;
    }
  if (out[3] == 1)
    f.Note(LineOf(f, "forge"), forged == (*blocks)[static_cast<std::size_t>(*proven)]
                                   ? "That is block " + std::to_string(*proven) + "'s own text, so it verifies."
                                   : "It verifies: " + Quote(forged) + " hashes the same as block " +
                                         std::to_string(*proven) + ".");
  if (out[4] == out[0])
    f.Note(LineOf(f, "tamper"), "Block " + std::to_string(*changed_at) + " already holds " + Quote(changed) +
                                    ", so nothing changes and neither does the root.");
  return f.Run(std::move(trace));
}

// ---- BSP tree: walls on a map, then where they are looked at from ----

constexpr int kSide = 8;         // the map, 0 to 7 each way
constexpr int kMostWalls = 10;   // A to J
constexpr int kMostPlaces = 7;   // a tree 8 leaves wide no longer stands beside the map
const char* kOnTheMap = "the map is 8 by 8, 0 to 7 each way (BSPTree.c itself takes any coordinates)";

std::string Point(int x, int y) { return "(" + std::to_string(x) + "," + std::to_string(y) + ")"; }

std::string BspText(const std::vector<int>& input) {
  const BspScript s = MakeBspScript(input);
  std::string walls = "walls:", views = "views:";
  for (const BspWall& w : s.walls)
    walls += (walls == "walls:" ? " " : "\n       ") + Join({w.x1, w.y1, w.x2, w.y2});
  for (const auto& [x, y] : s.views) views += (views == "views:" ? " " : ", ") + Join({x, y});
  return walls + "\n" + views;
}

Outcome RunBsp(const std::string& text) {
  Form f(text, {{"walls", "x1 y1 x2 y2 for each wall, in the order build() takes them"},
                {"views", "x y for each place backToFront() is called from"}});
  const auto numbers = f.Ints("walls", 0, kSide - 1, kOnTheMap, 1, 4 * kMostWalls, "10 walls, A to J, are plenty");
  const auto places = f.Ints("views", 0, kSide - 1, kOnTheMap, 1, 6, "three places to look from are plenty");
  if (!numbers || !places) return f.Refused();
  const int line = LineOf(f, "walls"), view_line = LineOf(f, "views");
  if (numbers->size() % 4 != 0)
    f.Refuse(line, "`walls` has " + std::to_string(numbers->size()) + " numbers; each wall takes 4: x1 y1 x2 y2.");
  if (places->size() % 2 != 0)
    f.Refuse(view_line, "`views` has " + std::to_string(places->size()) + " numbers; each place takes 2: x y.");
  if (!f.Ok()) return f.Refused();
  BspScript script;
  for (std::size_t k = 0; k < numbers->size(); k += 4) {
    const BspWall w{(*numbers)[k], (*numbers)[k + 1], (*numbers)[k + 2], (*numbers)[k + 3],
                    static_cast<char>('A' + script.walls.size())};
    const std::string name = std::string("Wall ") + w.name + " ";
    if (w.x1 == w.x2 && w.y1 == w.y2)
      f.Refuse(line, name + "starts and ends at " + Point(w.x1, w.y1) + ": a point has no line, so side() would be 0 "
                     "everywhere and every wall would land in front of it.");
    else if (w.x1 != w.x2 && w.y1 != w.y2)
      f.Refuse(line, name + "from " + Point(w.x1, w.y1) + " to " + Point(w.x2, w.y2) + " is slanted; the map draws "
                     "walls along its rows and columns. (BSPTree.c itself takes walls at any angle.)");
    script.walls.push_back(w);
  }
  for (std::size_t k = 0; k < places->size(); k += 2) script.views.emplace_back((*places)[k], (*places)[k + 1]);
  if (!f.Ok()) return f.Refused();
  const BspSize size = SizeOf(script.walls);
  if (size.places > kMostPlaces) {
    f.Refuse(line, "These walls make a tree " + std::to_string(size.places) + " leaves wide (an empty side under a "
                   "splitter takes a place too); 7 stand beside the map. Put first a wall that splits the rest "
                   "evenly, or use fewer.");
    return f.Refused();
  }
  // a wall on another's line, the earlier one being the splitter it meets first
  const auto on_line = [](const BspWall& a, int x, int y) {
    return (a.x2 - a.x1) * (y - a.y1) - (a.y2 - a.y1) * (x - a.x1) == 0;
  };
  for (std::size_t a = 0; a < script.walls.size(); ++a)
    for (std::size_t b = a + 1; b < script.walls.size(); ++b) {
      const BspWall &wa = script.walls[a], &wb = script.walls[b];
      if (on_line(wa, wb.x1, wb.y1) && on_line(wa, wb.x2, wb.y2)) {
        f.Note(line, std::string(1, wb.name) + " lies on " + wa.name + "'s line. build() sends a piece on the "
                     "splitter's line to the front, as side() is 0 for both its ends.");
        a = b = script.walls.size();
      }
    }
  if (size.pieces == static_cast<int>(script.walls.size()) && script.walls.size() > 1)
    f.Note(line, "No wall crosses the line of one split before it, so nothing is cut: " +
                     std::to_string(size.pieces) + " walls, " + std::to_string(size.pieces) + " pieces.");
  for (const auto& [x, y] : script.views) {
    const auto wall = std::ranges::find_if(script.walls, [&](const BspWall& w) { return on_line(w, x, y); });
    if (wall != script.walls.end()) {
      f.Note(view_line, "The view at " + Point(x, y) + " is on " + wall->name + "'s line: side() is 0 there, which "
                        "backToFront() counts as in front.");
      break;
    }
  }
  return f.Run(FilmBsp(script));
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
      {{"complete: every level filled from the left",
        "preorder: 1 2 4 -1 -1 5 -1 -1 3 -1 -1\nancestor: 4 5\ndelete: 1"},
       {"not complete: a gap, then a child", "preorder: 1 2 -1 4 -1 -1 3 -1 -1\nancestor: 4 3\ndelete: 4"},
       {"the array runs out", "preorder: 1 2 3\nancestor: 2 3\ndelete: 3"},
       {"numbers left over", "preorder: 1 -1 -1 7 8 9\nancestor: 1 1\ndelete: 1"},
       {"an empty tree", "preorder: -1\nancestor: 1 2\ndelete: 1"},
       {"only one of the two is there", "preorder: 1 2 -1 -1 3 -1 -1\nancestor: 2 9\ndelete: 9"},
       {"a value of -2 (refused)", "preorder: 1 -2 -1\nancestor: 1 1\ndelete: 1"}}};
  all[t + "BTree"] = {
      "insert: up to 24 keys, 0 to 99, in order; delete: keys to delete",
      BTreeText, RunBTree,
      {{"a mixed order: splits on the way down", "insert: 50 20 80 10 30 60 90 40 70 15 25\ndelete: 50"},
       {"delete until nodes merge", "insert: 10 20 30 40 50 60 70 80 90\ndelete: 40 50 60"},
       {"delete every key", "insert: 3 1 2\ndelete: 1 2 3 3"},
       {"a key not there", "insert: 10 20 30 40 50 60 70\ndelete: 35"},
       {"a key inserted twice", "insert: 40 20 40 60 40"},
       {"the most: 24 increasing keys",
        "insert: 10 13 16 19 22 25 28 31 34 37 40 43 46 49 52 55 58 61 64 67 70 73 76 79\ndelete: 10 79"},
       {"25 keys (refused)", "insert: 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20 21 22 23 24 25"}}};
  all[t + "B+Tree"] = {
      "insert: up to 12 keys, 0 to 99, in order; search: keys to look for; range: low high",
      BPlusText, RunBPlus,
      {{"a mixed order", "insert: 50 20 80 10 30 60 90 40\nsearch: 30 35\nrange: 25 65"},
       {"a range past every key", "insert: 5 15 25 35 45\nrange: 10 99"},
       {"low above high", "insert: 5 15 25 35 45\nrange: 40 20"},
       {"a key inserted twice", "insert: 7 7 7 7 7\nsearch: 7\nrange: 7 7"},
       {"the most: 12 keys", "insert: 99 88 77 66 55 44 33 22 11 10 20 30\nsearch: 44\nrange: 20 60"},
       {"no range (refused)", "insert: 1 2 3"}}};
  all[t + "FenwickTree"] = {
      "values: up to 15, -99 to 99; prefix: i; range: l r; update: i amount (added)",
      RangeText<true>, RunRange<true>,
      {{"the C's own example", "values: 3 2 -1 6 5 4 -3 3 7 2\nprefix: 4\nrange: 2 6\nupdate: 3 4"},
       {"one value", "values: 7\nprefix: 0\nrange: 0 0\nupdate: 0 -7"},
       {"a range given high first", "values: 1 2 3 4 5 6\nprefix: 5\nrange: 4 1\nupdate: 2 10"},
       {"the most: 15 values", "values: 1 2 3 4 5 6 7 8 9 1 2 3 4 5 6\nprefix: 14\nrange: 0 14\nupdate: 7 1"},
       {"the widest: 9 values of -99", "values: -99 -99 -99 -99 -99 -99 -99 -99 -99\nprefix: 8\nrange: 0 8\n"
                                       "update: 7 -99"},
       {"update(-1) never ends (refused)", "values: 1 2 3\nprefix: 2\nrange: 0 2\nupdate: -1 5"}}};
  all[t + "SegmentTree"] = {
      "values: up to 12, -99 to 99; range: l r; update: i value (set)",
      RangeText<false>, RunRange<false>,
      {{"the C's own example", "values: 1 3 5 7 9 11\nrange: 1 3\nupdate: 2 10"},
       {"one value", "values: 7\nrange: 0 0\nupdate: 0 -7"},
       {"a range past the end", "values: 1 2 3 4 5\nrange: 2 40\nupdate: 4 0"},
       {"a range given high first", "values: 1 2 3 4 5 6\nrange: 4 1\nupdate: 2 10"},
       {"the most: 12 values", "values: 1 2 3 4 5 6 7 8 9 10 11 12\nrange: 3 9\nupdate: 11 -5"},
       {"12 values of -99 (refused)",
        "values: -99 -99 -99 -99 -99 -99 -99 -99 -99 -99 -99 -99\nrange: 0 11\nupdate: 0 1"},
       {"an index past the end (refused)", "values: 1 2 3\nrange: 0 2\nupdate: 3 5"}}};
  all[t + "PatriciaTree"] = {
      "insert: words of a to z, up to 10 letters; search: words to look for",
      PatriciaText, RunPatricia,
      {{"the C's own words", "insert: romane romanus romulus rubens ruber rubicon rubicundus\n"
                             "search: romulus rubicon roman rub ruby"},
       {"a word inside another", "insert: team tea\nsearch: te tea"},
       {"a word inserted again", "insert: rope rope ropes"},
       {"words with nothing shared", "insert: cat dog emu fox\nsearch: cow"},
       {"the most: 14 edges", "insert: ab abc abd abe ac acd ace ad ade ae aef aeg b\nsearch: ae af"},
       {"a capital letter (refused)", "insert: Rome"}}};
  all[t + "MerkleTree"] = {
      "blocks: 1 to 10 texts; prove: i; forge: a text; tamper: j \"new text\"",
      MerkleText, RunMerkle,
      {{"the C's own example", "blocks: tx-a tx-b tx-c tx-d tx-e\nprove: 2\nforge: tx-x\ntamper: 3 tx-D"},
       {"one block", "blocks: only\nprove: 0\nforge: other\ntamper: 0 new"},
       {"a power of two: no one alone", "blocks: a b c d e f g h\nprove: 5\nforge: F\ntamper: 0 A"},
       {"forge the real block", "blocks: tx-a tx-b tx-c\nprove: 1\nforge: tx-b\ntamper: 2 tx-c"},
       {"the most: 10 blocks", "blocks: b0 b1 b2 b3 b4 b5 b6 b7 b8 b9\nprove: 9\nforge: b10\ntamper: 4 B4"},
       {"prove block 5 of 3 (refused)", "blocks: a b c\nprove: 5\nforge: x\ntamper: 0 y"}}};
  all[t + "BSPTree"] = {
      "walls: x1 y1 x2 y2 each, level or upright, 0 to 7; views: x y each",
      BspText, RunBsp,
      {{"a wall cut in two", "walls: 0 3 7 3\n       2 5 6 5\n       1 1 5 1\n       4 0 4 6\nviews: 4 7, 2 0"},
       {"nothing is cut", "walls: 0 0 0 7\n       3 0 3 7\n       6 0 6 7\nviews: 7 3"},
       {"walls on one line", "walls: 0 2 3 2\n       5 2 7 2\n       2 4 2 7\nviews: 1 6, 6 0"},
       {"the view on a wall's line", "walls: 0 4 7 4\n       3 0 3 3\nviews: 5 4"},
       {"the most: a tree 7 wide", "walls: 0 3 7 3\n       3 0 3 7\n       0 5 7 5\n       0 1 7 1\n"
                                   "       5 0 5 7\nviews: 6 6, 1 2"},
       {"a slanted wall (refused)", "walls: 0 0 3 3\nviews: 5 5"}}};
  all[t + "Rope"] = {
      "pieces: 1 to 4, quoted if they have spaces; char: i; insert: place \"text\"; erase: place length",
      RopeText, RunRope,
      {{"the C's own example", "pieces: \"Hello, \" \"world\"\nchar: 7\ninsert: 5 \" there\"\nerase: 5 6"},
       {"one piece", "pieces: rope\nchar: 0\ninsert: 4 s\nerase: 0 1"},
       {"insert at the start", "pieces: \"big \" fox\nchar: 4\ninsert: 0 \"the \"\nerase: 3 1"},
       {"erase past the end", "pieces: abc def\nchar: 5\ninsert: 3 xy\nerase: 6 20"},
       {"the most: 18 letters", "pieces: \"the \" \"big \" \"red\"\nchar: 10\ninsert: 8 \"tough \"\n"
                                "erase: 0 0"},
       {"charAt past the end (refused)", "pieces: abc\nchar: 3\ninsert: 0 x\nerase: 0 1"}}};
}

}  // namespace algoviz
