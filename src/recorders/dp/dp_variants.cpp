// The Variants files: each shows its memoised top-down way first, with the calls waiting on each
// other, then its other ways.
#include <algorithm>
#include <climits>
#include <cstring>
#include <string>

#include "recorders/dp/dp.hpp"
#include "recorders/dp/table.hpp"
#include "recorders/film.hpp"

namespace algoviz {
using namespace table;
namespace {

std::string S(long long v) { return std::to_string(v); }

// The calls that are waiting, outermost first; the last one is running.
// The calls waiting, newest last. Deeper than a row has room for, the oldest give way to "…" and the
// title says how many there are.
GridPanel Calls(const std::vector<std::string>& stack) {
  const int n = static_cast<int>(stack.size());
  std::size_t widest = 1;
  for (const auto& call : stack) widest = std::max(widest, call.size());
  const int room = 48 / static_cast<int>(widest + 1);  // cells a row holds, each as wide as the widest
  const int from = n > room ? n - room + 1 : 0;       // the first call shown; one cell is left for "…"
  const int shown = n - from + (from > 0);
  const std::string title = n == 0 ? "no calls waiting"
                            : from ? std::to_string(n) + " calls waiting, newest last"
                                   : "calls waiting, newest last";
  return Table(title, {}, {}, 1, shown,
               [&](int, int c) {
                 return from && c == 0 ? std::string("…") : stack[static_cast<std::size_t>(from + c - (from > 0))];
               },
               [&](int, int c) { return c + 1 == shown ? Tone::Mark : from && c == 0 ? Tone::Dim : Tone::Look; });
}

using Grid2 = std::vector<std::vector<long long>>;
Grid2 Blank(int rows, int cols) {
  return Grid2(static_cast<std::size_t>(rows), std::vector<long long>(static_cast<std::size_t>(cols), kUnset));
}

// A memo table with one cell lit.
GridPanel Memo(const std::string& title, std::vector<std::string> columns, std::vector<std::string> rows,
               const Grid2& memo, int ci, int cj, Tone tone, std::string (*text)(long long) = Num) {
  const int nr = static_cast<int>(memo.size()), nc = nr ? static_cast<int>(memo[0].size()) : 0;
  return Table(title, std::move(columns), std::move(rows), nr, nc, [&](int r, int c) { return text(memo[r][c]); },
               [&](int r, int c) { return r == ci && c == cj ? tone : Tone::Plain; });
}

std::vector<std::string> LettersOf(const std::string& s) {
  std::vector<std::string> out;
  for (char c : s) out.push_back(Ch(c));
  return out;
}

}  // namespace

// ---- Fibonacci: top-down with a memo, then two numbers at a time, then fast doubling ----

Trace FilmFibonacciVariants(int n, long long* answer) {
  Film film;
  if (n < 0 || n > 91) {
    film.Shot({}, "Fibonacci index must be between 0 and 91; return -1.");
    if (answer) *answer = -1;
    return film.Take();
  }
  std::vector<long long> memo(static_cast<std::size_t>(n + 1), kUnset);
  TreePanel tree;
  const auto shot = [&](int now, Tone tone, const std::string& caption) {
    TreePanel drawn = tree;
    if (now >= 0) drawn.nodes[static_cast<std::size_t>(now)].tone = tone;
    film.Shot({drawn, Row("", "memo", memo, [&](int) { return Tone::Plain; })}, caption);
  };
  shot(-1, Tone::Plain, "Top-down: f(n) calls f(n-1), f(n-2), with a memo.");
  const auto top = [&](const auto& self, int k, int parent) -> long long {
    const int node = static_cast<int>(tree.nodes.size());
    tree.nodes.push_back({S(k), Tone::Look, {}});
    if (parent < 0) tree.root = node;
    else tree.nodes[static_cast<std::size_t>(parent)].children.push_back(node);
    ++film.Count("calls");
    if (k <= 1) {
      tree.nodes[static_cast<std::size_t>(node)].tone = Tone::Done;
      shot(node, Tone::Change, "f(" + S(k) + ") = " + S(k) + ": a base case.");
      return k;
    }
    if (memo[k] != kUnset) {
      tree.nodes[static_cast<std::size_t>(node)].tone = Tone::Done;
      shot(node, Tone::Change, "f(" + S(k) + ") is in the memo: " + S(memo[k]) + ", no calls.");
      return memo[k];
    }
    shot(node, Tone::Mark, "f(" + S(k) + ") is not in the memo: call f(" + S(k - 1) + ").");
    const long long a = self(self, k - 1, node);
    const long long b = self(self, k - 2, node);
    memo[k] = a + b;
    tree.nodes[static_cast<std::size_t>(node)].tone = Tone::Done;
    shot(node, Tone::Change, "f(" + S(k) + ") = " + S(a) + " + " + S(b) + " = " + S(memo[k]) + ", into the memo.");
    return memo[k];
  };
  const long long first = top(top, n, -1);

  // two numbers at a time
  long long prev = 0, cur = 1;
  const auto pair = [&](int i, Tone tone) {
    return Table("O(1) space", {"i", "prev", "cur"}, {}, 1, 3,
                 [&](int, int c) { return c == 0 ? S(i) : S(c == 1 ? prev : cur); },
                 [&](int, int c) { return c ? tone : Tone::Plain; });
  };
  film.Shot({pair(1, Tone::Plain)}, "Now keep only the last two: prev = 0, cur = 1.");
  for (int i = 2; i <= n; ++i) {
    ++film.Count("additions");
    const long long next = prev + cur;
    prev = cur;
    cur = next;
    film.Shot({pair(i, Tone::Change)}, "i=" + S(i) + ": next = " + S(prev) + " + " + S(cur - prev) + " = " + S(cur) +
                                           ", slide along.");
  }

  // fast doubling: F(2k) and F(2k+1) from F(k) and F(k+1)
  std::vector<int> ks;
  for (int k = n; k > 0; k /= 2) ks.push_back(k);
  ks.push_back(0);
  const int count = static_cast<int>(ks.size());
  std::vector<long long> f(static_cast<std::size_t>(count), kUnset), g(f);
  const auto doubling = [&](int lit, const std::string& caption) {
    std::vector<std::string> columns;
    for (int k : ks) columns.push_back(S(k));
    film.Shot({Table("fast doubling, k halves each call", columns, {"F(k)", "F(k+1)"}, 2, count,
                     [&](int r, int c) { return Num(r ? g[c] : f[c]); },
                     [&](int, int c) { return c == lit ? Tone::Change : Tone::Plain; })},
              caption);
  };
  doubling(-1, "Fast doubling: F(" + S(n) + ") needs F(" + S(n / 2) + "), and so on.");
  f[count - 1] = 0;
  g[count - 1] = 1;
  doubling(count - 1, "k=0: F(0) = 0, F(1) = 1.");
  for (int c = count - 2; c >= 0; --c) {
    ++film.Count("doublings");
    const long long a = f[c + 1], b = g[c + 1];
    const long long twice = a * (2 * b - a), next = a * a + b * b;
    const bool even = ks[c] % 2 == 0;
    f[c] = even ? twice : next;
    g[c] = even ? next : twice + next;
    doubling(c,
             "k=" + S(ks[c]) + (even ? " (even)" : " (odd)") + ": F(k) = " + S(f[c]) + ", F(k+1) = " + S(g[c]) + ".");
  }
  film.Shot({Table("", {"top-down", "O(1) space", "doubling"}, {}, 1, 3,
                   [&](int, int c) { return S(c == 0 ? first : c == 1 ? cur : f[0]); },
                   [](int, int) { return Tone::Done; })},
            "Done: all three give F(" + S(n) + ") = " + S(first) + ".");
  if (answer) *answer = first;
  return film.Take();
}

// ---- coin change: top-down with a memo, then breadth first from the amount down to 0 ----

Trace FilmCoinChangeVariants(const Coins& p, long long* answer) {
  constexpr long long kImpossible = -1;
  Film film;
  const int amount = p.amount, n = static_cast<int>(p.coins.size());
  std::vector<long long> memo(static_cast<std::size_t>(amount + 1), kUnset);
  std::vector<std::string> stack;
  const auto coins = Table("", {}, {"coins"}, 1, n, [&](int, int c) { return S(p.coins[c]); },
                           [](int, int) { return Tone::Plain; });
  const auto memo_text = [](long long v) { return v == kImpossible ? std::string("✗") : Num(v); };
  const auto shot = [&](int lit, Tone tone, const std::string& caption) {
    film.Shot({coins, Table("memo: fewest coins, ✗ if none", Indices(0, amount), {"memo"}, 1, amount + 1,
                            [&](int, int c) { return memo_text(memo[c]); },
                            [&](int, int c) { return c == lit ? tone : Tone::Plain; }),
               Calls(stack)},
              caption);
  };
  shot(-1, Tone::Plain, "Top-down: try each coin, keep the best, memo it.");
  const auto top = [&](const auto& self, int a) -> long long {
    ++film.Count("calls");
    if (a == 0) return 0;
    if (a < 0) return kImpossible;
    if (memo[a] != kUnset) {
      shot(a, Tone::Look, "memo[" + S(a) + "] = " + memo_text(memo[a]) + ": solved before.");
      return memo[a];
    }
    stack.push_back(S(a));
    shot(a, Tone::Mark, "top(" + S(a) + "): try each coin.");
    long long best = kImpossible;
    for (int coin : p.coins) {
      if (coin <= 0) continue;
      const long long sub = self(self, a - coin);
      if (sub != kImpossible && (best == kImpossible || sub + 1 < best)) best = sub + 1;
    }
    memo[a] = best;
    stack.pop_back();
    shot(a, Tone::Change, best == kImpossible ? "top(" + S(a) + ") can't be made: memo ✗."
                                              : "top(" + S(a) + ") = " + S(best) + " coins, into the memo.");
    return best;
  };
  const long long first = top(top, amount);

  // breadth first: each step takes one coin off, so the first time 0 is reached is the fewest
  std::vector<long long> dist(static_cast<std::size_t>(amount + 1), kUnset);
  std::vector<int> queue{amount};
  std::size_t front = 0;
  dist[amount] = 0;
  const auto bfs = [&](int lit, Tone tone, const std::string& caption) {
    std::vector<std::string> waiting;
    for (std::size_t k = front; k < queue.size(); ++k) waiting.push_back(S(queue[k]));
    film.Shot({coins,
               Row("coins taken to get here", "dist", dist, [&](int i) { return i == lit ? tone : Tone::Plain; }),
               Table(waiting.empty() ? "queue empty" : "queue", {}, {}, 1, static_cast<int>(waiting.size()),
                     [&](int, int c) { return waiting[static_cast<std::size_t>(c)]; },
                     [](int, int) { return Tone::Look; })},
              caption);
  };
  long long second = amount == 0 ? 0 : kImpossible;
  bfs(amount, Tone::Mark, "Breadth first from " + S(amount) + ", one coin a step.");
  while (amount > 0 && front < queue.size() && second == kImpossible) {
    const int cur = queue[front++];
    for (int coin : p.coins) {
      if (coin <= 0) continue;
      const int next = cur - coin;
      if (next < 0 || dist[next] != kUnset) continue;
      ++film.Count("steps");
      dist[next] = dist[cur] + 1;
      if (next == 0) {
        second = dist[next];
        bfs(0, Tone::Done, "From " + S(cur) + ", coin " + S(coin) + " reaches 0 in " + S(second) + ".");
        break;
      }
      queue.push_back(next);
      bfs(next, Tone::Change, "From " + S(cur) + ", coin " + S(coin) + " reaches " + S(next) + ": " + S(dist[next]) +
                                  " coins.");
    }
  }
  film.Shot({coins, Table("", {"top-down", "breadth first"}, {}, 1, 2,
                          [&](int, int c) { return memo_text(c ? second : first); },
                          [](int, int) { return Tone::Done; })},
            first == kImpossible ? "Done: both say " + S(amount) + " can't be made."
                                 : "Done: both say " + S(amount) + " takes " + S(first) + " coins.");
  if (answer) *answer = first;
  return film.Take();
}

// ---- knapsack: top-down over (item, room), then one row filled right to left ----

Trace FilmKnapsackVariants(const Knapsack& p, long long* answer) {
  Film film;
  const int n = static_cast<int>(p.weights.size()), cap = p.capacity;
  Grid2 memo = Blank(n, cap + 1);
  std::vector<std::string> stack;
  const auto items = Table("items", Indices(0, n - 1), {"weight", "value"}, 2, n,
                           [&](int r, int c) { return S(r ? p.values[c] : p.weights[c]); },
                           [](int, int) { return Tone::Plain; });
  const auto shot = [&](int ci, int cw, Tone tone, const std::string& caption) {
    film.Shot({items, Memo("memo: best from item i on, room w", Indices(0, cap), Indices(0, n - 1), memo, ci, cw, tone),
               Calls(stack)},
              caption);
  };
  shot(-1, -1, Tone::Plain, "Top-down: skip item i, or take it if it fits.");
  const auto top = [&](const auto& self, int i, int w) -> long long {
    ++film.Count("calls");
    if (i == n) return 0;  // and not w == 0 too, since an item that weighs nothing still fits
    if (memo[i][w] != kUnset) {
      shot(i, w, Tone::Look, "memo[" + S(i) + "][" + S(w) + "] = " + S(memo[i][w]) + ": solved before.");
      return memo[i][w];
    }
    stack.push_back(S(i) + "," + S(w));
    shot(i, w, Tone::Mark, "top(" + S(i) + ", " + S(w) + "): skip or take item " + S(i) + ".");
    long long best = self(self, i + 1, w);
    if (p.weights[i] >= 0 && p.weights[i] <= w)
      best = std::max(best, p.values[i] + self(self, i + 1, w - p.weights[i]));
    memo[i][w] = best;
    stack.pop_back();
    shot(i, w, Tone::Change, "top(" + S(i) + ", " + S(w) + ") = " + S(best) + ", into the memo.");
    return best;
  };
  const long long first = top(top, 0, cap);

  std::vector<long long> dp(static_cast<std::size_t>(cap + 1), 0);
  const auto row = [&](int lit, int from, const std::string& caption) {
    film.Shot({items, Row("one row: best value for each room", "dp", dp,
                          [&](int w) { return w == lit ? Tone::Change : w == from ? Tone::Look : Tone::Plain; })},
              caption);
  };
  row(-1, -1, "One row is enough if it is filled right to left.");
  for (int i = 0; i < n; ++i) {
    for (int w = cap; p.weights[i] >= 0 && w >= p.weights[i]; --w) {
      ++film.Count("cells");
      const long long take = dp[w - p.weights[i]] + p.values[i], keep = dp[w];
      dp[w] = std::max(keep, take);
      row(w, w - p.weights[i],
          "Item " + S(i) + ", w=" + S(w) + ": max(" + S(keep) + ", " + S(take) + ") = " + S(dp[w]) + ".");
    }
  }
  film.Shot({items, Table("", {"top-down", "one row"}, {}, 1, 2, [&](int, int c) { return S(c ? dp[cap] : first); },
                          [](int, int) { return Tone::Done; })},
            "Done: both give a best value of " + S(first) + ".");
  if (answer) *answer = first;
  return film.Take();
}

// ---- subset sum: top-down over (item, sum left), then one row right to left ----

Trace FilmSubsetSumVariants(const Subset& p, long long* answer) {
  Film film;
  const int n = static_cast<int>(p.set.size()), target = p.sum;
  Grid2 memo = Blank(n, target + 1);
  std::vector<std::string> stack;
  const auto values = Table("", Indices(0, n - 1), {"values"}, 1, n, [&](int, int c) { return S(p.set[c]); },
                            [](int, int) { return Tone::Plain; });
  const auto truth = [](long long v) { return v == kUnset ? std::string() : v ? std::string("✓") : std::string("·"); };
  const auto shot = [&](int ci, int cs, Tone tone, const std::string& caption) {
    film.Shot({values, Memo("memo: can items i.. make s?", Indices(0, target), Indices(0, n - 1), memo, ci, cs, tone,
                            +[](long long v) {
                              return v == kUnset ? std::string() : v ? std::string("✓") : std::string("·");
                            }),
               Calls(stack)},
              caption);
  };
  shot(-1, -1, Tone::Plain, "Top-down: take item i, or leave it.");
  const auto top = [&](const auto& self, int i, int sum) -> long long {
    ++film.Count("calls");
    if (sum == 0) return 1;
    if (i == n || sum < 0) return 0;
    if (memo[i][sum] != kUnset) {
      shot(i, sum, Tone::Look, "memo[" + S(i) + "][" + S(sum) + "] = " + truth(memo[i][sum]) + ": solved before.");
      return memo[i][sum];
    }
    stack.push_back(S(i) + "," + S(sum));
    shot(i, sum, Tone::Mark, "top(" + S(i) + ", " + S(sum) + "): take " + S(p.set[i]) + " or leave it.");
    const long long result = (p.set[i] >= 0 && self(self, i + 1, sum - p.set[i])) || self(self, i + 1, sum);
    memo[i][sum] = result;
    stack.pop_back();
    shot(i, sum, Tone::Change, "top(" + S(i) + ", " + S(sum) + ") = " + truth(result) + ", into the memo.");
    return result;
  };
  const long long first = top(top, 0, target);

  std::vector<long long> dp(static_cast<std::size_t>(target + 1), 0);
  dp[0] = 1;
  const auto row = [&](int lit, int from, const std::string& caption) {
    film.Shot({values, Table("one row: can some values make s?", Indices(0, target), {"dp"}, 1, target + 1,
                             [&](int, int c) { return dp[c] ? std::string("✓") : std::string("·"); },
                             [&](int, int c) {
                               return c == lit ? Tone::Change : c == from ? Tone::Look : Tone::Plain;
                             })},
              caption);
  };
  row(0, -1, "One row, right to left: dp[0] is ✓.");
  for (int i = 0; i < n; ++i) {
    for (int s = target; p.set[i] >= 0 && s >= p.set[i]; --s) {
      ++film.Count("cells");
      if (dp[s - p.set[i]] && !dp[s]) {
        dp[s] = 1;
        row(s, s - p.set[i], S(p.set[i]) + ": dp[" + S(s - p.set[i]) + "] is ✓, so dp[" + S(s) + "] is ✓.");
      } else {
        row(-1, s - p.set[i], S(p.set[i]) + ": dp[" + S(s) + "] stays " + (dp[s] ? "✓." : "·."));
      }
    }
  }
  film.Shot({values, Table("", {"top-down", "one row"}, {}, 1, 2,
                           [&](int, int c) { return (c ? dp[target] : first) ? std::string("✓") : std::string("·"); },
                           [](int, int) { return Tone::Done; })},
            first ? "Done: both say some values add up to " + S(target) + "."
                            : "Done: both say none add up to " + S(target) + ".");
  if (answer) *answer = first;
  return film.Take();
}

// ---- edit distance and LCS: top-down over suffixes, then two rows ----

namespace {

// The way both share: memo[i][j] is about a[i..] and b[j..].
template <class Step>
long long TopDownWords(Film& film, const Words& p, const std::string& title, Grid2& memo, Step step) {
  std::vector<std::string> stack;
  const auto shot = [&](int ci, int cj, Tone tone, const std::string& caption) {
    film.Shot({Memo(title, LettersOf(p.b), LettersOf(p.a), memo, ci, cj, tone), Calls(stack)}, caption);
  };
  shot(-1, -1, Tone::Plain, "Top-down from the first letters, with a memo.");
  const auto top = [&](const auto& self, int i, int j) -> long long {
    ++film.Count("calls");
    long long base = 0;
    if (step.Base(i, j, base)) return base;
    if (memo[i][j] != kUnset) {
      shot(i, j, Tone::Look, "memo[" + S(i) + "][" + S(j) + "] = " + S(memo[i][j]) + ": solved before.");
      return memo[i][j];
    }
    stack.push_back(S(i) + "," + S(j));
    shot(i, j, Tone::Mark, "top(" + S(i) + ", " + S(j) + "): " + Ch(p.a[i]) + (p.a[i] == p.b[j] ? " = " : " ≠ ") +
                               Ch(p.b[j]) + ".");
    memo[i][j] = step.Combine(i, j, [&](int a, int b) { return self(self, a, b); });
    stack.pop_back();
    shot(i, j, Tone::Change, "top(" + S(i) + ", " + S(j) + ") = " + S(memo[i][j]) + ", into the memo.");
    return memo[i][j];
  };
  return top(top, 0, 0);
}

// `edge(k)` is what row 0 and column 0 hold at k.
template <class Cell>
long long TwoRows(Film& film, const Words& p, const std::string& title, long long edge(int), Cell cell) {
  const int m = static_cast<int>(p.a.size()), n = static_cast<int>(p.b.size());
  std::vector<long long> prev(static_cast<std::size_t>(n + 1)), cur(static_cast<std::size_t>(n + 1), kUnset);
  for (int j = 0; j <= n; ++j) prev[j] = edge(j);
  std::vector<std::string> columns{"-"};
  for (char c : p.b) columns.push_back(Ch(c));
  const auto shot = [&](int i, int j, const std::string& caption) {
    film.Shot({Table(title + (i > 0 ? ", row " + Ch(p.a[i - 1]) : ""), columns, {"prev", "cur"}, 2, n + 1,
                     [&](int r, int c) { return Num(r ? cur[c] : prev[c]); },
                     [&](int r, int c) {
                       if (r == 1 && c == j) return Tone::Change;
                       if (j > 0 && ((r == 0 && (c == j || c == j - 1)) || (r == 1 && c == j - 1))) return Tone::Look;
                       return Tone::Plain;
                     })},
              caption);
  };
  shot(0, -1, "Two rows are enough: the one above, and this one.");
  for (int i = 1; i <= m; ++i) {
    std::fill(cur.begin(), cur.end(), kUnset);
    cur[0] = edge(i);
    for (int j = 1; j <= n; ++j) {
      ++film.Count("cells");
      cur[j] = cell(i, j, prev, cur);
      shot(i, j, Ch(p.a[i - 1]) + (p.a[i - 1] == p.b[j - 1] ? " = " : " ≠ ") + Ch(p.b[j - 1]) + ": cur[" + S(j) +
                     "] = " + S(cur[j]) + ".");
    }
    prev = cur;
  }
  return prev[static_cast<std::size_t>(n)];
}

// One call of each top-down: the answer at the end of a word, and how a cell is made from others.
struct EditSteps {
  const Words& p;
  int m, n;
  bool Base(int i, int j, long long& out) const {
    if (i == m) return out = n - j, true;  // the rest of b is inserted
    if (j == n) return out = m - i, true;  // the rest of a is deleted
    return false;
  }
  template <class Call>
  long long Combine(int i, int j, Call call) const {
    if (p.a[i] == p.b[j]) return call(i + 1, j + 1);
    return 1 + std::min({call(i + 1, j), call(i, j + 1), call(i + 1, j + 1)});
  }
};

struct LcsSteps {
  const Words& p;
  int m, n;
  bool Base(int i, int j, long long& out) const {
    if (i == m || j == n) return out = 0, true;
    return false;
  }
  template <class Call>
  long long Combine(int i, int j, Call call) const {
    if (p.a[i] == p.b[j]) return 1 + call(i + 1, j + 1);
    return std::max(call(i + 1, j), call(i, j + 1));
  }
};

}  // namespace

Trace FilmLevenshteinVariants(const Words& p, long long* answer) {
  Film film;
  const int m = static_cast<int>(p.a.size()), n = static_cast<int>(p.b.size());
  Grid2 memo = Blank(m, n);
  const EditSteps step{p, m, n};
  const long long first = TopDownWords(film, p, "memo: edits from a[i..] to b[j..]", memo, step);
  const long long second = TwoRows(film, p, "edits", +[](int k) -> long long { return k; },
                                   [&](int i, int j, const std::vector<long long>& prev,
                                       const std::vector<long long>& cur) {
                                     if (p.a[i - 1] == p.b[j - 1]) return prev[j - 1];
                                     return 1 + std::min({prev[j], cur[j - 1], prev[j - 1]});
                                   });
  film.Shot({Table("", {"top-down", "two rows"}, {}, 1, 2, [&](int, int c) { return S(c ? second : first); },
                   [](int, int) { return Tone::Done; })},
            "Done: both say " + S(first) + (first == 1 ? " edit." : " edits."));
  if (answer) *answer = first;
  return film.Take();
}

Trace FilmLcsVariants(const Words& p, long long* answer) {
  Film film;
  const int m = static_cast<int>(p.a.size()), n = static_cast<int>(p.b.size());
  Grid2 memo = Blank(m, n);
  const LcsSteps step{p, m, n};
  const long long first = TopDownWords(film, p, "memo: LCS of a[i..] and b[j..]", memo, step);
  const long long second = TwoRows(film, p, "LCS", +[](int) -> long long { return 0; },
                                   [&](int i, int j, const std::vector<long long>& prev,
                                       const std::vector<long long>& cur) {
                                     if (p.a[i - 1] == p.b[j - 1]) return prev[j - 1] + 1;
                                     return std::max(prev[j], cur[j - 1]);
                                   });
  film.Shot({Table("", {"top-down", "two rows"}, {}, 1, 2, [&](int, int c) { return S(c ? second : first); },
                   [](int, int) { return Tone::Done; })},
            "Done: both say the LCS has " + S(first) + (first == 1 ? " letter." : " letters."));
  if (answer) *answer = first;
  return film.Take();
}

// ---- longest increasing subsequence: top-down per end, then patience with binary search ----

Trace FilmLisVariants(const std::vector<int>& arr, long long* answer) {
  Film film;
  const int n = static_cast<int>(arr.size());
  std::vector<long long> memo(static_cast<std::size_t>(n), kUnset);
  const std::vector<long long> values(arr.begin(), arr.end());
  std::vector<std::string> stack;
  const auto shot = [&](int lit, int other, Tone tone, const std::string& caption) {
    film.Shot({Table("memo: longest run ending at i", Indices(0, n - 1), {"arr", "memo"}, 2, n,
                     [&](int r, int c) { return Num(r ? memo[c] : values[c]); },
                     [&](int, int c) { return c == lit ? tone : c == other ? Tone::Look : Tone::Plain; }),
               Calls(stack)},
              caption);
  };
  shot(-1, -1, Tone::Plain, "Top-down: the longest run ending at each value.");
  const auto ending = [&](const auto& self, int i) -> long long {
    ++film.Count("calls");
    if (memo[i] != kUnset) return memo[i];
    stack.push_back(S(i));
    shot(i, -1, Tone::Mark, "end(" + S(i) + "): extend runs of smaller values.");
    long long best = 1;
    for (int j = 0; j < i; ++j) {
      if (arr[j] < arr[i]) {
        const long long len = self(self, j) + 1;
        if (len > best) best = len;
      }
    }
    memo[i] = best;
    stack.pop_back();
    shot(i, -1, Tone::Change, "end(" + S(i) + ") = " + S(best) + ", into the memo.");
    return best;
  };
  long long first = 0;
  for (int i = 0; i < n; ++i) first = std::max(first, ending(ending, i));

  // patience: tails[k] is the smallest value that ends a run of k + 1
  std::vector<long long> tails(static_cast<std::size_t>(n), kUnset);
  int len = 0;
  const auto pile = [&](int at, int lo, int hi, int mid, Tone tone, const std::string& caption) {
    film.Shot({Table("", Indices(0, n - 1), {"arr"}, 1, n, [&](int, int c) { return Num(values[c]); },
                     [&](int, int c) { return c == at ? Tone::Mark : c < at ? Tone::Dim : Tone::Plain; }),
               Table("tails: smallest end of a run of k + 1", Indices(0, n - 1), {"tails"}, 1, n,
                     [&](int, int c) { return Num(tails[c]); },
                     [&](int, int c) {
                       if (c == mid) return tone;
                       return c >= lo && c < hi ? Tone::Look : Tone::Plain;
                     })},
              caption);
  };
  pile(-1, 0, 0, -1, Tone::Plain, "Patience: keep the smallest end of each length.");
  for (int i = 0; i < n; ++i) {
    int lo = 0, hi = len;
    while (lo < hi) {
      ++film.Count("compares");
      const int mid = lo + (hi - lo) / 2;
      const bool below = tails[mid] < arr[i];
      pile(i, lo, hi, mid, Tone::Mark,
           S(arr[i]) + ": tails[" + S(mid) + "] = " + S(tails[mid]) + (below ? " < " : " ≥ ") + S(arr[i]) +
               (below ? ", go right." : ", go left."));
      if (below) lo = mid + 1;
      else hi = mid;
    }
    tails[lo] = arr[i];
    if (lo == len) ++len;
    pile(i, 0, 0, lo, Tone::Change, "tails[" + S(lo) + "] = " + S(arr[i]) + "; runs up to " + S(len) + " long.");
  }
  film.Shot({Table("", {"top-down", "patience"}, {}, 1, 2, [&](int, int c) { return S(c ? len : first); },
                   [](int, int) { return Tone::Done; })},
            "Done: both say the longest run is " + S(first) + ".");
  if (answer) *answer = first;
  return film.Take();
}

// ---- matrix chain: top-down over (i, j) with a memo ----

Trace FilmMatrixChainVariants(const std::vector<int>& dims, long long* answer) {
  Film film;
  const int n = static_cast<int>(dims.size());
  Grid2 memo = Blank(n - 1, n - 1);  // memo[i - 1][j - 1], matrices 1 to n - 1
  std::vector<std::string> stack;
  GridPanel sizes = Table("", {}, {"sizes"}, 1, n - 1, [&](int, int c) {
    return S(dims[c]) + "×" + S(dims[c + 1]);
  }, [](int, int) { return Tone::Plain; });
  for (int c = 0; c < n - 1; ++c) sizes.columns.push_back("A" + S(c + 1));
  const auto shot = [&](int ci, int cj, Tone tone, const std::string& caption) {
    film.Shot({sizes, Memo("memo: fewest multiplications, i to j", Indices(1, n - 1), Indices(1, n - 1), memo, ci - 1,
                           cj - 1, tone),
               Calls(stack)},
              caption);
  };
  shot(-1, -1, Tone::Plain, "Top-down: try every split k, with a memo.");
  const auto top = [&](const auto& self, int i, int j) -> long long {
    ++film.Count("calls");
    if (i == j) return 0;
    if (memo[i - 1][j - 1] != kUnset) {
      shot(i, j, Tone::Look, "memo[" + S(i) + "][" + S(j) + "] = " + S(memo[i - 1][j - 1]) + ": solved before.");
      return memo[i - 1][j - 1];
    }
    stack.push_back(S(i) + ".." + S(j));
    shot(i, j, Tone::Mark, "top(" + S(i) + ", " + S(j) + "): try each split.");
    long long best = LLONG_MAX;
    for (int k = i; k < j; ++k) {
      const long long left = self(self, i, k), right = self(self, k + 1, j);
      const long long join = 1LL * dims[i - 1] * dims[k] * dims[j], cost = left + right + join;
      if (cost < best) best = cost;
    }
    memo[i - 1][j - 1] = best;
    stack.pop_back();
    shot(i, j, Tone::Change, "top(" + S(i) + ", " + S(j) + ") = " + S(best) + ", into the memo.");
    return best;
  };
  const long long result = top(top, 1, n - 1);
  shot(1, n - 1, Tone::Done, "Done: " + S(result) + " multiplications at least.");
  if (answer) *answer = result;
  return film.Take();
}

// The call tree has a level for each n, and 6 is what fits down beside the memo
Trace RecordFibonacciVariants(std::vector<int> input) { return FilmFibonacciVariants(Sized(input, 4, 6)); }
Trace RecordCoinChangeVariants(std::vector<int> input) { return FilmCoinChangeVariants(MakeCoins(input)); }
Trace RecordKnapsackVariants(std::vector<int> input) { return FilmKnapsackVariants(MakeKnapsack(input)); }
Trace RecordSubsetSumVariants(std::vector<int> input) { return FilmSubsetSumVariants(MakeSubset(input)); }
Trace RecordLevenshteinVariants(std::vector<int> input) { return FilmLevenshteinVariants(MakeWords(input)); }
Trace RecordLcsVariants(std::vector<int> input) { return FilmLcsVariants(MakeLetters(input)); }
Trace RecordLisVariants(std::vector<int> input) { return FilmLisVariants(MakeSequence(input)); }
Trace RecordMatrixChainVariants(std::vector<int> input) { return FilmMatrixChainVariants(MakeDims(input)); }

}  // namespace algoviz
