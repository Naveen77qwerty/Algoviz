#include "recorders/backtracking/backtracking.hpp"

#include <algorithm>
#include <cmath>
#include <string>
#include <utility>

#include "recorders/film.hpp"

namespace algoviz {
namespace {

std::string S(int v) { return std::to_string(v); }
template <class V>
decltype(auto) At(V& v, int k) { return v[static_cast<std::size_t>(k)]; }

std::string Joined(const std::vector<int>& values) {
  std::string out;
  for (int v : values) out += (out.empty() ? "" : " ") + S(v);
  return out;
}

std::vector<std::vector<bool>> Matrix(const Net& net) {
  std::vector<std::vector<bool>> adj(static_cast<std::size_t>(net.n),
                                     std::vector<bool>(static_cast<std::size_t>(net.n)));
  for (const auto& arc : net.arcs) adj[static_cast<std::size_t>(arc.from)][static_cast<std::size_t>(arc.to)] =
      adj[static_cast<std::size_t>(arc.to)][static_cast<std::size_t>(arc.from)] = true;
  return adj;
}

}  // namespace

// ---- graph colouring: give each vertex in turn the first colour no neighbour has ----

Coloring MakeColoring(const std::vector<int>& input) {
  auto rng = Seeded(input);
  NetShape shape;
  shape.extra = static_cast<int>(rng() % 101);
  Coloring problem;
  problem.net = MakeNet(rng, 4, shape);
  problem.colors = rng() % 3 == 0 ? 2 : 3;
  return problem;
}

Trace FilmGraphColoring(const Coloring& problem, std::vector<int>* colors_out) {
  static constexpr const char* kShort[] = {"", "R", "G", "B", "Y", "P", "O"};
  static constexpr const char* kLong[] = {"", "red", "green", "blue", "yellow", "purple", "orange"};
  Film film;
  const Net& net = problem.net;
  const int V = net.n;
  const int m = problem.colors;
  const auto adj = Matrix(net);
  std::vector<int> color(V, 0);
  int cur = -1, clash = -1;
  const auto picture = [&](const std::string& caption) {
    std::vector<Tone> nodes(V, Tone::Plain), arcs(net.arcs.size(), Tone::Plain);
    for (int v = 0; v < V; ++v)
      if (At(color, v)) At(nodes, v) = Tone::Done;
    if (cur >= 0) At(nodes, cur) = Tone::Mark;
    if (clash >= 0) {
      At(nodes, clash) = Tone::Change;
      arcs[static_cast<std::size_t>(net.Find(cur, clash))] = Tone::Change;  // undirected: either way round
    }
    GraphPanel graph = Draw(net, nodes, arcs);
    for (int v = 0; v < V; ++v)
      if (At(color, v)) graph.nodes[static_cast<std::size_t>(v)].label += std::string(":") + kShort[At(color, v)];
    film.Shot({graph}, caption);
  };
  picture((V == 1 ? "1 vertex, " : S(V) + " vertices, ") + S(m) + (m == 1 ? " colour" : " colours") +
          "; no edge joins two alike.");
  const auto solve = [&](const auto& self, int v) -> bool {
    if (v == V) return true;
    for (int c = 1; c <= m; ++c) {
      cur = v;
      clash = -1;
      for (int i = 0; i < V && clash < 0; ++i)  // isSafe stops at the first neighbour with c
        if (adj[static_cast<std::size_t>(v)][static_cast<std::size_t>(i)] && At(color, i) == c) clash = i;
      ++film.Count("tries");
      if (clash >= 0) {
        picture("Vertex " + S(v) + ": " + kLong[c] + " clashes with " + S(clash) + ".");
        continue;
      }
      At(color, v) = c;
      picture("Vertex " + S(v) + ": " + kLong[c] + " fits.");
      if (self(self, v + 1)) return true;
      At(color, v) = 0;
    }
    cur = v;
    clash = -1;
    ++film.Count("back");
    picture("No colour left for " + S(v) + (v ? ": undo " + S(v - 1) + "." : "."));
    return false;
  };
  const bool found = solve(solve, 0);
  cur = clash = -1;
  picture(found ? "Done: every vertex coloured."
                : "Done: " + S(m) + (m == 1 ? " colour is" : " colours are") + " not enough.");
  if (colors_out) *colors_out = found ? color : std::vector<int>{};
  return film.Take();
}

// ---- Hamiltonian cycle: extend a path from 0 through unvisited neighbours, back up at dead ends ----

// On a grid five nodes leave one corner with a single neighbour, so no cycle could ever pass
// through it; here they sit on a pentagon and any two may be joined, so some graphs have a cycle.
Net MakeHamiltonian(const std::vector<int>& input) {
  auto rng = Seeded(input);
  constexpr int V = 5;
  Net net;
  net.n = V;
  Ring(net);
  for (;;) {  // until every node can be reached
    net.arcs.clear();
    for (int a = 0; a < V; ++a)
      for (int b = a + 1; b < V; ++b)
        if (rng() % 100 < 55) net.arcs.push_back({a, b});
    std::vector<int> seen{0};
    for (std::size_t k = 0; k < seen.size(); ++k)
      for (const auto& arc : net.arcs) {
        const int other = arc.from == seen[k] ? arc.to : arc.to == seen[k] ? arc.from : -1;
        if (other >= 0 && std::find(seen.begin(), seen.end(), other) == seen.end()) seen.push_back(other);
      }
    if (static_cast<int>(seen.size()) == V) return net;
  }
}

Trace FilmHamiltonianCycle(const Net& net, std::vector<int>* cycle_out) {
  const int V = net.n;
  Film film;
  const auto adj = Matrix(net);
  std::vector<int> path{0};
  bool closed = false;
  const auto edge = [&](int a, int b) { return static_cast<std::size_t>(net.Find(a, b)); };
  const auto picture = [&](const std::string& caption) {
    std::vector<Tone> nodes(V, Tone::Plain), arcs(net.arcs.size(), Tone::Plain);
    for (int v : path) At(nodes, v) = Tone::Done;
    At(nodes, path.back()) = Tone::Mark;
    for (std::size_t k = 1; k < path.size(); ++k) arcs[edge(path[k - 1], path[k])] = Tone::Done;
    if (path.size() > 1) arcs[edge(path[path.size() - 2], path.back())] = Tone::Change;
    if (closed) arcs[edge(path.back(), 0)] = Tone::Change;
    GridPanel row;
    row.rows = {"path"};
    row.cells.emplace_back();
    for (int v : path) row.cells[0].push_back({S(v), Tone::Done});
    film.Shot({Draw(net, nodes, arcs), row}, caption);
  };
  picture("Start at 0; visit every vertex once, then return.");
  const auto solve = [&](const auto& self, int pos) -> bool {
    const int last = path.back();
    if (pos == V) {  // a cycle takes 3 vertices: with 2 the way back is the edge just taken
      closed = V >= 3 && adj[static_cast<std::size_t>(last)][0];
      picture(V == 1   ? std::string("One vertex alone has no way round.")
              : V == 2 ? std::string("0 1 0 crosses one edge twice: no cycle.")
              : closed ? S(last) + " has an edge back to 0: a cycle."
                       : S(last) + " has no edge back to 0: back up.");
      return closed;
    }
    for (int v = 1; v < V; ++v) {
      if (!adj[static_cast<std::size_t>(last)][static_cast<std::size_t>(v)]) continue;
      if (std::find(path.begin(), path.end(), v) != path.end()) continue;
      path.push_back(v);
      ++film.Count("steps");
      picture("From " + S(last) + " to " + S(v) + ", not yet visited.");
      if (self(self, pos + 1)) return true;
      path.pop_back();
    }
    ++film.Count("back");
    picture("No way on from " + S(last) + (pos > 1 ? ": back up." : "."));
    return false;
  };
  const bool found = solve(solve, 1);
  std::vector<int> cycle;
  if (found) {
    cycle = path;
    cycle.push_back(0);
  }
  picture(found ? "Done: " + Joined(cycle) + "." : "Done: no Hamiltonian cycle.");
  if (cycle_out) *cycle_out = cycle;
  return film.Take();
}

// The two searches above again, with a step for each picture after the first.

int ColoringSteps(const Coloring& problem, int most) {
  const int V = problem.net.n;
  const auto adj = Matrix(problem.net);
  std::vector<int> color(static_cast<std::size_t>(V), 0);
  int steps = 1;  // the last picture
  const auto solve = [&](const auto& self, int v) -> bool {
    if (v == V) return true;
    for (int c = 1; c <= problem.colors && steps <= most; ++c) {
      ++steps;
      bool clash = false;
      for (int i = 0; i < V && !clash; ++i) clash = adj[static_cast<std::size_t>(v)][static_cast<std::size_t>(i)] &&
                                                     At(color, i) == c;
      if (clash) continue;
      At(color, v) = c;
      if (self(self, v + 1)) return true;
      At(color, v) = 0;
    }
    ++steps;
    return false;
  };
  solve(solve, 0);
  return steps;
}

int HamiltonianSteps(const Net& net, int most) {
  const auto adj = Matrix(net);
  std::vector<int> path{0};
  int steps = 1;
  const auto solve = [&](const auto& self) -> bool {
    const auto last = static_cast<std::size_t>(path.back());
    if (static_cast<int>(path.size()) == net.n) {
      ++steps;
      return net.n >= 3 && adj[last][0];
    }
    for (int v = 1; v < net.n && steps <= most; ++v) {
      if (!adj[last][static_cast<std::size_t>(v)] || std::find(path.begin(), path.end(), v) != path.end()) continue;
      path.push_back(v);
      ++steps;
      if (self(self)) return true;
      path.pop_back();
    }
    ++steps;
    return false;
  };
  solve(solve);
  return steps;
}

// ---- N queens: a queen per row, in the first column no earlier queen attacks ----

int QueensFor(const std::vector<int>& input) { return Sized(input, 4, 8); }
int BitmaskQueensFor(const std::vector<int>& input) { return Sized(input, 4, 6); }

Trace FilmNQueens(int n, std::vector<int>* columns_out) {
  Film film;
  std::vector<int> queen(static_cast<std::size_t>(n), -1);  // the column of each row's queen
  int row = -1;
  std::vector<int> attacked;  // columns of `row` the queens above attack
  const auto safe = [&](int r, int c) {
    for (int i = 0; i < r; ++i) {
      const int q = At(queen, i);
      if (q == c || q - c == i - r || q - c == r - i) return false;
    }
    return true;
  };
  const auto picture = [&](const std::string& caption) {
    GridPanel board;
    for (int r = 0; r < n; ++r) {
      board.rows.push_back(S(r));
      board.columns.push_back(S(r));
      board.cells.emplace_back();
      for (int c = 0; c < n; ++c) {
        Cell cell{"·", Tone::Dim};
        if (r == row && std::find(attacked.begin(), attacked.end(), c) != attacked.end()) cell = {"×", Tone::Look};
        if (At(queen, r) == c) cell = {"Q", r == row ? Tone::Mark : Tone::Done};
        board.cells.back().push_back(cell);
      }
    }
    film.Shot({board}, caption);
  };
  const std::string queens = n == 1 ? "1 queen" : S(n) + " queens";
  picture(queens + ", one per row; none may attack another.");
  const auto solve = [&](const auto& self, int r) -> bool {
    if (r == n) return true;
    for (int c = 0; c < n; ++c) {
      if (!safe(r, c)) continue;
      row = r;
      attacked.clear();
      for (int k = 0; k < c; ++k) attacked.push_back(k);  // the ones passed over were all attacked
      At(queen, r) = c;
      ++film.Count("placed");
      picture("Row " + S(r) + ": " + (c ? "0-" + S(c - 1) + " attacked, " : "") + "queen on " + S(c) + ".");
      if (self(self, r + 1)) return true;
      At(queen, r) = -1;
    }
    row = r;
    attacked.clear();
    for (int k = 0; k < n; ++k) attacked.push_back(k);
    ++film.Count("back");
    picture("Row " + S(r) + ": every column attacked; back up.");
    return false;
  };
  const bool found = solve(solve, 0);
  row = -1;
  attacked.clear();
  picture(found ? "Done: " + queens + (n == 1 ? ", with none to attack." : ", none attacking.")
                : "Done: no way to place them.");
  if (columns_out) *columns_out = found ? queen : std::vector<int>{};
  return film.Take();
}

Trace FilmNQueensBitmask(int n, int* solutions_out) {
  Film film;
  const int mask = (1 << n) - 1;
  std::vector<int> queen(static_cast<std::size_t>(n), -1);
  int row = -1, cols = 0, d1 = 0, d2 = 0, free = 0, bit = 0;
  // the board, then the masks for the current row, one bit under each column
  const auto picture = [&](const std::string& caption) {
    GridPanel grid;
    for (int c = 0; c < n; ++c) grid.columns.push_back(S(c));
    for (int r = 0; r < n; ++r) {
      grid.rows.push_back(S(r));
      grid.cells.emplace_back();
      for (int c = 0; c < n; ++c)
        grid.cells.back().push_back(At(queen, r) == c ? Cell{"Q", r == row ? Tone::Mark : Tone::Done}
                                                      : Cell{"·", Tone::Dim});
    }
    if (row >= 0) {
      const std::pair<const char*, int> masks[] = {{"cols", cols}, {"↘", d1}, {"↙", d2}, {"free", free}};
      for (const auto& [name, bits] : masks) {
        grid.rows.push_back(name);
        grid.cells.emplace_back();
        const bool is_free = std::string(name) == "free";
        for (int c = 0; c < n; ++c) {
          const bool on = (bits >> c) & 1;
          grid.cells.back().push_back({on ? "1" : "·", is_free && (bit >> c) & 1 ? Tone::Mark
                                                       : on                     ? (is_free ? Tone::Done : Tone::Look)
                                                                                : Tone::Dim});
        }
      }
    }
    film.Shot({grid}, caption);
  };
  int found = 0;
  const std::string queens = n == 1 ? "1 queen" : S(n) + " queens";
  picture("Count every way to place " + queens + ".");
  const auto solve = [&](const auto& self, int r, int c_mask, int a, int b) -> int {
    if (r == n) {
      ++found;
      ++film.Count("solutions");
      row = -1;
      picture("All " + S(n) + " placed: solution " + S(found) + ".");
      return 1;
    }
    int f = ~(c_mask | a | b) & mask;
    int count = 0;
    if (!f) {
      row = r;
      cols = c_mask, d1 = a, d2 = b, free = 0, bit = 0;
      ++film.Count("dead ends");
      picture("Row " + S(r) + ": free is 0, every square attacked.");
    }
    while (f) {
      const int low = f & -f;
      row = r;
      cols = c_mask, d1 = a, d2 = b, free = f, bit = low;
      int c = 0;
      while ((low >> c) != 1) ++c;
      At(queen, r) = c;
      picture("Row " + S(r) + ": lowest free bit is column " + S(c) + ".");
      f -= low;
      count += self(self, r + 1, c_mask | low, ((a | low) << 1) & mask, (b | low) >> 1);
      At(queen, r) = -1;
    }
    return count;
  };
  const int total = solve(solve, 0, 0, 0, 0);
  row = -1;
  picture("Done: " + S(total) + (total == 1 ? " solution" : " solutions") + " for " + queens + ".");
  if (solutions_out) *solutions_out = total;
  return film.Take();
}

// ---- sudoku: the first empty cell gets the first digit that fits, then on to the next ----

namespace {

bool Fits(const Sudoku& g, int row, int col, int num) {
  for (int x = 0; x < 9; ++x)
    if (g[static_cast<std::size_t>(row)][static_cast<std::size_t>(x)] == num ||
        g[static_cast<std::size_t>(x)][static_cast<std::size_t>(col)] == num)
      return false;
  const int r0 = row - row % 3, c0 = col - col % 3;
  for (int i = 0; i < 3; ++i)
    for (int j = 0; j < 3; ++j)
      if (g[static_cast<std::size_t>(r0 + i)][static_cast<std::size_t>(c0 + j)] == num) return false;
  return true;
}

// The search SudokuSolver.c makes; `visit(grid, row, col, num, clashed)` is told of each digit
// placed (num > 0, with the digits that clashed before it) and each dead end (num == 0). Setting
// `stop` ends the search at once.
template <class Visit>
bool Solve(Sudoku& g, Visit& visit, bool& stop) {
  for (int row = 0; row < 9; ++row)
    for (int col = 0; col < 9; ++col) {
      auto& cell = g[static_cast<std::size_t>(row)][static_cast<std::size_t>(col)];
      if (cell != 0) continue;
      std::vector<int> clashed;
      for (int num = 1; num <= 9; ++num) {
        if (!Fits(g, row, col, num)) {
          clashed.push_back(num);
          continue;
        }
        cell = num;
        visit(g, row, col, num, clashed);
        clashed.clear();
        if (stop) return false;
        if (Solve(g, visit, stop)) return true;
        if (stop) return false;
        cell = 0;
      }
      visit(g, row, col, 0, clashed);
      return false;
    }
  return true;
}

}  // namespace

std::string SudokuClash(const Sudoku& g) {
  const auto twice = [&](const auto& cell, const std::string& where) -> std::string {
    std::array<int, 10> seen{};
    for (int k = 0; k < 9; ++k) {
      const int v = cell(k);
      if (v >= 1 && v <= 9 && ++seen[static_cast<std::size_t>(v)] == 2) return where + " has " + S(v) + " twice";
    }
    return "";
  };
  const auto at = [&](int r, int c) { return g[static_cast<std::size_t>(r)][static_cast<std::size_t>(c)]; };
  for (int i = 0; i < 9; ++i) {
    std::string found = twice([&](int k) { return at(i, k); }, "row " + S(i));
    if (found.empty()) found = twice([&](int k) { return at(k, i); }, "column " + S(i));
    const int r0 = i / 3 * 3, c0 = i % 3 * 3;  // the box whose top left cell is (r0,c0)
    if (found.empty())
      found = twice([&](int k) { return at(r0 + k / 3, c0 + k % 3); }, "box (" + S(r0) + "," + S(c0) + ")");
    if (!found.empty()) return found;
  }
  return "";
}

int SudokuTries(const Sudoku& puzzle, int most) {
  if (!SudokuClash(puzzle).empty()) return 0;  // validGrid() says no before the search starts
  Sudoku grid = puzzle;
  int tries = 0;
  bool stop = false;
  auto count = [&](const Sudoku&, int, int, int, const std::vector<int>&) { stop = ++tries > most; };
  Solve(grid, count, stop);
  return tries;
}

Sudoku MakeSudoku(const std::vector<int>& input) {
  auto rng = Seeded(input);
  // a full grid: the standard pattern, with digits, rows within bands and columns within stacks shuffled
  std::array<int, 9> digit{}, rows{}, cols{};
  for (int k = 0; k < 9; ++k) digit[static_cast<std::size_t>(k)] = k + 1;
  std::shuffle(digit.begin(), digit.end(), rng);
  for (auto* order : {&rows, &cols}) {
    std::array<int, 3> bands{0, 1, 2};
    std::shuffle(bands.begin(), bands.end(), rng);
    for (int b = 0; b < 3; ++b) {
      std::array<int, 3> inner{0, 1, 2};
      std::shuffle(inner.begin(), inner.end(), rng);
      for (int i = 0; i < 3; ++i)
        (*order)[static_cast<std::size_t>(3 * b + i)] =
            3 * bands[static_cast<std::size_t>(b)] + inner[static_cast<std::size_t>(i)];
    }
  }
  Sudoku full{};
  for (int r = 0; r < 9; ++r)
    for (int c = 0; c < 9; ++c) {
      const int pr = rows[static_cast<std::size_t>(r)], pc = cols[static_cast<std::size_t>(c)];
      full[static_cast<std::size_t>(r)][static_cast<std::size_t>(c)] =
          digit[static_cast<std::size_t>((pr * 3 + pr / 3 + pc) % 9)];
    }
  // empty some cells; while the search would take too long to watch, put one back
  std::vector<int> cells(81);
  for (int k = 0; k < 81; ++k) At(cells, k) = k;
  std::shuffle(cells.begin(), cells.end(), rng);
  int blanks = Sized(input, 20, 45);
  for (;; --blanks) {
    Sudoku puzzle = full;
    for (int k = 0; k < blanks; ++k)
      puzzle[static_cast<std::size_t>(At(cells, k) / 9)][static_cast<std::size_t>(At(cells, k) % 9)] = 0;
    int steps = 0;
    bool stop = false;
    auto count = [&](const Sudoku&, int, int, int, const std::vector<int>&) { stop = ++steps > 400; };
    Sudoku trial = puzzle;
    if (Solve(trial, count, stop)) return puzzle;
  }
}

Trace FilmSudoku(const Sudoku& puzzle, Sudoku* solved) {
  Film film;
  Sudoku grid = puzzle;
  int cur_r = -1, cur_c = -1;
  bool dead = false;
  const auto picture = [&](const std::string& caption) {
    GridPanel board;
    board.box = 3;
    for (int k = 0; k < 9; ++k) {
      board.columns.push_back(S(k));
      board.rows.push_back(S(k));
    }
    for (int r = 0; r < 9; ++r) {
      board.cells.emplace_back();
      for (int c = 0; c < 9; ++c) {
        const int v = grid[static_cast<std::size_t>(r)][static_cast<std::size_t>(c)];
        Tone tone = puzzle[static_cast<std::size_t>(r)][static_cast<std::size_t>(c)] ? Tone::Dim : Tone::Done;
        if (r == cur_r && c == cur_c) tone = dead ? Tone::Change : Tone::Mark;
        board.cells.back().push_back({v ? S(v) : "·", tone});
      }
    }
    film.Shot({board}, caption);
  };
  picture("Grey digits are given; fill the dots, 1 to 9.");
  if (const std::string given = SudokuClash(puzzle); !given.empty()) {  // validGrid(), before any search
    picture("Done: given " + given + ": no solution.");
    if (solved) *solved = puzzle;
    return film.Take();
  }
  auto visit = [&](const Sudoku& g, int row, int col, int num, const std::vector<int>& clashed) {
    grid = g;
    cur_r = row;
    cur_c = col;
    dead = num == 0;
    const std::string at = "(" + S(row) + "," + S(col) + ")";
    const std::string tried = clashed.empty() ? "" : "; " + Joined(clashed) + " clash";
    if (dead) {
      ++film.Count("back");
      picture(at + ": no digit left that fits; back up.");
    } else {
      ++film.Count("placed");
      picture(at + ": " + S(num) + " fits" + tried + ".");
    }
  };
  bool stop = false;
  const bool found = Solve(grid, visit, stop);
  cur_r = cur_c = -1;
  dead = false;
  picture(found ? "Done: every row, column and box has 1 to 9." : "Done: no solution.");
  if (solved) *solved = grid;
  return film.Take();
}

Trace RecordGraphColoring(std::vector<int> input) { return FilmGraphColoring(MakeColoring(input)); }
Trace RecordHamiltonianCycle(std::vector<int> input) { return FilmHamiltonianCycle(MakeHamiltonian(input)); }
Trace RecordNQueens(std::vector<int> input) { return FilmNQueens(QueensFor(input)); }
Trace RecordNQueensBitmask(std::vector<int> input) { return FilmNQueensBitmask(BitmaskQueensFor(input)); }
Trace RecordSudoku(std::vector<int> input) { return FilmSudoku(MakeSudoku(input)); }

}  // namespace algoviz
