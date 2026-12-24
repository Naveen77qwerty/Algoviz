#include <algorithm>
#include <climits>
#include <numeric>
#include <string>
#include <utility>

#include "recorders/film.hpp"
#include "recorders/greedy/greedy.hpp"

namespace algoviz {
namespace {

std::string S(int v) { return std::to_string(v); }
// v[k] with an int index; decltype(auto) so vector<bool> hands back its proxy
template <class V>
decltype(auto) At(V& v, int k) { return v[static_cast<std::size_t>(k)]; }

std::string Name(const Net::Arc& arc) { return S(arc.from) + "-" + S(arc.to); }
std::string Named(const Net::Arc& arc) { return Name(arc) + " (" + S(arc.weight) + ")"; }

// The edges as a list, the way WeightedGraph.c keeps them: a column each, in `order`, nine to a
// band so the list fits beside the catalogue at 80 columns.
GridPanel EdgeList(const Net& net, const std::vector<int>& order, const std::vector<Tone>& tones) {
  constexpr std::size_t kBand = 9;
  GridPanel grid;
  for (std::size_t k = 0; k < order.size(); ++k) {
    if (k % kBand == 0) {
      grid.rows.insert(grid.rows.end(), {k == 0 ? "edge" : "", k == 0 ? "weight" : ""});
      grid.cells.resize(grid.cells.size() + 2);
    }
    const auto& arc = net.arcs[static_cast<std::size_t>(order[k])];
    const Tone tone = tones[static_cast<std::size_t>(order[k])];
    grid.cells[grid.cells.size() - 2].push_back({Name(arc), tone});
    grid.cells.back().push_back({S(arc.weight), tone});
  }
  return grid;
}

// Union-find as Kruskal.c and Boruvka.c write it: no path compression, union by rank of two roots.
struct Forest {
  std::vector<int> parent, rank;
  explicit Forest(int n) : parent(static_cast<std::size_t>(n)), rank(static_cast<std::size_t>(n), 0) {
    std::iota(parent.begin(), parent.end(), 0);
  }
  int Find(int i) {
    while (At(parent, i) != i) i = At(parent, i);
    return i;
  }
  void Union(int x, int y) {
    if (At(rank, x) < At(rank, y)) {
      At(parent, x) = y;
    } else if (At(rank, x) > At(rank, y)) {
      At(parent, y) = x;
    } else {
      At(parent, y) = x;
      ++At(rank, x);
    }
  }
};

// The last words of Kruskal and Boruvka on a graph in pieces: a forest, not a tree.
std::string Apart(int trees, int total) {
  return "Done: no edge joins the " + S(trees) + " trees; they weigh " + S(total) + ".";
}

}  // namespace

Net MakeDistinctWeights(const std::vector<int>& input) {
  auto rng = Seeded(input);
  NetShape shape;
  shape.weighted = true;
  shape.extra = 60;
  Net net = MakeNet(rng, Sized(input, 5, 9), shape);
  std::vector<int> weights(net.arcs.size());
  std::iota(weights.begin(), weights.end(), 1);
  std::shuffle(weights.begin(), weights.end(), rng);
  for (std::size_t k = 0; k < net.arcs.size(); ++k) net.arcs[k].weight = weights[k];
  return net;
}

Net MakeRoads(const std::vector<int>& input) {
  auto rng = Seeded(input);
  NetShape shape;
  shape.weighted = true;
  return MakeNet(rng, Sized(input, 5, 9), shape);
}

// ---- Dijkstra: settle the nearest node not yet settled, then relax its edges ----

Trace FilmDijkstra(const Net& net, std::vector<int>* printed, int start) {
  Film film;
  const int n = net.n;
  auto lists = net.Next();  // WeightedAdjacencyListGraph.c puts each new neighbour at the front
  for (auto& list : lists) std::reverse(list.begin(), list.end());
  std::vector<int> dist(static_cast<std::size_t>(n), INT_MAX), parent(static_cast<std::size_t>(n), -1);
  std::vector<bool> done(static_cast<std::size_t>(n), false);
  int cur = -1, other = -1, changed = -1;
  bool finished = false;
  Tone look = Tone::Look;
  const auto picture = [&](const std::string& caption) {
    std::vector<Tone> nodes(static_cast<std::size_t>(n), Tone::Plain), arcs(net.arcs.size(), Tone::Dim);
    for (int v = 0; v < n; ++v) {
      if (At(dist, v) != INT_MAX) At(nodes, v) = Tone::Look;
      if (At(done, v) || finished) At(nodes, v) = At(dist, v) == INT_MAX ? Tone::Dim : Tone::Done;
      if (At(parent, v) >= 0) arcs[static_cast<std::size_t>(net.Find(At(parent, v), v))] = Tone::Done;
    }
    if (cur >= 0) At(nodes, cur) = Tone::Mark;
    if (other >= 0) arcs[static_cast<std::size_t>(net.Find(cur, other))] = look;
    GridPanel row;
    row.rows = {"dist"};
    row.cells.emplace_back();
    for (int v = 0; v < n; ++v) {
      row.columns.push_back(S(v));
      const bool settled = At(done, v) || finished;
      row.cells[0].push_back({At(dist, v) == INT_MAX ? "∞" : S(At(dist, v)),
                              v == changed            ? Tone::Change
                              : v == cur              ? Tone::Mark
                              : !settled              ? Tone::Plain
                              : At(dist, v) < INT_MAX ? Tone::Done
                                                      : Tone::Dim});
    }
    film.Shot({Draw(net, nodes, arcs), row}, caption);
  };
  At(dist, start) = 0;
  picture("dist[" + S(start) + "] = 0; every other node is ∞ away.");
  for (int count = 0; count < n - 1; ++count) {
    int u = -1, min = INT_MAX;
    for (int v = 0; v < n; ++v)
      if (!At(done, v) && At(dist, v) <= min) {  // <=: the last of equals, as minDistance does
        min = At(dist, v);
        u = v;
      }
    if (u == -1) break;
    At(done, u) = true;
    cur = u;
    other = changed = -1;
    if (min == INT_MAX) {  // minDistance's <= still picks it; dist[u] != INT_MAX then stops every relax
      picture("Nearest not settled: " + S(u) + ", at ∞: no path reaches it.");
      continue;
    }
    picture("Nearest not settled: " + S(u) + ", at " + S(min) + ". Settle it.");
    for (int v : At(lists, u)) {
      if (At(done, v)) continue;
      const int w = net.Weight(u, v), via = At(dist, u) + w;
      other = v;
      ++film.Count("checks");
      if (via < At(dist, v)) {
        const std::string was = At(dist, v) == INT_MAX ? "∞" : S(At(dist, v));
        At(dist, v) = via;
        At(parent, v) = u;
        changed = v;
        look = Tone::Change;
        ++film.Count("shorter");
        picture(S(At(dist, u)) + " + " + S(w) + " = " + S(via) + " < " + was + ": dist[" + S(v) + "] = " + S(via) +
                ".");
      } else {
        changed = -1;
        look = Tone::Look;
        picture(S(At(dist, u)) + " + " + S(w) + " = " + S(via) + ", not under " + S(At(dist, v)) + ": keep.");
      }
    }
  }
  cur = other = changed = -1;
  finished = true;
  const auto lost = static_cast<int>(std::count(dist.begin(), dist.end(), INT_MAX));
  picture(lost ? "Done: " + S(lost) + (lost == 1 ? " node" : " nodes") + " can't be reached from " + S(start) + "."
               : "Done: the shortest distance from " + S(start) + " to each.");
  if (printed) *printed = dist;
  return film.Take();
}

// ---- Prim: grow one tree by its cheapest edge out ----

Trace FilmPrim(const Net& net, std::vector<int>* printed) {
  Film film;
  const int n = net.n;
  const auto edges = static_cast<int>(net.arcs.size());
  std::vector<bool> inside(static_cast<std::size_t>(n), false), taken(net.arcs.size(), false);
  std::vector<int> crossing, order(net.arcs.size());
  std::iota(order.begin(), order.end(), 0);
  int chosen = -1, total = 0;
  std::vector<int> out;
  const auto picture = [&](const std::string& caption) {
    std::vector<Tone> nodes(static_cast<std::size_t>(n), Tone::Plain), arcs(net.arcs.size(), Tone::Plain);
    for (int v = 0; v < n; ++v)
      if (At(inside, v)) At(nodes, v) = Tone::Done;
    for (int k = 0; k < edges; ++k) {
      if (At(taken, k)) At(arcs, k) = Tone::Done;
      else if (std::find(crossing.begin(), crossing.end(), k) != crossing.end()) At(arcs, k) = Tone::Look;
    }
    std::vector<Tone> cells = arcs;
    if (chosen >= 0) {
      At(arcs, chosen) = Tone::Change;
      At(cells, chosen) = Tone::Mark;
    }
    film.Shot({Draw(net, nodes, arcs), EdgeList(net, order, cells)}, caption);
  };
  inside[0] = true;
  picture("Start the tree at 0.");
  for (int count = 0; count < n - 1; ++count) {
    crossing.clear();
    int best = -1;
    for (int k = 0; k < edges; ++k) {
      const auto& e = net.arcs[static_cast<std::size_t>(k)];
      ++film.Count("edges read");
      if (At(inside, e.from) == At(inside, e.to)) continue;
      crossing.push_back(k);
      if (best < 0 || e.weight < net.arcs[static_cast<std::size_t>(best)].weight) best = k;
    }
    if (best < 0) break;
    chosen = -1;
    picture(S(static_cast<int>(crossing.size())) + " edges cross from the tree to the rest.");
    const auto& e = net.arcs[static_cast<std::size_t>(best)];
    const int from = At(inside, e.from) ? e.from : e.to, to = At(inside, e.from) ? e.to : e.from;
    chosen = best;
    At(taken, best) = true;
    At(inside, to) = true;
    total += e.weight;
    out.insert(out.end(), {from, to, e.weight});
    picture("The cheapest is " + S(from) + "-" + S(to) + " (" + S(e.weight) + "): " + S(to) + " joins the tree.");
  }
  crossing.clear();
  chosen = -1;
  const auto lost = static_cast<int>(std::count(inside.begin(), inside.end(), false));
  picture(lost ? "Done: " + S(lost) + (lost == 1 ? " node can't" : " nodes can't") + " be reached; it weighs " +
                     S(total) + "."
               : "Done: the tree weighs " + S(total) + ".");
  out.push_back(total);
  if (printed) *printed = out;
  return film.Take();
}

// ---- Kruskal: every edge, cheapest first, unless it would close a loop ----

Trace FilmKruskal(const Net& net, std::vector<int>* printed) {
  Film film;
  const int n = net.n;
  std::vector<int> order(net.arcs.size());
  std::iota(order.begin(), order.end(), 0);
  enum class State { Waiting, Taken, Skipped };
  std::vector<State> state(net.arcs.size(), State::Waiting);
  int at = -1;
  const auto picture = [&](const std::string& caption) {
    std::vector<Tone> arcs(net.arcs.size(), Tone::Plain), cells(net.arcs.size(), Tone::Plain);
    for (std::size_t k = 0; k < net.arcs.size(); ++k) {
      arcs[k] = cells[k] = state[k] == State::Taken ? Tone::Done : state[k] == State::Skipped ? Tone::Dim : Tone::Plain;
    }
    if (at >= 0) {
      At(arcs, at) = At(state, at) == State::Taken ? Tone::Change : Tone::Look;
      At(cells, at) = Tone::Mark;
    }
    film.Shot({Draw(net, std::vector<Tone>(static_cast<std::size_t>(n), Tone::Plain), arcs),
               EdgeList(net, order, cells)},
              caption);
  };
  picture("Each node starts as a tree of its own.");
  std::stable_sort(order.begin(), order.end(),
                   [&](int a, int b) {
                     return net.arcs[static_cast<std::size_t>(a)].weight < net.arcs[static_cast<std::size_t>(b)].weight;
                   });
  picture("The edges sorted, cheapest first.");
  Forest forest(n);
  int total = 0, count = 0;
  std::vector<int> out;
  for (std::size_t i = 0; i < order.size() && count < n - 1; ++i) {
    at = order[i];
    const auto& e = net.arcs[static_cast<std::size_t>(at)];
    const int a = forest.Find(e.from), b = forest.Find(e.to);
    ++film.Count("edges read");
    if (a != b) {
      At(state, at) = State::Taken;
      total += e.weight;
      out.insert(out.end(), {e.from, e.to, e.weight});
      forest.Union(a, b);
      ++count;
      picture(Named(e) + " joins two trees: take it.");
    } else {
      At(state, at) = State::Skipped;
      picture(Named(e) + ": already in one tree, skip.");
    }
  }
  at = -1;
  picture(count < n - 1 ? Apart(n - count, total) : "Done: " + S(count) + " edges, weighing " + S(total) + ".");
  out.push_back(total);
  if (printed) *printed = out;
  return film.Take();
}

// ---- Boruvka: every tree takes its cheapest edge out, all at once, round after round ----

Trace FilmBoruvka(const Net& net, std::vector<int>* printed) {
  Film film;
  const int n = net.n;
  const auto edges = static_cast<int>(net.arcs.size());
  std::vector<bool> taken(net.arcs.size(), false);
  std::vector<int> marked, order(net.arcs.size());
  std::iota(order.begin(), order.end(), 0);
  int at = -1;
  const auto picture = [&](const std::string& caption) {
    std::vector<Tone> arcs(net.arcs.size(), Tone::Plain);
    for (int k = 0; k < edges; ++k) {
      if (std::find(marked.begin(), marked.end(), k) != marked.end()) At(arcs, k) = Tone::Look;
      if (At(taken, k)) At(arcs, k) = Tone::Done;
    }
    std::vector<Tone> cells = arcs;
    if (at >= 0) {
      At(arcs, at) = Tone::Change;
      At(cells, at) = Tone::Mark;
    }
    film.Shot({Draw(net, std::vector<Tone>(static_cast<std::size_t>(n), Tone::Plain), arcs),
               EdgeList(net, order, cells)},
              caption);
  };
  Forest forest(n);
  int trees = n, total = 0, round = 0;
  std::vector<int> out;
  picture("Each node starts as a tree of its own.");
  while (trees > 1) {
    ++round;
    std::vector<int> cheapest(static_cast<std::size_t>(n), -1);
    for (int k = 0; k < edges; ++k) {
      const auto& e = net.arcs[static_cast<std::size_t>(k)];
      const int a = forest.Find(e.from), b = forest.Find(e.to);
      ++film.Count("edges read");
      if (a == b) continue;
      for (const int end : {a, b})
        if (At(cheapest, end) == -1 || net.arcs[static_cast<std::size_t>(At(cheapest, end))].weight > e.weight)
          At(cheapest, end) = k;
    }
    marked.clear();
    for (int k : cheapest)
      if (k >= 0 && std::find(marked.begin(), marked.end(), k) == marked.end()) marked.push_back(k);
    at = -1;
    if (marked.empty()) {  // the graph is in pieces: Boruvka.c stops here too
      picture("Round " + S(round) + ": no tree has an edge out, so stop.");
      break;
    }
    picture("Round " + S(round) + ": each tree marks its cheapest edge out.");
    for (int i = 0; i < n; ++i) {
      if (At(cheapest, i) == -1) continue;
      at = At(cheapest, i);
      const auto& e = net.arcs[static_cast<std::size_t>(at)];
      const int a = forest.Find(e.from), b = forest.Find(e.to);
      if (a != b) {
        At(taken, at) = true;
        total += e.weight;
        out.insert(out.end(), {e.from, e.to, e.weight});
        forest.Union(a, b);
        --trees;
        picture("Take " + Named(e) + ": " + S(trees) + (trees == 1 ? " tree" : " trees") + " left.");
      } else {
        picture(Named(e) + " was marked by both its trees.");
      }
    }
    marked.clear();
  }
  at = -1;
  picture(trees > 1 ? Apart(trees, total)
                    : "Done: " + S(round) + (round == 1 ? " round" : " rounds") + ", weighing " + S(total) + ".");
  out.push_back(total);
  if (printed) *printed = out;
  return film.Take();
}

Trace RecordDijkstra(std::vector<int> input) { return FilmDijkstra(MakeRoads(input)); }
Trace RecordPrim(std::vector<int> input) { return FilmPrim(MakeDistinctWeights(input)); }
Trace RecordKruskal(std::vector<int> input) { return FilmKruskal(MakeDistinctWeights(input)); }
Trace RecordBoruvka(std::vector<int> input) { return FilmBoruvka(MakeDistinctWeights(input)); }

}  // namespace algoviz
