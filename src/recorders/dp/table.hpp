#pragma once
#include <string>
#include <vector>

#include "core/scene.hpp"

// Small helpers for drawing tables, shared by the recorders that fill one in.
namespace algoviz::table {

inline constexpr long long kUnset = -(1LL << 40);  // a cell not filled in yet, drawn blank

inline std::string Num(long long v) { return v == kUnset ? "" : v >= (1 << 29) ? "∞" : std::to_string(v); }
inline std::string Ch(char c) { return c == ' ' ? "␣" : std::string(1, c); }  // a space, drawn so it shows

// A word as a title or caption shows it: its spaces drawn, and "" when it is empty.
inline std::string Word(const std::string& s) {
  std::string out = s.empty() ? "\"\"" : "";
  for (char c : s) out += Ch(c);
  return out;
}

inline std::vector<std::string> Indices(int from, int to) {
  std::vector<std::string> out;
  for (int i = from; i <= to; ++i) out.push_back(std::to_string(i));
  return out;
}

// A table of `rows` x `cols` cells; text(r, c) and tone(r, c) say what is in each.
template <class Text, class ToneOf>
GridPanel Table(std::string title, std::vector<std::string> columns, std::vector<std::string> row_names, int rows,
                int cols, Text text, ToneOf tone) {
  GridPanel grid{std::move(title), std::move(columns), std::move(row_names), {}};
  for (int r = 0; r < rows; ++r) {
    grid.cells.emplace_back();
    for (int c = 0; c < cols; ++c) grid.cells.back().push_back({text(r, c), tone(r, c)});
  }
  return grid;
}

// One array as a row, its indices above it.
template <class ToneOf>
GridPanel Row(std::string title, std::string name, const std::vector<long long>& values, ToneOf tone,
              int first = 0) {
  const int n = static_cast<int>(values.size());
  return Table(std::move(title), Indices(first, first + n - 1), {std::move(name)}, 1, n,
               [&](int, int c) { return Num(values[static_cast<std::size_t>(c)]); },
               [&](int, int c) { return tone(c); });
}

}  // namespace algoviz::table
