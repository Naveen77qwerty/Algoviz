#include "recorders/graphs/disjoint_set.hpp"

#include <algorithm>
#include <string>
#include <utility>

#include "recorders/film.hpp"

namespace algoviz {
namespace {

std::string S(int v) { return std::to_string(v); }

}  // namespace

Unions MakeUnions(const std::vector<int>& input) {
  auto rng = Seeded(input);
  Unions unions;
  unions.n = Sized(input, 6, 10);
  const int count = Sized(input, 6, 12);
  for (int k = 0; k < count; ++k) {
    Unions::Op op;
    // mostly unions, a connected() now and then
    op.call = k < 2 || rng() % 4 != 0 ? Unions::Call::Union : Unions::Call::Connected;
    op.a = static_cast<int>(rng() % static_cast<unsigned>(unions.n));
    do op.b = static_cast<int>(rng() % static_cast<unsigned>(unions.n));
    while (op.b == op.a);
    unions.ops.push_back(op);
  }
  return unions;
}

Trace FilmDisjointSet(const Unions& unions, std::vector<int>* out) {
  Film film;
  const int n = unions.n;
  std::vector<int> parent(static_cast<std::size_t>(n)), rank(static_cast<std::size_t>(n), 0);
  for (int v = 0; v < n; ++v) parent[static_cast<std::size_t>(v)] = v;
  int sets = n;
  std::vector<int> results;

  // Union by rank keeps every tree no taller than its root's rank, so the levels are spread over the
  // highest rank this run will reach (worked out first, without pictures), and no lower than 2.
  int levels = 2;
  {
    std::vector<int> up(parent), r(rank);
    const auto root = [&](int v) {
      while (up[static_cast<std::size_t>(v)] != v) v = up[static_cast<std::size_t>(v)];
      return v;
    };
    for (const auto& op : unions.ops) {
      int a = root(op.a), b = root(op.b);
      if (op.call != Unions::Call::Union || a == b) continue;
      if (r[static_cast<std::size_t>(a)] < r[static_cast<std::size_t>(b)]) std::swap(a, b);
      up[static_cast<std::size_t>(b)] = a;
      if (r[static_cast<std::size_t>(a)] == r[static_cast<std::size_t>(b)])
        levels = std::max(levels, ++r[static_cast<std::size_t>(a)]);
    }
  }

  // lit for the next picture
  std::vector<int> path;           // the nodes a find walked through, ending at the root
  std::vector<int> moved;          // nodes whose parent just changed
  bool rank_changed = false;
  int ranked = -1;

  const auto picture = [&](const std::string& caption) {
    const auto at = [&](int v) { return parent[static_cast<std::size_t>(v)]; };
    // each set is a tree drawn root up; leaves get a place each, left to right, parents sit over
    // the middle of their children. A line goes up from each node to its parent; no arrowheads,
    // since up is always the way, and they crowd round a root with many children
    std::vector<std::vector<int>> kids(static_cast<std::size_t>(n));
    for (int v = 0; v < n; ++v)
      if (at(v) != v) kids[static_cast<std::size_t>(at(v))].push_back(v);
    std::vector<double> x(static_cast<std::size_t>(n), 0);
    std::vector<int> depth(static_cast<std::size_t>(n), 0);
    int leaves = 0;
    const auto place = [&](const auto& self, int v, int d) -> void {
      depth[static_cast<std::size_t>(v)] = d;
      const auto& mine = kids[static_cast<std::size_t>(v)];
      if (mine.empty()) {
        x[static_cast<std::size_t>(v)] = leaves++;
        return;
      }
      for (int k : mine) self(self, k, d + 1);
      x[static_cast<std::size_t>(v)] =
          (x[static_cast<std::size_t>(mine.front())] + x[static_cast<std::size_t>(mine.back())]) / 2;
    };
    for (int v = 0; v < n; ++v)
      if (at(v) == v) place(place, v, 0);
    GraphPanel forest;
    for (int v = 0; v < n; ++v) {
      const auto k = static_cast<std::size_t>(v);
      Tone tone = at(v) == v ? Tone::Done : Tone::Plain;
      for (int p : path) tone = p == v ? Tone::Look : tone;
      if (!path.empty() && path.back() == v) tone = Tone::Mark;
      forest.nodes.push_back({S(v), leaves > 1 ? static_cast<int>(x[k] * 100 / (leaves - 1)) : 50,
                              depth[k] * 100 / levels, tone});
      if (at(v) == v) continue;
      Tone edge = Tone::Plain;
      for (int p : path) edge = p == v ? Tone::Look : edge;
      for (int m : moved) edge = m == v ? Tone::Change : edge;
      forest.edges.push_back({v, at(v), "", edge});
    }
    GridPanel arrays;
    arrays.title = S(sets) + (sets == 1 ? " set" : " sets");
    arrays.rows = {"parent", "rank"};
    arrays.cells.resize(2);
    for (int v = 0; v < n; ++v) {
      arrays.columns.push_back(S(v));
      bool changed = false;
      for (int m : moved) changed = changed || m == v;
      arrays.cells[0].push_back({S(at(v)), changed ? Tone::Change : Tone::Plain});
      arrays.cells[1].push_back({S(rank[static_cast<std::size_t>(v)]),
                                 rank_changed && ranked == v ? Tone::Change : Tone::Plain});
    }
    film.Shot({forest, arrays}, caption);
    moved.clear();
    rank_changed = false;
  };

  // find with path compression, shown as the walk up and then, if anything moved, the shortcut
  const auto find = [&](int v) {
    ++film.Count("finds");
    path = {v};
    while (parent[static_cast<std::size_t>(path.back())] != path.back())
      path.push_back(parent[static_cast<std::size_t>(path.back())]);
    const int root = path.back();
    std::string walk;
    for (int p : path) walk += (walk.empty() ? "" : " → ") + S(p);
    picture(path.size() == 1 ? "find(" + S(v) + "): " + S(v) + " is a root." : "find(" + S(v) + "): up " + walk + ".");
    for (int p : path)
      if (p != root && parent[static_cast<std::size_t>(p)] != root) {
        parent[static_cast<std::size_t>(p)] = root;
        moved.push_back(p);
      }
    if (!moved.empty()) {
      std::string who;
      for (int m : moved) who += (who.empty() ? "" : ", ") + S(m);
      picture("Path compression: " + who + " now point" + (moved.size() == 1 ? "s" : "") + " at " + S(root) + ".");
    }
    return root;
  };

  picture("Each of the " + S(n) + " starts as a set of its own.");
  for (const auto& op : unions.ops) {
    if (op.call == Unions::Call::Find) {
      const int root = find(op.a);
      path.clear();
      results.push_back(root);
      picture("find(" + S(op.a) + ") returns " + S(root) + ", the root of its set.");
      continue;
    }
    const bool join = op.call == Unions::Call::Union;
    const std::string call = (join ? "union(" : "connected(") + S(op.a) + ", " + S(op.b) + ")";
    const int ra = find(op.a), rb = find(op.b);
    path.clear();
    if (!join) {
      results.push_back(ra == rb);
      picture(call + ": " + (ra == rb ? "same root, yes." : "roots " + S(ra) + " and " + S(rb) + ", no."));
      continue;
    }
    if (ra == rb) {
      results.push_back(0);
      picture(call + ": same root " + S(ra) + ", nothing to do.");
      continue;
    }
    ++film.Count("unions");
    results.push_back(1);
    int low = ra, high = rb;  // low goes under high
    std::string why;
    if (rank[static_cast<std::size_t>(ra)] < rank[static_cast<std::size_t>(rb)]) {
      why = "lower rank";
    } else if (rank[static_cast<std::size_t>(ra)] > rank[static_cast<std::size_t>(rb)]) {
      std::swap(low, high);
      why = "lower rank";
    } else {
      std::swap(low, high);
      ++rank[static_cast<std::size_t>(high)];
      rank_changed = true;
      ranked = high;
      why = "same rank, " + S(high) + "'s grows";
    }
    parent[static_cast<std::size_t>(low)] = high;
    moved.push_back(low);
    --sets;
    picture(call + ": " + S(low) + " under " + S(high) + " (" + why + ").");
  }
  picture("Done: " + S(sets) + (sets == 1 ? " set" : " sets") + " left.");

  if (out) {
    *out = results;
    out->insert(out->end(), parent.begin(), parent.end());
    out->insert(out->end(), rank.begin(), rank.end());
    out->push_back(sets);
  }
  return film.Take();
}

Trace RecordDisjointSet(std::vector<int> input) { return FilmDisjointSet(MakeUnions(input)); }

}  // namespace algoviz
