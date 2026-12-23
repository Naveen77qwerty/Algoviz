// Your own trees for the binary tree walks.
#include <algorithm>
#include <set>

#include "custom/form.hpp"
#include "custom/registry.hpp"
#include "recorders/graphs/tree_walks.hpp"

namespace algoviz {
namespace {

// The tree stands above two or three rows of calls and prints: 15 lines leave it 5 levels.
constexpr int kMostLevels = 5;

std::string WalkText(const std::vector<int>& input) { return "tree: " + Join(LevelOrder(MakeBinaryTree(input))); }

int Levels(const BinaryTree& tree, int node) {
  if (node < 0) return 0;
  const auto k = static_cast<std::size_t>(node);
  return 1 + std::max(Levels(tree, tree.left[k]), Levels(tree, tree.right[k]));
}

enum Walk { kRecursive, kIterative, kMorris };

// Every tree shape of up to 5 levels was drawn with two-digit values: the printed row holds 14, and Morris's
// threads (45↗82) widen a deep tree of 13 past the pane.
constexpr int MostNodes(Walk walk) { return walk == kMorris ? 12 : 14; }

template <Walk kWalk>
Outcome RunWalk(const std::string& text) {
  constexpr int most = MostNodes(kWalk);
  Form f(text, {{"tree", "the nodes level by level, left to right, -1 for an empty spot"}});
  const auto values = f.Ints("tree", -1, 99, "a node holds 0 to 99, drawn two digits wide, and -1 marks an empty spot",
                             1, 1 + 2 * most,
                             std::to_string(most) + " nodes take at most " + std::to_string(1 + 2 * most) +
                                 " values: the root, then two spots under each node");
  if (!values) return f.Refused();
  const int line = f.Find("tree")->line;
  if ((*values)[0] == -1) {
    f.Refuse(line, "-1 first is the empty tree: every walk would print nothing. Start with the root's value.");
    return f.Refused();
  }
  const BinaryTree tree = FromLevelOrder(*values);
  const int levels = Levels(tree, tree.root), nodes = static_cast<int>(tree.value.size());
  if (levels > kMostLevels) {
    f.Refuse(line, "That tree is " + std::to_string(levels) + " levels deep; 5 fit above the rows of calls and "
                   "prints.");
    return f.Refused();
  }
  if (nodes > most) {
    f.Refuse(line, std::to_string(nodes) + " nodes; " + std::to_string(most) +
                       (kWalk == kMorris ? " fit: Morris writes threads like 45↗82 into the nodes, and past 12 "
                                           "they can make a deep tree too wide."
                                         : " fit: every walk prints all of them in one row, 3 cells each."));
    return f.Refused();
  }
  int spots = 0;  // how many values FromLevelOrder read: the root, then two for each node, as far as given
  for (std::size_t k = 0, nodes_seen = 0; k < values->size(); ++k) {
    if (k > 2 * nodes_seen) break;
    nodes_seen += (*values)[k] != -1;
    spots = static_cast<int>(k) + 1;
  }
  if (spots < static_cast<int>(values->size()))
    f.Note(line, "The tree is whole after " + std::to_string(spots) + " values: only a node has spots for children, "
                 "so the last " + std::to_string(values->size() - static_cast<std::size_t>(spots)) +
                 " are never read.");
  std::set<int> seen;
  for (int v : tree.value)
    if (!seen.insert(v).second) {
      f.Note(line, std::to_string(v) + " is in more than one node; the walks print each node, so it comes out more "
                   "than once.");
      break;
    }
  if (kWalk == kRecursive && nodes == levels && nodes > 2)
    f.Note(line, "Every node has at most one child, so the calls nest " + std::to_string(nodes) +
                     " deep: recursion takes as much stack as the tree is tall.");
  if (kWalk == kMorris && nodes > 1 && std::ranges::all_of(tree.left, [](int l) { return l < 0; }))
    f.Note(line, "No node has a left child, so Morris threads nothing: it prints each node and steps right.");
  return f.Run(kWalk == kRecursive   ? FilmRecursiveTraversals(tree)
               : kWalk == kIterative ? FilmIterativeTraversals(tree)
                                     : FilmMorrisTraversal(tree));
}

const char* kHelp = "tree: level by level, left to right, -1 for an empty spot; up to 5 levels and 14 nodes";
const char* kMorrisHelp = "tree: level by level, left to right, -1 for an empty spot; up to 5 levels and 12 nodes";

std::vector<Example> WalkExamples(Walk walk) {
  std::vector<Example> all = {{"the C's own tree", "tree: 1 2 3 4 5 6 7"},
                              {"a gap: 2 has only a right child", "tree: 1 2 3 -1 5 6 7"},
                              {"a chain leaning left", "tree: 1 2 -1 3 -1 4"},
                              {"no left child anywhere", "tree: 1 -1 2 -1 3 -1 4"},
                              {"repeated values", "tree: 5 3 5 3"},
                              {"values left over", "tree: 1 -1 2 -1 -1 8 9"},
                              {"6 levels (refused)", "tree: 1 2 -1 3 -1 4 -1 5 -1 6"}};
  if (walk == kMorris) {
    all.push_back({"the most: 12 nodes", "tree: 8 4 12 2 6 10 14 1 3 5 7 9"});
    all.push_back({"13 nodes (refused)", "tree: 8 4 12 2 6 10 14 1 3 5 7 9 11"});
  } else {
    all.push_back({"the most: 14 nodes", "tree: 8 4 12 2 6 10 14 1 3 5 7 9 11 13"});
    all.push_back({"a full 4-level tree (refused)", "tree: 8 4 12 2 6 10 14 1 3 5 7 9 11 13 15"});
  }
  return all;
}

}  // namespace

void AddTraversals(Customs& all) {
  const std::string t = "Algorithms/Traversal/";
  all[t + "RecursiveBinaryTreeTraversal"] = {kHelp, WalkText, RunWalk<kRecursive>, WalkExamples(kRecursive)};
  all[t + "IterativeBinaryTreeTraversal"] = {kHelp, WalkText, RunWalk<kIterative>, WalkExamples(kIterative)};
  all[t + "MorrisTraversal"] = {kMorrisHelp, WalkText, RunWalk<kMorris>, WalkExamples(kMorris)};
}

}  // namespace algoviz
