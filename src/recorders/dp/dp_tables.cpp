#include <algorithm>
#include <climits>
#include <string>

#include "recorders/dp/dp.hpp"
#include "recorders/dp/table.hpp"
#include "recorders/film.hpp"

namespace algoviz {
using namespace table;

// ---- the problems ----

Coins MakeCoins(const std::vector<int>& input) {
  auto rng = Seeded(input);
  Coins p;
  p.amount = Sized(input, 6, 14);  // the variants' memo row: 4 for its name, 3 a cell, so 15 cells fill 50
  const int lowest = rng() % 3 == 0 ? 2 : 1;  // without a 1, some amounts cannot be made
  while (p.coins.size() < 3) {
    const int coin = lowest + static_cast<int>(rng() % static_cast<unsigned>(8 - lowest));
    if (std::find(p.coins.begin(), p.coins.end(), coin) == p.coins.end()) p.coins.push_back(coin);
  }
  std::sort(p.coins.begin(), p.coins.end());
  if (lowest == 1) p.coins[0] = 1;
  return p;
}

Knapsack MakeKnapsack(const std::vector<int>& input) {
  auto rng = Seeded(input);
  Knapsack p;
  const int n = Sized(input, 3, 5);
  for (int i = 0; i < n; ++i) {
    p.weights.push_back(1 + static_cast<int>(rng() % 5));
    p.values.push_back(1 + static_cast<int>(rng() % 12));
  }
  p.capacity = Sized(input, 5, 10);
  return p;
}

Subset MakeSubset(const std::vector<int>& input) {
  auto rng = Seeded(input);
  Subset p;
  const int n = Sized(input, 3, 6);
  for (int i = 0; i < n; ++i) p.set.push_back(1 + static_cast<int>(rng() % 9));
  p.sum = Sized(input, 6, 15);
  return p;
}

Words MakeWords(const std::vector<int>& input) {
  static const Words kPairs[] = {{"cat", "cut"},       {"flaw", "lawn"},     {"book", "back"},
                                 {"lead", "deal"},     {"horse", "ros"},     {"rain", "shine"},
                                 {"house", "mouse"},   {"plane", "planet"},  {"gumbo", "gambol"},
                                 {"kitten", "sitting"}, {"intent", "indent"}, {"sunday", "saturday"},
                                 {"garden", "danger"}, {"winter", "writer"}, {"orange", "arrange"}};
  auto rng = Seeded(input);
  const std::size_t longest = static_cast<std::size_t>(Sized(input, 4, 8));
  std::vector<Words> fit;
  for (const auto& pair : kPairs)
    if (pair.a.size() <= longest && pair.b.size() <= longest) fit.push_back(pair);
  return fit[rng() % fit.size()];
}

Words MakeLetters(const std::vector<int>& input) {
  auto rng = Seeded(input);
  Words p;
  for (int i = Sized(input, 4, 7); i > 0; --i) p.a += static_cast<char>('A' + rng() % 4);
  for (int i = Sized(input, 4, 8); i > 0; --i) p.b += static_cast<char>('A' + rng() % 4);
  return p;
}

std::vector<int> MakeDims(const std::vector<int>& input) {
  auto rng = Seeded(input);
  std::vector<int> dims;
  for (int i = Sized(input, 3, 6); i >= 0; --i) dims.push_back(2 + static_cast<int>(rng() % 19));
  return dims;
}

std::vector<int> MakeSequence(const std::vector<int>& input) {
  const auto n = std::min(input.size(), static_cast<std::size_t>(Sized(input, 5, 12)));
  return {input.begin(), input.begin() + static_cast<std::ptrdiff_t>(n)};
}

namespace {

// ---- Fibonacci ----

// The dp array in rows of nine, so even F(16) fits across. Both rows have the same width, so their
// columns line up.
template <class ToneOf>
std::vector<Panel> Nines(const std::vector<long long>& dp, ToneOf tone) {
  std::size_t width = 2;
  for (long long v : dp) width = std::max(width, Num(v).size());
  const auto padded = [&](std::string s) { return std::string(width - std::min(width, s.size()), ' ') + s; };
  std::vector<Panel> panels;
  for (std::size_t from = 0; from < dp.size(); from += 9) {
    GridPanel row{"", {}, {"dp"}, {{}}};
    for (std::size_t i = from; i < from + 9; ++i) {
      const bool there = i < dp.size();
      row.columns.push_back(there ? std::to_string(i) : "");
      row.cells[0].push_back({padded(there ? Num(dp[i]) : ""), there ? tone(static_cast<int>(i)) : Tone::Plain});
    }
    panels.push_back(row);
  }
  return panels;
}

}  // namespace

Trace FilmFibonacci(int n, long long* answer) {
  Film film;
  if (n < 0 || n > 92) {
    film.Shot({}, "Fibonacci index must be between 0 and 92; return -1.");
    if (answer) *answer = -1;
    return film.Take();
  }
  std::vector<long long> dp(static_cast<std::size_t>(n + 1), kUnset);
  const auto shot = [&](int now, const std::string& caption) {
    film.Shot(Nines(dp, [&](int i) {
                return i == now ? Tone::Change : now >= 2 && (i == now - 1 || i == now - 2) ? Tone::Look : Tone::Plain;
              }),
              caption);
  };
  if (n <= 1) {  // fibonacci() returns n before it makes the table
    dp[static_cast<std::size_t>(n)] = n;
    film.Shot(Nines(dp, [&](int i) { return i == n ? Tone::Done : Tone::Plain; }),
              "Done: n <= 1, so fibonacci() returns " + std::to_string(n) + " at once.");
    if (answer) *answer = n;
    return film.Take();
  }
  shot(-1, "Bottom up: dp[i] = dp[i-1] + dp[i-2].");
  dp[0] = 0;
  shot(0, "dp[0] = 0.");
  dp[1] = 1;
  shot(1, "dp[1] = 1.");
  for (int i = 2; i <= n; ++i) {
    ++film.Count("additions");
    dp[i] = dp[i - 1] + dp[i - 2];
    shot(i, "dp[" + std::to_string(i) + "] = " + Num(dp[i - 1]) + " + " + Num(dp[i - 2]) + " = " + Num(dp[i]) + ".");
  }
  film.Shot(Nines(dp, [&](int i) { return i == n ? Tone::Done : Tone::Plain; }),
            "Done: F(" + std::to_string(n) + ") = " + Num(dp[n]) + ".");
  if (answer) *answer = dp[n];
  return film.Take();
}

// ---- coin change: the fewest coins for each amount up to the one asked for ----

Trace FilmCoinChange(const Coins& p, long long* answer) {
  Film film;
  const int n = static_cast<int>(p.coins.size());
  std::vector<long long> dp(static_cast<std::size_t>(p.amount + 1), kUnset);
  const auto shot = [&](int coin, int at, int from, Tone tone, const std::string& caption) {
    GridPanel coins = Table("", {}, {"coins"}, 1, n, [&](int, int c) { return Num(p.coins[c]); },
                            [&](int, int c) { return c == coin ? Tone::Look : Tone::Plain; });
    film.Shot({coins, Row("fewest coins for each amount", "dp", dp, [&](int i) {
                 return i == at ? tone : i == from ? Tone::Look : Tone::Plain;
               })},
              caption);
  };
  dp[0] = 0;
  shot(-1, 0, -1, Tone::Change, "dp[0] = 0: no coins make 0.");
  for (int i = 1; i <= p.amount; ++i) {
    dp[i] = INT_MAX;
    const std::string here = "dp[" + std::to_string(i) + "]: coin ";
    for (int j = 0; j < n; ++j) {
      const int coin = p.coins[j];
      ++film.Count("checks");
      if (coin <= 0) {
        shot(j, i, -1, Tone::Mark, here + std::to_string(coin) + " is not positive, so skip it.");
      } else if (coin > i) {
        shot(j, i, -1, Tone::Mark, here + std::to_string(coin) + " is more than " + std::to_string(i) + ".");
      } else if (dp[i - coin] == INT_MAX) {
        shot(j, i, i - coin, Tone::Mark, here + std::to_string(coin) + " leaves " + std::to_string(i - coin) +
                                             ", which can't be made.");
      } else if (dp[i - coin] + 1 < dp[i]) {
        dp[i] = dp[i - coin] + 1;
        shot(j, i, i - coin, Tone::Change, here + std::to_string(coin) + " + dp[" + std::to_string(i - coin) +
                                               "] = " + Num(dp[i]) + " coins, best yet.");
      } else {
        shot(j, i, i - coin, Tone::Mark, here + std::to_string(coin) + " + dp[" + std::to_string(i - coin) +
                                             "] = " + Num(dp[i - coin] + 1) + ", no better.");
      }
    }
  }
  const long long result = dp[p.amount] == INT_MAX ? -1 : dp[p.amount];
  shot(-1, p.amount, -1, Tone::Done,
       result < 0 ? "Done: no mix of these coins makes " + std::to_string(p.amount) + "."
                  : "Done: " + std::to_string(p.amount) + " takes " + Num(result) + " coins.");
  if (answer) *answer = result;
  return film.Take();
}

// ---- 0/1 knapsack: dp[i][w] is the best value from the first i items in a bag that holds w ----

namespace {

GridPanel Items(const Knapsack& p, int lit) {
  const int n = static_cast<int>(p.weights.size());
  return Table("items", Indices(1, n), {"weight", "value"}, 2, n,
               [&](int r, int c) { return Num(r ? p.values[c] : p.weights[c]); },
               [&](int, int c) { return c == lit ? Tone::Look : Tone::Plain; });
}

}  // namespace

Trace FilmKnapsack(const Knapsack& p, long long* answer) {
  Film film;
  const int n = static_cast<int>(p.weights.size()), cap = p.capacity;
  std::vector<std::vector<long long>> dp(static_cast<std::size_t>(n + 1),
                                         std::vector<long long>(static_cast<std::size_t>(cap + 1), kUnset));
  const auto shot = [&](int item, int ci, int cw, std::vector<std::pair<int, int>> read, Tone tone,
                        const std::string& caption) {
    GridPanel table = Table("best value: items × room", Indices(0, cap), Indices(0, n), n + 1, cap + 1,
                            [&](int r, int c) { return Num(dp[r][c]); },
                            [&](int r, int c) {
                              if (r == ci && c == cw) return tone;
                              for (auto [rr, cc] : read)
                                if (rr == r && cc == c) return Tone::Look;
                              return Tone::Plain;
                            });
    film.Shot({Items(p, item), table}, caption);
  };
  for (int w = 0; w <= cap; ++w) dp[0][w] = 0;
  shot(-1, -1, -1, {}, Tone::Plain, "Row 0 is 0: with no items, no value.");
  for (int i = 1; i <= n; ++i) {
    const int wt = p.weights[i - 1], val = p.values[i - 1];
    for (int w = 0; w <= cap; ++w) {
      ++film.Count("cells");
      if (w == 0 && wt > 0) {  // nothing fits in no room, so the cell above comes down with the row's first shot
        dp[i][0] = dp[i - 1][0];
        continue;
      }
      const std::string item = "Item " + std::to_string(i);
      if (wt >= 0 && wt <= w) {
        const long long take = val + dp[i - 1][w - wt], leave = dp[i - 1][w];
        dp[i][w] = std::max(take, leave);
        shot(i - 1, i, w, {{i - 1, w - wt}, {i - 1, w}}, Tone::Change,
             item + " fits w=" + std::to_string(w) + ": max(" + std::to_string(val) + "+" + Num(dp[i - 1][w - wt]) +
                 ", " + Num(leave) + ") = " + Num(dp[i][w]) + ".");
      } else {
        dp[i][w] = dp[i - 1][w];
        shot(i - 1, i, w, {{i - 1, w}}, Tone::Change,
             wt < 0 ? item + " has a negative weight and is skipped."
                    : item + " (weight " + std::to_string(wt) + ") is too heavy for " + std::to_string(w) + ".");
      }
    }
  }
  shot(-1, n, cap, {}, Tone::Done, "Done: the best value is " + Num(dp[n][cap]) + ".");
  if (answer) *answer = dp[n][cap];
  return film.Take();
}

// ---- subset sum: dp[i][j] says whether some of the first i values add up to j ----

namespace {

std::string Truth(long long v) { return v == kUnset ? "" : v ? "✓" : "·"; }

}  // namespace

Trace FilmSubsetSum(const Subset& p, long long* answer) {
  Film film;
  const int n = static_cast<int>(p.set.size()), sum = p.sum;
  std::vector<std::vector<long long>> dp(static_cast<std::size_t>(n + 1),
                                         std::vector<long long>(static_cast<std::size_t>(sum + 1), kUnset));
  std::vector<std::string> rows{"-"};
  for (int v : p.set) rows.push_back(std::to_string(v));
  const auto shot = [&](int ci, int cj, std::vector<std::pair<int, int>> read, Tone tone, const std::string& caption) {
    film.Shot({Table("can the values above make j?", Indices(0, sum), rows, n + 1, sum + 1,
                     [&](int r, int c) { return Truth(dp[r][c]); },
                     [&](int r, int c) {
                       if (r == ci && c == cj) return tone;
                       for (auto [rr, cc] : read)
                         if (rr == r && cc == c) return Tone::Look;
                       return Tone::Plain;
                     })},
              caption);
  };
  for (int i = 0; i <= n; ++i) dp[i][0] = 1;
  for (int j = 1; j <= sum; ++j) dp[0][j] = 0;
  shot(-1, -1, {}, Tone::Plain, "Any set makes 0; no values make more.");
  for (int i = 1; i <= n; ++i) {
    const int v = p.set[i - 1];
    for (int j = 1; j <= sum; ++j) {
      ++film.Count("cells");
      const std::string at = "j=" + std::to_string(j);
      if (v < 0 || v > j) {
        dp[i][j] = dp[i - 1][j];
        shot(i, j, {{i - 1, j}}, Tone::Change,
             v < 0 ? std::to_string(v) + " is negative, so skip it."
                   : std::to_string(v) + " > " + std::to_string(j) + ": copy from above, " + Truth(dp[i][j]) + ".");
      } else {
        dp[i][j] = dp[i - 1][j] || dp[i - 1][j - v];
        shot(i, j, {{i - 1, j}, {i - 1, j - v}}, Tone::Change,
             at + ": above " + Truth(dp[i - 1][j]) + " or above-left " + Truth(dp[i - 1][j - v]) + " = " +
                 Truth(dp[i][j]) + ".");
      }
    }
  }
  shot(n, sum, {}, dp[n][sum] ? Tone::Done : Tone::Change,
       dp[n][sum] ? "Done: some of them add up to " + std::to_string(sum) + "."
                  : "Done: no subset adds up to " + std::to_string(sum) + ".");
  if (answer) *answer = dp[n][sum];
  return film.Take();
}

// ---- edit distance and LCS: a table over two words, a letter per row and column ----

namespace {

std::vector<std::string> Letters(const std::string& s) {
  std::vector<std::string> out{"-"};
  for (char c : s) out.push_back(Ch(c));
  return out;
}

using Grid2 = std::vector<std::vector<long long>>;

GridPanel WordTable(const std::string& title, const Words& p, const Grid2& dp, int ci, int cj,
                    const std::vector<std::pair<int, int>>& read, Tone tone) {
  const int m = static_cast<int>(p.a.size()), n = static_cast<int>(p.b.size());
  return Table(title, Letters(p.b), Letters(p.a), m + 1, n + 1, [&](int r, int c) { return Num(dp[r][c]); },
               [&](int r, int c) {
                 if (r == ci && c == cj) return tone;
                 for (auto [rr, cc] : read)
                   if (rr == r && cc == c) return Tone::Look;
                 return Tone::Plain;
               });
}

}  // namespace

Trace FilmLevenshtein(const Words& p, long long* answer) {
  Film film;
  const int m = static_cast<int>(p.a.size()), n = static_cast<int>(p.b.size());
  Grid2 dp(static_cast<std::size_t>(m + 1), std::vector<long long>(static_cast<std::size_t>(n + 1), kUnset));
  const std::string title = "edits: " + Word(p.a) + " → " + Word(p.b);
  for (int i = 0; i <= m; ++i) dp[i][0] = i;
  for (int j = 0; j <= n; ++j) dp[0][j] = j;
  film.Shot({WordTable(title, p, dp, -1, -1, {}, Tone::Plain)}, "From nothing, i letters take i edits.");
  for (int i = 1; i <= m; ++i) {
    for (int j = 1; j <= n; ++j) {
      ++film.Count("cells");
      const char x = p.a[i - 1], y = p.b[j - 1];
      if (x == y) {
        dp[i][j] = dp[i - 1][j - 1];
        film.Shot({WordTable(title, p, dp, i, j, {{i - 1, j - 1}}, Tone::Change)},
                  Ch(x) + " = " + Ch(y) + ": no edit, copy the diagonal, " + Num(dp[i][j]) + ".");
      } else {
        dp[i][j] = 1 + std::min({dp[i - 1][j - 1], dp[i - 1][j], dp[i][j - 1]});
        film.Shot({WordTable(title, p, dp, i, j, {{i - 1, j - 1}, {i - 1, j}, {i, j - 1}}, Tone::Change)},
                  Ch(x) + " ≠ " + Ch(y) + ": 1 + min(" + Num(dp[i - 1][j - 1]) + ", " + Num(dp[i - 1][j]) + ", " +
                      Num(dp[i][j - 1]) + ") = " + Num(dp[i][j]) + ".");
      }
    }
  }
  const std::string edits = Num(dp[m][n]) + (dp[m][n] == 1 ? " edit." : " edits.");
  const auto glyphs = [](const std::string& s) { return std::max<std::size_t>(2, s.size()); };  // as Word draws it
  film.Shot({WordTable(title, p, dp, m, n, {}, Tone::Done)},
            glyphs(p.a) + glyphs(p.b) + 26 <= 49 ? "Done: " + Word(p.a) + " to " + Word(p.b) + " takes " + edits
                                                 : "Done: it takes " + edits);
  if (answer) *answer = dp[m][n];
  return film.Take();
}

Trace FilmLcs(const Words& p, long long* answer) {
  Film film;
  const int m = static_cast<int>(p.a.size()), n = static_cast<int>(p.b.size());
  Grid2 dp(static_cast<std::size_t>(m + 1), std::vector<long long>(static_cast<std::size_t>(n + 1), kUnset));
  const std::string title = "LCS of " + Word(p.a) + " and " + Word(p.b);
  for (int i = 0; i <= m; ++i) dp[i][0] = 0;
  for (int j = 0; j <= n; ++j) dp[0][j] = 0;
  film.Shot({WordTable(title, p, dp, -1, -1, {}, Tone::Plain)}, "With an empty string the LCS is 0.");
  for (int i = 1; i <= m; ++i) {
    for (int j = 1; j <= n; ++j) {
      ++film.Count("cells");
      const char x = p.a[i - 1], y = p.b[j - 1];
      if (x == y) {
        dp[i][j] = dp[i - 1][j - 1] + 1;
        film.Shot({WordTable(title, p, dp, i, j, {{i - 1, j - 1}}, Tone::Change)},
                  Ch(x) + " = " + Ch(y) + ": the diagonal + 1 = " + Num(dp[i][j]) + ".");
      } else {
        dp[i][j] = std::max(dp[i - 1][j], dp[i][j - 1]);
        film.Shot({WordTable(title, p, dp, i, j, {{i - 1, j}, {i, j - 1}}, Tone::Change)},
                  Ch(x) + " ≠ " + Ch(y) + ": max(above " + Num(dp[i - 1][j]) + ", left " + Num(dp[i][j - 1]) +
                      ") = " + Num(dp[i][j]) + ".");
      }
    }
  }
  film.Shot({WordTable(title, p, dp, m, n, {}, Tone::Done)},
            "Done: the longest common subsequence has " + Num(dp[m][n]) + ".");
  if (answer) *answer = dp[m][n];
  return film.Take();
}

// ---- longest increasing subsequence: dp[i] is the longest one that ends at arr[i] ----

Trace FilmLis(const std::vector<int>& arr, long long* answer) {
  Film film;
  if (arr.empty()) {
    film.Shot({}, "Done: no values, so the longest run is 0.");
    if (answer) *answer = 0;
    return film.Take();
  }
  const int n = static_cast<int>(arr.size());
  std::vector<long long> dp(static_cast<std::size_t>(n), 1);
  const std::vector<long long> values(arr.begin(), arr.end());
  long long best = 1;
  const auto shot = [&](int i, int j, Tone tone, const std::string& caption) {
    const auto tone_of = [&](int k) { return k == i ? tone : k == j ? Tone::Look : k < i ? Tone::Plain : Tone::Dim; };
    film.Shot({Table("", Indices(0, n - 1), {"arr", "dp"}, 2, n,
                     [&](int r, int c) { return Num(r ? dp[c] : values[c]); },
                     [&](int, int c) { return tone_of(c); })},
              caption);
  };
  shot(0, -1, Tone::Plain, "Each value alone is a run of 1.");
  for (int i = 1; i < n; ++i) {
    for (int j = 0; j < i; ++j) {
      ++film.Count("compares");
      const std::string pair = std::to_string(arr[j]) + (arr[j] < arr[i] ? " < " : " ≥ ") + std::to_string(arr[i]);
      if (arr[j] < arr[i] && dp[j] + 1 > dp[i]) {
        dp[i] = dp[j] + 1;
        shot(i, j, Tone::Change, pair + ": extend its run, dp[" + std::to_string(i) + "] = " + Num(dp[i]) + ".");
      } else {
        shot(i, j, Tone::Mark, pair + (arr[j] < arr[i] ? ": no longer than " + Num(dp[i]) + "." : ": can't extend."));
      }
    }
    best = std::max(best, dp[i]);
  }
  film.Shot({Table("", Indices(0, n - 1), {"arr", "dp"}, 2, n,
                   [&](int r, int c) { return Num(r ? dp[c] : values[c]); },
                   [&](int, int c) { return dp[c] == best ? Tone::Done : Tone::Plain; })},
            "Done: the longest increasing run is " + Num(best) + ".");
  if (answer) *answer = best;
  return film.Take();
}

// ---- matrix chain: dp[i][j] is the fewest multiplications for matrices i to j ----

Trace FilmMatrixChain(const std::vector<int>& dims, long long* answer) {
  Film film;
  if (dims.size() < 2) {
    film.Shot({}, "Done: no matrices, 0 multiplications.");
    if (answer) *answer = 0;
    return film.Take();
  }
  const int n = static_cast<int>(dims.size());  // n - 1 matrices, numbered 1 to n - 1, as in the C file
  Grid2 dp(static_cast<std::size_t>(n), std::vector<long long>(static_cast<std::size_t>(n), kUnset));
  GridPanel sizes = Table("", {}, {"sizes"}, 1, n - 1, [&](int, int c) {
    return std::to_string(dims[c]) + "×" + std::to_string(dims[c + 1]);
  }, [](int, int) { return Tone::Plain; });
  for (int c = 0; c < n - 1; ++c) sizes.columns.push_back("A" + std::to_string(c + 1));
  const auto shot = [&](int ci, int cj, std::vector<std::pair<int, int>> read, Tone tone, const std::string& caption) {
    film.Shot({sizes, Table("fewest multiplications, i to j", Indices(1, n - 1), Indices(1, n - 1), n - 1, n - 1,
                            [&](int r, int c) { return Num(dp[r + 1][c + 1]); },
                            [&](int r, int c) {
                              if (r + 1 == ci && c + 1 == cj) return tone;
                              for (auto [rr, cc] : read)
                                if (rr == r + 1 && cc == c + 1) return Tone::Look;
                              return c < r ? Tone::Dim : Tone::Plain;
                            })},
              caption);
  };
  for (int i = 1; i < n; ++i) dp[i][i] = 0;
  shot(-1, -1, {}, Tone::Plain, "One matrix alone needs no multiplications.");
  for (int len = 2; len < n; ++len) {
    for (int i = 1; i < n - len + 1; ++i) {
      const int j = i + len - 1;
      dp[i][j] = INT_MAX;
      for (int k = i; k < j; ++k) {
        ++film.Count("splits");
        const long long join = 1LL * dims[i - 1] * dims[k] * dims[j];
        const long long cost = dp[i][k] + dp[k + 1][j] + join;
        const bool better = cost < dp[i][j];
        if (better) dp[i][j] = cost;
        shot(i, j, {{i, k}, {k + 1, j}}, better ? Tone::Change : Tone::Mark,
             "[" + std::to_string(i) + ".." + std::to_string(j) + "] k=" + std::to_string(k) + ": " + Num(dp[i][k]) +
                 "+" + Num(dp[k + 1][j]) + "+" + Num(join) + " = " + Num(cost) + (better ? ", best" : "") + ".");
      }
    }
  }
  shot(1, n - 1, {}, Tone::Done, "Done: " + Num(dp[1][n - 1]) + " multiplications at least.");
  if (answer) *answer = dp[1][n - 1];
  return film.Take();
}

Trace RecordFibonacci(std::vector<int> input) { return FilmFibonacci(Sized(input, 6, 16)); }
Trace RecordCoinChange(std::vector<int> input) { return FilmCoinChange(MakeCoins(input)); }
Trace RecordKnapsack(std::vector<int> input) { return FilmKnapsack(MakeKnapsack(input)); }
Trace RecordSubsetSum(std::vector<int> input) { return FilmSubsetSum(MakeSubset(input)); }
Trace RecordLevenshtein(std::vector<int> input) { return FilmLevenshtein(MakeWords(input)); }
Trace RecordLcs(std::vector<int> input) { return FilmLcs(MakeLetters(input)); }
Trace RecordLis(std::vector<int> input) { return FilmLis(MakeSequence(input)); }
Trace RecordMatrixChain(std::vector<int> input) { return FilmMatrixChain(MakeDims(input)); }

}  // namespace algoviz
