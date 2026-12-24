// Your own graphs for the six that weigh their edges: Dijkstra, the three spanning trees,
// Bellman-Ford and Floyd-Warshall.
#include <algorithm>
#include <set>
#include <string>

#include "custom/form.hpp"
#include "custom/net_text.hpp"
#include "custom/registry.hpp"
#include "recorders/dp/dp.hpp"
#include "recorders/greedy/greedy.hpp"

namespace algoviz {
namespace {

std::string S(int v) { return std::to_string(v); }

// Up to 9 nodes, and these many edges, every weight can still be read: past them, labels crowd
// the lines until some touch (measured on every frame of thousands of graphs).
constexpr int kMostNodes = 9;
constexpr int kMostTreeEdges = 18;  // the edge list under the graph takes rows from it
constexpr int kMostArcs = 24;
constexpr int kMostFloydNodes = 6;  // the table of every pair, beside the graph, grows as n²

const char* kWide = "a weight is drawn at most two characters wide";

NetRules Rules(bool directed, const char* loop) {
  NetRules rules;
  rules.directed = directed;
  rules.most_nodes = kMostNodes;
  rules.why_most = "a graph needs a node, and 9 is what fits with every weight readable";
  rules.loop = loop;
  rules.weighted = true;
  rules.lightest = -9;
  rules.heaviest = 99;
  rules.why_weight = kWide;
  return rules;
}

// The nodes no path from `start` reaches.
std::vector<int> Unreached(const Net& net, int start) {
  const auto next = net.Next();
  std::vector<bool> seen(static_cast<std::size_t>(net.n), false);
  std::vector<int> queue{start}, missed;
  seen[static_cast<std::size_t>(start)] = true;
  for (std::size_t k = 0; k < queue.size(); ++k)
    for (int v : next[static_cast<std::size_t>(queue[k])])
      if (!seen[static_cast<std::size_t>(v)]) seen[static_cast<std::size_t>(v)] = true, queue.push_back(v);
  for (int v = 0; v < net.n; ++v)
    if (!seen[static_cast<std::size_t>(v)]) missed.push_back(v);
  return missed;
}

std::string Few(const std::vector<int>& nodes) {  // "3 and 5", or "6 nodes" when that would be long
  return nodes.size() > 4 ? S(static_cast<int>(nodes.size())) + " nodes" : Names(nodes);
}

// The `start` key, 0 when it is not given.
std::optional<int> Start(Form& f, const Net& net) {
  if (!f.Find("start")) return 0;
  return f.Int("start", 0, net.n - 1, "the nodes are 0 to " + S(net.n - 1) + ", and it starts at one of them");
}

// A node on a cycle whose arcs add up to less than nothing, and whether `start` reaches it; -1 if none.
std::pair<int, bool> NegativeCycle(const Net& net, int start) {
  const auto n = static_cast<std::size_t>(net.n);
  std::vector<std::vector<long long>> d(n, std::vector<long long>(n, kInfinity));
  for (std::size_t v = 0; v < n; ++v) d[v][v] = 0;
  for (const auto& arc : net.arcs)
    d[static_cast<std::size_t>(arc.from)][static_cast<std::size_t>(arc.to)] =
        std::min<long long>(d[static_cast<std::size_t>(arc.from)][static_cast<std::size_t>(arc.to)], arc.weight);
  for (std::size_t k = 0; k < n; ++k)
    for (std::size_t i = 0; i < n; ++i)
      for (std::size_t j = 0; j < n; ++j)
        if (d[i][k] < kInfinity && d[k][j] < kInfinity) d[i][j] = std::min(d[i][j], d[i][k] + d[k][j]);
  for (std::size_t v = 0; v < n; ++v)
    if (d[v][v] < 0) return {static_cast<int>(v), d[static_cast<std::size_t>(start)][v] < kInfinity};
  return {-1, false};
}

// ---- Dijkstra ----

Outcome RunDijkstra(const std::string& text) {
  NetRules rules = Rules(false, "dijkstra() would skip it anyway: the node is settled before its list is read.");
  rules.lightest = 0;
  rules.why_light = "Dijkstra settles the nearest node for good, so a negative edge found later comes too late. "
                    "Bellman-Ford takes negative weights";
  std::vector<Form::Key> keys = NetKeys(rules);
  keys.push_back({"start", "the node dijkstra(graph, src) starts from", false});
  Form f(text, keys);
  const std::optional<Net> net = ReadNet(f, rules);
  if (!net) return f.Refused();
  const std::optional<int> start = Start(f, *net);
  if (!start) return f.Refused();
  const std::vector<int> missed = Unreached(*net, *start);
  if (!missed.empty())
    f.Note(f.Find("start") ? f.Find("start")->line : 0,
           Few(missed) + " can't be reached from " + S(*start) + ": the C prints 2147483647, INT_MAX, as " +
               (missed.size() == 1 ? "its" : "their") + " distance.");
  // the first time two nodes not yet settled are equally near, as dijkstra() runs
  std::vector<int> dist(static_cast<std::size_t>(net->n), kInfinity);
  std::vector<bool> done(static_cast<std::size_t>(net->n), false);
  dist[static_cast<std::size_t>(*start)] = 0;
  for (int round = 0; round < net->n - 1; ++round) {
    int least = kInfinity;
    std::vector<int> nearest;
    for (int v = 0; v < net->n; ++v) {
      const int d = dist[static_cast<std::size_t>(v)];
      if (done[static_cast<std::size_t>(v)] || d > least) continue;
      if (d < least) least = d, nearest.clear();
      nearest.push_back(v);
    }
    if (least >= kInfinity) break;
    const int u = nearest.back();
    if (nearest.size() > 1) {
      f.Note(f.Find("edges")->line, Few(nearest) + " are equally near, at " + S(least) + ": minDistance's <= " +
                                        "takes the last of equals, so " + S(u) + " is settled first.");
      break;
    }
    done[static_cast<std::size_t>(u)] = true;
    for (const auto& arc : net->arcs)
      for (const auto& [a, b] : {std::pair{arc.from, arc.to}, std::pair{arc.to, arc.from}})
        if (a == u) dist[static_cast<std::size_t>(b)] = std::min(dist[static_cast<std::size_t>(b)], least + arc.weight);
  }
  return f.Run(FilmDijkstra(*net, nullptr, *start));
}

std::string DijkstraText(const std::vector<int>& input) { return NetText(MakeRoads(input)) + "\nstart: 0"; }

// The graph in the mains of Prim.c, Kruskal.c and Boruvka.c; Dijkstra.c has no main of its own.
#define TREES_GRAPH "nodes: 5\nedges: 0-1:2 0-3:6 1-2:3 1-3:8 1-4:5 2-4:7 3-4:9"

std::vector<Example> DijkstraExamples() {
  return {{"the spanning trees' graph, from 0", TREES_GRAPH "\nstart: 0"},
          {"the same, from 4", TREES_GRAPH "\nstart: 4"},
          {"two equally near: the last is taken", "nodes: 4\nedges: 0-1:5 0-2:5 1-3:1 2-3:1\nstart: 0"},
          {"a long way round is shorter", "nodes: 4\nedges: 0-3:20 0-1:2 1-2:2 2-3:2\nstart: 0"},
          {"weight 0", "nodes: 3\nedges: 0-1:0 1-2:0 0-2:1\nstart: 0"},
          {"in pieces: some never reached", "nodes: 5\nedges: 0-1:4 1-2:3 3-4:1\nstart: 0"},
          {"every pair joined", "nodes: 6\nedges: 0-1:7 0-2:9 0-3:14 0-4:3 0-5:12 1-2:10 1-3:15 1-4:8 1-5:6 2-3:11 "
                                "2-4:2 2-5:4 3-4:6 3-5:9 4-5:5\nstart: 0"},
          {"a negative weight (refused)", "nodes: 3\nedges: 0-1:4 1-2:-2\nstart: 0"},
          {"a start that isn't there (refused)", "nodes: 3\nedges: 0-1:4 1-2:2\nstart: 3"},
          {"10 nodes (refused)", "nodes: 10\nedges: 0-9:1\nstart: 0"}};
}

// ---- the three spanning trees ----

enum class Tree { Prim, Kruskal, Boruvka };

template <Tree kTree>
Outcome RunTree(const std::string& text) {
  const NetRules rules = Rules(false, "no tree would take it, as both its ends are always in one tree.");
  Form f(text, NetKeys(rules));
  const std::optional<Net> net = ReadNet(f, rules);
  if (!net) return f.Refused();
  const int line = f.Find("edges")->line, edges = static_cast<int>(net->arcs.size());
  if (edges > kMostTreeEdges) {
    f.Refuse(line, S(edges) + " edges; " + S(kMostTreeEdges) + " is the most that keeps every weight readable: the " +
                       "list of edges under the graph takes the rows it needs.");
    return f.Refused();
  }
  int pieces = 0;
  std::vector<bool> seen(static_cast<std::size_t>(net->n), false);
  for (int v = 0; v < net->n; ++v) {
    if (seen[static_cast<std::size_t>(v)]) continue;
    ++pieces;
    const std::vector<int> missed = Unreached(*net, v);
    for (int w = 0; w < net->n; ++w)
      if (std::find(missed.begin(), missed.end(), w) == missed.end()) seen[static_cast<std::size_t>(w)] = true;
  }
  if (pieces > 1) {
    const std::string head = "The graph is in " + S(pieces) + " pieces: ";
    if (kTree == Tree::Prim)
      f.Note(line, head + "prim() grows the tree from 0 and stops when no edge leaves it, so " +
                       Few(Unreached(*net, 0)) + " stay out.");
    else if (kTree == Tree::Kruskal)
      f.Note(line, head + "no one tree spans it, so kruskal() ends with a tree for each piece, a forest.");
    else
      f.Note(line, head + "Boruvka.c used to loop for ever here, hunting an edge between them; it now stops " +
                       "when no tree has an edge out.");
  }
  std::set<int> weights;
  bool negative = false;
  for (const auto& arc : net->arcs) weights.insert(arc.weight), negative |= arc.weight < 0;
  if (weights.size() < net->arcs.size())
    f.Note(line, kTree == Tree::Kruskal
                     ? "Some edges weigh the same: qsort may put them in either order, so your C may print another "
                       "tree of the same weight."
                     : std::string("Some edges weigh the same: ") +
                           (kTree == Tree::Prim ? "prim()" : "each tree") +
                           " takes the first it reads, so another tree of the same weight may exist.");
  if (negative)
    f.Note(line, "Negative weights are fine: a tree takes the cheapest edges, and a negative one is cheap.");
  return f.Run(kTree == Tree::Prim ? FilmPrim(*net) : kTree == Tree::Kruskal ? FilmKruskal(*net) : FilmBoruvka(*net));
}

std::string TreeText(const std::vector<int>& input) { return NetText(MakeDistinctWeights(input)); }

std::vector<Example> TreeExamples() {
  return {
      {"the C's own graph", TREES_GRAPH},
      {"a square of equal weights", "nodes: 4\nedges: 0-1:1 1-2:1 2-3:1 3-0:1"},
      {"negative weights", "nodes: 4\nedges: 0-1:-3 1-2:5 2-3:-9 3-0:2 0-2:0"},
      {"in pieces", "nodes: 6\nedges: 0-1:2 1-2:3 3-4:1 4-5:5 3-5:4"},
      {"a lone node", "nodes: 1\nedges:"},
      {"the most: 18 edges", "nodes: 9\nedges: 0-1:4 1-2:8 3-4:7 4-5:9 6-7:14 7-8:10 0-3:11 3-6:2 1-4:6 4-7:1 2-5:3 "
                             "5-8:12 0-4:13 1-5:5 3-7:15 4-8:16 2-4:17 4-6:18"},
      {"19 edges (refused)", "nodes: 9\nedges: 0-1:4 1-2:8 3-4:7 4-5:9 6-7:14 7-8:10 0-3:11 3-6:2 1-4:6 4-7:1 2-5:3 "
                             "5-8:12 0-4:13 1-5:5 3-7:15 4-8:16 2-4:17 4-6:18 0-8:19"},
      {"a loop (refused)", "nodes: 3\nedges: 0-1:4 1-1:2"}};
}

// ---- Bellman-Ford ----

Outcome RunBellmanFord(const std::string& text) {
  const NetRules rules = Rules(true, "relaxing it changes nothing if it weighs 0 or more, and if less, it is a "
                                     "negative cycle on its own.");
  std::vector<Form::Key> keys = NetKeys(rules);
  keys.push_back({"start", "the source bellmanFord(edges, V, E, source) starts from", false});
  Form f(text, keys);
  const std::optional<Net> net = ReadNet(f, rules);
  if (!net) return f.Refused();
  const int line = f.Find("edges")->line, arcs = static_cast<int>(net->arcs.size());
  if (arcs > kMostArcs) {
    f.Refuse(line, S(arcs) + " arcs; " + S(kMostArcs) + " is the most that keeps every weight readable on the screen.");
    return f.Refused();
  }
  const std::optional<int> start = Start(f, *net);
  if (!start) return f.Refused();
  const auto [cycle, reached] = NegativeCycle(*net, *start);
  if (cycle >= 0 && reached)
    f.Note(line, "A cycle through " + S(cycle) + " adds up to less than nothing: bellmanFord() finds it on its " +
                     "extra pass, says so, and prints no distances.");
  if (cycle >= 0 && !reached)
    f.Note(line, "A cycle through " + S(cycle) + " adds up to less than nothing, but it can't be reached from " +
                     S(*start) + ", so bellmanFord() never sees it.");
  const std::vector<int> missed = Unreached(*net, *start);
  if (!missed.empty() && !(cycle >= 0 && reached))
    f.Note(f.Find("start") ? f.Find("start")->line : 0,
           Few(missed) + " can't be reached from " + S(*start) + ": the C prints 2147483647, INT_MAX, as " +
               (missed.size() == 1 ? "its" : "their") + " distance.");
  return f.Run(FilmBellmanFord(*net, nullptr, *start));
}

std::string BellmanText(const std::vector<int>& input) {
  return NetText(MakeShortestPaths(input, 4, 7, true)) + "\nstart: 0";
}

#define BELLMAN_GRAPH "nodes: 5\nedges: 0>1:-1 0>2:4 1>2:3 1>3:2 1>4:2 3>2:5 3>1:1 4>3:-3"

std::vector<Example> BellmanExamples() {
  return {{"BellmanFord.c's own graph", BELLMAN_GRAPH "\nstart: 0"},
          {"the same, from 3", BELLMAN_GRAPH "\nstart: 3"},
          {"a negative cycle", "nodes: 3\nedges: 0>1:2 1>2:-3 2>1:1\nstart: 0"},
          {"a negative cycle out of reach", "nodes: 4\nedges: 0>1:5 2>3:-2 3>2:1\nstart: 0"},
          {"arcs both ways", "nodes: 3\nedges: 0>1:4 1>0:7 1>2:-2\nstart: 0"},
          {"a long way round is shorter", "nodes: 4\nedges: 0>3:5 0>1:2 1>2:-1 2>3:1\nstart: 0"},
          {"an edge with no direction (refused)", "nodes: 3\nedges: 0-1:4\nstart: 0"},
          {"a negative loop (refused)", "nodes: 3\nedges: 0>1:4 1>1:-1\nstart: 0"},
          {"25 arcs (refused)", "nodes: 6\nedges: 0>1:1 0>2:1 0>3:1 0>4:1 0>5:1 1>0:1 1>2:1 1>3:1 1>4:1 1>5:1 2>0:1 "
                                "2>1:1 2>3:1 2>4:1 2>5:1 3>0:1 3>1:1 3>2:1 3>4:1 3>5:1 4>0:1 4>1:1 4>2:1 4>3:1 4>5:1\n"
                                "start: 0"}};
}

// ---- Floyd-Warshall ----

Outcome RunFloydWarshall(const std::string& text) {
  NetRules rules = Rules(true, "it would only set graph[v][v], which starts at 0; a negative one would be a "
                               "negative cycle on its own.");
  rules.most_nodes = kMostFloydNodes;
  rules.why_most = "a graph needs a node, and the table of every pair fits beside 6";
  Form f(text, NetKeys(rules));
  const std::optional<Net> net = ReadNet(f, rules);
  if (!net) return f.Refused();
  if (net->n != 4)
    f.Note(f.Find("nodes")->line, "FloydWarshall.c is fixed at #define V 4: to run these " + S(net->n) +
                                      " nodes there, change it to #define V " + S(net->n) + ".");
  const int cycle = NegativeCycle(*net, 0).first;
  if (cycle >= 0)
    f.Note(f.Find("edges")->line, "A cycle through " + S(cycle) + " adds up to less than nothing: dist[" + S(cycle) +
                                      "][" + S(cycle) + "] ends below 0, and floydWarshall() prints the table " +
                                      "with no warning.");
  return f.Run(FilmFloydWarshall(*net));
}

std::string FloydText(const std::vector<int>& input) { return NetText(MakeShortestPaths(input, 3, 5, false)); }

std::vector<Example> FloydExamples() {
  return {{"FloydWarshall.c's own graph", "nodes: 4\nedges: 0>1:5 0>3:10 1>2:3 2>3:1"},
          {"a negative arc, no negative cycle", "nodes: 4\nedges: 0>1:4 1>2:-2 2>3:3 0>2:5 3>0:1"},
          {"a negative cycle", "nodes: 4\nedges: 0>1:1 1>2:-4 2>0:2 2>3:1"},
          {"in pieces: ∞ stays", "nodes: 4\nedges: 0>1:3 2>3:4"},
          {"6 nodes: change V in the C", "nodes: 6\nedges: 0>1:2 1>2:2 2>3:2 3>4:2 4>5:2 5>0:2 0>3:9"},
          {"7 nodes (refused)", "nodes: 7\nedges: 0>1:1"},
          {"an edge with no direction (refused)", "nodes: 4\nedges: 0-1:4"}};
}

}  // namespace

void AddWeightedGraphs(Customs& all) {
  all["Algorithms/Greedy/Dijkstra"] = {"nodes: up to 9; edges: 0-1:4, weighing 0 to 99; start: a node",
                                       DijkstraText, RunDijkstra, DijkstraExamples()};
  const char* trees = "nodes: up to 9; edges: 0-1:4, up to 18, weighing -9 to 99";
  all["Algorithms/Greedy/Prim"] = {trees, TreeText, RunTree<Tree::Prim>, TreeExamples()};
  all["Algorithms/Greedy/Kruskal"] = {trees, TreeText, RunTree<Tree::Kruskal>, TreeExamples()};
  all["Algorithms/Greedy/Boruvka"] = {trees, TreeText, RunTree<Tree::Boruvka>, TreeExamples()};
  all["Algorithms/DP/BellmanFord"] = {"nodes: up to 9; edges: 0>1:4, up to 24, weighing -9 to 99; start: a node",
                                      BellmanText, RunBellmanFord, BellmanExamples()};
  all["Algorithms/DP/FloydWarshall"] = {"nodes: up to 6; edges: 0>1:4, weighing -9 to 99", FloydText,
                                        RunFloydWarshall, FloydExamples()};
}

}  // namespace algoviz
