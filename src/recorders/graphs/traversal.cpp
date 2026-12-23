#include "recorders/graphs/traversal.hpp"

#include <algorithm>
#include <string>
#include <utility>

#include "recorders/film.hpp"

namespace algoviz {
namespace {

std::string S(int v) { return std::to_string(v); }

std::string Joined(const std::vector<int>& values) {
  std::string out;
  for (int v : values) out += (out.empty() ? "" : " ") + S(v);
  return out;
}

// "Done: <lead> 0 2 1." when it fits on the caption line, else `otherwise`.
std::string Listed(const std::string& lead, const std::vector<int>& order, const std::string& otherwise) {
  const std::string full = "Done: " + lead + " " + Joined(order) + ".";
  return full.size() <= 49 ? full : otherwise;
}

// The last caption of a walk from `start`: the order it printed, or how many nodes it never reached.
std::string Walked(const std::vector<int>& order, int n, int start) {
  const int missed = n - static_cast<int>(order.size());
  if (missed > 0)
    return "Done: " + S(missed) + (missed == 1 ? " node" : " nodes") + " can't be reached from " + S(start) + ".";
  return Listed("the visit order is", order, "Done: the visit order is in the row below.");
}

// Neighbours as an adjacency list holds them when each addEdge puts the new one at the front.
std::vector<std::vector<int>> FrontFirst(const Net& net) {
  auto next = net.Next();
  for (auto& list : next) std::reverse(list.begin(), list.end());
  return next;
}

// Neighbours as a loop over an adjacency matrix finds them: in number order.
std::vector<std::vector<int>> InOrder(const Net& net) {
  auto next = net.Next();
  for (auto& list : next) std::sort(list.begin(), list.end());
  return next;
}

// Rows of values under the graph: the queue, the stack, the order so far.
using Line = std::pair<std::string, std::vector<Cell>>;
GridPanel Lines(const std::vector<Line>& lines) {
  GridPanel grid;
  for (const auto& [name, cells] : lines) {
    grid.rows.push_back(name);
    grid.cells.push_back(cells);
  }
  return grid;
}

Line Values(std::string name, const std::vector<int>& values, Tone tone = Tone::Plain, int lit = -1) {
  std::vector<Cell> cells;
  for (std::size_t k = 0; k < values.size(); ++k)
    cells.push_back({S(values[k]), static_cast<int>(k) == lit ? Tone::Mark : tone});
  return {std::move(name), cells};
}

// A stack's row, top on the right. It can hold a node once per edge into it, so a long one shows
// only its top 13 after a "…": 14 cells two digits wide still fit the screen.
Line Top(std::string name, const std::vector<int>& stack) {
  constexpr std::size_t kShown = 13;
  if (stack.size() <= kShown + 1) return Values(std::move(name), stack, Tone::Look, static_cast<int>(stack.size()) - 1);
  Line line = Values(std::move(name), std::vector<int>(stack.end() - kShown, stack.end()), Tone::Look, kShown - 1);
  line.second.insert(line.second.begin(), Cell{"…", Tone::Dim});
  return line;
}

// A row with a value per node, the nodes numbered above it.
GridPanel PerNode(const std::vector<std::pair<std::string, std::vector<std::string>>>& rows, int lit = -1) {
  GridPanel grid;
  const std::size_t n = rows.empty() ? 0 : rows[0].second.size();
  for (std::size_t v = 0; v < n; ++v) grid.columns.push_back(S(static_cast<int>(v)));
  for (const auto& [name, values] : rows) {
    grid.rows.push_back(name);
    grid.cells.emplace_back();
    for (std::size_t v = 0; v < values.size(); ++v)
      grid.cells.back().push_back({values[v], static_cast<int>(v) == lit ? Tone::Mark : Tone::Plain});
  }
  return grid;
}

// The tones of the graph for one picture: a tone per node and per arc.
struct Paint {
  const Net& net;
  std::vector<Tone> node;
  std::vector<Tone> arc;
  explicit Paint(const Net& n)
      : net(n), node(static_cast<std::size_t>(n.n), Tone::Plain), arc(n.arcs.size(), Tone::Plain) {}
  void Edge(int a, int b, Tone tone) {
    int k = net.Find(a, b);
    if (k < 0 && net.directed) k = net.Find(b, a);
    if (k >= 0) arc[static_cast<std::size_t>(k)] = tone;
  }
  GraphPanel Panel(const std::string& title = "") const { return Draw(net, node, arc, title); }
};

std::string Components(int count) {
  return "Done: " + S(count) + (count == 1 ? " strongly connected component." : " strongly connected components.");
}

// The same graph with every arc turned round, for the second pass of Kosaraju.
Net Reversed(Net net) {
  for (auto& arc : net.arcs) std::swap(arc.from, arc.to);
  return net;
}

}  // namespace

// ---- the graphs ----

Net MakeUndirected(const std::vector<int>& input) {
  auto rng = Seeded(input);
  return MakeNet(rng, Sized(input, 5, 9), {});
}

Net MakeMaybeBipartite(const std::vector<int>& input) {
  auto rng = Seeded(input);
  NetShape shape;
  shape.diagonals = rng() % 2 == 0;
  shape.extra = 60;
  return MakeNet(rng, Sized(input, 5, 9), shape);
}

Net MakeMaybeCyclic(const std::vector<int>& input, bool directed) {
  auto rng = Seeded(input);
  NetShape shape;
  shape.directed = directed;
  const bool cycle = rng() % 2 == 0;
  shape.acyclic = directed && !cycle;    // directed: arcs that all go forward have no cycle
  shape.extra = directed || cycle ? 40 : 0;  // undirected: only the spanning tree has none
  return MakeNet(rng, Sized(input, 5, 9), shape);
}

// Random arcs often leave every node on its own, which has nothing to show; so the graph is drawn
// again until it has at least two components and one of them holds more than one node.
Net MakeStronglyConnected(const std::vector<int>& input) {
  auto rng = Seeded(input);
  NetShape shape;
  shape.directed = true;
  shape.extra = 70;
  const int n = Sized(input, 5, 9);
  for (;;) {
    Net net = MakeNet(rng, n, shape);
    std::vector<std::vector<bool>> reach(static_cast<std::size_t>(n), std::vector<bool>(static_cast<std::size_t>(n)));
    for (int v = 0; v < n; ++v) reach[v][v] = true;
    for (const auto& arc : net.arcs) reach[arc.from][arc.to] = true;
    for (int k = 0; k < n; ++k)
      for (int a = 0; a < n; ++a)
        for (int b = 0; b < n; ++b)
          if (reach[a][k] && reach[k][b]) reach[a][b] = true;
    int components = 0;
    for (int v = 0; v < n; ++v) {
      bool first = true;  // the smallest node of its component
      for (int u = 0; u < v; ++u) first = first && !(reach[u][v] && reach[v][u]);
      components += first;
    }
    if (components >= 2 && components < n) return net;
  }
}

Net MakeDag(const std::vector<int>& input, bool sometimes_cyclic) {
  auto rng = Seeded(input);
  NetShape shape;
  shape.directed = true;
  shape.acyclic = !sometimes_cyclic || rng() % 5 != 0;
  return MakeNet(rng, Sized(input, 5, 9), shape);
}

// ---- breadth first: a queue, so nearer nodes come first ----

Trace FilmBfs(const Net& net, std::vector<int>* out, int start) {
  Film film;
  const auto next = FrontFirst(net);
  std::vector<bool> seen(static_cast<std::size_t>(net.n), false), done(seen);
  std::vector<int> queue, order, parent(static_cast<std::size_t>(net.n), -1);
  std::size_t front = 0;
  const auto shot = [&](int cur, int look, Tone tone, const std::string& caption) {
    Paint paint(net);
    for (int v = 0; v < net.n; ++v) {
      paint.node[v] = done[v] ? Tone::Done : seen[v] ? Tone::Look : Tone::Plain;
      if (parent[v] >= 0) paint.Edge(parent[v], v, Tone::Done);
    }
    if (look >= 0) paint.Edge(cur, look, tone);
    if (cur >= 0) paint.node[cur] = Tone::Mark;
    const std::vector<int> waiting(queue.begin() + static_cast<std::ptrdiff_t>(front), queue.end());
    film.Shot({paint.Panel(), Lines({Values("queue", waiting, Tone::Look), Values("order", order, Tone::Done)})},
              caption);
  };
  seen[start] = true;
  queue.push_back(start);
  shot(-1, -1, Tone::Plain, "Start at " + S(start) + ": mark it seen and queue it.");
  while (front < queue.size()) {
    const int cur = queue[front++];
    order.push_back(cur);
    ++film.Count("visits");
    shot(cur, -1, Tone::Plain, "Take " + S(cur) + " from the front of the queue.");
    for (int v : next[static_cast<std::size_t>(cur)]) {
      ++film.Count("checks");
      if (!seen[v]) {
        seen[v] = true;
        parent[v] = cur;
        queue.push_back(v);
        shot(cur, v, Tone::Done, S(v) + " is new: mark it seen and queue it.");
      } else {
        shot(cur, v, Tone::Look, S(v) + " was seen already.");
      }
    }
    done[cur] = true;
  }
  shot(-1, -1, Tone::Plain, Walked(order, net.n, start));
  if (out) *out = order;
  return film.Take();
}

// ---- depth first: as deep as it can go, then back ----

Trace FilmDfs(const Net& net, std::vector<int>* out, int start) {
  Film film;
  const auto next = FrontFirst(net);
  std::vector<bool> visited(static_cast<std::size_t>(net.n), false), done(visited);
  std::vector<int> stack, order, parent(static_cast<std::size_t>(net.n), -1);
  const auto shot = [&](int cur, int look, Tone tone, const std::string& caption) {
    Paint paint(net);
    for (int v = 0; v < net.n; ++v) {
      paint.node[v] = done[v] ? Tone::Done : visited[v] ? Tone::Look : Tone::Plain;
      if (parent[v] >= 0) paint.Edge(parent[v], v, Tone::Done);
    }
    if (look >= 0) paint.Edge(cur, look, tone);
    if (cur >= 0) paint.node[cur] = Tone::Mark;
    film.Shot({paint.Panel(), Lines({Values("calls", stack, Tone::Look, static_cast<int>(stack.size()) - 1),
                                     Values("order", order, Tone::Done)})},
              caption);
  };
  const auto visit = [&](const auto& self, int u) -> void {
    visited[u] = true;
    order.push_back(u);
    stack.push_back(u);
    ++film.Count("visits");
    shot(u, -1, Tone::Plain, "Visit " + S(u) + ".");
    for (int v : next[static_cast<std::size_t>(u)]) {
      ++film.Count("checks");
      if (!visited[v]) {
        parent[v] = u;
        shot(u, v, Tone::Done, S(v) + " is new: go deeper.");
        self(self, v);
      } else {
        shot(u, v, Tone::Look, S(v) + " is visited already.");
      }
    }
    stack.pop_back();
    done[u] = true;
    shot(u, -1, Tone::Plain, S(u) + " has nothing new: go back.");
  };
  visit(visit, start);
  shot(-1, -1, Tone::Plain, Walked(order, net.n, start));
  if (out) *out = order;
  return film.Take();
}

Trace FilmIterativeDfs(const Net& net, std::vector<int>* out, int start) {
  Film film;
  const auto next = FrontFirst(net);
  std::vector<bool> visited(static_cast<std::size_t>(net.n), false);
  std::vector<int> stack{start}, order;
  const auto shot = [&](int cur, int look, const std::string& caption) {
    Paint paint(net);
    for (int v = 0; v < net.n; ++v) paint.node[v] = visited[v] ? Tone::Done : Tone::Plain;
    for (int v : stack)
      if (!visited[v]) paint.node[v] = Tone::Look;
    if (look >= 0) paint.Edge(cur, look, Tone::Look);
    if (cur >= 0) paint.node[cur] = Tone::Mark;
    film.Shot({paint.Panel(), Lines({Top("stack", stack), Values("order", order, Tone::Done)})}, caption);
  };
  shot(-1, -1, "Push " + S(start) + ". The top of the stack is on the right.");
  while (!stack.empty()) {
    const int v = stack.back();
    stack.pop_back();
    if (visited[v]) {
      shot(v, -1, "Pop " + S(v) + ": visited already, skip it.");
      continue;
    }
    visited[v] = true;
    order.push_back(v);
    ++film.Count("visits");
    shot(v, -1, "Pop " + S(v) + " and visit it.");
    for (int w : next[static_cast<std::size_t>(v)]) {
      if (visited[w]) continue;
      stack.push_back(w);
      ++film.Count("pushes");
      shot(v, w, "Push " + S(w) + ", not visited yet.");
    }
  }
  shot(-1, -1, Walked(order, net.n, start));
  if (out) *out = order;
  return film.Take();
}

// ---- two colours: every edge must join different colours ----

Trace FilmBipartite(const Net& net, std::vector<int>* out) {
  Film film;
  const auto next = InOrder(net);
  std::vector<int> color(static_cast<std::size_t>(net.n), -1), queue;
  const auto shot = [&](int cur, int look, Tone tone, const std::string& caption) {
    Paint paint(net);
    for (int v = 0; v < net.n; ++v) paint.node[v] = color[v] < 0 ? Tone::Plain : color[v] ? Tone::Done : Tone::Look;
    if (look >= 0) paint.Edge(cur, look, tone);
    if (cur >= 0) paint.node[cur] = Tone::Mark;
    std::vector<std::string> colors;
    for (int c : color) colors.push_back(c < 0 ? "" : S(c));
    film.Shot({paint.Panel(), PerNode({{"color", colors}}, cur)}, caption);
  };
  shot(-1, -1, Tone::Plain, "Color 0 is yellow, color 1 is green.");
  for (int s = 0; s < net.n; ++s) {
    if (color[s] != -1) continue;
    color[s] = 0;
    queue = {s};
    shot(s, -1, Tone::Plain, "Give " + S(s) + " color 0 and queue it.");
    for (std::size_t front = 0; front < queue.size(); ++front) {
      const int u = queue[front];
      for (int v : next[static_cast<std::size_t>(u)]) {
        ++film.Count("checks");
        if (color[v] == -1) {
          color[v] = 1 - color[u];
          queue.push_back(v);
          shot(u, v, Tone::Look, S(v) + " gets color " + S(color[v]) + ", the other one.");
        } else if (color[v] == color[u]) {
          shot(u, v, Tone::Change, S(u) + " and " + S(v) + " both have color " + S(color[u]) + ".");
          film.Shot({Paint(net).Panel()}, "Done: not bipartite, an edge joins one color.");
          if (out) *out = {0};
          return film.Take();
        } else {
          shot(u, v, Tone::Look, S(v) + " has the other color already.");
        }
      }
    }
  }
  shot(-1, -1, Tone::Plain, "Done: bipartite, every edge joins 0 and 1.");
  if (out) *out = {1};
  return film.Take();
}

// ---- cycles ----

Trace FilmDirectedCycle(const Net& net, std::vector<int>* out) {
  enum { kWhite, kGray, kBlack };
  Film film;
  const auto next = InOrder(net);
  std::vector<int> color(static_cast<std::size_t>(net.n), kWhite);
  const auto shot = [&](int cur, int look, Tone tone, const std::string& caption) {
    Paint paint(net);
    for (int v = 0; v < net.n; ++v)
      paint.node[v] = color[v] == kGray ? Tone::Look : color[v] == kBlack ? Tone::Done : Tone::Plain;
    if (look >= 0) paint.Edge(cur, look, tone);
    if (cur >= 0) paint.node[cur] = Tone::Mark;
    film.Shot({paint.Panel()}, caption);
  };
  shot(-1, -1, Tone::Plain, "Gray: on the path now. Green: finished.");
  const auto from = [&](const auto& self, int u) -> bool {
    color[u] = kGray;
    shot(u, -1, Tone::Plain, S(u) + " turns gray: it is on the path.");
    for (int v : next[static_cast<std::size_t>(u)]) {
      ++film.Count("checks");
      if (color[v] == kGray) {
        shot(u, v, Tone::Change, S(u) + "→" + S(v) + " goes back into the path: a cycle!");
        return true;
      }
      if (color[v] == kWhite) {
        shot(u, v, Tone::Look, S(u) + "→" + S(v) + ": " + S(v) + " is new, go deeper.");
        if (self(self, v)) return true;
      } else {
        shot(u, v, Tone::Look, S(u) + "→" + S(v) + ": " + S(v) + " is finished, no cycle there.");
      }
    }
    color[u] = kBlack;
    shot(u, -1, Tone::Plain, S(u) + " is finished: no cycle through it.");
    return false;
  };
  for (int i = 0; i < net.n; ++i) {
    if (color[i] == kWhite && from(from, i)) {
      film.Shot({Paint(net).Panel()}, "Done: the graph has a cycle.");
      if (out) *out = {1};
      return film.Take();
    }
  }
  shot(-1, -1, Tone::Plain, "Done: no cycle, every node is finished.");
  if (out) *out = {0};
  return film.Take();
}

Trace FilmUndirectedCycle(const Net& net, std::vector<int>* out) {
  Film film;
  const auto next = InOrder(net);
  std::vector<bool> visited(static_cast<std::size_t>(net.n), false);
  std::vector<int> parent(static_cast<std::size_t>(net.n), -1), queue;
  const auto shot = [&](int cur, int look, Tone tone, const std::string& caption) {
    Paint paint(net);
    for (int v = 0; v < net.n; ++v) {
      paint.node[v] = visited[v] ? Tone::Done : Tone::Plain;
      if (parent[v] >= 0) paint.Edge(parent[v], v, Tone::Done);
    }
    if (look >= 0) paint.Edge(cur, look, tone);
    if (cur >= 0) paint.node[cur] = Tone::Mark;
    std::vector<std::string> from;
    for (int p : parent) from.push_back(p < 0 ? "" : S(p));
    film.Shot({paint.Panel(), PerNode({{"parent", from}}, cur)}, caption);
  };
  // depth first, as dfsCycle does
  shot(-1, -1, Tone::Plain, "DFS: a seen node, not the parent, means a cycle.");
  const auto dfs = [&](const auto& self, int u, int from) -> bool {
    visited[u] = true;
    parent[u] = from;
    shot(u, -1, Tone::Plain, from < 0 ? "Visit " + S(u) + "." : "Visit " + S(u) + ", from " + S(from) + ".");
    for (int v : next[static_cast<std::size_t>(u)]) {
      ++film.Count("checks");
      if (!visited[v]) {
        if (self(self, v, u)) return true;
      } else if (v != from) {
        shot(u, v, Tone::Change, S(v) + " is seen and not " + S(u) + "'s parent: a cycle.");
        return true;
      }
    }
    return false;
  };
  int by_dfs = 0, by_bfs = 0;
  for (int i = 0; i < net.n && !by_dfs; ++i)
    if (!visited[i] && dfs(dfs, i, -1)) by_dfs = 1;
  if (!by_dfs) shot(-1, -1, Tone::Plain, "DFS saw every edge: no cycle.");

  // breadth first, as bfsCycle does
  std::fill(visited.begin(), visited.end(), false);
  std::fill(parent.begin(), parent.end(), -1);
  shot(-1, -1, Tone::Plain, "Now BFS, the same test with a queue.");
  for (int s = 0; s < net.n && !by_bfs; ++s) {
    if (visited[s]) continue;
    visited[s] = true;
    queue = {s};
    for (std::size_t front = 0; front < queue.size() && !by_bfs; ++front) {
      const int u = queue[front];
      shot(u, -1, Tone::Plain, "Take " + S(u) + " from the queue.");
      for (int v : next[static_cast<std::size_t>(u)]) {
        ++film.Count("checks");
        if (!visited[v]) {
          visited[v] = true;
          parent[v] = u;
          queue.push_back(v);
          shot(u, v, Tone::Done, S(v) + " is new: queue it, parent " + S(u) + ".");
        } else if (v != parent[u]) {
          shot(u, v, Tone::Change, S(v) + " is seen and not " + S(u) + "'s parent: a cycle.");
          by_bfs = 1;
          break;
        }
      }
    }
  }
  film.Shot({Paint(net).Panel()}, by_dfs ? "Done: both find a cycle." : "Done: both say there is no cycle.");
  if (out) *out = {by_dfs, by_bfs};
  return film.Take();
}

// ---- strongly connected components ----

Trace FilmKosaraju(const Net& net, std::vector<int>* out) {
  Film film;
  const auto next = InOrder(net);
  const Net back = Reversed(net);
  const auto into = InOrder(back);  // adj[v][u] for each v, in number order
  std::vector<bool> visited(static_cast<std::size_t>(net.n), false);
  std::vector<int> order, scc(static_cast<std::size_t>(net.n), 0);
  int count = 0;
  const auto shot = [&](const Net& drawn, int cur, const std::string& caption) {
    Paint paint(drawn);
    for (int v = 0; v < net.n; ++v) paint.node[v] = scc[v] ? Tone::Done : visited[v] ? Tone::Look : Tone::Plain;
    if (cur >= 0) paint.node[cur] = Tone::Mark;
    std::vector<std::string> sccs;
    for (int c : scc) sccs.push_back(c ? S(c) : "");
    film.Shot({paint.Panel(), Lines({Values("finished", order)}), PerNode({{"scc", sccs}}, cur)}, caption);
  };
  shot(net, -1, "First pass: DFS, noting when each node finishes.");
  const auto fill = [&](const auto& self, int u) -> void {
    visited[u] = true;
    shot(net, u, "Visit " + S(u) + ".");
    for (int v : next[static_cast<std::size_t>(u)]) {
      ++film.Count("checks");
      if (!visited[v]) self(self, v);
    }
    order.push_back(u);
    shot(net, u, S(u) + " is finished: add it to the order.");
  };
  for (int i = 0; i < net.n; ++i)
    if (!visited[i]) fill(fill, i);
  std::fill(visited.begin(), visited.end(), false);
  shot(back, -1, "Pass 2: arcs reversed, last finished first.");
  const auto collect = [&](const auto& self, int u) -> void {
    visited[u] = true;
    scc[u] = count;
    shot(back, u, S(u) + " joins SCC " + S(count) + ".");
    for (int v : into[static_cast<std::size_t>(u)]) {
      ++film.Count("checks");
      if (!visited[v]) self(self, v);
    }
  };
  for (int i = net.n - 1; i >= 0; --i) {
    const int u = order[static_cast<std::size_t>(i)];
    if (visited[u]) continue;
    ++count;
    collect(collect, u);
  }
  shot(net, -1, Components(count));
  if (out) *out = scc;
  return film.Take();
}

Trace FilmTarjan(const Net& net, std::vector<int>* out) {
  Film film;
  const auto next = InOrder(net);
  const std::size_t n = static_cast<std::size_t>(net.n);
  std::vector<int> disc(n, 0), low(n, 0), stack, scc(n, 0);
  std::vector<bool> on_stack(n, false);
  int timer = 0, count = 0;
  const auto shot = [&](int cur, int look, Tone tone, const std::string& caption) {
    Paint paint(net);
    for (int v = 0; v < net.n; ++v) paint.node[v] = scc[v] ? Tone::Done : on_stack[v] ? Tone::Look : Tone::Plain;
    if (look >= 0) paint.Edge(cur, look, tone);
    if (cur >= 0) paint.node[cur] = Tone::Mark;
    std::vector<std::string> d, l, c;
    for (std::size_t v = 0; v < n; ++v) {
      d.push_back(disc[v] ? S(disc[v]) : "");
      l.push_back(disc[v] ? S(low[v]) : "");
      c.push_back(scc[v] ? S(scc[v]) : "");
    }
    film.Shot({paint.Panel(), PerNode({{"disc", d}, {"low", l}, {"scc", c}}, cur), Lines({Values("stack", stack)})},
              caption);
  };
  shot(-1, -1, Tone::Plain, "disc: when first seen. low: oldest it reaches.");
  const auto dfs = [&](const auto& self, int u) -> void {
    disc[u] = low[u] = ++timer;
    stack.push_back(u);
    on_stack[u] = true;
    shot(u, -1, Tone::Plain, "Visit " + S(u) + ": disc = low = " + S(timer) + ", push it.");
    for (int v : next[static_cast<std::size_t>(u)]) {
      ++film.Count("checks");
      if (!disc[v]) {
        self(self, v);
        if (low[v] < low[u]) low[u] = low[v];
        shot(u, v, Tone::Look, "Back at " + S(u) + ": low = " + S(low[u]) + ".");
      } else if (on_stack[v]) {
        if (disc[v] < low[u]) low[u] = disc[v];
        shot(u, v, Tone::Look, S(v) + " is on the stack: low[" + S(u) + "] = " + S(low[u]) + ".");
      }
    }
    if (low[u] == disc[u]) {
      ++count;
      std::vector<int> members;
      int w;
      do {
        w = stack.back();
        stack.pop_back();
        on_stack[w] = false;
        scc[w] = count;
        members.push_back(w);
      } while (w != u);
      const std::string popped = "low = disc at " + S(u) + ": pop SCC " + S(count);
      const std::string named = popped + ": " + Joined(members) + ".";  // or, if too long, how many
      const std::string counted = popped + ", " + S(static_cast<int>(members.size())) + " nodes.";
      shot(u, -1, Tone::Plain, named.size() <= 49 ? named : counted);
    }
  };
  for (int u = 0; u < net.n; ++u)
    if (!disc[u]) dfs(dfs, u);
  shot(-1, -1, Tone::Plain, Components(count));
  if (out) *out = scc;
  return film.Take();
}

// ---- topological order ----

Trace FilmTopologicalSort(const Net& net, std::vector<int>* out) {
  Film film;
  const auto next = FrontFirst(net);
  std::vector<int> in(static_cast<std::size_t>(net.n), 0), queue, order;
  std::size_t front = 0;
  for (const auto& list : next)
    for (int v : list) ++in[v];
  std::vector<bool> placed(static_cast<std::size_t>(net.n), false);
  const auto shot = [&](int cur, int look, const std::string& caption) {
    Paint paint(net);
    for (int v = 0; v < net.n; ++v) paint.node[v] = placed[v] ? Tone::Done : Tone::Plain;
    for (std::size_t k = front; k < queue.size(); ++k) paint.node[queue[k]] = Tone::Look;
    if (look >= 0) paint.Edge(cur, look, Tone::Look);
    if (cur >= 0) paint.node[cur] = Tone::Mark;
    std::vector<std::string> degrees;
    for (int d : in) degrees.push_back(S(d));
    const std::vector<int> waiting(queue.begin() + static_cast<std::ptrdiff_t>(front), queue.end());
    film.Shot({paint.Panel(), PerNode({{"arcs in", degrees}}, look),
               Lines({Values("queue", waiting, Tone::Look), Values("order", order, Tone::Done)})},
              caption);
  };
  shot(-1, -1, "Count the arcs into each node.");
  for (int v = 0; v < net.n; ++v)
    if (in[v] == 0) queue.push_back(v);
  shot(-1, -1, "Queue every node with no arcs in.");
  while (front < queue.size()) {
    const int u = queue[front++];
    order.push_back(u);
    placed[u] = true;
    shot(u, -1, "Take " + S(u) + ": nothing left points to it.");
    for (int v : next[static_cast<std::size_t>(u)]) {
      ++film.Count("checks");
      if (--in[v] == 0) {
        queue.push_back(v);
        shot(u, v, S(u) + "→" + S(v) + ": " + S(v) + " has no arcs in now, queue it.");
      } else {
        shot(u, v, S(u) + "→" + S(v) + ": " + S(v) + " still has " + S(in[v]) + " in.");
      }
    }
  }
  if (static_cast<int>(order.size()) != net.n) {
    shot(-1, -1, "Done: a cycle, so no order exists.");
    if (out) out->clear();
  } else {
    shot(-1, -1, Listed("the order is", order, "Done: the order is in the row below."));
    if (out) *out = order;
  }
  return film.Take();
}

Trace FilmTopologicalSortDfs(const Net& net, std::vector<int>* out) {
  Film film;
  const auto next = FrontFirst(net);
  std::vector<bool> visited(static_cast<std::size_t>(net.n), false), done(visited);
  std::vector<int> stack, calls;
  bool cycle = false;  // topologicalSortUtil never checks: it prints an order all the same
  const auto shot = [&](int cur, int look, const std::string& caption) {
    Paint paint(net);
    for (int v = 0; v < net.n; ++v) paint.node[v] = done[v] ? Tone::Done : visited[v] ? Tone::Look : Tone::Plain;
    if (look >= 0) paint.Edge(cur, look, Tone::Look);
    if (cur >= 0) paint.node[cur] = Tone::Mark;
    film.Shot({paint.Panel(), Lines({Values("calls", calls, Tone::Look), Values("stack", stack, Tone::Done)})},
              caption);
  };
  shot(-1, -1, "A node goes on the stack after all it points to.");
  const auto util = [&](const auto& self, int u) -> void {
    visited[u] = true;
    calls.push_back(u);
    shot(u, -1, "Visit " + S(u) + ".");
    for (int v : next[static_cast<std::size_t>(u)]) {
      ++film.Count("checks");
      if (!visited[v]) {
        self(self, v);
      } else if (!done[v]) {
        cycle = true;
        shot(u, v, S(u) + "→" + S(v) + ": " + S(v) + " is unfinished, so a cycle.");
      }
    }
    calls.pop_back();
    stack.push_back(u);
    done[u] = true;
    shot(u, -1, S(u) + " is finished: push it on the stack.");
  };
  for (int v = 0; v < net.n; ++v)
    if (!visited[v]) util(util, v);
  std::vector<int> order(stack.rbegin(), stack.rend());
  shot(-1, -1, cycle ? "Done: a cycle, so this order breaks an arc."
                     : Listed("the order is", order, "Done: the order is the stack, top first."));
  if (out) *out = order;
  return film.Take();
}

Trace RecordBfs(std::vector<int> input) { return FilmBfs(MakeUndirected(input)); }
Trace RecordDfs(std::vector<int> input) { return FilmDfs(MakeUndirected(input)); }
Trace RecordIterativeDfs(std::vector<int> input) { return FilmIterativeDfs(MakeUndirected(input)); }
Trace RecordBipartite(std::vector<int> input) { return FilmBipartite(MakeMaybeBipartite(input)); }
Trace RecordDirectedCycle(std::vector<int> input) { return FilmDirectedCycle(MakeMaybeCyclic(input, true)); }
Trace RecordUndirectedCycle(std::vector<int> input) { return FilmUndirectedCycle(MakeMaybeCyclic(input, false)); }
Trace RecordKosaraju(std::vector<int> input) { return FilmKosaraju(MakeStronglyConnected(input)); }
Trace RecordTarjan(std::vector<int> input) { return FilmTarjan(MakeStronglyConnected(input)); }
Trace RecordTopologicalSort(std::vector<int> input) { return FilmTopologicalSort(MakeDag(input, true)); }
Trace RecordTopologicalSortDfs(std::vector<int> input) { return FilmTopologicalSortDfs(MakeDag(input, false)); }

}  // namespace algoviz
