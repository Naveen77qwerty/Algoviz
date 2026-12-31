#include "recorders/branch_bound/branch_bound.hpp"

#include <algorithm>
#include <climits>
#include <cstdio>
#include <string>
#include <utility>

#include "recorders/film.hpp"
#include "recorders/graphs/net.hpp"

namespace algoviz {
namespace {

std::string S(int v) { return std::to_string(v); }
template <class V>
decltype(auto) At(V& v, int k) { return v[static_cast<std::size_t>(k)]; }
std::string Letter(int k) { return std::string(1, static_cast<char>('A' + k)); }
std::string OneDecimal(float v) {
  char text[32];
  std::snprintf(text, sizeof text, "%.1f", static_cast<double>(v));
  return text;
}

}  // namespace

// ---- A*: open the cell with the smallest g + h, where h is the distance left ignoring walls ----

Maze MakeMaze(const std::vector<int>& input) {
  auto rng = Seeded(input);
  Maze maze;
  maze.cells.assign(5, std::vector<int>(5, 0));
  const int walls = 5 + static_cast<int>(rng() % 5);
  for (int k = 0; k < walls; ++k) {
    const int r = static_cast<int>(rng() % 5), c = static_cast<int>(rng() % 5);
    if ((r == 0 && c == 0) || (r == 4 && c == 4)) continue;
    maze.cells[static_cast<std::size_t>(r)][static_cast<std::size_t>(c)] = 1;
  }
  return maze;
}

Trace FilmAStar(const Maze& maze, std::vector<int>* path_out) {
  const int R = static_cast<int>(maze.cells.size()), C = static_cast<int>(maze.cells.front().size());
  const int src_r = maze.start.first, src_c = maze.start.second, dest_r = maze.goal.first, dest_c = maze.goal.second;
  const auto wall = [&](int r, int c) {
    return maze.cells[static_cast<std::size_t>(r)][static_cast<std::size_t>(c)] != 0;
  };
  Film film;
  using Grid = std::vector<std::vector<int>>;
  Grid g(static_cast<std::size_t>(R), std::vector<int>(static_cast<std::size_t>(C), INT_MAX));
  Grid parent_r(g.size(), std::vector<int>(static_cast<std::size_t>(C))), parent_c = parent_r, closed = parent_r;
  const bool off = src_r < 0 || src_r >= R || src_c < 0 || src_c >= C;  // AStar.c's isValid() for the start
  if (!off) g[static_cast<std::size_t>(src_r)][static_cast<std::size_t>(src_c)] = 0;
  const auto h = [&](int r, int c) { return std::abs(r - dest_r) + std::abs(c - dest_c); };
  int cur_r = -1, cur_c = -1;
  std::vector<std::pair<int, int>> changed, path;
  const auto picture = [&](const std::string& caption) {
    GridPanel grid;
    for (int k = 0; k < R; ++k) grid.rows.push_back(S(k));
    for (int k = 0; k < C; ++k) grid.columns.push_back(S(k));
    for (int r = 0; r < R; ++r) {
      grid.cells.emplace_back();
      for (int c = 0; c < C; ++c) {
        Cell cell{"·", Tone::Plain};
        if (wall(r, c)) {
          cell = {"██", Tone::Dim};
        } else if (g[r][c] != INT_MAX) {
          cell = {S(g[r][c] + h(r, c)), closed[r][c] != 0 ? Tone::Done : Tone::Look};
        } else if (r == dest_r && c == dest_c) {
          cell = {"G", Tone::Plain};
        }
        if (std::find(changed.begin(), changed.end(), std::pair{r, c}) != changed.end()) cell.tone = Tone::Change;
        if (std::find(path.begin(), path.end(), std::pair{r, c}) != path.end()) cell.tone = Tone::Change;
        if (r == cur_r && c == cur_c) cell.tone = Tone::Mark;
        grid.cells.back().push_back(cell);
      }
    }
    film.Shot({grid}, caption);
  };
  picture("From (" + S(src_r) + "," + S(src_c) + ") to G. Each cell shows f = g + h.");
  if (off || wall(src_r, src_c)) {  // AStar.c checks this before it searches
    picture(off ? "Done: the start is off the grid, so no path." : "Done: the start is a wall, so no path.");
    if (path_out) path_out->clear();
    return film.Take();
  }
  const int dr[] = {-1, 1, 0, 0}, dc[] = {0, 0, -1, 1};
  std::vector<int> out;
  for (;;) {
    int best = INT_MAX, x = -1, y = -1;
    for (int r = 0; r < R; ++r)
      for (int c = 0; c < C; ++c)
        if (!closed[r][c] && g[r][c] != INT_MAX && g[r][c] + h(r, c) < best) {
          best = g[r][c] + h(r, c);
          x = r;
          y = c;
        }
    changed.clear();
    if (x == -1) {
      cur_r = cur_c = -1;
      picture("Done: no open cell left, so no path.");
      break;
    }
    cur_r = x;
    cur_c = y;
    const std::string at = "(" + S(x) + "," + S(y) + ")";
    if (x == dest_r && y == dest_c) {
      for (int r = x, c = y;;) {
        path.insert(path.begin(), {r, c});
        if (r == src_r && c == src_c) break;
        const int pr = parent_r[r][c], pc = parent_c[r][c];
        r = pr;
        c = pc;
      }
      for (auto [r, c] : path) out.insert(out.end(), {r, c});
      out.push_back(g[x][y]);
      cur_r = cur_c = -1;
      picture("Done: G is the smallest open cell; cost " + S(g[x][y]) + ".");
      break;
    }
    closed[x][y] = true;
    for (int d = 0; d < 4; ++d) {
      const int nx = x + dr[d], ny = y + dc[d];
      if (nx < 0 || nx >= R || ny < 0 || ny >= C || wall(nx, ny) || closed[nx][ny]) continue;
      if (g[x][y] + 1 < g[nx][ny]) {
        g[nx][ny] = g[x][y] + 1;
        parent_r[nx][ny] = x;
        parent_c[nx][ny] = y;
        changed.emplace_back(nx, ny);
      }
    }
    ++film.Count("expanded");
    picture(at + ": f = " + S(g[x][y]) + " + " + S(h(x, y)) + " = " + S(best) + ", smallest; " +
            S(static_cast<int>(changed.size())) + " updated.");
  }
  if (path_out) *path_out = out;
  return film.Take();
}

// ---- job assignment: expand the live node with the lowest bound ----

Costs MakeJobCosts(const std::vector<int>& input) {
  auto rng = Seeded(input);
  Costs cost(4, std::vector<int>(4));
  for (auto& row : cost)
    for (int& v : row) v = 1 + static_cast<int>(rng() % 9);
  return cost;
}

Trace FilmJobAssignment(const Costs& cost, std::vector<int>* answer) {
  const int N = static_cast<int>(cost.size());
  struct Node {
    std::vector<int> assigned, assignment;
    int level = -1, pair_cost = 0, total = 0;
  };
  const auto at = [&](int i, int j) { return cost[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)]; };
  const auto lower = [&](int level, const std::vector<int>& assigned) {  // calculateCost
    int sum = 0;
    for (int i = level + 1; i < N; ++i) {
      int min = INT_MAX;
      for (int j = 0; j < N; ++j)
        if (!assigned[static_cast<std::size_t>(j)] && at(i, j) < min) min = at(i, j);
      sum += min;
    }
    return sum;
  };
  Film film;
  std::vector<Node> queue;
  int focus = -1;           // the queue entry being expanded
  std::size_t fresh = 0;    // entries from here on were just added
  Node shown;               // whose choices the cost matrix shows
  bool show = false;
  const auto picture = [&](const std::string& caption) {
    GridPanel matrix;
    matrix.title = "cost";
    for (int k = 0; k < N; ++k) {
      matrix.rows.push_back("w" + S(k));
      matrix.columns.push_back("j" + S(k));
    }
    for (int i = 0; i < N; ++i) {
      matrix.cells.emplace_back();
      // the cheapest free job of each worker not yet given one: what the bound adds up
      int pick = -1;
      if (show && i > shown.level)
        for (int j = 0; j < N; ++j)
          if (!shown.assigned[static_cast<std::size_t>(j)] && (pick < 0 || at(i, j) < at(i, pick))) pick = j;
      for (int j = 0; j < N; ++j) {
        Tone tone = Tone::Plain;
        if (show && i <= shown.level && shown.assignment[static_cast<std::size_t>(i)] == j) tone = Tone::Done;
        if (j == pick) tone = Tone::Look;
        matrix.cells.back().push_back({S(at(i, j)), tone});
      }
    }
    GridPanel live;
    live.title = S(static_cast<int>(queue.size())) + " live";
    for (int i = 0; i < N; ++i) live.columns.push_back("w" + S(i));
    live.columns.push_back("cost");
    constexpr std::size_t kRows = 10;
    for (std::size_t k = 0; k < queue.size() && k < kRows; ++k) {
      const Node& node = queue[k];
      const Tone tone = static_cast<int>(k) == focus ? Tone::Mark : k >= fresh ? Tone::Change : Tone::Plain;
      live.cells.emplace_back();
      for (int i = 0; i < N; ++i)
        live.cells.back().push_back(
            {i <= node.level ? "j" + S(node.assignment[static_cast<std::size_t>(i)]) : "·", tone});
      live.cells.back().push_back({S(node.total), tone});
    }
    if (queue.size() > kRows) live.cells.push_back({{"+" + S(static_cast<int>(queue.size() - kRows)), Tone::Dim}});
    film.Shot({matrix, live}, caption);
  };
  Node root;
  root.assigned.assign(static_cast<std::size_t>(N), 0);
  root.assignment.assign(static_cast<std::size_t>(N), -1);
  root.total = lower(-1, root.assigned);
  queue.push_back(root);
  fresh = queue.size();
  shown = root;
  show = true;
  picture("Bound: each worker's cheapest job, " + S(root.total) + " in all.");
  std::vector<int> out;
  while (!queue.empty()) {
    int min = 0;
    for (int k = 1; k < static_cast<int>(queue.size()); ++k)
      if (At(queue, k).total < At(queue, min).total) min = k;
    const Node node = At(queue, min);
    focus = min;
    fresh = queue.size();
    shown = node;
    const int level = node.level + 1;
    if (level == N) {
      out.push_back(node.total);
      for (int j : node.assignment) out.push_back(j);
      picture("Done: the cheapest is complete; cost " + S(node.total) + ".");
      break;
    }
    ++film.Count("expanded");
    picture("Cheapest live: " + S(node.pair_cost) + " so far + " + S(node.total - node.pair_cost) + " at least = " +
            S(node.total) + ".");
    At(queue, min) = queue.back();  // swap-remove, as the C file does
    queue.pop_back();
    focus = -1;
    fresh = queue.size();
    int added = 0;
    for (int j = 0; j < N; ++j) {
      if (node.assigned[static_cast<std::size_t>(j)]) continue;
      Node child = node;
      child.assigned[static_cast<std::size_t>(j)] = 1;
      child.assignment[static_cast<std::size_t>(level)] = j;
      child.level = level;
      child.pair_cost = node.pair_cost + at(level, j);
      child.total = child.pair_cost + lower(level, child.assigned);
      queue.push_back(child);
      ++added;
    }
    show = false;
    picture("Worker " + S(level) + " tries each free job: " + S(added) + (added == 1 ? " new node." : " new nodes."));
    show = true;
  }
  if (answer) *answer = out;
  return film.Take();
}

// ---- knapsack: breadth first over take / leave, dropping nodes whose bound cannot beat the best ----

Bag MakeBranchBag(const std::vector<int>& input) {
  auto rng = Seeded(input);
  Bag bag;
  const int n = Sized(input, 3, 5);
  int total = 0;
  for (int k = 0; k < n; ++k) {
    bag.items.push_back({1 + static_cast<int>(rng() % 9), 1 + static_cast<int>(rng() % 30)});
    total += bag.items.back().weight;
  }
  bag.capacity = std::max(1, total / 2 + static_cast<int>(rng() % 3) - 1);
  return bag;
}

Trace FilmKnapsackBranchAndBound(const Bag& bag, int* profit_out) {
  Film film;
  const int n = static_cast<int>(bag.items.size());
  const int capacity = bag.capacity;
  std::vector<int> order(bag.items.size());  // item letters stay with their items when sorted
  for (int k = 0; k < n; ++k) At(order, k) = k;
  const auto per_unit = [&](int k) {  // as the table shows it
    const Item& it = bag.items[static_cast<std::size_t>(k)];
    if (it.weight == 0) return std::string(it.value > 0 ? "∞" : it.value < 0 ? "-∞" : "0");
    return OneDecimal(static_cast<float>(it.value) / static_cast<float>(it.weight));
  };
  const auto better = [&](int a, int b) {  // the C file's betterThan()
    const Item &x = bag.items[static_cast<std::size_t>(a)], &y = bag.items[static_cast<std::size_t>(b)];
    if ((x.value > 0) != (y.value > 0)) return x.value > 0;
    return x.value > 0 && static_cast<long long>(x.value) * y.weight > static_cast<long long>(y.value) * x.weight;
  };
  for (int i = 0; i < n - 1; ++i)  // the C file's bubble sort, best value per unit first
    for (int j = 0; j < n - i - 1; ++j)
      if (better(At(order, j + 1), At(order, j))) std::swap(At(order, j), At(order, j + 1));
  const auto item = [&](int level) { return bag.items[static_cast<std::size_t>(At(order, level))]; };
  struct Node {
    int level = -1, profit = 0, weight = 0;
    float bound = 0;
    std::string choices;  // ✓ or ✗ for each item decided
  };
  const auto bound = [&](const Node& u) {  // stops at the first item worth nothing or less
    if (u.weight > capacity) return 0.0f;
    float profit = static_cast<float>(u.profit);
    int j = u.level + 1, weight = u.weight;
    while (j < n && item(j).value > 0 && weight + item(j).weight <= capacity) {
      weight += item(j).weight;
      profit += static_cast<float>(item(j).value);
      ++j;
    }
    if (j < n && item(j).value > 0)
      profit += static_cast<float>(capacity - weight) *
                (static_cast<float>(item(j).value) / static_cast<float>(item(j).weight));
    return profit;
  };
  std::vector<Node> queue;
  std::size_t front = 0;
  int best = 0, lit = -1;  // lit: the item being decided
  const auto picture = [&](const std::string& caption) {
    GridPanel items;
    items.title = "holds " + S(capacity);
    items.rows = {"weight", "value", "per unit"};
    items.cells.resize(3);
    for (int k = 0; k < n; ++k) {
      items.columns.push_back(Letter(At(order, k)));
      const Tone tone = k == lit ? Tone::Mark : Tone::Plain;
      items.cells[0].push_back({S(item(k).weight), tone});
      items.cells[1].push_back({S(item(k).value), tone});
      items.cells[2].push_back({per_unit(At(order, k)), tone});
    }
    GridPanel waiting;
    waiting.title = "queue, best " + S(best);
    waiting.columns = {"profit", "weight", "bound"};
    constexpr std::size_t kRows = 6;  // under the items, with a line to say how many more
    for (std::size_t k = front; k < queue.size() && k < front + kRows; ++k) {
      const Node& node = queue[k];
      waiting.rows.push_back(node.choices.empty() ? "start" : node.choices);
      const Tone tone = k == front ? Tone::Look : Tone::Plain;
      waiting.cells.push_back({{S(node.profit), tone}, {S(node.weight), tone}, {OneDecimal(node.bound), tone}});
    }
    if (queue.size() > front + kRows) {
      waiting.rows.push_back("+" + S(static_cast<int>(queue.size() - front - kRows)));
      waiting.cells.emplace_back();
    }
    film.Shot({items, waiting}, caption);
  };
  picture("Items sorted by value per unit, best first.");
  queue.push_back({});
  picture("Each node is the choices so far: ✓ took, ✗ left.");
  while (front < queue.size()) {
    const Node v = queue[front];
    if (v.level == n - 1) {
      lit = -1;
      picture((v.choices.empty() ? std::string("start") : v.choices) + ": every item decided already.");
      ++front;
      continue;
    }
    Node u;
    u.level = v.level + 1;
    lit = u.level;
    const std::string name = Letter(At(order, u.level));
    u.weight = v.weight + item(u.level).weight;
    u.profit = v.profit + item(u.level).value;
    u.choices = v.choices + "✓";
    std::string news;
    if (u.weight <= capacity && u.profit > best) {
      best = u.profit;
      news = " (best)";
    }
    u.bound = bound(u);
    // The C file has already taken v off the queue; here it stays at the front, lit, until both its
    // children are decided, which changes nothing else.
    const bool keep_take = u.bound > static_cast<float>(best);
    if (keep_take) queue.push_back(u);
    ++film.Count("nodes");
    const std::string verdict = ", bound " + OneDecimal(u.bound) + (keep_take ? ": queued." : ": dropped.");
    const std::string take = "Take " + name + ": profit " + S(u.profit) + news + verdict;
    picture(take.size() <= 49 ? take : "Take " + name + ": " + S(u.profit) + news + verdict);
    u.weight = v.weight;
    u.profit = v.profit;
    u.choices = v.choices + "✗";
    u.bound = bound(u);
    const bool keep_leave = u.bound > static_cast<float>(best);
    if (keep_leave) queue.push_back(u);
    ++film.Count("nodes");
    picture("Leave " + name + ": bound " + OneDecimal(u.bound) + (keep_leave ? " > " : " ≤ ") + S(best) +
            (keep_leave ? ", queued." : ", dropped."));
    ++front;
  }
  lit = -1;
  picture("Done: the queue is empty; best profit " + S(best) + ".");
  if (profit_out) *profit_out = best;
  return film.Take();
}

// ---- N queens with used-column and used-diagonal flags, so each check is three lookups ----

Trace FilmNQueensBranchAndBound(int n, std::vector<int>* columns_out) {
  Film film;
  std::vector<int> queen(static_cast<std::size_t>(n), -1);
  std::vector<int> col_used(static_cast<std::size_t>(n), 0), d1_used(static_cast<std::size_t>(2 * n - 1), 0),
      d2_used(static_cast<std::size_t>(2 * n - 1), 0);
  int row = -1, fresh_col = -1, fresh_d1 = -1, fresh_d2 = -1;
  std::vector<int> blocked;
  const auto picture = [&](const std::string& caption) {
    GridPanel board;
    for (int r = 0; r < n; ++r) {
      board.rows.push_back(S(r));
      board.columns.push_back(S(r));
      board.cells.emplace_back();
      for (int c = 0; c < n; ++c) {
        Cell cell{"·", Tone::Dim};
        if (r == row && std::find(blocked.begin(), blocked.end(), c) != blocked.end()) cell = {"×", Tone::Look};
        if (At(queen, r) == c) cell = {"Q", r == row ? Tone::Mark : Tone::Done};
        board.cells.back().push_back(cell);
      }
    }
    GridPanel flags;
    flags.title = "used";
    const std::pair<const char*, const std::vector<int>*> rows[] = {
        {"col", &col_used}, {"diag1", &d1_used}, {"diag2", &d2_used}};
    const int fresh[] = {fresh_col, fresh_d1, fresh_d2};
    for (int k = 0; k < 3; ++k) {
      flags.rows.push_back(rows[k].first);
      flags.cells.emplace_back();
      for (int i = 0; i < static_cast<int>(rows[k].second->size()); ++i) {
        const bool on = (*rows[k].second)[static_cast<std::size_t>(i)] != 0;
        flags.cells.back().push_back({on ? "1" : "·", i == fresh[k] ? Tone::Change : on ? Tone::Done : Tone::Dim});
      }
    }
    film.Shot({board, flags}, caption);
  };
  picture("diag1 is row - col + " + S(n - 1) + ", diag2 is row + col.");
  const auto solve = [&](const auto& self, int r) -> bool {
    if (r == n) return true;
    blocked.clear();
    for (int c = 0; c < n; ++c) {
      const int d1 = r - c + n - 1, d2 = r + c;
      if (At(col_used, c) || At(d1_used, d1) || At(d2_used, d2)) {
        blocked.push_back(c);
        continue;
      }
      At(queen, r) = c;
      At(col_used, c) = At(d1_used, d1) = At(d2_used, d2) = 1;
      row = r;
      fresh_col = c, fresh_d1 = d1, fresh_d2 = d2;
      ++film.Count("placed");
      picture("Row " + S(r) + ": col " + S(c) + ", diag1 " + S(d1) + ", diag2 " + S(d2) + " all free.");
      if (self(self, r + 1)) return true;
      At(queen, r) = -1;
      At(col_used, c) = At(d1_used, d1) = At(d2_used, d2) = 0;
      blocked.clear();
      for (int k = 0; k <= c; ++k) blocked.push_back(k);
    }
    row = r;
    fresh_col = fresh_d1 = fresh_d2 = -1;
    blocked.clear();
    for (int k = 0; k < n; ++k) blocked.push_back(k);
    ++film.Count("back");
    picture("Row " + S(r) + ": every column is blocked; back up.");
    return false;
  };
  const bool found = solve(solve, 0);
  row = fresh_col = fresh_d1 = fresh_d2 = -1;
  blocked.clear();
  picture(!found  ? "Done: no way to place them."
          : n == 1 ? "Done: 1 queen, with none to attack."
                   : "Done: " + S(n) + " queens, none attacking.");
  if (columns_out) *columns_out = found ? queen : std::vector<int>{};
  return film.Take();
}

int BranchQueensFor(const std::vector<int>& input) { return Sized(input, 4, 8); }

// ---- travelling salesman: depth first over tours, cut off when the bound reaches the best ----

Costs MakeDistances(const std::vector<int>& input) {
  auto rng = Seeded(input);
  Costs cost(4, std::vector<int>(4, 0));
  for (int i = 0; i < 4; ++i)
    for (int j = i + 1; j < 4; ++j)
      cost[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)] =
          cost[static_cast<std::size_t>(j)][static_cast<std::size_t>(i)] = 5 + static_cast<int>(rng() % 36);
  return cost;
}

Trace FilmTravelingSalesman(const Costs& cost, std::vector<int>* answer) {
  const int N = static_cast<int>(cost.size());
  const auto at = [&](int i, int j) { return cost[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)]; };
  const auto first_min = [&](int i) {
    int min = INT_MAX;
    for (int k = 0; k < N; ++k)
      if (at(i, k) != 0 && at(i, k) < min) min = at(i, k);
    return min;
  };
  const auto second_min = [&](int i) {
    int first = INT_MAX, second = INT_MAX;
    for (int j = 0; j < N; ++j) {
      if (i == j || at(i, j) == 0) continue;
      if (at(i, j) <= first) {
        second = first;
        first = at(i, j);
      } else if (at(i, j) <= second) {
        second = at(i, j);
      }
    }
    return second;
  };
  Net net;
  net.n = N;
  net.weighted = true;
  if (N == 4)
    net.spots = {{50, 62}, {50, 0}, {100, 100}, {0, 100}};  // a triangle with one in the middle: no two lines cross
  else
    Ring(net);
  for (int i = 0; i < N; ++i)
    for (int j = i + 1; j < N; ++j)
      if (at(i, j) != 0) net.arcs.push_back({i, j, at(i, j)});

  Film film;
  int best = INT_MAX;
  std::vector<int> path{0}, best_tour;
  int trying = -1;
  Tone trying_tone = Tone::Look;
  const auto picture = [&](const std::string& caption) {
    std::vector<Tone> nodes(N, Tone::Plain), arcs(net.arcs.size(), Tone::Plain);
    for (std::size_t k = 1; k < best_tour.size(); ++k)
      At(arcs, net.Find(best_tour[k - 1], best_tour[k])) = Tone::Change;
    for (std::size_t k = 1; k < path.size(); ++k) At(arcs, net.Find(path[k - 1], path[k])) = Tone::Done;
    for (int v : path) At(nodes, v) = Tone::Done;
    At(nodes, path.back()) = Tone::Mark;
    if (trying >= 0) At(arcs, net.Find(path.back(), trying)) = trying_tone;
    GridPanel row;
    row.rows = {"path", "best"};
    row.cells.resize(2);
    for (int v : path) row.cells[0].push_back({S(v), Tone::Done});
    for (int v : best_tour) row.cells[1].push_back({S(v), Tone::Change});
    if (best_tour.empty()) row.cells[1].push_back({"none yet", Tone::Dim});
    film.Shot({Draw(net, nodes, arcs), row}, caption);
  };
  const std::string inf = "∞";
  const auto best_text = [&] { return best == INT_MAX ? inf : S(best); };
  for (int i = 0; i < N; ++i)  // tsp() checks each city has 2 roads before it starts
    if (second_min(i) == INT_MAX) {
      picture("Done: city " + S(i) + " has fewer than 2 roads: no tour.");
      if (answer) *answer = {INT_MAX};
      return film.Take();
    }
  int start_bound = 0;
  for (int i = 0; i < N; ++i) start_bound += first_min(i) + second_min(i);
  start_bound = (start_bound & 1) ? start_bound / 2 + 1 : start_bound / 2;
  picture("Lower bound " + S(start_bound) + ": half each city's two cheapest.");
  const auto rec = [&](const auto& self, int bound, int weight, int level) -> void {
    const int last = path.back();
    if (level == N) {
      if (at(last, 0) == 0) {  // the C file checks for the road home before it adds it
        picture("No road from " + S(last) + " back to 0: no tour here.");
        return;
      }
      const int tour = weight + at(last, 0);
      trying = 0;
      if (tour < best) {
        best = tour;
        best_tour = path;
        best_tour.push_back(0);
        trying_tone = Tone::Change;
        picture("Back to 0: " + S(tour) + ", the best so far.");
      } else {
        trying_tone = Tone::Look;
        picture("Back to 0: " + S(tour) + ", no better than " + best_text() + ".");
      }
      trying = -1;
      return;
    }
    for (int i = 0; i < N; ++i) {
      if (at(last, i) == 0 || std::find(path.begin(), path.end(), i) != path.end()) continue;
      const int new_weight = weight + at(last, i);
      const int new_bound = bound - (level == 1 ? (second_min(last) + second_min(i) + 1) / 2
                                                : (first_min(last) + second_min(i) + 1) / 2);
      trying = i;
      ++film.Count("branches");
      const std::string sum = S(last) + "→" + S(i) + ": " + S(new_bound) + " + " + S(new_weight) + " = " +
                              S(new_bound + new_weight);
      if (new_bound + new_weight < best) {
        trying_tone = Tone::Look;
        picture(sum + " < " + best_text() + ": go on.");
        path.push_back(i);
        trying = -1;
        self(self, new_bound, new_weight, level + 1);
        path.pop_back();
      } else {
        trying_tone = Tone::Dim;
        ++film.Count("cut");
        picture(sum + ", not under " + best_text() + ": cut.");
      }
      trying = -1;
    }
  };
  rec(rec, start_bound, 0, 1);
  std::string tour;
  for (int v : best_tour) tour += (tour.empty() ? "" : " ") + S(v);
  picture(best_tour.empty() ? "Done: no tour visits every city." : "Done: " + tour + ", cost " + S(best) + ".");
  if (answer) {
    *answer = {best};
    answer->insert(answer->end(), best_tour.begin(), best_tour.end());
  }
  return film.Take();
}

Trace RecordAStar(std::vector<int> input) { return FilmAStar(MakeMaze(input)); }
Trace RecordJobAssignment(std::vector<int> input) { return FilmJobAssignment(MakeJobCosts(input)); }
Trace RecordKnapsackBranchAndBound(std::vector<int> input) { return FilmKnapsackBranchAndBound(MakeBranchBag(input)); }
Trace RecordNQueensBranchAndBound(std::vector<int> input) { return FilmNQueensBranchAndBound(BranchQueensFor(input)); }
Trace RecordTravelingSalesman(std::vector<int> input) { return FilmTravelingSalesman(MakeDistances(input)); }

}  // namespace algoviz
