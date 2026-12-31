#include "recorders/divide/divide.hpp"

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstdio>
#include <string>

#include "recorders/film.hpp"

namespace algoviz {
namespace {

std::string S(long long v) { return std::to_string(v); }
std::string Letter(int k) { return std::string(1, static_cast<char>('A' + k)); }
std::string TwoDecimals(float v) {
  char text[32];
  std::snprintf(text, sizeof text, "%.2f", static_cast<double>(v));
  return text;
}
template <class V>
decltype(auto) At(V& v, int k) { return v[static_cast<std::size_t>(k)]; }

// Points spread out across the picture: distinct columns at least three apart.
Points Spread(const std::vector<int>& input, int n, int height) {
  auto rng = Seeded(input);
  std::vector<int> slots(14);
  for (int k = 0; k < 14; ++k) At(slots, k) = k;
  std::shuffle(slots.begin(), slots.end(), rng);
  Points points;
  for (int k = 0; k < n; ++k)
    points.emplace_back(3 * At(slots, k), static_cast<int>(rng() % static_cast<unsigned>(height + 1)));
  return points;
}

// The points as nodes where they lie, y upwards, labelled with `names`; 0, 0 is the bottom left
// corner unless a point lies left of it or below it.
GraphPanel Plot(const Points& points, const std::vector<std::string>& names, const std::vector<Tone>& tones) {
  int top = 1, right = 1, bottom = 0, left = 0;
  for (auto [x, y] : points) {
    top = std::max(top, y);
    right = std::max(right, x);
    bottom = std::min(bottom, y);
    left = std::min(left, x);
  }
  GraphPanel plot;
  for (std::size_t k = 0; k < points.size(); ++k)
    plot.nodes.push_back({names[k], (points[k].first - left) * 100 / (right - left),
                          (top - points[k].second) * 100 / (top - bottom), tones[k]});
  return plot;
}

}  // namespace

// ---- closest pair: split by x, solve each half, then check the strip along the split ----

Points MakeClosestPoints(const std::vector<int>& input) { return Spread(input, Sized(input, 6, 12), 12); }

Trace FilmClosestPair(const Points& given, float* distance_out) {
  Film film;
  Points points = given;
  std::sort(points.begin(), points.end());  // by x, as the C file's qsort does; no two share an x
  const int n = static_cast<int>(points.size());
  std::vector<std::string> names;
  for (int k = 0; k < n; ++k) names.push_back(Letter(k));
  const auto dist = [&](int a, int b) {
    const float dx = static_cast<float>(At(points, a).first) - static_cast<float>(At(points, b).first);
    const float dy = static_cast<float>(At(points, a).second) - static_cast<float>(At(points, b).second);
    return static_cast<float>(std::sqrt(static_cast<double>(dx * dx + dy * dy)));
  };
  int lo = 0, hi = n;  // the part being worked on
  int split = -1;
  std::vector<int> lit;  // in the strip, or the points tried
  std::pair<int, int> best{-1, -1}, trying{-1, -1};
  float best_d = FLT_MAX;
  const auto picture = [&](const std::string& caption) {
    std::vector<Tone> tones(points.size(), Tone::Dim);
    for (int k = lo; k < hi; ++k) At(tones, k) = split >= 0 && k >= split ? Tone::Plain : Tone::Look;
    for (int k : lit) At(tones, k) = Tone::Change;
    GraphPanel plot = Plot(points, names, tones);
    if (best.first >= 0) plot.edges.push_back({best.first, best.second, TwoDecimals(best_d), Tone::Done});
    if (trying.first >= 0 && trying != best) plot.edges.push_back({trying.first, trying.second, "", Tone::Look});
    GridPanel coords;
    coords.rows = {"x", "y"};
    coords.cells.resize(2);
    for (int k = 0; k < n; ++k) {
      coords.columns.push_back(At(names, k));
      const Tone tone = k >= lo && k < hi ? Tone::Plain : Tone::Dim;
      coords.cells[0].push_back({S(At(points, k).first), tone});
      coords.cells[1].push_back({S(At(points, k).second), tone});
    }
    film.Shot({plot, coords}, caption);
  };
  const auto span = [&](int a, int b) { return At(names, a) + "-" + At(names, b - 1); };
  const auto note = [&](int a, int b, float d) {  // remember the closest pair seen anywhere
    if (d < best_d) {
      best_d = d;
      best = {a, b};
    }
  };
  picture("Named left to right by x. Which two are closest?");
  const auto solve = [&](const auto& self, int from, int count) -> float {
    lo = from, hi = from + count, split = -1;
    lit.clear();
    trying = {-1, -1};
    if (count <= 3) {
      float min = FLT_MAX;
      std::pair<int, int> pair{-1, -1};
      for (int i = from; i < from + count; ++i)
        for (int j = i + 1; j < from + count; ++j) {
          ++film.Count("distances");
          const float d = dist(i, j);
          if (d < min) {
            min = d;
            pair = {i, j};
          }
        }
      if (pair.first >= 0) note(pair.first, pair.second, min);
      trying = pair;
      picture(span(from, from + count) + ": " + S(count) + " points, try every pair" +
              (pair.first >= 0 ? ": " + TwoDecimals(min) + "." : "."));
      return min;
    }
    const int mid = count / 2;
    const int mid_x = At(points, from + mid).first;
    split = from + mid;
    picture("Split " + span(from, from + count) + " at " + At(names, from + mid) + ": " + span(from, from + mid) +
            " and " + span(from + mid, from + count) + ".");
    const float dl = self(self, from, mid);
    const float dr = self(self, from + mid, count - mid);
    const float d = dl < dr ? dl : dr;
    lo = from, hi = from + count, split = from + mid;
    std::vector<int> strip;
    for (int i = from; i < from + count; ++i)
      if (std::fabs(static_cast<float>(At(points, i).first - mid_x)) < d) strip.push_back(i);
    lit = strip;
    trying = {-1, -1};
    std::string names_in;
    for (int k : strip) names_in += At(names, k);
    picture("d = " + TwoDecimals(d) + "; near the split: " + (strip.empty() ? "none" : names_in) + ".");
    // stripClosest: by y, each point against those above it until the gap in y reaches the best
    std::stable_sort(strip.begin(), strip.end(),
                     [&](int a, int b) { return At(points, a).second < At(points, b).second; });
    float min = d;
    std::pair<int, int> pair{-1, -1};
    for (std::size_t i = 0; i < strip.size(); ++i)
      for (std::size_t j = i + 1; j < strip.size() &&
                                  static_cast<float>(At(points, strip[j]).second - At(points, strip[i]).second) < min;
           ++j) {
        ++film.Count("distances");
        const float e = dist(strip[i], strip[j]);
        if (e < min) {
          min = e;
          pair = {std::min(strip[i], strip[j]), std::max(strip[i], strip[j])};
        }
      }
    if (pair.first >= 0) {
      note(pair.first, pair.second, min);
      trying = pair;
      picture("Across the split, " + At(names, pair.first) + At(names, pair.second) +
              " is closer: " + TwoDecimals(min) + ".");
    } else if (!strip.empty()) {
      picture("Nothing across the split beats " + TwoDecimals(d) + ".");
    }
    return d < min ? d : min;
  };
  const float d = solve(solve, 0, n);
  lo = 0, hi = n, split = -1;
  lit.clear();
  trying = {-1, -1};
  picture("Done: " + At(names, best.first) + " and " + At(names, best.second) + ", " + TwoDecimals(d) + " apart.");
  if (distance_out) *distance_out = d;
  return film.Take();
}

// ---- Karatsuba: three half-size products instead of four ----

std::pair<long long, long long> MakeFactors(const std::vector<int>& input) {
  auto rng = Seeded(input);
  const int digits = Sized(input, 2, 5);
  long long low = 1;
  for (int k = 1; k < digits; ++k) low *= 10;
  const auto pick = [&] { return low + static_cast<long long>(rng() % static_cast<unsigned long long>(9 * low)); };
  const long long x = pick();
  return {x, pick()};
}

Trace FilmKaratsuba(long long x0, long long y0, long long* product_out) {
  Film film;
  struct Frame {
    long long x, y;
    std::string z2 = "?", z1 = "?", z0 = "?", result = "";
  };
  std::vector<Frame> stack;
  const auto picture = [&](const std::string& caption) {
    // one line per call waiting, padded to one length so they line up on the left
    std::vector<std::string> lines;
    std::size_t width = 0;
    for (const Frame& f : stack) {
      std::string line = S(f.x) + " × " + S(f.y);
      line += f.result.empty() ? ": z2 " + f.z2 + ", z1 " + f.z1 + ", z0 " + f.z0 : " = " + f.result;
      lines.push_back(line);
      width = std::max(width, line.size());
    }
    GridPanel calls;
    calls.title = "calls waiting, newest last";
    for (std::size_t k = 0; k < lines.size(); ++k) {
      calls.rows.push_back(k == 0 ? "" : std::string(2 * std::min<std::size_t>(k, 4), ' ').substr(1) + "↳");
      calls.cells.push_back({{lines[k] + std::string(width - lines[k].size(), ' '),
                              k + 1 == lines.size() ? Tone::Mark : Tone::Plain}});
    }
    film.Shot({calls}, caption);
  };
  const auto digits = [](long long n) {
    int count = 0;
    if (n == 0) return 1;
    while (n > 0) {
      ++count;
      n /= 10;
    }
    return count;
  };
  const auto rec = [&](const auto& self, long long x, long long y) -> long long {
    stack.push_back({x, y});
    ++film.Count("calls");
    if (x < 10 || y < 10) {
      const long long p = x * y;
      stack.back().result = S(p);
      ++film.Count("multiplies");
      // x < 10 holds for any negative x, so a negative number is multiplied at once, never split
      picture(x < 0 || y < 0 ? S(x < 10 ? x : y) + " < 10: just multiply, " + S(p) + "."
                             : S(x) + " or " + S(y) + " is one digit: just multiply, " + S(p) + ".");
      stack.pop_back();
      return p;
    }
    const int half = std::max(digits(x), digits(y)) / 2;
    const auto power = static_cast<long long>(std::pow(10, half));
    const long long h1 = x / power, l1 = x % power, h2 = y / power, l2 = y % power;
    picture("Split at 10^" + S(half) + ": " + S(h1) + "|" + S(l1) + " and " + S(h2) + "|" + S(l2) + ".");
    const long long z0 = self(self, l1, l2);
    stack.back().z0 = S(z0);
    const long long z1 = self(self, l1 + h1, l2 + h2);
    stack.back().z1 = S(z1);
    const long long z2 = self(self, h1, h2);
    stack.back().z2 = S(z2);
    const long long p = z2 * static_cast<long long>(std::pow(10, 2 * half)) + (z1 - z2 - z0) * power + z0;
    stack.back().result = S(p);
    picture("z2·10^" + S(2 * half) + " + (z1-z2-z0)·10^" + S(half) + " + z0 = " + S(p) + ".");
    stack.pop_back();
    return p;
  };
  picture(S(x0) + " × " + S(y0) + ", by three smaller products.");
  const long long p = rec(rec, x0, y0);
  stack.push_back({x0, y0});
  stack.back().result = S(p);
  const std::string multiplies = S(film.Count("multiplies"));
  picture(film.Count("calls") == 1 ? "Done: " + S(p) + ", in one multiply."
                                   : "Done: " + S(p) + " with " + multiplies + " one-digit multiplies.");
  if (product_out) *product_out = p;
  return film.Take();
}

// ---- QuickHull: the point farthest from a line is on the hull; recurse on the two new lines ----

Points MakeHullPoints(const std::vector<int>& input) {
  auto rng = Seeded(input);
  Points points = Spread(input, Sized(input, 6, 12), 12);
  std::shuffle(points.begin(), points.end(), rng);  // the C file takes them in any order
  return points;
}

Trace FilmQuickHull(const Points& points, Points* hull_out) {
  Film film;
  const int n = static_cast<int>(points.size());
  std::vector<std::string> names;
  for (int k = 0; k < n; ++k) names.push_back(Letter(k));
  const auto cross = [&](int a, int b, int p) {
    const auto &p1 = At(points, a), &p2 = At(points, b), &q = At(points, p);
    using L = long long;  // each side widened before it is subtracted
    return (L{q.second} - p1.second) * (L{p2.first} - p1.first) - (L{p2.second} - p1.second) * (L{q.first} - p1.first);
  };
  const auto along = [&](int a, int b, int p) {  // how far along the line from a to b, unscaled
    const auto &p1 = At(points, a), &p2 = At(points, b), &q = At(points, p);
    using L = long long;
    return (L{q.first} - p1.first) * (L{p2.first} - p1.first) + (L{q.second} - p1.second) * (L{p2.second} - p1.second);
  };
  const auto side = [&](int a, int b, int p) {
    const long long v = cross(a, b, p);
    return v > 0 ? 1 : v < 0 ? -1 : 0;
  };
  std::vector<int> hull;
  int line_a = -1, line_b = -1, far = -1, which = 0;
  const auto picture = [&](const std::string& caption) {
    std::vector<Tone> tones(points.size(), Tone::Plain);
    if (line_a >= 0)
      for (int k = 0; k < n; ++k)
        if (side(line_a, line_b, k) == which) At(tones, k) = Tone::Look;
    for (int k : hull) At(tones, k) = Tone::Done;
    if (line_a >= 0) At(tones, line_a) = At(tones, line_b) = Tone::Done;
    if (far >= 0) At(tones, far) = Tone::Mark;
    GraphPanel plot = Plot(points, names, tones);
    for (std::size_t k = 1; k < hull.size(); ++k) plot.edges.push_back({hull[k - 1], hull[k], "", Tone::Done});
    if (line_a >= 0) plot.edges.push_back({line_a, line_b, "", Tone::Look});
    if (far >= 0) {
      plot.edges.push_back({line_a, far, "", Tone::Change});
      plot.edges.push_back({far, line_b, "", Tone::Change});
    }
    GridPanel order;
    order.rows = {"hull"};
    order.cells.emplace_back();
    for (int k : hull) order.cells[0].push_back({At(names, k), Tone::Done});
    if (hull.empty()) order.cells[0].push_back({"-", Tone::Dim});
    film.Shot({plot, order}, caption);
  };
  int lo = 0, hi = 0;  // the lowest of the leftmost and the highest of the rightmost: both corners
  for (int k = 1; k < n; ++k) {
    const auto &p = At(points, k), &l = At(points, lo), &h = At(points, hi);
    if (p.first < l.first || (p.first == l.first && p.second < l.second)) lo = k;
    if (p.first > h.first || (p.first == h.first && p.second > h.second)) hi = k;
  }
  if (At(points, lo) == At(points, hi)) {  // every point the same
    hull = {lo};
    picture("Done: every point is the same, so the hull is " + At(names, lo) + ".");
    if (hull_out) *hull_out = {At(points, lo)};
    return film.Take();
  }
  line_a = lo, line_b = hi, which = 0;
  picture("Leftmost " + At(names, lo) + " and rightmost " + At(names, hi) + " are on the hull.");
  const auto find = [&](const auto& self, int a, int b, int s) -> void {
    int best = -1;
    long long max = 0;
    for (int k = 0; k < n; ++k) {  // of points just as far, the one nearest a: only the ends are corners
      if (side(a, b, k) != s) continue;
      const long long d = std::abs(cross(a, b, k));
      if (d > max || (d == max && best >= 0 && along(a, b, k) < along(a, b, best))) {
        max = d;
        best = k;
      }
    }
    line_a = a, line_b = b, which = s, far = best;
    ++film.Count("lines");
    const std::string line = At(names, a) + At(names, b);
    if (best < 0) {
      hull.push_back(b);
      far = -1;
      picture("Nothing beyond " + line + ": " + At(names, b) + " goes on the hull.");
      return;
    }
    picture("Farthest beyond " + line + ": " + At(names, best) + ". Try " + At(names, a) + At(names, best) + " and " +
            At(names, best) + At(names, b) + ".");
    self(self, a, best, -side(a, best, b));
    self(self, best, b, -side(best, b, a));
  };
  find(find, lo, hi, 1);
  find(find, hi, lo, 1);
  line_a = line_b = far = -1;
  hull.push_back(hull.front());  // close the loop in the picture
  std::string names_in;
  for (std::size_t k = 0; k + 1 < hull.size(); ++k) names_in += (names_in.empty() ? "" : " ") + At(names, hull[k]);
  picture("Done: the hull is " + names_in + ".");
  hull.pop_back();
  if (hull_out) {
    hull_out->clear();
    for (int k : hull) hull_out->push_back(At(points, k));
  }
  return film.Take();
}

// ---- Strassen: seven products of half-size blocks instead of eight ----

std::pair<Square, Square> MakeSquares(const std::vector<int>& input) {
  Square a{}, b{};
  for (int k = 0; k < 16; ++k) {
    a[static_cast<std::size_t>(k / 4)][static_cast<std::size_t>(k % 4)] =
        At(input, k % static_cast<int>(input.size())) % 10;
    b[static_cast<std::size_t>(k / 4)][static_cast<std::size_t>(k % 4)] =
        At(input, (k + 16) % static_cast<int>(input.size())) / 10 % 10;
  }
  return {a, b};
}

Trace FilmStrassen(const Square& a, const Square& b, Square* product_out) {
  using Block = std::array<std::array<int, 2>, 2>;
  Film film;
  const auto block = [](const Square& m, int r, int c) {  // quadrant r, c (0 or 1)
    Block out{};
    for (int i = 0; i < 2; ++i)
      for (int j = 0; j < 2; ++j)
        out[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)] =
            m[static_cast<std::size_t>(2 * r + i)][static_cast<std::size_t>(2 * c + j)];
    return out;
  };
  const auto add = [](const Block& x, const Block& y, int sign) {
    Block out{};
    for (int i = 0; i < 2; ++i)
      for (int j = 0; j < 2; ++j)
        out[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)] =
            x[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)] +
            sign * y[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)];
    return out;
  };
  int multiplies = 0;
  // a 2 by 2 product the way strassen() does it one level down, where the blocks are single numbers
  const auto times = [&](const Block& x, const Block& y) {
    const auto v = [](const Block& m, int i, int j) {
      return m[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)];
    };
    const int m1 = (v(x, 0, 0) + v(x, 1, 1)) * (v(y, 0, 0) + v(y, 1, 1));
    const int m2 = (v(x, 1, 0) + v(x, 1, 1)) * v(y, 0, 0);
    const int m3 = v(x, 0, 0) * (v(y, 0, 1) - v(y, 1, 1));
    const int m4 = v(x, 1, 1) * (v(y, 1, 0) - v(y, 0, 0));
    const int m5 = (v(x, 0, 0) + v(x, 0, 1)) * v(y, 1, 1);
    const int m6 = (v(x, 1, 0) - v(x, 0, 0)) * (v(y, 0, 0) + v(y, 0, 1));
    const int m7 = (v(x, 0, 1) - v(x, 1, 1)) * (v(y, 1, 0) + v(y, 1, 1));
    multiplies += 7;
    return Block{{{m1 + m4 - m5 + m7, m3 + m5}, {m2 + m4, m1 - m2 + m3 + m6}}};
  };
  const Block a11 = block(a, 0, 0), a12 = block(a, 0, 1), a21 = block(a, 1, 0), a22 = block(a, 1, 1);
  const Block b11 = block(b, 0, 0), b12 = block(b, 0, 1), b21 = block(b, 1, 0), b22 = block(b, 1, 1);
  struct Product {
    const char* formula;
    std::vector<std::pair<int, int>> from_a, from_b;  // quadrants used
    Block value;
  };
  std::vector<Product> m = {
      {"M1 = (A11+A22)(B11+B22)", {{0, 0}, {1, 1}}, {{0, 0}, {1, 1}}, times(add(a11, a22, 1), add(b11, b22, 1))},
      {"M2 = (A21+A22) B11", {{1, 0}, {1, 1}}, {{0, 0}}, times(add(a21, a22, 1), b11)},
      {"M3 = A11 (B12-B22)", {{0, 0}}, {{0, 1}, {1, 1}}, times(a11, add(b12, b22, -1))},
      {"M4 = A22 (B21-B11)", {{1, 1}}, {{1, 0}, {0, 0}}, times(a22, add(b21, b11, -1))},
      {"M5 = (A11+A12) B22", {{0, 0}, {0, 1}}, {{1, 1}}, times(add(a11, a12, 1), b22)},
      {"M6 = (A21-A11)(B11+B12)", {{1, 0}, {0, 0}}, {{0, 0}, {0, 1}}, times(add(a21, a11, -1), add(b11, b12, 1))},
      {"M7 = (A12-A22)(B21+B22)", {{0, 1}, {1, 1}}, {{1, 0}, {1, 1}}, times(add(a12, a22, -1), add(b21, b22, 1))},
  };
  Square c{};
  std::vector<bool> filled(4, false);
  int shown = 0, lit_c = -1;  // products shown so far; the quadrant of C being filled
  std::vector<int> lit_m;
  std::vector<std::pair<int, int>> lit_a, lit_b;
  const auto matrix = [](const std::string& title, const Square& s, const std::vector<std::pair<int, int>>& lit,
                         const std::vector<bool>* known, int fresh) {
    GridPanel grid;
    grid.title = title;
    grid.box = 2;
    for (int r = 0; r < 4; ++r) {
      grid.cells.emplace_back();
      for (int col = 0; col < 4; ++col) {
        const int q = (r / 2) * 2 + col / 2;
        const bool on = std::find(lit.begin(), lit.end(), std::pair{r / 2, col / 2}) != lit.end();
        const bool there = !known || (*known)[static_cast<std::size_t>(q)];
        grid.cells.back().push_back({there ? S(s[static_cast<std::size_t>(r)][static_cast<std::size_t>(col)]) : "·",
                                     q == fresh       ? Tone::Change
                                     : on             ? Tone::Look
                                     : there && known ? Tone::Done
                                                      : Tone::Plain});
      }
    }
    return grid;
  };
  // A over B in one grid: beside it there is room for the products, or for C, even when the
  // numbers in A and B have two digits, as in StrassenMatrixMultiplication.c's main()
  const auto both = [&] {
    GridPanel grid = matrix("", a, lit_a, nullptr, -1);
    const GridPanel lower = matrix("", b, lit_b, nullptr, -1);
    grid.cells.insert(grid.cells.end(), lower.cells.begin(), lower.cells.end());
    grid.rows = {"A", "", "", "", "B", "", "", ""};
    return grid;
  };
  // A and B with the products while they are made, then C with the products while it is put
  // together, then A, B and C: two panels, side by side at 80 columns, but for five-digit
  // products, which put C above them
  enum class Phase { Products, Combine, Done };
  Phase phase = Phase::Products;
  const auto picture = [&](const std::string& caption) {
    GridPanel products;
    products.columns = {"11", "12", "21", "22"};
    for (int k = 0; k < shown; ++k) {
      products.rows.push_back("M" + S(k + 1));
      const Block& v = m[static_cast<std::size_t>(k)].value;
      const bool on = std::find(lit_m.begin(), lit_m.end(), k) != lit_m.end();
      const Tone tone = on ? Tone::Look : k + 1 == shown && lit_c < 0 ? Tone::Change : Tone::Plain;
      products.cells.push_back({{S(v[0][0]), tone}, {S(v[0][1]), tone}, {S(v[1][0]), tone}, {S(v[1][1]), tone}});
    }
    std::vector<Panel> panels;
    if (phase != Phase::Combine) panels.push_back(both());
    if (phase != Phase::Products) panels.push_back(matrix("C = A × B", c, {}, &filled, lit_c));
    if (phase != Phase::Done && shown) panels.push_back(products);
    film.Shot(panels, caption);
  };
  picture("Cut A and B into four 2 by 2 blocks each.");
  for (shown = 1; shown <= 7; ++shown) {
    const Product& p = m[static_cast<std::size_t>(shown - 1)];
    lit_a = p.from_a;
    lit_b = p.from_b;
    picture(std::string(p.formula) + ": 7 multiplies inside.");
  }
  shown = 7;
  lit_a.clear();
  lit_b.clear();
  const struct {
    int quadrant;
    std::vector<int> uses;
    const char* formula;
  } parts[] = {{0, {0, 3, 4, 6}, "C11 = M1 + M4 - M5 + M7."},
               {1, {2, 4}, "C12 = M3 + M5."},
               {2, {1, 3}, "C21 = M2 + M4."},
               {3, {0, 1, 2, 5}, "C22 = M1 - M2 + M3 + M6."}};
  for (int i = 0; i < 2; ++i)
    for (int j = 0; j < 2; ++j) {
      const auto v = [&](int k) {
        return m[static_cast<std::size_t>(k)].value[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)];
      };
      c[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)] = v(0) + v(3) - v(4) + v(6);
      c[static_cast<std::size_t>(i)][static_cast<std::size_t>(j + 2)] = v(2) + v(4);
      c[static_cast<std::size_t>(i + 2)][static_cast<std::size_t>(j)] = v(1) + v(3);
      c[static_cast<std::size_t>(i + 2)][static_cast<std::size_t>(j + 2)] = v(0) - v(1) + v(2) + v(5);
    }
  phase = Phase::Combine;
  for (const auto& part : parts) {
    lit_c = part.quadrant;
    lit_m = part.uses;
    filled[static_cast<std::size_t>(part.quadrant)] = true;
    picture(part.formula);
  }
  lit_c = -1;
  lit_m.clear();
  phase = Phase::Done;
  film.Count("multiplies") = multiplies;
  picture("Done: " + S(multiplies) + " multiplies; the usual way takes 64.");
  if (product_out) *product_out = c;
  return film.Take();
}

Trace RecordClosestPair(std::vector<int> input) { return FilmClosestPair(MakeClosestPoints(input)); }
Trace RecordKaratsuba(std::vector<int> input) {
  const auto [x, y] = MakeFactors(input);
  return FilmKaratsuba(x, y);
}
Trace RecordQuickHull(std::vector<int> input) { return FilmQuickHull(MakeHullPoints(input)); }
Trace RecordStrassen(std::vector<int> input) {
  const auto [a, b] = MakeSquares(input);
  return FilmStrassen(a, b);
}

}  // namespace algoviz
