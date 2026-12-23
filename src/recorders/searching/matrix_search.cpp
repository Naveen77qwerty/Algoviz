#include "recorders/searching/matrix_search.hpp"

#include <algorithm>
#include <string>

#include "recorders/film.hpp"

namespace algoviz {
namespace {

std::string Num(int v) { return std::to_string(v); }

// The matrix, with each cell's tone given by `tone(r, c)`.
template <class ToneOf>
GridPanel Draw(const Matrix& m, ToneOf tone) {
  GridPanel grid{"looking for " + Num(m.target), {}, {}, {}};
  for (int c = 0; c < m.cols; ++c) grid.columns.push_back(Num(c));
  for (int r = 0; r < m.rows; ++r) {
    grid.rows.push_back(Num(r));
    grid.cells.emplace_back();
    for (int c = 0; c < m.cols; ++c) grid.cells.back().push_back({Num(m.at(r, c)), tone(r, c)});
  }
  return grid;
}

// Mostly a value that is there; sometimes one that falls between two that are.
int PickTarget(const std::vector<int>& cells, std::mt19937& rng) {
  const int at = cells[rng() % cells.size()];
  if (rng() % 5) return at;
  for (int v = at + 1; v < at + 10; ++v)
    if (std::find(cells.begin(), cells.end(), v) == cells.end()) return v;
  return at;
}

std::string Place(int r, int c) { return "[" + Num(r) + "][" + Num(c) + "]"; }

}  // namespace

Matrix MakeRowColSorted(const std::vector<int>& input) {
  auto rng = Seeded(input);
  Matrix m{Sized(input, 3, 6), Sized(input, 4, 7), {}, 0};
  m.cells.assign(static_cast<std::size_t>(m.rows * m.cols), 0);
  for (int r = 0; r < m.rows; ++r) {
    for (int c = 0; c < m.cols; ++c) {
      const int above = r ? m.at(r - 1, c) : 0, left = c ? m.at(r, c - 1) : 0;
      m.cells[static_cast<std::size_t>(r * m.cols + c)] = std::max(above, left) + 1 + static_cast<int>(rng() % 7);
    }
  }
  m.target = PickTarget(m.cells, rng);
  return m;
}

Matrix MakeStrictlySorted(const std::vector<int>& input) {
  auto rng = Seeded(input);
  Matrix m{Sized(input, 3, 5), Sized(input, 4, 6), {}, 0};
  for (int k = 0, v = 0; k < m.rows * m.cols; ++k) m.cells.push_back(v += 1 + static_cast<int>(rng() % 4));
  m.target = PickTarget(m.cells, rng);
  return m;
}

// From the top right corner: too big rules out the column, too small rules out the row.
Trace FilmStaircaseSearch(const Matrix& m, std::vector<int>* found) {
  Film film;
  int r = 0, c = m.cols - 1;
  const auto shot = [&](Tone here, const std::string& caption) {
    film.Shot({Draw(m, [&](int i, int j) {
                 if (i == r && j == c) return here;
                 return i < r || j > c ? Tone::Dim : Tone::Plain;
               })},
              caption);
  };
  shot(Tone::Plain, "Start at the top right corner.");
  while (r < m.rows && c >= 0) {
    ++film.Count("compares");
    const int v = m.at(r, c);
    if (v == m.target) {
      shot(Tone::Done, Place(r, c) + " = " + Num(v) + ": found it.");
      film.Shot({Draw(m, [&](int i, int j) { return i == r && j == c ? Tone::Done : Tone::Dim; })},
                "Done: " + Num(m.target) + " is at row " + Num(r) + ", column " + Num(c) + ".");
      if (found) *found = {r, c};
      return film.Take();
    }
    if (v > m.target) {
      shot(Tone::Mark, Place(r, c) + " = " + Num(v) + " > " + Num(m.target) + ": drop column " + Num(c) + ".");
      --c;
    } else {
      shot(Tone::Mark, Place(r, c) + " = " + Num(v) + " < " + Num(m.target) + ": drop row " + Num(r) + ".");
      ++r;
    }
  }
  film.Shot({Draw(m, [](int, int) { return Tone::Dim; })},
            "Done: every row or column is ruled out, no " + Num(m.target) + ".");
  if (found) *found = {-1, -1};
  return film.Take();
}

// The matrix read row by row is one sorted array: index k is row k / cols, column k % cols.
Trace FilmMatrixBinarySearch(const Matrix& m, std::vector<int>* found) {
  Film film;
  int low = 0, high = m.rows * m.cols - 1;
  const auto draw = [&](int mid, Tone tone) {
    return Draw(m, [&, mid, tone](int i, int j) {
      const int k = i * m.cols + j;
      if (k == mid) return tone;
      return k < low || k > high ? Tone::Dim : Tone::Plain;
    });
  };
  film.Shot({draw(-1, Tone::Plain)}, "Read row by row, it is one sorted array.");
  while (low <= high) {
    ++film.Count("compares");
    const int mid = low + (high - low) / 2, r = mid / m.cols, c = mid % m.cols, v = m.at(r, c);
    const std::string where = "mid " + Num(mid) + " is " + Place(r, c) + " = " + Num(v);
    if (v == m.target) {
      film.Shot({draw(mid, Tone::Done)}, where + ": found it.");
      film.Shot({Draw(m, [&](int i, int j) { return i == r && j == c ? Tone::Done : Tone::Dim; })},
                "Done: " + Num(m.target) + " is at row " + Num(r) + ", column " + Num(c) + ".");
      if (found) *found = {r, c};
      return film.Take();
    }
    if (v < m.target) {
      film.Shot({draw(mid, Tone::Mark)}, where + " < " + Num(m.target) + ": low = " + Num(mid + 1) + ".");
      low = mid + 1;
    } else {
      film.Shot({draw(mid, Tone::Mark)}, where + " > " + Num(m.target) + ": high = " + Num(mid - 1) + ".");
      high = mid - 1;
    }
  }
  film.Shot({draw(-1, Tone::Plain)}, "Done: low passed high, no " + Num(m.target) + ".");
  if (found) *found = {-1, -1};
  return film.Take();
}

Trace RecordRowColMatrixSearch(std::vector<int> input) { return FilmStaircaseSearch(MakeRowColSorted(input)); }
Trace RecordMatrixBinarySearch(std::vector<int> input) { return FilmMatrixBinarySearch(MakeStrictlySorted(input)); }

}  // namespace algoviz
