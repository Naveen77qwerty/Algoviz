// Your own problems for four of the divide and conquer programs (BinarySearch reuses the searching one).
#include "recorders/divide/divide.hpp"

#include <algorithm>
#include <string>

#include "custom/form.hpp"
#include "custom/registry.hpp"

namespace algoviz {
namespace {

std::string S(long long v) { return std::to_string(v); }
std::string Letter(std::size_t k) { return std::string(1, static_cast<char>('A' + k)); }
std::string At(const std::pair<int, int>& p) { return "(" + S(p.first) + ", " + S(p.second) + ")"; }

// "2 3, 12 30"
std::string PointsText(const Points& points) {
  std::string text = "points:";
  for (std::size_t k = 0; k < points.size(); ++k)
    text += (k ? ", " : " ") + S(points[k].first) + " " + S(points[k].second);
  return text;
}

// The points, typed as x y pairs: "2 3, 12 30". Brackets are passed over, so the C file's own
// {{2, 3}, {12, 30}} can be pasted in as it is.
std::optional<Points> ReadPoints(Form& f, std::size_t most, int lo, int hi, const std::string& why,
                                 const std::string& why_most) {
  const Form::Field* field = f.Need("points");
  if (!field) return std::nullopt;
  std::vector<Form::Token> numbers;
  for (Form::Token t : field->tokens) {
    const auto first = t.text.find_first_not_of("({["), last = t.text.find_last_not_of(")}]");
    if (first == std::string::npos || last == std::string::npos || first > last) continue;  // only brackets
    t.text = t.text.substr(first, last - first + 1);
    numbers.push_back(t);
  }
  if (numbers.size() % 2 != 0) {
    f.Refuse(numbers.back().line,
             "`" + Shown(numbers.back().text) + "` is an x with no y after it: a point is two numbers, x then y.");
    return std::nullopt;
  }
  if (numbers.size() / 2 > most) {
    f.Refuse(field->line, S(static_cast<long long>(numbers.size() / 2)) + " points is more than " +
                              S(static_cast<long long>(most)) + ": " + why_most + ".");
    return std::nullopt;
  }
  Points points;
  for (std::size_t k = 0; k + 1 < numbers.size(); k += 2) {
    const auto x = f.Number(numbers[k], lo, hi, why), y = f.Number(numbers[k + 1], lo, hi, why);
    if (x && y) points.emplace_back(*x, *y);
  }
  if (!f.Ok()) return std::nullopt;
  return points;
}

// ---- closest pair ----

constexpr std::size_t kMostClosest = 12;  // a column each in the table of x and y

Outcome RunClosest(const std::string& text) {
  Form f(text, {{"points", "the points, each an x then a y: 2 3, 12 30"}});
  const auto points = ReadPoints(f, kMostClosest, -99, 999,
                                 "x and y are written in a table under the picture, "
                                 "three places wide at most",
                                 "the table of x and y under the picture has a column for each, and 12 fit");
  if (points && points->size() < 2)
    f.Refuse(f.Find("points")->line,
             (points->empty() ? std::string("No points make") : "1 point makes") +
                 " no pair: bruteForce() would return FLT_MAX, and main() would print The smallest distance is "
                 "340282346638528859811704183484516925440.0000.");
  if (!points || !f.Ok()) return f.Refused();
  const int line = f.Find("points")->line;
  Points sorted = *points;  // named A, B, ... in this order, as the picture names them
  std::sort(sorted.begin(), sorted.end());
  for (std::size_t k = 1; k < sorted.size(); ++k)
    if (sorted[k] == sorted[k - 1]) {
      f.Note(line, Letter(k - 1) + " and " + Letter(k) + " are the same point, " + At(sorted[k]) +
                       ": the closest pair is 0 apart, and one is drawn over the other.");
      break;
    }
  for (std::size_t k = 1; k < sorted.size(); ++k)
    if (sorted[k].first == sorted[k - 1].first && sorted[k] != sorted[k - 1]) {
      f.Note(line, Letter(k - 1) + " and " + Letter(k) + " share x = " + S(sorted[k].first) +
                       ". compareX() calls them equal, so qsort() may put either first; here the lower y comes "
                       "first. The distance comes out the same.");
      break;
    }
  return f.Run(FilmClosestPair(*points));
}

std::string ClosestText(const std::vector<int>& input) { return PointsText(MakeClosestPoints(input)); }

std::vector<Example> ClosestExamples() {
  return {
      {"ClosestPairOfPoints.c's own points", "points: 2 3, 12 30, 40 50, 5 1, 12 10, 3 4"},
      {"the C's own array, pasted in", "points: {{2, 3}, {12, 30}, {40, 50}, {5, 1}, {12, 10}, {3, 4}}"},
      {"the closest pair straddles the split", "points: 0 0, 10 10, 19 0, 21 0, 30 10, 40 0"},
      {"two points", "points: 0 0, 3 4"},
      {"three points: no split, every pair", "points: 0 0, 30 5, 9 12"},
      {"the same point twice: 0 apart", "points: 5 5, 1 9, 5 5, 8 2"},
      {"points sharing an x", "points: 4 0, 4 7, 4 3, 9 9, 0 5"},
      {"all on one line", "points: 0 0, 10 0, 25 0, 31 0, 50 0"},
      {"below and left of 0", "points: -50 -20, 30 40, -10 5, 0 -7, 25 33"},
      {"12 points: the most", "points: 0 0, 90 10, 15 70, 40 40, 75 85, 5 30, 60 5, 99 99, 30 95, 50 60, 85 45, 20 15"},
      {"one point (refused)", "points: 3 4"},
      {"13 points (refused)", "points: 0 0, 1 1, 2 2, 3 3, 4 4, 5 5, 6 6, 7 7, 8 8, 9 9, 10 10, 11 11, 12 12"},
      {"an x without its y (refused)", "points: 2 3, 12"}};
}

// ---- Karatsuba ----

constexpr int kMostFactor = 99999;  // 5 digits

Outcome RunKaratsuba(const std::string& text) {
  Form f(text, {{"x", "the first number"}, {"y", "the second number"}});
  const std::string why =
      "each call waiting is a line across the picture, and 5 digits fit. Karatsuba.c itself "
      "takes up to 9 before x * y could pass a long long";
  const auto x = f.Int("x", -kMostFactor, kMostFactor, why);
  const auto y = f.Int("y", -kMostFactor, kMostFactor, why);
  if (!f.Ok()) return f.Refused();
  for (const auto& [key, v] : {std::pair{"x", *x}, std::pair{"y", *y}})
    if (v < 0) {
      f.Note(f.Find(key)->line, S(v) +
                                    " is below 10, so karatsuba() returns x * y at once: a negative number is "
                                    "never split, though the product is still right.");
      break;
    }
  return f.Run(FilmKaratsuba(*x, *y));
}

std::string KaratsubaText(const std::vector<int>& input) {
  const auto [x, y] = MakeFactors(input);
  return "x: " + S(x) + "\ny: " + S(y);
}

std::vector<Example> KaratsubaExamples() {
  return {{"Karatsuba.c's own numbers", "x: 1234\ny: 5678"},
          {"one digit: no split", "x: 7\ny: 8"},
          {"lengths that differ", "x: 12345\ny: 67"},
          {"zeros in the middle", "x: 10001\ny: 10001"},
          {"the largest: 99999 × 99999", "x: 99999\ny: 99999"},
          {"a negative number: multiplied at once", "x: -1234\ny: 5678"},
          {"times 0", "x: 0\ny: 99999"},
          {"6 digits (refused)", "x: 123456\ny: 2"},
          {"a decimal (refused)", "x: 12.5\ny: 4"}};
}

// ---- QuickHull ----

constexpr std::size_t kMostHull = 15;  // the last caption names the hull's points in one line

long long Cross(const std::pair<int, int>& a, const std::pair<int, int>& b, const std::pair<int, int>& p) {
  return static_cast<long long>(p.second - a.second) * (b.first - a.first) -
         static_cast<long long>(b.second - a.second) * (p.first - a.first);
}

// Whether p lies on the segment from a to b, ends included.
bool OnSegment(const std::pair<int, int>& a, const std::pair<int, int>& b, const std::pair<int, int>& p) {
  return Cross(a, b, p) == 0 && std::min(a.first, b.first) <= p.first && p.first <= std::max(a.first, b.first) &&
         std::min(a.second, b.second) <= p.second && p.second <= std::max(a.second, b.second);
}

Outcome RunHull(const std::string& text) {
  Form f(text, {{"points", "the points, each an x then a y: 0 3, 1 1"}});
  const auto points = ReadPoints(f, kMostHull, -9999, 9999,
                                 "sideOfLine() multiplies two differences in an int, "
                                 "and 4 digits keep that from overflowing",
                                 "the last picture names the points of the hull in one line, and 15 fit");
  if (points && points->size() < 3)
    f.Refuse(f.Find("points")->line, S(static_cast<long long>(points->size())) +
                                         (points->size() == 1 ? " point" : " points") +
                                         ": quickHull() prints Convex hull requires at least 3 points and stops.");
  if (!points || !f.Ok()) return f.Refused();
  const Points& p = *points;
  const int line = f.Find("points")->line;
  Points hull;
  Trace trace = FilmQuickHull(p, &hull);
  // A point as the picture names it: the letter of the first point there, as quickHull() keeps the first.
  const auto name = [&](const std::pair<int, int>& q) {
    return Letter(static_cast<std::size_t>(std::find(p.begin(), p.end(), q) - p.begin()));
  };
  std::size_t lo = 0, hi = 0;  // as quickHull() picks them: the first with the smallest x, and the largest
  for (std::size_t k = 1; k < p.size(); ++k) {
    if (p[k].first < p[lo].first) lo = k;
    if (p[k].first > p[hi].first) hi = k;
  }
  if (p[lo].first == p[hi].first) {  // every point has the same x
    const auto [low, high] =
        std::minmax_element(p.begin(), p.end(), [](const auto& a, const auto& b) { return a.second < b.second; });
    if (*low == *high) {
      f.Note(line, "Every point is " + At(p[0]) +
                       ", so the leftmost and the rightmost are the same, A, and "
                       "quickHull() prints it twice.");
    } else {
      std::string missed;
      for (const auto& end : {*low, *high})
        if (end != p[0]) missed += (missed.empty() ? "" : " and ") + name(end);
      const bool both = *low != p[0] && *high != p[0];
      f.Note(line, "Every point has x = " + S(p[0].first) +
                       ", so the leftmost and the rightmost are both A. "
                       "findHull() looks beyond the line from A to A, finds nothing, and prints A twice: it missed " +
                       missed + (both ? ", the two ends." : ", the other end."));
    }
    return f.Run(std::move(trace));
  }
  const bool line_up = std::all_of(p.begin(), p.end(), [&](const auto& q) { return Cross(p[lo], p[hi], q) == 0; });
  if (line_up) {
    f.Note(line, "Every point is on one line, so the hull is just its two ends, " + name(p[hi]) + " and " +
                     name(p[lo]) + ".");
  } else {
    const std::size_t n = hull.size();
    for (std::size_t k = 0; k < n; ++k) {  // a point printed as if a corner, on a straight edge
      const auto &before = hull[(k + n - 1) % n], &at = hull[k], &after = hull[(k + 1) % n];
      if (Cross(before, after, at) != 0) continue;
      const bool end = at == p[lo] || at == p[hi];
      f.Note(line, name(at) + " is on the straight edge from " + name(before) + " to " + name(after) +
                       ", not a corner, yet quickHull() prints it: it came first of the points " +
                       (!end          ? "just as far from the line."
                        : at == p[lo] ? "with the smallest x, " + S(at.first) + "."
                                      : "with the largest x, " + S(at.first) + "."));
      break;
    }
    for (const auto& q : p) {  // a point on an edge, left out
      if (std::find(hull.begin(), hull.end(), q) != hull.end()) continue;
      std::size_t k = 0;
      while (k < n && !OnSegment(hull[k], hull[(k + 1) % n], q)) ++k;
      if (k == n) continue;
      f.Note(line, name(q) + " is on the edge from " + name(hull[k]) + " to " + name(hull[(k + 1) % n]) +
                       ", but sideOfLine() gives it 0, neither side, so quickHull() leaves it out.");
      break;
    }
  }
  for (std::size_t i = 0; i < p.size(); ++i)
    for (std::size_t j = i + 1; j < p.size(); ++j)
      if (p[i] == p[j]) {
        f.Note(line,
               Letter(i) + " and " + Letter(j) + " are the same point, " + At(p[i]) + ": one is drawn over the other.");
        return f.Run(std::move(trace));
      }
  return f.Run(std::move(trace));
}

std::string HullText(const std::vector<int>& input) { return PointsText(MakeHullPoints(input)); }

std::vector<Example> HullExamples() {
  return {{"QuickHull.c's own points", "points: 0 3, 1 1, 2 2, 4 4, 0 0, 1 2, 3 1, 3 3"},
          {"every point a corner", "points: 50 0, 90 30, 80 80, 20 80, 10 30"},
          {"a point on an edge, left out", "points: 0 0, 2 0, 4 0, 2 3"},
          {"a point on an edge, kept: the first leftmost", "points: 0 2, 0 0, 0 4, 4 0, 4 4"},
          {"a point on an edge, kept: the first farthest", "points: 0 0, 4 0, 2 4, 1 4, 3 4"},
          {"all on one line", "points: 0 0, 2 1, 4 2, 6 3"},
          {"every x the same: wrong answer", "points: 3 5, 3 0, 3 9"},
          {"the same point twice", "points: 0 0, 6 0, 3 5, 3 5, 3 2"},
          {"below and left of 0", "points: -40 -10, 25 -30, 10 35, -20 20, 0 0, 30 15"},
          {"15 points: the most",
           "points: 50 0, 79 10, 97 35, 97 65, 79 90, 50 100, 21 90, 3 65, 3 35, 21 10, 50 50, 30 40, 70 60, 40 70, "
           "60 30"},
          {"2 points (refused)", "points: 0 0, 5 5"},
          {"16 points (refused)",
           "points: 0 0, 1 5, 2 1, 3 8, 4 2, 5 9, 6 3, 7 7, 8 0, 9 6, 10 4, 11 9, 12 1, 13 5, 14 8, 15 2"},
          {"past 4 digits (refused)", "points: 0 0, 20000 0, 0 20000"}};
}

// ---- Strassen ----

constexpr int kSide = 4;  // main()'s n

std::string MatrixText(const char* key, const Square& m) {
  std::string text = std::string(key) + ":";
  for (const auto& row : m) {
    text += "\n";
    for (std::size_t k = 0; k < row.size(); ++k) text += (k ? " " : "") + S(row[k]);
  }
  return text;
}

// Why an n by n matrix other than 4 by 4 is not drawn, or "" for 4.
std::string SideReason(int n) {
  int odd = n;
  while (odd % 2 == 0) odd /= 2;
  if (odd > 1) {
    const std::string left_out = S(odd) + " / 2 = " + S(odd / 2) + " leaves ";
    return S(n) + " is not a power of 2: strassen() halves n each time" +
           (odd == n ? ", and " + left_out + "row " + S(n - 1) + " and column " + S(n - 1) + " out"
                     : ". Halving " + S(n) + " comes to " + S(odd) + ", and " + left_out +
                           "a row and a column of each block out") +
           ": those cells of the result are never set, and C prints whatever malloc() left there.";
  }
  if (n < kSide)
    return "The picture draws main()'s n = 4, cut into 2 by 2 blocks. strassen() takes " + S(n) + " by " + S(n) +
           " too: to see it here, put A and B in the top-left corners of 4 by 4 grids of zeros, and the top-left "
           "corner of C is their product.";
  if (n > kSide)
    return S(n) + " by " + S(n) +
           " is more than the picture holds: it draws main()'s n = 4, A and B cut into 2 by 2 "
           "blocks.";
  return "";
}

Outcome RunStrassen(const std::string& text) {
  Form f(text, {{"a", "matrix A, a row a line: 1 2 3 4"}, {"b", "matrix B, a row a line"}});
  std::vector<std::optional<std::vector<std::vector<int>>>> read;
  for (const char* key : {"a", "b"}) {
    auto rows = f.Rows(key, -9, 99, "A and B are drawn two places wide, so the products still fit beside them", 8, 8,
                       "and the picture draws main()'s 4 by 4");
    if (rows && rows->size() != rows->front().size()) {
      f.Refuse(f.Find(key)->line, std::string(key[0] == 'a' ? "A" : "B") + " is " +
                                      S(static_cast<long long>(rows->size())) + (rows->size() == 1 ? " row" : " rows") +
                                      " of " + S(static_cast<long long>(rows->front().size())) +
                                      ": strassen() takes n by n matrices, as many rows as columns.");
      rows.reset();
    }
    read.push_back(rows);
  }
  const auto &a = read[0], &b = read[1];
  if (a && b && a->size() != b->size()) {
    f.Refuse(f.Find("b")->line, "A is " + S(static_cast<long long>(a->size())) + " by " +
                                    S(static_cast<long long>(a->size())) + " but B is " +
                                    S(static_cast<long long>(b->size())) + " by " +
                                    S(static_cast<long long>(b->size())) + ": strassen(a, b, n) takes one n for both.");
  } else if (a && b) {
    const std::string why = SideReason(static_cast<int>(a->size()));
    if (!why.empty()) f.Refuse(f.Find("a")->line, why);
  }
  if (!f.Ok()) return f.Refused();
  Square sa{}, sb{};
  for (std::size_t i = 0; i < kSide; ++i)
    for (std::size_t j = 0; j < kSide; ++j) {
      sa[i][j] = (*a)[i][j];
      sb[i][j] = (*b)[i][j];
    }
  return f.Run(FilmStrassen(sa, sb));
}

std::string StrassenText(const std::vector<int>& input) {
  const auto [a, b] = MakeSquares(input);
  return MatrixText("a", a) + "\n" + MatrixText("b", b);
}

std::vector<Example> StrassenExamples() {
  return {
      {"StrassenMatrixMultiplication.c's own matrices",
       "a:\n1 2 3 4\n5 6 7 8\n9 10 11 12\n13 14 15 16\nb:\n16 15 14 13\n12 11 10 9\n8 7 6 5\n4 3 2 1"},
      {"times the identity: A again",
       "a:\n1 2 3 4\n5 6 7 8\n9 10 11 12\n13 14 15 16\nb:\n1 0 0 0\n0 1 0 0\n0 0 1 0\n0 0 0 1"},
      {"a 2 by 2, padded with zeros", "a:\n1 2 0 0\n3 4 0 0\n0 0 0 0\n0 0 0 0\nb:\n5 6 0 0\n7 8 0 0\n0 0 0 0\n0 0 0 0"},
      {"negative numbers",
       "a:\n-9 2 0 7\n3 -1 4 -5\n0 6 -2 1\n8 -3 5 -9\nb:\n2 -4 1 0\n-6 3 -9 5\n1 0 -2 8\n-3 7 4 -1"},
      {"the widest numbers",
       "a:\n99 99 99 99\n99 99 99 99\n99 99 99 99\n99 99 99 99\nb:\n99 -9 99 -9\n-9 99 -9 99\n99 -9 99 -9\n-9 99 -9 "
       "99"},
      {"3 by 3 (refused)", "a:\n1 2 3\n4 5 6\n7 8 9\nb:\n9 8 7\n6 5 4\n3 2 1"},
      {"2 by 2 (refused)", "a:\n1 2\n3 4\nb:\n5 6\n7 8"},
      {"not square (refused)", "a:\n1 2 3 4\n5 6 7 8\nb:\n1 2\n3 4\n5 6\n7 8"},
      {"A and B of different sizes (refused)", "a:\n1 2 3 4\n5 6 7 8\n9 10 11 12\n13 14 15 16\nb:\n1 2\n3 4"},
      {"100 (refused)", "a:\n100 0 0 0\n0 1 0 0\n0 0 1 0\n0 0 0 1\nb:\n1 0 0 0\n0 1 0 0\n0 0 1 0\n0 0 0 1"}};
}

}  // namespace

void AddDivideAndConquer(Customs& all) {
  const std::string d = "Algorithms/DivideAndConquer/";
  all[d + "ClosestPairOfPoints"] = {"points: x y pairs, 2 to 12, each -99 to 999: 2 3, 12 30", ClosestText, RunClosest,
                                    ClosestExamples()};
  all[d + "Karatsuba"] = {"x, y: whole numbers of up to 5 digits", KaratsubaText, RunKaratsuba, KaratsubaExamples()};
  all[d + "QuickHull"] = {"points: x y pairs, 3 to 15, each -9999 to 9999: 0 3, 1 1", HullText, RunHull,
                          HullExamples()};
  all[d + "StrassenMatrixMultiplication"] = {"a, b: 4 rows of 4 numbers each, -9 to 99", StrassenText, RunStrassen,
                                             StrassenExamples()};
}

}  // namespace algoviz
