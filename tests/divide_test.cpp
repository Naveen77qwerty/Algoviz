#include <gtest/gtest.h>

#include <regex>
#include <string>
#include <vector>

#include "capture.hpp"
#include "core/input.hpp"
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

}  // namespace
}  // namespace algoviz
