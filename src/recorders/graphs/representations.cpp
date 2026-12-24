#include "recorders/graphs/representations.hpp"

#include <string>
#include <utility>

#include "recorders/film.hpp"

namespace algoviz {
namespace {

std::string S(int v) { return std::to_string(v); }

bool Weighted(Store store) { return store == Store::WeightedList || store == Store::WeightedEdges; }
bool Listed(Store store) { return store == Store::List || store == Store::WeightedList; }

}  // namespace

int Busiest(const Net& net) {
  const auto next = net.Next();
  int busy = 0;
  for (int v = 1; v < net.n; ++v)
    if (next[static_cast<std::size_t>(v)].size() > next[static_cast<std::size_t>(busy)].size()) busy = v;
  return busy;
}

Net MakeStored(const std::vector<int>& input, Store store) {
  auto rng = Seeded(input);
  NetShape shape;
  shape.weighted = Weighted(store);
  return MakeNet(rng, Sized(input, 5, 8), shape);
}

Trace FilmStore(const Net& net, Store store, std::vector<int>* printed, int ask) {
  Film film;
  const auto n = static_cast<std::size_t>(net.n);
  const bool weighted = Weighted(store);
  struct Entry {
    int to, weight;
  };
  std::vector<std::vector<Entry>> lists(n);  // front first, as addEdge leaves them
  std::vector<std::vector<int>> matrix(n, std::vector<int>(n, 0));
  std::size_t added = 0;  // arcs stored so far

  // What is lit in the store, at [row][column] for the matrix, [node][place] for the lists and
  // [0][edge] for the edge list: the cells just written, and the cells read so far.
  std::vector<std::pair<int, int>> fresh;
  std::vector<std::pair<std::pair<int, int>, Tone>> read_cells;
  const auto tone_of = [&](int r, int c) {
    for (auto p : fresh)
      if (p == std::pair{r, c}) return Tone::Change;
    for (const auto& [p, tone] : read_cells)
      if (p == std::pair{r, c}) return tone;
    return Tone::Plain;
  };
  const auto entry = [&](const Entry& e) { return weighted ? "(" + S(e.to) + "," + S(e.weight) + ")" : S(e.to); };

  const auto picture = [&](int lit_node, std::size_t lit_arc) {
    std::vector<Tone> nodes(n, Tone::Plain), arcs(net.arcs.size(), Tone::Dim);
    for (std::size_t k = 0; k < added; ++k) arcs[k] = Tone::Plain;
    if (lit_arc < net.arcs.size()) arcs[lit_arc] = Tone::Change;
    if (lit_node >= 0) nodes[static_cast<std::size_t>(lit_node)] = Tone::Mark;
    GridPanel grid;
    if (Listed(store)) {
      for (std::size_t v = 0; v < n; ++v) {
        grid.rows.push_back(S(static_cast<int>(v)) + " →");
        grid.cells.emplace_back();
        for (std::size_t k = 0; k < lists[v].size(); ++k)
          grid.cells.back().push_back({entry(lists[v][k]), tone_of(static_cast<int>(v), static_cast<int>(k))});
      }
    } else if (store == Store::Matrix) {
      for (std::size_t v = 0; v < n; ++v) {
        grid.columns.push_back(S(static_cast<int>(v)));
        grid.rows.push_back(S(static_cast<int>(v)));
        grid.cells.emplace_back();
        for (std::size_t u = 0; u < n; ++u)
          grid.cells.back().push_back({matrix[v][u] ? "1" : "·", tone_of(static_cast<int>(v), static_cast<int>(u))});
      }
    } else {
      grid.rows = {"from", "to"};
      if (weighted) grid.rows.push_back("weight");
      grid.cells.resize(grid.rows.size());
      for (std::size_t k = 0; k < added; ++k) {
        grid.columns.push_back(S(static_cast<int>(k)));
        const auto& arc = net.arcs[k];
        const Tone tone = tone_of(0, static_cast<int>(k));
        grid.cells[0].push_back({S(arc.from), tone});
        grid.cells[1].push_back({S(arc.to), tone});
        if (weighted) grid.cells[2].push_back({S(arc.weight), tone});
      }
    }
    return std::vector<Panel>{Draw(net, nodes, arcs), grid};
  };

  // ---- building it ----
  film.Shot(picture(-1, net.arcs.size()), weighted ? "Each edge has a weight. None stored yet."
                                                   : "The graph, with no edges stored yet.");
  for (const auto& arc : net.arcs) {
    const int a = arc.from, b = arc.to;
    const std::string call = "addEdge(" + S(a) + ", " + S(b) + (weighted ? ", " + S(arc.weight) : "") + "): ";
    fresh.clear();
    std::string caption;
    if (Listed(store)) {
      lists[static_cast<std::size_t>(a)].insert(lists[static_cast<std::size_t>(a)].begin(), {b, arc.weight});
      lists[static_cast<std::size_t>(b)].insert(lists[static_cast<std::size_t>(b)].begin(), {a, arc.weight});
      fresh = {{a, 0}, {b, 0}};
      film.Count("entries") += 2;
      caption = call + "front of both lists.";
    } else if (store == Store::Matrix) {
      matrix[static_cast<std::size_t>(a)][static_cast<std::size_t>(b)] = 1;
      matrix[static_cast<std::size_t>(b)][static_cast<std::size_t>(a)] = 1;
      fresh = {{a, b}, {b, a}};
      film.Count("cells set") += 2;
      caption = call + "set [" + S(a) + "][" + S(b) + "] and [" + S(b) + "][" + S(a) + "].";
    } else {
      fresh = {{0, static_cast<int>(added)}};
      ++film.Count("edges");
      caption = call + "append it as edge " + S(static_cast<int>(added)) + ".";
    }
    ++added;
    film.Shot(picture(-1, added - 1), caption);
  }
  fresh.clear();

  // ---- reading it: who are the neighbours of the busiest node? ----
  const int busy = ask >= 0 ? ask : Busiest(net);
  const std::string who = S(busy);
  std::vector<int> found;
  film.Shot(picture(busy, net.arcs.size()), "Now: which nodes are next to " + who + "?");
  // the cell being read is lit; once read, it stays green if it named a neighbour, dim if not
  const auto read = [&](int r, int c, bool hit, const std::string& caption) {
    ++film.Count("read");
    read_cells.push_back({{r, c}, Tone::Mark});
    film.Shot(picture(busy, net.arcs.size()), caption);
    read_cells.back().second = hit ? Tone::Done : Tone::Dim;
  };
  if (Listed(store)) {
    const auto& list = lists[static_cast<std::size_t>(busy)];
    for (std::size_t k = 0; k < list.size(); ++k) {
      found.push_back(list[k].to);
      read(busy, static_cast<int>(k), true,
           who + "'s list, entry " + S(static_cast<int>(k)) + ": " + S(list[k].to) + ".");
    }
  } else if (store == Store::Matrix) {
    for (int u = 0; u < net.n; ++u) {
      const bool hit = matrix[static_cast<std::size_t>(busy)][static_cast<std::size_t>(u)] != 0;
      if (hit) found.push_back(u);
      read(busy, u, hit, "[" + who + "][" + S(u) + "] is " + (hit ? "1: " + S(u) + " is next to it." : "0."));
    }
  } else {
    for (std::size_t k = 0; k < net.arcs.size(); ++k) {
      const auto& arc = net.arcs[k];
      const int other = arc.from == busy ? arc.to : arc.to == busy ? arc.from : -1;
      if (other >= 0) found.push_back(other);
      read(0, static_cast<int>(k), other >= 0,
           "Edge " + S(static_cast<int>(k)) + " is " + S(arc.from) + "-" + S(arc.to) +
               (other >= 0 ? ": " + S(other) + " is next to it." : ": not " + who + "'s."));
    }
  }
  std::string names;
  for (int v : found) names += (names.empty() ? "" : " ") + S(v);
  const std::string reads = " (" + S(film.Count("read")) + (film.Count("read") == 1 ? " read)." : " reads).");
  film.Shot(picture(busy, net.arcs.size()),
            found.empty() ? "Done: nothing is next to " + who + reads
                          : "Done: next to " + who + ": " + names + reads);

  if (printed) {  // what display() prints
    printed->clear();
    if (Listed(store)) {
      for (std::size_t v = 0; v < n; ++v) {
        printed->push_back(static_cast<int>(v));
        for (const Entry& e : lists[v]) {
          printed->push_back(e.to);
          if (weighted) printed->push_back(e.weight);
        }
      }
    } else if (store == Store::Matrix) {
      for (const auto& row : matrix) printed->insert(printed->end(), row.begin(), row.end());
    } else {
      for (const auto& arc : net.arcs) {
        printed->push_back(arc.from);
        printed->push_back(arc.to);
        if (weighted) printed->push_back(arc.weight);
      }
    }
  }
  return film.Take();
}

Trace RecordAdjacencyList(std::vector<int> input) { return FilmStore(MakeStored(input, Store::List), Store::List); }
Trace RecordAdjacencyMatrix(std::vector<int> input) {
  return FilmStore(MakeStored(input, Store::Matrix), Store::Matrix);
}
Trace RecordEdgeList(std::vector<int> input) { return FilmStore(MakeStored(input, Store::Edges), Store::Edges); }
Trace RecordWeightedAdjacencyList(std::vector<int> input) {
  return FilmStore(MakeStored(input, Store::WeightedList), Store::WeightedList);
}
Trace RecordWeightedEdgeList(std::vector<int> input) {
  return FilmStore(MakeStored(input, Store::WeightedEdges), Store::WeightedEdges);
}

}  // namespace algoviz
