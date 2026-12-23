// Your own graphs for the five ways of keeping one.
#include <algorithm>
#include <string>

#include "custom/calls.hpp"
#include "custom/form.hpp"
#include "custom/net_text.hpp"
#include "custom/registry.hpp"
#include "recorders/graphs/disjoint_set.hpp"
#include "recorders/graphs/representations.hpp"

namespace algoviz {
namespace {

std::string S(int v) { return std::to_string(v); }

constexpr int kPictureWidth = 50;
// A matrix of 10 by 10, or 10 lists, no longer fits under the graph; the five keep one limit so
// one graph can be tried in each.
constexpr int kMostNodes = 9;

bool Weighted(Store store) { return store == Store::WeightedList || store == Store::WeightedEdges; }
bool Listed(Store store) { return store == Store::List || store == Store::WeightedList; }
bool EdgeList(Store store) { return store == Store::Edges || store == Store::WeightedEdges; }

const char* Loop(Store store) {
  if (Listed(store)) return "addEdge would put the node in its own list twice, once for each end.";
  if (store == Store::Matrix) return "it would set the one cell on the diagonal, [v][v].";
  return "it would be one more edge in the list, from a node to itself.";
}

template <Store kStore>
Outcome RunStore(const std::string& text) {
  NetRules rules;
  rules.most_nodes = kMostNodes;
  rules.why_most = "a graph needs a node, and 9 rows of matrix or lists are what fit under the graph";
  rules.loop = Loop(kStore);
  rules.weighted = Weighted(kStore);
  rules.lightest = -9;
  rules.heaviest = 99;
  rules.why_weight = "a weight is drawn at most two characters wide";
  std::vector<Form::Key> keys = NetKeys(rules);
  keys.push_back({"ask", "the node whose neighbours are looked up", false});
  Form f(text, keys);
  const std::optional<Net> net = ReadNet(f, rules);
  if (!net) return f.Refused();
  int ask = Busiest(*net);
  if (f.Find("ask")) {
    const auto asked = f.Int("ask", 0, net->n - 1, "the nodes are 0 to " + S(net->n - 1));
    if (!asked) return f.Refused();
    ask = *asked;
  }
  const int line = f.Find("edges")->line, edges = static_cast<int>(net->arcs.size());
  const int most_edges = Weighted(kStore) ? 14 : 15;
  if (EdgeList(kStore) && edges > most_edges) {
    f.Refuse(line, S(edges) + " edges; " + S(most_edges) + " fit: the edge list is a column per edge, 3 cells wide " +
                       "each, and the screen has " + S(kPictureWidth) + ".");
    return f.Refused();
  }
  const auto next = net->Next();
  if (kStore == Store::WeightedList) {  // a row of (node,weight) pairs: the longest list and widest pair
    std::size_t entries = 0;
    int busiest = 0;
    std::string widest;
    for (int v = 0; v < net->n; ++v)
      if (next[static_cast<std::size_t>(v)].size() > entries) {
        entries = next[static_cast<std::size_t>(v)].size();
        busiest = v;
      }
    for (const auto& arc : net->arcs) {
      const std::string pair = "(" + S(std::max(arc.from, arc.to)) + "," + S(arc.weight) + ")";
      if (pair.size() > widest.size()) widest = pair;
    }
    const int cells = 3 + static_cast<int>(entries * (widest.size() + 1));
    if (cells > kPictureWidth) {
      f.Refuse(line, S(busiest) + "'s list holds " + S(static_cast<int>(entries)) + " pairs like " + widest +
                         ": a row " + S(cells) + " cells wide, and the screen has " + S(kPictureWidth) +
                         ". Give it fewer edges, or one-digit weights.");
      return f.Refused();
    }
  }
  const int degree = static_cast<int>(next[static_cast<std::size_t>(ask)].size());
  const std::string asking = "; asking " + S(ask) + " reads ";
  if (Listed(kStore))
    f.Note(line, S(edges) + (edges == 1 ? " edge makes " : " edges make ") + S(2 * edges) +
                     " entries, each in both its ends' lists" + asking +
                     (degree ? "only its " + S(degree) + "." : "nothing: its list is empty."));
  else if (kStore == Store::Matrix)
    f.Note(line, S(net->n) + " nodes keep " + S(net->n * net->n) + " cells for " + S(edges) + " edges" + asking +
                     "its whole row, all " + S(net->n) + ".");
  else
    f.Note(line, S(edges) + " edges keep " + S(edges) + " entries" + asking + "all " + S(edges) + " to find " +
                     (degree ? "its " + S(degree) + "." : "none."));
  return f.Run(FilmStore(*net, kStore, nullptr, ask));
}

template <Store kStore>
std::string StoreText(const std::vector<int>& input) {
  const Net net = MakeStored(input, kStore);
  return NetText(net) + "\nask: " + S(Busiest(net));
}

std::vector<Example> StoreExamples(Store store) {
  const bool w = Weighted(store);
  std::vector<Example> all = {
      {"a small graph", w ? "nodes: 5\nedges: 0-1:4 0-4:8 1-2:3 1-3:9 1-4:2 2-3:7 3-4:5\nask: 1"
                          : "nodes: 5\nedges: 0-1 0-4 1-2 1-3 1-4 2-3 3-4\nask: 1"},
      {"the same, ask a quiet node", w ? "nodes: 5\nedges: 0-1:4 0-4:8 1-2:3 1-3:9 1-4:2 2-3:7 3-4:5\nask: 0"
                                       : "nodes: 5\nedges: 0-1 0-4 1-2 1-3 1-4 2-3 3-4\nask: 0"},
      {"sparse: a node with no edges",
       w ? "nodes: 9\nedges: 0-1:1 1-2:2\nask: 8" : "nodes: 9\nedges: 0-1 1-2\nask: 8"},
      {"every pair joined", w ? "nodes: 5\nedges: 0-1:1 0-2:2 0-3:3 0-4:4 1-2:5 1-3:6 1-4:7 2-3:8 2-4:9 3-4:10"
                              : "nodes: 5\nedges: 0-1 0-2 0-3 0-4 1-2 1-3 1-4 2-3 2-4 3-4"},
      {"the same edge twice (refused)", w ? "nodes: 3\nedges: 0-1:4 1-0:4" : "nodes: 3\nedges: 0-1 1-0"},
      {"a loop (refused)", w ? "nodes: 3\nedges: 0-1:4 1-1:2" : "nodes: 3\nedges: 0-1 1-1"},
      {"10 nodes (refused)", w ? "nodes: 10\nedges: 0-9:1" : "nodes: 10\nedges: 0-9"}};
  if (w) {
    all.push_back({"negative and zero weights", "nodes: 4\nedges: 0-1:-9 1-2:0 2-3:99 3-0:-1"});
    all.push_back({"an edge with no weight (refused)", "nodes: 3\nedges: 0-1:4 1-2"});
    all.push_back({"a weight of 100 (refused)", "nodes: 3\nedges: 0-1:100"});
  }
  if (store == Store::Edges) {
    all.push_back({"the most: 15 edges",
                   "nodes: 6\nedges: 0-1 0-2 0-3 0-4 0-5 1-2 1-3 1-4 1-5 2-3 2-4 2-5 3-4 3-5 4-5"});
    all.push_back({"16 edges (refused)",
                   "nodes: 7\nedges: 0-1 0-2 0-3 0-4 0-5 1-2 1-3 1-4 1-5 2-3 2-4 2-5 3-4 3-5 4-5 5-6"});
  }
  if (store == Store::WeightedEdges) {
    all.push_back({"the most: 14 edges",
                   "nodes: 6\nedges: 0-1:10 0-2:20 0-3:30 0-4:40 0-5:50 1-2:60 1-3:70 1-4:80 1-5:90 2-3:11 2-4:12 "
                   "2-5:13 3-4:14 3-5:15"});
    all.push_back({"15 edges (refused)",
                   "nodes: 6\nedges: 0-1:10 0-2:20 0-3:30 0-4:40 0-5:50 1-2:60 1-3:70 1-4:80 1-5:90 2-3:11 2-4:12 "
                   "2-5:13 3-4:14 3-5:15 4-5:16"});
  }
  if (store == Store::WeightedList) {
    all.push_back({"7 pairs of one-digit weights",
                   "nodes: 8\nedges: 0-1:1 0-2:2 0-3:3 0-4:4 0-5:5 0-6:6 0-7:7\nask: 0"});
    all.push_back({"7 pairs of two-digit weights (refused)",
                   "nodes: 8\nedges: 0-1:11 0-2:12 0-3:13 0-4:14 0-5:15 0-6:16 0-7:17\nask: 0"});
  }
  return all;
}

// ---- union-find ----

// Ten sets side by side fill the screen across; at 11 the labels touch.
constexpr int kMostSets = 10;
const char* kWhySets = "createSet(n) makes sets 0 to n-1, and 10 side by side is what fits across";

const Calls& UnionCalls() {
  static const Calls calls{"DisjointSet.c",
                           {{"unionSets", {{"x", 0, kMostSets - 1, kWhySets, 0}, {"y", 0, kMostSets - 1, kWhySets, 1}}},
                            {"connected", {{"x", 0, kMostSets - 1, kWhySets, 0}, {"y", 0, kMostSets - 1, kWhySets, 1}}},
                            {"find", {{"x", 0, kMostSets - 1, kWhySets, 3}}}},
                           {{"union", "is unionSets here: union is a word C keeps for itself"},
                            {"merge", "is unionSets here"},
                            {"join", "is unionSets here"},
                            {"same", "is connected here"}}};
  return calls;
}

Outcome RunUnions(const std::string& text) {
  Form f(text, {{"sets", "how many: createSet(n) makes sets 0 to n-1"}, {"ops", "the calls, in order"}});
  const auto n = f.Int("sets", 1, kMostSets, "a run needs a set, and 10 side by side is what fits across");
  const auto calls = ReadCalls(f, "ops", UnionCalls());
  if (!n || !calls) return f.Refused();
  Unions unions;
  unions.n = *n;
  bool twice = false;
  for (const Called& c : *calls) {
    const Signature& s = UnionCalls().signatures[c.which];
    for (int v : c.args)
      if (v >= *n) {
        f.Refuse(c.line, "`" + std::string(s.name) + " " + Join(c.args) + "`: there is no " + S(v) + "; with sets: " +
                             S(*n) + " they are 0 to " + S(*n - 1) + ".");
        return f.Refused();
      }
    const auto call = c.which == 0 ? Unions::Call::Union : c.which == 1 ? Unions::Call::Connected : Unions::Call::Find;
    unions.ops.push_back({call, c.args[0], c.args.size() > 1 ? c.args[1] : 0});
    if (call == Unions::Call::Union && c.args[0] == c.args[1] && !twice) {
      twice = true;
      f.Note(c.line, "unionSets " + S(c.args[0]) + " " + S(c.args[0]) + " names one set twice: both finds give the " +
                         "same root, so it returns 0 and changes nothing.");
    }
  }
  return f.Run(FilmDisjointSet(unions));
}

std::string UnionsText(const std::vector<int>& input) {
  const Unions unions = MakeUnions(input);
  std::vector<std::string> calls;
  for (const auto& op : unions.ops)
    calls.push_back(op.call == Unions::Call::Union       ? "unionSets " + S(op.a) + " " + S(op.b)
                    : op.call == Unions::Call::Connected ? "connected " + S(op.a) + " " + S(op.b)
                                                         : "find " + S(op.a));
  return "sets: " + S(unions.n) + "\n" + Script("ops", calls);
}

std::vector<Example> UnionExamples() {
  return {{"DisjointSet.c's own calls", "sets: 8\nops: unionSets 0 1, unionSets 2 3, unionSets 1 3, unionSets 5 6,\n"
                                         "  connected 0 2, connected 0 5, unionSets 0 3"},
          {"a chain, then find squashes it", "sets: 8\nops: unionSets 0 1, unionSets 2 3, unionSets 0 2,\n"
                                              "  unionSets 4 5, unionSets 6 7, unionSets 4 6, unionSets 0 4, find 7"},
          {"rank keeps trees short", "sets: 8\nops: unionSets 0 1, unionSets 0 2, unionSets 0 3, unionSets 0 4,\n"
                                      "  unionSets 0 5, unionSets 0 6, unionSets 0 7"},
          {"all ten into one", "sets: 10\nops: unionSets 0 1, unionSets 2 3, unionSets 4 5, unionSets 6 7,\n"
                                "  unionSets 8 9, unionSets 1 3, unionSets 5 7, unionSets 3 7, unionSets 9 0,\n"
                                "  connected 2 8"},
          {"a set with itself", "sets: 3\nops: unionSets 1 1, find 1"},
          {"find on its own", "sets: 4\nops: find 2, connected 0 3"},
          {"a set that isn't there (refused)", "sets: 4\nops: unionSets 1 4"},
          {"union, a C keyword (refused)", "sets: 4\nops: union 0 1"},
          {"11 sets (refused)", "sets: 11\nops: unionSets 0 10"}};
}

// ---- the five ways to keep a graph ----

const char* kHelp = "nodes: up to 9; edges: 0-1 2-3, in the order addEdge gets them; ask: a node";
const char* kWeightedHelp = "nodes: up to 9; edges: 0-1:4, a weight from -9 to 99; ask: a node";

}  // namespace

void AddGraphs(Customs& all) {
  const std::string g = "data_structures/non-linear/Graphs/";
  all[g + "AdjacencyListGraph"] = {kHelp, StoreText<Store::List>, RunStore<Store::List>, StoreExamples(Store::List)};
  all[g + "AdjacencyMatrixGraph"] = {kHelp, StoreText<Store::Matrix>, RunStore<Store::Matrix>,
                                     StoreExamples(Store::Matrix)};
  all[g + "EdgeListGraph"] = {kHelp, StoreText<Store::Edges>, RunStore<Store::Edges>, StoreExamples(Store::Edges)};
  all[g + "WeightedAdjacencyListGraph"] = {kWeightedHelp, StoreText<Store::WeightedList>,
                                           RunStore<Store::WeightedList>, StoreExamples(Store::WeightedList)};
  all[g + "WeightedGraph"] = {kWeightedHelp, StoreText<Store::WeightedEdges>, RunStore<Store::WeightedEdges>,
                              StoreExamples(Store::WeightedEdges)};
  all["data_structures/non-linear/DisjointSet/DisjointSet"] = {
      "sets: up to 10; ops: unionSets x y, connected x y, find x", UnionsText, RunUnions, UnionExamples()};
}

}  // namespace algoviz
