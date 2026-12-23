// Your own trees for the binary tree walks.
#include <algorithm>
#include <set>

#include "custom/form.hpp"
#include "custom/net_text.hpp"
#include "custom/registry.hpp"
#include "recorders/graphs/traversal.hpp"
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

// ---- graphs ----

enum Graphs { kBfs, kDfs, kIterativeDfs, kBipartite, kUndirectedCycle, kDirectedCycle, kKosaraju, kTarjan, kKahn,
              kTopologicalDfs };

struct GraphProgram {
  const char* name;  // as captions say it
  bool directed;
  bool listed;  // an adjacency list, each new edge at the front, so the newest is tried first
  bool start;   // walks from one node, as BFS(graph, start)
  const char* loop;
  Trace (*film)(const Net& net, int start);
};

constexpr GraphProgram kGraphPrograms[] = {
    {"BFS", false, true, true, "a walk would only find the node already seen.",
     [](const Net& net, int start) { return FilmBfs(net, nullptr, start); }},
    {"DFS", false, true, true, "a walk would only find the node already visited.",
     [](const Net& net, int start) { return FilmDfs(net, nullptr, start); }},
    {"the DFS", false, true, true, "a walk would only find the node already visited.",
     [](const Net& net, int start) { return FilmIterativeDfs(net, nullptr, start); }},
    {"", false, false, false, "the node would need both colors, so no graph with a loop is bipartite.",
     [](const Net& net, int) { return FilmBipartite(net); }},
    {"", false, false, false, "a loop is a cycle by itself: the node sees itself, and it is not its own parent.",
     [](const Net& net, int) { return FilmUndirectedCycle(net); }},
    {"", true, false, false, "a loop is a cycle by itself: the node is gray when it sees itself.",
     [](const Net& net, int) { return FilmDirectedCycle(net); }},
    {"", true, false, false, "a loop changes no component, as a node reaches itself anyway.",
     [](const Net& net, int) { return FilmKosaraju(net); }},
    {"", true, false, false, "a loop changes no component, as a node reaches itself anyway.",
     [](const Net& net, int) { return FilmTarjan(net); }},
    {"", true, true, false, "a loop is a cycle: the node always has an arc in, so it never gets queued.",
     [](const Net& net, int) { return FilmTopologicalSort(net); }},
    {"", true, true, false, "a loop is a cycle, and this sort never checks for one.",
     [](const Net& net, int) { return FilmTopologicalSortDfs(net); }},
};

std::string Names(const std::vector<int>& nodes) {  // "4", "4 and 5", "4, 5 and 6"
  std::string out;
  for (std::size_t k = 0; k < nodes.size(); ++k)
    out += (k == 0 ? "" : k + 1 == nodes.size() ? " and " : ", ") + std::to_string(nodes[k]);
  return out;
}

template <Graphs kWhich>
Outcome RunGraph(const std::string& text) {
  const GraphProgram& program = kGraphPrograms[kWhich];
  NetRules rules;
  rules.directed = program.directed;
  rules.loop = program.loop;
  std::vector<Form::Key> keys = NetKeys(rules);
  if (program.start) keys.push_back({"start", "the node the walk starts from"});
  Form f(text, keys);
  std::optional<Net> net = ReadNet(f, rules);
  std::optional<int> start = 0;
  if (program.start && net)
    start = f.Int("start", 0, net->n - 1,
                  "the nodes are 0 to " + std::to_string(net->n - 1) + ", and the walk starts at one of them");
  if (!net || !start) return f.Refused();
  const int line = f.Find("edges")->line;
  const auto next = net->Next();
  if (program.listed) {  // the order neighbours are tried in surprises: say so where it shows
    std::vector<int> order(static_cast<std::size_t>(net->n));
    for (int v = 0; v < net->n; ++v) order[static_cast<std::size_t>(v)] = v;
    if (program.start) std::swap(order[0], order[static_cast<std::size_t>(*start)]);
    for (int v : order) {
      std::vector<int> tried(next[static_cast<std::size_t>(v)].rbegin(), next[static_cast<std::size_t>(v)].rend());
      if (!std::is_sorted(tried.begin(), tried.end())) {
        f.Note(line, "addEdge puts each new one at the front of the list, so " + std::to_string(v) + " tries " +
                         Names(tried) + " in that order: the last given first.");
        break;
      }
    }
  }
  if (program.start) {
    std::vector<bool> seen(static_cast<std::size_t>(net->n), false);
    std::vector<int> queue{*start}, missed;
    seen[static_cast<std::size_t>(*start)] = true;
    for (std::size_t k = 0; k < queue.size(); ++k)
      for (int v : next[static_cast<std::size_t>(queue[k])])
        if (!seen[static_cast<std::size_t>(v)]) seen[static_cast<std::size_t>(v)] = true, queue.push_back(v);
    for (int v = 0; v < net->n; ++v)
      if (!seen[static_cast<std::size_t>(v)]) missed.push_back(v);
    if (!missed.empty())
      f.Note(f.Find("start")->line,
             (missed.size() > 4 ? std::to_string(missed.size()) + " nodes" : Names(missed)) +
                 " can't be reached from " + std::to_string(*start) + ": no path of edges leads there, so " +
                 program.name + " never prints " + (missed.size() == 1 ? "it." : "them."));
  }
  if (kWhich == kKahn || kWhich == kTopologicalDfs) {
    std::vector<int> cycle;
    FilmDirectedCycle(*net, &cycle);
    if (cycle[0])
      f.Note(line, kWhich == kKahn ? "There is a cycle: no node on it ever has 0 arcs in, so the C prints the "
                                     "nodes it took, then \"Graph has a cycle\"."
                                   : "There is a cycle, and topologicalSortUtil never checks: the C prints an order "
                                     "anyway, with some arc pointing backwards.");
  }
  return f.Run(program.film(*net, *start));
}

template <Graphs kWhich, Net (*kMake)(const std::vector<int>&)>
std::string GraphText(const std::vector<int>& input) {
  return NetText(kMake(input)) + (kGraphPrograms[kWhich].start ? "\nstart: 0" : "");
}

Net Bipartite(const std::vector<int>& input) { return MakeMaybeBipartite(input); }
Net Undirected(const std::vector<int>& input) { return MakeMaybeCyclic(input, false); }
Net Directed(const std::vector<int>& input) { return MakeMaybeCyclic(input, true); }
Net Kahn(const std::vector<int>& input) { return MakeDag(input, true); }
Net Acyclic(const std::vector<int>& input) { return MakeDag(input, false); }

const char* kWalkHelp = "nodes: how many; edges: 0-1 2-3, each new one tried first; start: a node; up to 14 nodes";
const char* kEdgesHelp = "nodes: how many; edges: 0-1 2-3; up to 14 nodes";
const char* kArcsHelp = "nodes: how many; edges: 0>1 for an arc from 0 to 1; up to 14 nodes";

std::vector<Example> WalkGraphExamples() {
  return {{"IterativeDFS.c's own graph", "nodes: 5\nedges: 0-1 0-2 1-3 2-4\nstart: 0"},
          {"the same, from 3", "nodes: 5\nedges: 0-1 0-2 1-3 2-4\nstart: 3"},
          {"edges in another order", "nodes: 5\nedges: 2-4 1-3 0-2 0-1\nstart: 0"},
          {"two pieces: some never reached", "nodes: 6\nedges: 0-1 1-2 3-4 4-5\nstart: 0"},
          {"every pair joined", "nodes: 6\nedges: 0-1 0-2 0-3 0-4 0-5 1-2 1-3 1-4 1-5 2-3 2-4 2-5 3-4 3-5 4-5\n"
                                "start: 0"},
          {"the most: 14 nodes", "nodes: 14\nedges: 0-1 1-2 2-3 3-4 4-9 9-8 8-7 7-6 6-5 5-0 5-10 10-11 11-12 "
                                 "12-13 13-9 2-7 7-12\nstart: 7"},
          {"a lone node", "nodes: 1\nedges:\nstart: 0"},
          {"node 5 of 5 (refused)", "nodes: 5\nedges: 0-1 1-5\nstart: 0"},
          {"a loop (refused)", "nodes: 3\nedges: 0-1 1-1 1-2\nstart: 0"},
          {"an arc (refused)", "nodes: 3\nedges: 0>1 1-2\nstart: 0"},
          {"a start that isn't there (refused)", "nodes: 3\nedges: 0-1 1-2\nstart: 3"}};
}

std::vector<Example> BipartiteExamples() {
  return {{"BipartiteCheck.c's square", "nodes: 4\nedges: 0-1 1-2 2-3 3-0"},
          {"BipartiteCheck.c's triangle", "nodes: 3\nedges: 0-1 1-2 2-0"},
          {"an odd cycle of 5", "nodes: 5\nedges: 0-1 1-2 2-3 3-4 4-0"},
          {"a tree is always bipartite", "nodes: 7\nedges: 0-1 0-2 1-3 1-4 2-5 2-6"},
          {"two pieces, the second odd", "nodes: 7\nedges: 0-1 1-2 2-3 3-0 4-5 5-6 6-4"},
          {"no edges at all", "nodes: 4\nedges:"},
          {"a loop (refused)", "nodes: 2\nedges: 0-1 1-1"},
          {"the same edge twice (refused)", "nodes: 3\nedges: 0-1 1-2 1-0"}};
}

std::vector<Example> UndirectedCycleExamples() {
  return {{"the C's forest", "nodes: 6\nedges: 0-1 1-2 2-3 4-5"},
          {"the C's forest and 3-0", "nodes: 6\nedges: 0-1 1-2 2-3 4-5 3-0"},
          {"a cycle far from 0", "nodes: 7\nedges: 0-1 1-2 3-4 4-5 5-6 6-3"},
          {"a star: no cycle", "nodes: 6\nedges: 0-1 0-2 0-3 0-4 0-5"},
          {"a loop (refused)", "nodes: 2\nedges: 0-1 1-1"},
          {"0-1 and 1-0 (refused)", "nodes: 2\nedges: 0-1 1-0"}};
}

std::vector<Example> DirectedCycleExamples() {
  return {{"the C's graph 1: no cycle", "nodes: 5\nedges: 0>1 0>2 1>3 2>3 3>4"},
          {"the C's graph 2: 4>1 closes one", "nodes: 5\nedges: 0>1 0>2 1>3 2>3 3>4 4>1"},
          {"a cycle of two", "nodes: 3\nedges: 0>1 1>0 1>2"},
          {"two ways to 3, still no cycle", "nodes: 4\nedges: 0>1 0>2 1>3 2>3"},
          {"a loop (refused)", "nodes: 2\nedges: 0>1 1>1"},
          {"an edge with no direction (refused)", "nodes: 3\nedges: 0>1 1-2"}};
}

std::vector<Example> ComponentExamples() {
  return {{"the C's graph: 3 components", "nodes: 8\nedges: 0>1 1>2 2>0 2>3 3>4 4>5 5>3 6>5 6>7 7>6"},
          {"a chain: every node alone", "nodes: 5\nedges: 0>1 1>2 2>3 3>4"},
          {"one big cycle", "nodes: 6\nedges: 0>1 1>2 2>3 3>4 4>5 5>0"},
          {"no arcs at all", "nodes: 4\nedges:"},
          {"a loop (refused)", "nodes: 3\nedges: 0>1 1>1"}};
}

std::vector<Example> TopologicalExamples() {
  return {{"the C's own graph", "nodes: 6\nedges: 5>2 5>0 4>0 4>1 2>3 3>1"},
          {"the same with a cycle", "nodes: 6\nedges: 5>2 5>0 4>0 4>1 2>3 3>1 1>2"},
          {"a chain: one order only", "nodes: 5\nedges: 3>1 1>4 4>0 0>2"},
          {"no arcs: any order", "nodes: 4\nedges:"},
          {"a cycle of two", "nodes: 3\nedges: 0>1 1>0 1>2"},
          {"a loop (refused)", "nodes: 3\nedges: 0>1 1>1"}};
}

}  // namespace

void AddTraversals(Customs& all) {
  const std::string t = "Algorithms/Traversal/";
  all[t + "RecursiveBinaryTreeTraversal"] = {kHelp, WalkText, RunWalk<kRecursive>, WalkExamples(kRecursive)};
  all[t + "IterativeBinaryTreeTraversal"] = {kHelp, WalkText, RunWalk<kIterative>, WalkExamples(kIterative)};
  all[t + "MorrisTraversal"] = {kMorrisHelp, WalkText, RunWalk<kMorris>, WalkExamples(kMorris)};
  all[t + "BFS"] = {kWalkHelp, GraphText<kBfs, MakeUndirected>, RunGraph<kBfs>, WalkGraphExamples()};
  all[t + "DFS"] = {kWalkHelp, GraphText<kDfs, MakeUndirected>, RunGraph<kDfs>, WalkGraphExamples()};
  all[t + "IterativeDFS"] = {kWalkHelp, GraphText<kIterativeDfs, MakeUndirected>, RunGraph<kIterativeDfs>,
                             WalkGraphExamples()};
  all[t + "BipartiteCheck"] = {kEdgesHelp, GraphText<kBipartite, Bipartite>, RunGraph<kBipartite>,
                               BipartiteExamples()};
  all[t + "UndirectedCycleDetection"] = {kEdgesHelp, GraphText<kUndirectedCycle, Undirected>,
                                         RunGraph<kUndirectedCycle>, UndirectedCycleExamples()};
  all[t + "DirectedCycleDetection"] = {kArcsHelp, GraphText<kDirectedCycle, Directed>, RunGraph<kDirectedCycle>,
                                       DirectedCycleExamples()};
  all[t + "Kosaraju"] = {kArcsHelp, GraphText<kKosaraju, MakeStronglyConnected>, RunGraph<kKosaraju>,
                         ComponentExamples()};
  all[t + "Tarjan"] = {kArcsHelp, GraphText<kTarjan, MakeStronglyConnected>, RunGraph<kTarjan>, ComponentExamples()};
  all[t + "TopologicalSort"] = {kArcsHelp, GraphText<kKahn, Kahn>, RunGraph<kKahn>, TopologicalExamples()};
  all[t + "TopologicalSortDFS"] = {kArcsHelp, GraphText<kTopologicalDfs, Acyclic>, RunGraph<kTopologicalDfs>,
                                   TopologicalExamples()};
}

}  // namespace algoviz
