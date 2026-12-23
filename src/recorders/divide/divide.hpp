#pragma once
#include <array>
#include <utility>
#include <vector>

#include "core/step.hpp"

// Four of the divide and conquer programs in third_party/dsa/C/Algorithms/DivideAndConquer.
namespace algoviz {

using Points = std::vector<std::pair<int, int>>;  // x, y

Points MakeClosestPoints(const std::vector<int>& input);  // no two share an x
Trace FilmClosestPair(const Points& points, float* distance = nullptr);

std::pair<long long, long long> MakeFactors(const std::vector<int>& input);
Trace FilmKaratsuba(long long x, long long y, long long* product = nullptr);

Points MakeHullPoints(const std::vector<int>& input);  // no two share an x
Trace FilmQuickHull(const Points& points, Points* hull = nullptr);  // in the order the C file prints

using Square = std::array<std::array<int, 4>, 4>;
std::pair<Square, Square> MakeSquares(const std::vector<int>& input);
Trace FilmStrassen(const Square& a, const Square& b, Square* product = nullptr);

Trace RecordClosestPair(std::vector<int> input);
Trace RecordKaratsuba(std::vector<int> input);
Trace RecordQuickHull(std::vector<int> input);
Trace RecordStrassen(std::vector<int> input);

}  // namespace algoviz
