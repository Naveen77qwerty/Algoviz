#include <gtest/gtest.h>

#include <algorithm>
#include <random>
#include <set>
#include <regex>
#include <string>
#include <vector>

#include "capture.hpp"
#include "core/input.hpp"
#include "fits.hpp"
#include "recorders/divide/divide.hpp"

// Your divide and conquer files, renamed per file so they can all be linked (see tests/CMakeLists.txt).
extern "C" {
struct FloatPoint {
  float x, y;
};
float cp_closestPair(FloatPoint points[], int n);
long long kar_karatsuba(long long x, long long y);
struct IntPoint {
  int x, y;
};
void qh_quickHull(IntPoint points[], int n);
int** str_allocMatrix(int n);
void str_freeMatrix(int** m, int n);
int** str_strassen(int** a, int** b, int n);
}

namespace algoviz {
namespace {

std::vector<std::vector<int>> Inputs() {
  std::vector<std::vector<int>> all;
  for (std::uint32_t seed = 1; seed <= 60; ++seed)
    all.push_back(
        MakeInput(seed % 3 ? InputKind::Random : InputKind::FewUnique, 4 + static_cast<int>(seed % 12) * 4, seed));
  return all;
}

std::vector<int> Numbers(const std::string& text) {
  std::vector<int> out;
  const std::regex number("-?[0-9]+");
  for (auto it = std::sregex_iterator(text.begin(), text.end(), number); it != std::sregex_iterator(); ++it)
    out.push_back(std::stoi(it->str()));
  return out;
}

TEST(DivideAndConquer, ClosestPairMatchesYourCode) {
  for (const auto& input : Inputs()) {
    const Points points = MakeClosestPoints(input);
    float ours = 0;
    FilmClosestPair(points, &ours);
    std::vector<FloatPoint> theirs;
    for (auto [x, y] : points) theirs.push_back({static_cast<float>(x), static_cast<float>(y)});
    EXPECT_EQ(ours, cp_closestPair(theirs.data(), static_cast<int>(theirs.size())));
  }
}

TEST(DivideAndConquer, KaratsubaMatchesYourCode) {
  for (const auto& input : Inputs()) {
    const auto [x, y] = MakeFactors(input);
    long long ours = 0;
    FilmKaratsuba(x, y, &ours);
    EXPECT_EQ(ours, kar_karatsuba(x, y));
    EXPECT_EQ(ours, x * y);
  }
}

TEST(DivideAndConquer, QuickHullMatchesYourCode) {
  for (const auto& input : Inputs()) {
    const Points points = MakeHullPoints(input);
    Points ours;
    FilmQuickHull(points, &ours);
    std::vector<IntPoint> theirs;
    for (auto [x, y] : points) theirs.push_back({x, y});
    std::vector<int> flat;
    for (auto [x, y] : ours) flat.insert(flat.end(), {x, y});
    EXPECT_EQ(flat, Numbers(Captured([&] { qh_quickHull(theirs.data(), static_cast<int>(theirs.size())); })));
  }
}

TEST(DivideAndConquer, StrassenMatchesYourCode) {
  for (const auto& input : Inputs()) {
    const auto [a, b] = MakeSquares(input);
    Square ours{};
    FilmStrassen(a, b, &ours);
    int** ca = str_allocMatrix(4);
    int** cb = str_allocMatrix(4);
    for (int i = 0; i < 4; ++i)
      for (int j = 0; j < 4; ++j) {
        ca[i][j] = a[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)];
        cb[i][j] = b[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)];
      }
    int** cc = str_strassen(ca, cb, 4);
    for (int i = 0; i < 4; ++i)
      for (int j = 0; j < 4; ++j) EXPECT_EQ(ours[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)], cc[i][j]);
    str_freeMatrix(ca, 4);
    str_freeMatrix(cb, 4);
    str_freeMatrix(cc, 4);
  }
}

TEST(DivideAndConquer, StrassenPadsNonPowerOfTwoMatrices) {
  for (int n : {1, 3, 5, 6, 7}) {
    int** a = str_allocMatrix(n);
    int** b = str_allocMatrix(n);
    for (int i = 0; i < n; ++i)
      for (int j = 0; j < n; ++j) {
        a[i][j] = (i * 3 + j * 2) % 7 - 3;
        b[i][j] = (i * 2 - j * 3) % 5;
      }
    int** product = str_strassen(a, b, n);
    for (int i = 0; i < n; ++i)
      for (int j = 0; j < n; ++j) {
        int expected = 0;
        for (int k = 0; k < n; ++k) expected += a[i][k] * b[k][j];
        EXPECT_EQ(product[i][j], expected) << "n=" << n << ", row=" << i << ", column=" << j;
      }
    str_freeMatrix(a, n);
    str_freeMatrix(b, n);
    str_freeMatrix(product, n);
  }
}

// Every picture of the film fits the screen, and its captions are sound.
void ExpectFits(const Trace& trace) {
  std::string why;
  for (const Scene& scene : trace.scenes) ASSERT_TRUE(Fits(scene, &why)) << scene.caption << "\n" << why;
  EXPECT_EQ(BadCaption(trace), "");
}

// n points from lo to hi; a small range gives points that share an x, or a spot.
Points Scattered(std::mt19937& rng, int n, int lo, int hi) {
  Points points;
  for (int k = 0; k < n; ++k)
    points.emplace_back(lo + static_cast<int>(rng() % static_cast<unsigned>(hi - lo + 1)),
                        lo + static_cast<int>(rng() % static_cast<unsigned>(hi - lo + 1)));
  return points;
}

TEST(DivideAndConquer, ClosestPairMatchesYourCodeOnAnyPoints) {
  std::mt19937 rng(41);
  int shared_x = 0, same_spot = 0;
  for (int round = 0; round < 150; ++round) {
    const int n = 2 + round % 11;
    const Points points = round % 3 == 0 ? Scattered(rng, n, 0, 3) : round % 3 == 1 ? Scattered(rng, n, -99, 999)
                                                                                     : Scattered(rng, n, -99, 99);
    float ours = 0;
    const Trace trace = FilmClosestPair(points, &ours);
    std::vector<FloatPoint> theirs;
    for (auto [x, y] : points) theirs.push_back({static_cast<float>(x), static_cast<float>(y)});
    ASSERT_EQ(ours, cp_closestPair(theirs.data(), n));
    ExpectFits(trace);
    Points sorted = points;
    std::sort(sorted.begin(), sorted.end());
    for (std::size_t k = 1; k < sorted.size(); ++k) {
      shared_x += sorted[k].first == sorted[k - 1].first && sorted[k] != sorted[k - 1];
      same_spot += sorted[k] == sorted[k - 1];
    }
  }
  EXPECT_GT(shared_x, 0);
  EXPECT_GT(same_spot, 0);
}

TEST(DivideAndConquer, KaratsubaMatchesYourCodeOnAnyNumbers) {
  std::vector<long long> some = {0, 1, 9, 10, 11, 99, 100, 101, 999, 1000, 9999, 10000, 10001, 54321, 99999};
  for (std::size_t k = 0, n = some.size(); k < n; ++k) some.push_back(-some[k]);
  std::mt19937 rng(43);
  for (int k = 0; k < 40; ++k) some.push_back(static_cast<long long>(rng() % 199999) - 99999);
  for (std::size_t i = 0; i < some.size(); ++i)
    for (std::size_t j = 0; j < some.size(); ++j) {
      const long long x = some[i], y = some[j];
      long long ours = 0;
      const Trace trace = FilmKaratsuba(x, y, &ours);
      ASSERT_EQ(ours, kar_karatsuba(x, y)) << x << " × " << y;
      ASSERT_EQ(ours, x * y);
      EXPECT_EQ(trace.scenes.back().caption.ends_with(", in one multiply."), x < 10 || y < 10) << x << " × " << y;
      if (i < 30 && j < 30 && (i + j) % 3 == 0) ExpectFits(trace);  // drawing is slow: the picked numbers, often
    }
}

// The corners of the hull, worked out another way (Andrew's monotone chain), with no point on a
// straight edge: what a right answer must hold, whatever order it comes in.
std::set<std::pair<int, int>> Corners(Points p) {
  std::sort(p.begin(), p.end());
  p.erase(std::unique(p.begin(), p.end()), p.end());
  if (p.size() < 3) return {p.begin(), p.end()};
  const auto cross = [](const auto& o, const auto& a, const auto& b) {
    return static_cast<long long>(a.first - o.first) * (b.second - o.second) -
           static_cast<long long>(a.second - o.second) * (b.first - o.first);
  };
  Points chain(2 * p.size());
  std::size_t k = 0;
  for (std::size_t i = 0; i < p.size(); ++i) {  // lower, then upper
    while (k >= 2 && cross(chain[k - 2], chain[k - 1], p[i]) <= 0) --k;
    chain[k++] = p[i];
  }
  for (std::size_t i = p.size() - 1, t = k + 1; i-- > 0;) {
    while (k >= t && cross(chain[k - 2], chain[k - 1], p[i]) <= 0) --k;
    chain[k++] = p[i];
  }
  return {chain.begin(), chain.begin() + static_cast<long>(k - 1)};
}

TEST(DivideAndConquer, QuickHullMatchesYourCodeOnAnyPoints) {
  std::mt19937 rng(47);
  int one_x = 0;
  for (int round = 0; round < 130; ++round) {
    const int n = 3 + round % 13;
    Points points = round % 3 == 0 ? Scattered(rng, n, 0, 4) : Scattered(rng, n, -9999, 9999);
    if (round % 10 == 0)
      for (auto& p : points) p.first = 7;  // every point at one x
    if (round % 20 == 5)
      for (auto& p : points) p = points[0];  // every point the same
    one_x += std::all_of(points.begin(), points.end(), [&](const auto& p) { return p.first == points[0].first; });
    Points ours;
    const Trace trace = FilmQuickHull(points, &ours);
    std::vector<IntPoint> theirs;
    for (auto [x, y] : points) theirs.push_back({x, y});
    std::vector<int> flat;
    for (auto [x, y] : ours) flat.insert(flat.end(), {x, y});
    ASSERT_EQ(flat, Numbers(Captured([&] { qh_quickHull(theirs.data(), n); })));
    // every corner once, and nothing else: no point twice, none on a straight edge
    const std::set<std::pair<int, int>> got(ours.begin(), ours.end());
    ASSERT_EQ(got.size(), ours.size()) << "a point twice, round " << round;
    ASSERT_EQ(got, Corners(points)) << "round " << round;
    ExpectFits(trace);
  }
  EXPECT_GT(one_x, 0);
}

TEST(DivideAndConquer, StrassenMatchesYourCodeOnAnyMatrices) {
  std::mt19937 rng(53);
  for (int round = 0; round < 60; ++round) {
    Square a{}, b{};
    for (Square* m : {&a, &b})
      for (auto& row : *m)
        for (int& v : row)
          v = round % 2 ? (rng() % 2 ? -9 : 99) : -9 + static_cast<int>(rng() % 109);  // the ends, or anything
    Square ours{};
    const Trace trace = FilmStrassen(a, b, &ours);
    int** ca = str_allocMatrix(4);
    int** cb = str_allocMatrix(4);
    for (std::size_t i = 0; i < 4; ++i)
      for (std::size_t j = 0; j < 4; ++j) {
        ca[i][j] = a[i][j];
        cb[i][j] = b[i][j];
      }
    int** cc = str_strassen(ca, cb, 4);
    for (std::size_t i = 0; i < 4; ++i)
      for (std::size_t j = 0; j < 4; ++j) EXPECT_EQ(ours[i][j], cc[i][j]);
    str_freeMatrix(ca, 4);
    str_freeMatrix(cb, 4);
    str_freeMatrix(cc, 4);
    ExpectFits(trace);
  }
}

TEST(DivideAndConquer, PointsLeftOfOrBelowZeroStayInThePicture) {
  std::mt19937 rng(59);
  for (int round = 0; round < 200; ++round) {
    const Points points = Scattered(rng, 3 + round % 10, round % 2 ? -9999 : -99, round % 4 < 2 ? -1 : 999);
    for (const Trace& trace : {FilmClosestPair(points), FilmQuickHull(points)}) {
      const auto& plot = std::get<GraphPanel>(trace.scenes.at(0).panels.at(0));
      for (const auto& node : plot.nodes) {
        EXPECT_TRUE(node.x >= 0 && node.x <= 100 && node.y >= 0 && node.y <= 100) << node.x << " " << node.y;
      }
      // the leftmost point at the left edge, when it lies left of 0
      const auto left = [](const auto& p, const auto& q) { return p.x < q.x; };
      if (std::min_element(points.begin(), points.end())->first <= 0) {
        EXPECT_EQ(std::min_element(plot.nodes.begin(), plot.nodes.end(), left)->x, 0);
      }
    }
  }
}

}  // namespace
}  // namespace algoviz
