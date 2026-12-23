#include <gtest/gtest.h>

#include <vector>

#include "core/input.hpp"
#include "core/player.hpp"
#include "recorders/searching/matrix_search.hpp"

extern "C" {
struct SearchResult {
  int row;
  int col;
};
// the matrix is int[rows][cols], which is a pointer to its first int
SearchResult searchRowColSorted(int rows, int cols, const int* matrix, int target);
SearchResult binarySearchStrictlySorted(int rows, int cols, const int* matrix, int target);
}

namespace algoviz {
namespace {

std::vector<std::vector<int>> Inputs() {
  std::vector<std::vector<int>> all;
  for (std::uint32_t seed = 1; seed <= 80; ++seed)
    all.push_back(MakeInput(InputKind::Random, 4 + static_cast<int>(seed % 12) * 4, seed));
  return all;
}

TEST(MatrixSearch, TheStaircaseEndsWhereYourCodeDoes) {
  int absent = 0;
  for (const auto& input : Inputs()) {
    const Matrix m = MakeRowColSorted(input);
    std::vector<int> found;
    FilmStaircaseSearch(m, &found);
    const SearchResult c = searchRowColSorted(m.rows, m.cols, m.cells.data(), m.target);
    EXPECT_EQ(found, (std::vector<int>{c.row, c.col}));
    absent += c.row < 0;
  }
  EXPECT_GT(absent, 0);  // some targets are not there
}

TEST(MatrixSearch, TheBinarySearchEndsWhereYourCodeDoes) {
  for (const auto& input : Inputs()) {
    const Matrix m = MakeStrictlySorted(input);
    std::vector<int> found;
    FilmMatrixBinarySearch(m, &found);
    const SearchResult c = binarySearchStrictlySorted(m.rows, m.cols, m.cells.data(), m.target);
    EXPECT_EQ(found, (std::vector<int>{c.row, c.col}));
  }
}

TEST(MatrixSearch, RowsAndColumnsGoUp) {
  for (const auto& input : Inputs()) {
    const Matrix m = MakeRowColSorted(input);
    for (int r = 0; r < m.rows; ++r)
      for (int c = 0; c < m.cols; ++c) {
        if (r) {
          EXPECT_LT(m.at(r - 1, c), m.at(r, c));
        }
        if (c) {
          EXPECT_LT(m.at(r, c - 1), m.at(r, c));
        }
      }
    const Matrix s = MakeStrictlySorted(input);
    for (std::size_t k = 1; k < s.cells.size(); ++k) EXPECT_LT(s.cells[k - 1], s.cells[k]);
  }
}

TEST(MatrixSearch, EachStepRulesOutARowOrAColumn) {
  Player p;
  p.Load(FilmStaircaseSearch({2, 2, {1, 3, 2, 4}, 2}));
  p.Forward();
  EXPECT_EQ(p.Picture()->caption, "[0][1] = 3 > 2: drop column 1.");
  p.Forward();
  EXPECT_EQ(p.Picture()->caption, "[0][0] = 1 < 2: drop row 0.");
  p.ToEnd();
  EXPECT_EQ(p.Picture()->caption, "Done: 2 is at row 1, column 0.");
}

}  // namespace
}  // namespace algoviz
