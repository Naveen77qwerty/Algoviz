#include "recorders/graphs/net.hpp"

#include <algorithm>
#include <cmath>
#include <numeric>
#include <string>

namespace algoviz {

std::vector<std::vector<int>> Net::Next() const {
  std::vector<std::vector<int>> next(static_cast<std::size_t>(n));
  for (const auto& arc : arcs) {
    next[static_cast<std::size_t>(arc.from)].push_back(arc.to);
    if (!directed) next[static_cast<std::size_t>(arc.to)].push_back(arc.from);
  }
  return next;
}

int Net::Find(int a, int b) const {
  for (std::size_t k = 0; k < arcs.size(); ++k) {
    if ((arcs[k].from == a && arcs[k].to == b) || (!directed && arcs[k].from == b && arcs[k].to == a))
      return static_cast<int>(k);
  }
  return -1;
}

int Net::Weight(int a, int b) const {
  const int k = Find(a, b);
  return k < 0 ? 0 : arcs[static_cast<std::size_t>(k)].weight;
}

void Place(Net& net) {
  const int n = net.n;
  const int rows = n <= 3 ? 1 : n <= 6 ? 2 : 3;
  const int cols = (n + rows - 1) / rows;
  net.columns = cols;
  net.spots.clear();
  for (int k = 0; k < n; ++k) {
    const int r = k / cols, c = k % cols;
    net.spots.emplace_back(cols > 1 ? c * 100 / (cols - 1) : 50, rows > 1 ? r * 100 / (rows - 1) : 50);
  }
}

void Ring(Net& net) {
  constexpr double kPi = 3.14159265358979323846;
  const int n = net.n;
  const double low = 1 - std::cos(2 * kPi * (n / 2) / n);  // the node halfway round sits at the bottom
  net.spots.clear();
  for (int k = 0; k < n; ++k) {
    const double angle = 2 * kPi * k / n;
    net.spots.emplace_back(static_cast<int>(std::lround(50 + 50 * std::sin(angle))),
                           n > 1 ? static_cast<int>(std::lround(100 * (1 - std::cos(angle)) / low)) : 50);
  }
}

Net MakeNet(std::mt19937& rng, int n, const NetShape& shape) {
  Net net;
  net.n = n;
  net.directed = shape.directed;
  net.weighted = shape.weighted;
  Place(net);
  const int rows = n <= 3 ? 1 : n <= 6 ? 2 : 3;
  const int cols = net.columns;
  std::vector<std::pair<int, int>> grid;  // (row, column) of each node
  for (int k = 0; k < n; ++k) grid.emplace_back(k / cols, k % cols);
  const auto at = [&](int r, int c) {
    const int k = r * cols + c;
    return r < rows && c >= 0 && c < cols && k < n ? k : -1;
  };
  // near pairs: right, down, and in some squares one diagonal, so no two lines cross
  std::vector<std::pair<int, int>> near;
  for (int k = 0; k < n; ++k) {
    const auto [r, c] = grid[static_cast<std::size_t>(k)];
    if (at(r, c + 1) >= 0) near.emplace_back(k, at(r, c + 1));
    if (at(r + 1, c) >= 0) near.emplace_back(k, at(r + 1, c));
    if (shape.diagonals && at(r + 1, c + 1) >= 0 && rng() % 2) {
      if (rng() % 2) near.emplace_back(k, at(r + 1, c + 1));
      else near.emplace_back(at(r, c + 1), at(r + 1, c));
    }
  }
  std::shuffle(near.begin(), near.end(), rng);
  // a spanning tree first, so every node is reached, then some of the rest
  std::vector<int> group(static_cast<std::size_t>(n));
  std::iota(group.begin(), group.end(), 0);
  const auto find = [&](int x) {
    while (group[static_cast<std::size_t>(x)] != x) x = group[static_cast<std::size_t>(x)];
    return x;
  };
  std::vector<std::pair<int, int>> chosen, rest;
  for (const auto& [a, b] : near) {
    if (find(a) != find(b)) {
      group[static_cast<std::size_t>(find(a))] = find(b);
      chosen.emplace_back(a, b);
    } else {
      rest.emplace_back(a, b);
    }
  }
  for (const auto& pair : rest)
    if (static_cast<int>(rng() % 100) < shape.extra) chosen.push_back(pair);
  std::sort(chosen.begin(), chosen.end());
  std::vector<int> order(static_cast<std::size_t>(n));  // for acyclic: arcs go forward in this order
  std::iota(order.begin(), order.end(), 0);
  std::shuffle(order.begin(), order.end(), rng);
  std::vector<int> rank(static_cast<std::size_t>(n));
  for (int k = 0; k < n; ++k) rank[static_cast<std::size_t>(order[static_cast<std::size_t>(k)])] = k;
  for (auto [a, b] : chosen) {
    if (shape.directed) {
      const bool flip =
          shape.acyclic ? rank[static_cast<std::size_t>(a)] > rank[static_cast<std::size_t>(b)] : rng() % 2;
      if (flip) std::swap(a, b);
    }
    const int span = shape.heaviest - shape.lightest + 1;
    net.arcs.push_back(
        {a, b, shape.weighted ? shape.lightest + static_cast<int>(rng() % static_cast<unsigned>(span)) : 1});
  }
  return net;
}

GraphPanel Draw(const Net& net, const std::vector<Tone>& nodes, const std::vector<Tone>& arcs,
                const std::string& title) {
  GraphPanel graph;
  graph.title = title;
  graph.directed = net.directed;
  for (int k = 0; k < net.n; ++k) {
    const auto [x, y] = net.spots[static_cast<std::size_t>(k)];
    graph.nodes.push_back({std::to_string(k), x, y, k < static_cast<int>(nodes.size()) ? nodes[k] : Tone::Plain});
  }
  for (std::size_t k = 0; k < net.arcs.size(); ++k) {
    const auto& arc = net.arcs[k];
    graph.edges.push_back({arc.from, arc.to, net.weighted ? std::to_string(arc.weight) : "",
                           k < arcs.size() ? arcs[k] : Tone::Plain});
  }
  return graph;
}

}  // namespace algoviz
