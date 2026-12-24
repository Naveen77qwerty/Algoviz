#pragma once
#include <random>
#include <string>
#include <utility>
#include <vector>

#include "core/scene.hpp"

// The graphs the graph programs run on, made up from the input, and how to draw them.
namespace algoviz {

struct Net {
  struct Arc {
    int from;
    int to;
    int weight = 1;
  };
  int n = 0;
  bool directed = false;
  bool weighted = false;
  std::vector<Arc> arcs;
  std::vector<std::pair<int, int>> spots;  // where each node is drawn, 0..100 across and down
  int columns = 1;                         // nodes are laid out row by row, this many to a row

  // Who each node can reach in one step, in the order the arcs were added; both ways if undirected.
  std::vector<std::vector<int>> Next() const;
  // The weight of the arc from a to b (either way if undirected), or 0 if there is none.
  int Weight(int a, int b) const;
  int Find(int a, int b) const;  // the index of that arc, or -1
};

struct NetShape {
  bool directed = false;
  bool weighted = false;
  int lightest = 1;     // weights run from lightest to heaviest
  int heaviest = 9;
  int extra = 40;       // percent of the other near pairs that get an arc too
  bool acyclic = false; // directed: arcs only go forward in some order, so there is no cycle
  bool diagonals = true; // without them a grid has no odd cycle, so it is bipartite
};

// Puts net.n nodes on a grid, row by row in number order, three rows at most: sets spots and columns.
void Place(Net& net);
// Puts the nodes on a ring, 0 at the top and on round clockwise: then no edge passes through a node.
void Ring(Net& net);

// `n` nodes on a grid, three rows at most. Arcs only join near neighbours, so lines seldom cross,
// and they always connect every node.
Net MakeNet(std::mt19937& rng, int n, const NetShape& shape);

// The net drawn with a tone per node and per arc (arc index order).
GraphPanel Draw(const Net& net, const std::vector<Tone>& nodes, const std::vector<Tone>& arcs,
                const std::string& title = "");

// A big number that is not there yet, drawn as ∞.
inline constexpr int kInfinity = 1 << 29;

}  // namespace algoviz
