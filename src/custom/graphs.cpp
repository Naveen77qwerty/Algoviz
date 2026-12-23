// Your own graphs for the five ways of keeping one.
#include <algorithm>
#include <string>

#include "custom/form.hpp"
#include "custom/net_text.hpp"
#include "custom/registry.hpp"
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
}

}  // namespace algoviz
