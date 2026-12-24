// Shortest paths: Bellman-Ford relaxes every arc again and again, Floyd-Warshall lets paths go
// through one more node at a time.
#include <algorithm>
#include <climits>
#include <queue>
#include <string>

#include "recorders/dp/dp.hpp"
#include "recorders/dp/table.hpp"
#include "recorders/film.hpp"

namespace algoviz {
using namespace table;
namespace {

std::string S(long long v) { return std::to_string(v); }
std::string Arrow(int a, int b) { return S(a) + "→" + S(b); }

}  // namespace

Net MakeShortestPaths(const std::vector<int>& input, int least, int most, bool negative) {
  auto rng = Seeded(input);
  Net net = MakeNet(rng, Sized(input, least, most), {true, true, 1, 9, 40, false});
  // most arcs point away from node 0, so it reaches most of the graph, but some point back
  std::vector<int> depth(static_cast<std::size_t>(net.n), -1);
  std::queue<int> queue;
  depth[0] = 0;
  queue.push(0);
  while (!queue.empty()) {
    const int u = queue.front();
    queue.pop();
    for (const auto& arc : net.arcs) {
      for (auto [a, b] : {std::pair{arc.from, arc.to}, std::pair{arc.to, arc.from}}) {
        if (a == u && depth[b] < 0) {
          depth[b] = depth[u] + 1;
          queue.push(b);
        }
      }
    }
  }
  for (auto& arc : net.arcs) {
    if (depth[arc.from] > depth[arc.to] && rng() % 4) std::swap(arc.from, arc.to);
    if (negative && rng() % 6 == 0) arc.weight = -1 - static_cast<int>(rng() % 2);
  }
  // now and then, a cycle around the top left square that adds up to less than nothing
  if (negative && net.n > net.columns + 1 && rng() % 5 == 0) {
    const int ring[] = {0, 1, net.columns + 1, net.columns};
    const int weight[] = {2, -3, 1, -2};
    for (int k = 0; k < 4; ++k) {
      const int u = ring[k], v = ring[(k + 1) % 4], at = net.Find(u, v) >= 0 ? net.Find(u, v) : net.Find(v, u);
      if (at >= 0) net.arcs[static_cast<std::size_t>(at)] = {u, v, weight[k]};
      else net.arcs.push_back({u, v, weight[k]});
    }
  }
  return net;
}

Trace FilmBellmanFord(const Net& net, std::vector<int>* dist_out, int start) {
  Film film;
  const int n = net.n, e = static_cast<int>(net.arcs.size());
  std::vector<long long> dist(static_cast<std::size_t>(n), kInfinity);
  dist[static_cast<std::size_t>(start)] = 0;
  const std::string from = "distance from " + S(start);
  const auto shot = [&](int arc, Tone tone, int changed, const std::string& caption) {
    std::vector<Tone> nodes(static_cast<std::size_t>(n)), arcs(static_cast<std::size_t>(e), Tone::Plain);
    for (int v = 0; v < n; ++v) nodes[v] = dist[v] >= kInfinity ? Tone::Dim : Tone::Plain;
    if (arc >= 0) {
      arcs[arc] = tone;
      nodes[net.arcs[arc].from] = Tone::Look;
      nodes[net.arcs[arc].to] = tone == Tone::Change ? Tone::Change : Tone::Look;
    }
    film.Shot({Draw(net, nodes, arcs), Row(from, "dist", dist, [&](int v) {
                 return v == changed ? Tone::Change : Tone::Plain;
               })},
              caption);
  };
  const std::string times = n == 2 ? "once" : n == 3 ? "twice" : S(n - 1) + " times over";
  shot(-1, Tone::Plain, -1, n == 1 ? "dist[0] = 0, and there is no other node."
                                   : "dist[" + S(start) + "] = 0. Relax every arc, " + times + ".");
  for (int pass = 1; pass <= n - 1; ++pass) {
    for (int j = 0; j < e; ++j) {
      ++film.Count("relaxations");
      const auto& [u, v, w] = net.arcs[j];
      const std::string head = "Pass " + S(pass) + ", " + Arrow(u, v) + ": ";
      if (dist[u] >= kInfinity) {
        shot(j, Tone::Look, -1, head + S(u) + " is not reached yet.");
      } else if (dist[u] + w < dist[v]) {
        const std::string before = Num(dist[v]);
        dist[v] = dist[u] + w;
        shot(j, Tone::Change, v, head + S(dist[u]) + " + " + S(w) + " < " + before + ", dist[" + S(v) + "] = " +
                                     S(dist[v]) + ".");
      } else {
        shot(j, Tone::Look, -1, head + S(dist[u]) + " + " + S(w) + " ≥ " + S(dist[v]) + ", no change.");
      }
    }
  }
  for (int j = 0; j < e; ++j) {  // one more pass: anything that still gets shorter is on a negative cycle
    ++film.Count("relaxations");
    const auto& [u, v, w] = net.arcs[j];
    if (dist[u] < kInfinity && dist[u] + w < dist[v]) {
      shot(j, Tone::Change, -1, "Check " + Arrow(u, v) + ": still shorter, a negative cycle.");
      film.Shot({Draw(net, {}, {})}, "Done: there is a negative weight cycle.");
      if (dist_out) dist_out->clear();
      return film.Take();
    }
  }
  shot(-1, Tone::Plain, -1, "One more pass: nothing gets shorter.");
  std::vector<Tone> done(static_cast<std::size_t>(n), Tone::Done);
  for (int v = 0; v < n; ++v)
    if (dist[v] >= kInfinity) done[v] = Tone::Dim;
  const auto lost = static_cast<int>(std::count(dist.begin(), dist.end(), kInfinity));
  film.Shot({Draw(net, done, {}), Row(from, "dist", dist, [&](int v) {
               return dist[static_cast<std::size_t>(v)] >= kInfinity ? Tone::Dim : Tone::Done;
             })},
            lost ? "Done: " + S(lost) + (lost == 1 ? " node" : " nodes") + " can't be reached from " + S(start) + "."
                 : "Done: the shortest distances from " + S(start) + ".");
  if (dist_out) dist_out->assign(dist.begin(), dist.end());
  return film.Take();
}

Trace FilmFloydWarshall(const Net& net, std::vector<int>* dist_out) {
  Film film;
  const int n = net.n;
  std::vector<std::vector<long long>> dist(static_cast<std::size_t>(n),
                                           std::vector<long long>(static_cast<std::size_t>(n), kInfinity));
  for (int i = 0; i < n; ++i) dist[i][i] = 0;
  for (const auto& arc : net.arcs) dist[arc.from][arc.to] = arc.weight;
  const auto shot = [&](int k, int i, int j, Tone tone, const std::string& caption) {
    std::vector<Tone> nodes(static_cast<std::size_t>(n), Tone::Plain);
    if (i >= 0) nodes[i] = nodes[j] = Tone::Look;
    if (k >= 0) nodes[k] = Tone::Mark;
    GridPanel matrix = Table("dist[i][j]", Indices(0, n - 1), Indices(0, n - 1), n, n,
                             [&](int r, int c) { return Num(dist[r][c]); },
                             [&](int r, int c) {
                               if (r == i && c == j) return tone;
                               if (i >= 0 && ((r == i && c == k) || (r == k && c == j))) return Tone::Look;
                               return Tone::Plain;
                             });
    film.Shot({Draw(net, nodes, {}), matrix}, caption);
  };
  shot(-1, -1, -1, Tone::Plain, "dist starts as the arcs, ∞ where there is none.");
  for (int k = 0; k < n; ++k) {
    shot(k, -1, -1, Tone::Plain, "Now paths may go through node " + S(k) + ".");
    for (int i = 0; i < n; ++i) {
      for (int j = 0; j < n; ++j) {
        if (dist[i][k] >= kInfinity || dist[k][j] >= kInfinity) continue;
        const long long through = dist[i][k] + dist[k][j];
        if ((i == k || j == k || i == j) && through >= dist[i][j]) continue;  // only a negative cycle changes these
        ++film.Count("checks");
        const std::string path = S(i) + "→" + S(k) + "→" + S(j) + ": " + S(dist[i][k]) + " + " + S(dist[k][j]) + " = " +
                                 S(through);
        if (through < dist[i][j]) {
          const std::string before = Num(dist[i][j]);
          dist[i][j] = through;
          shot(k, i, j, Tone::Change, path + " < " + before + ", take it.");
        } else {
          shot(k, i, j, Tone::Mark, path + ", keep " + S(dist[i][j]) + ".");
        }
      }
    }
  }
  int below = -1;  // a node whose way back to itself costs less than nothing
  for (int v = 0; v < n && below < 0; ++v)
    if (dist[v][v] < 0) below = v;
  bool none = false;  // a pair with no path at all
  for (const auto& row : dist) none |= std::count(row.begin(), row.end(), kInfinity) > 0;
  film.Shot({Draw(net, std::vector<Tone>(static_cast<std::size_t>(n), Tone::Done), {}),
             Table("dist[i][j]", Indices(0, n - 1), Indices(0, n - 1), n, n,
                   [&](int r, int c) { return Num(dist[r][c]); },
                   [&](int r, int c) { return r == below && c == below ? Tone::Change : Tone::Done; })},
            below >= 0 ? "Done: dist[" + S(below) + "][" + S(below) + "] = " + S(dist[below][below]) +
                             " < 0, so a negative cycle."
            : none     ? std::string("Done: the shortest paths; ∞ where there is none.")
                       : std::string("Done: the shortest path between every pair."));
  if (dist_out) {
    dist_out->clear();
    for (const auto& row : dist)
      for (long long v : row) dist_out->push_back(static_cast<int>(std::min<long long>(v, kInfinity)));
  }
  return film.Take();
}

Trace RecordBellmanFord(std::vector<int> input) { return FilmBellmanFord(MakeShortestPaths(input, 4, 7, true)); }
Trace RecordFloydWarshall(std::vector<int> input) { return FilmFloydWarshall(MakeShortestPaths(input, 3, 5, false)); }

}  // namespace algoviz
