#pragma once
#include <algorithm>
#include <string>
#include <string_view>
#include <vector>

#include <ftxui/dom/elements.hpp>

#include "ui/theme.hpp"

namespace algoviz {

// How many cells a string takes: one per code point.
inline int Glyphs(std::string_view s) {
  return static_cast<int>(std::count_if(s.begin(), s.end(), [](char c) { return (c & 0xC0) != 0x80; }));
}

// A grid of coloured glyphs, one per cell, for what is drawn with lines rather than bars. A cell
// can also hold braille dots, two across and four down, for lines at any slope.
class Canvas {
 public:
  Canvas(int width, int height)
      : cells_(static_cast<std::size_t>(std::max(0, height)),
               std::vector<Cell>(static_cast<std::size_t>(std::max(0, width)))) {}

  int Width() const { return cells_.empty() ? 0 : static_cast<int>(cells_[0].size()); }
  int Height() const { return static_cast<int>(cells_.size()); }

  // Writes `glyphs` from (x, y) to the right, one code point per cell.
  void Put(int x, int y, std::string_view glyphs, ftxui::Color colour, bool strong = false,
           bool invert = false) {
    for (std::size_t k = 0; k < glyphs.size(); ++x) {
      const auto lead = static_cast<unsigned char>(glyphs[k]);
      const std::size_t length = lead >= 0xF0 ? 4 : lead >= 0xE0 ? 3 : lead >= 0xC0 ? 2 : 1;
      if (Inside(x, y)) {
        At(x, y) = {std::string(glyphs.substr(k, length)), colour, strong, invert, 0};
      }
      k += length;
    }
  }

  // One braille dot at (x, y), counted in dots. It only lands on a cell with no glyph in it.
  void Dot(int x, int y, ftxui::Color colour) {
    if (x < 0 || y < 0 || !Inside(x / 2, y / 4)) return;
    Cell& cell = At(x / 2, y / 4);
    if (cell.glyph != " ") return;
    static constexpr unsigned char kBits[4][2] = {{0x01, 0x08}, {0x02, 0x10}, {0x04, 0x20}, {0x40, 0x80}};
    cell.dots |= kBits[y % 4][x % 2];
    cell.colour = colour;
  }

  bool Empty(int x, int y) const { return Inside(x, y) && cells_[y][x].glyph == " " && !cells_[y][x].dots; }

  ftxui::Element Render() const {
    using namespace ftxui;
    Elements rows;
    for (const auto& row : cells_) {
      Elements runs;
      std::string run;
      const Cell* style = nullptr;
      const auto flush = [&] {
        if (!style) return;
        Element piece = text(run) | color(style->colour);
        if (style->strong) piece = piece | bold;
        if (style->invert) piece = piece | inverted;
        runs.push_back(std::move(piece));
        run.clear();
      };
      for (const Cell& cell : row) {
        if (!style || cell.colour != style->colour || cell.strong != style->strong ||
            cell.invert != style->invert) {
          flush();
          style = &cell;
        }
        if (cell.dots) {  // U+2800 + the dots, in UTF-8
          run += static_cast<char>(0xE2);
          run += static_cast<char>(0xA0 | (cell.dots >> 6));
          run += static_cast<char>(0x80 | (cell.dots & 0x3F));
        } else {
          run += cell.glyph;
        }
      }
      flush();
      rows.push_back(hbox(std::move(runs)));
    }
    return vbox(std::move(rows));
  }

 private:
  struct Cell {
    std::string glyph = " ";
    ftxui::Color colour = theme::Dim();
    bool strong = false;
    bool invert = false;
    unsigned char dots = 0;
  };
  bool Inside(int x, int y) const { return y >= 0 && y < Height() && x >= 0 && x < Width(); }
  Cell& At(int x, int y) { return cells_[static_cast<std::size_t>(y)][static_cast<std::size_t>(x)]; }

  std::vector<std::vector<Cell>> cells_;
};

}  // namespace algoviz
