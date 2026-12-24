#include "ui/scene_view.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "ui/canvas.hpp"
#include "ui/theme.hpp"

namespace algoviz {
namespace {
using namespace ftxui;

struct Style {
  Color colour;
  bool strong;
  bool invert;
};

Style StyleOf(Tone tone) {
  switch (tone) {
    case Tone::Plain: return {theme::Text(), false, false};
    case Tone::Dim: return {theme::Dim(), false, false};
    case Tone::Look: return {theme::Compare(), true, false};
    case Tone::Change: return {theme::Swap(), true, true};
    case Tone::Mark: return {theme::Mark(), true, true};
    case Tone::Done: return {theme::Sorted(), true, false};
  }
  return {theme::Text(), false, false};
}

// Where two lines cross, the busier one is drawn on top.
int Rank(Tone tone) {
  switch (tone) {
    case Tone::Dim: return 0;
    case Tone::Plain: return 1;
    case Tone::Done: return 2;
    case Tone::Look: return 3;
    case Tone::Change: return 4;
    case Tone::Mark: return 5;
  }
  return 1;
}

void Put(Canvas& canvas, int x, int y, const std::string& s, Tone tone) {
  const Style style = StyleOf(tone);
  canvas.Put(x, y, s, style.colour, style.strong, style.invert);
}

void Title(Canvas& canvas, const std::string& title) {
  if (!title.empty()) canvas.Put(0, 0, title, theme::Accent());
}

std::string RightAligned(const std::string& s, int width) {
  const int n = Glyphs(s);
  return n >= width ? s : std::string(static_cast<std::size_t>(width - n), ' ') + s;
}

// The box-drawing glyph that joins the given sides of a cell.
const char* Joint(bool up, bool down, bool left, bool right) {
  if (up && down) return left && right ? "┼" : left ? "┤" : right ? "├" : "│";
  if (up) return left && right ? "┴" : left ? "┘" : right ? "└" : "│";
  if (down) return left && right ? "┬" : left ? "┐" : right ? "┌" : "│";
  return "─";
}

// ---- tables ----

// How a zoom is drawn. Zooms 2 and 3 spread everything twice as far apart, 4 three times; from
// zoom 3 a table of short cells is drawn as boxes, which take more room than spreading it does.
int Scale(int zoom) { return zoom <= 1 ? 1 : zoom <= 3 ? 2 : 3; }
bool Lined(int zoom) { return zoom >= 3; }

// Zoomed, a table of short cells is drawn as boxes, as a board or a spreadsheet is: a box round
// every cell that holds something, with room inside it that grows with the zoom. Cells that hold
// nothing get no box, so a table still being filled shows how far it has got.
Canvas DrawLinedGrid(const GridPanel& grid, int cell, int count, int names, int zoom) {
  const int rows = static_cast<int>(grid.cells.size());
  const int pad = 2 * zoom - 3;  // blanks either side of the text, and lines inside a box
  const int left = names ? names + 1 : 0;
  const int top = (grid.title.empty() ? 0 : 1) + (grid.columns.empty() ? 0 : 1);
  const auto x_of = [&](int c) { return left + c * (cell + 2 * pad + 1); };  // the line left of column c
  const auto y_of = [&](int r) { return top + r * (pad + 1); };              // the line above row r
  const auto filled = [&](int r, int c) {
    if (r < 0 || r >= rows || c < 0) return false;
    const auto& row = grid.cells[static_cast<std::size_t>(r)];
    return c < static_cast<int>(row.size()) && !row[static_cast<std::size_t>(c)].text.empty();
  };
  Canvas canvas(std::max(x_of(count) + 1, Glyphs(grid.title)), y_of(rows) + 1);
  Title(canvas, grid.title);
  std::vector<bool> lit_row(static_cast<std::size_t>(rows), false), lit_column(static_cast<std::size_t>(count), false);
  for (int r = 0; r < rows; ++r)
    for (int c = 0; c < count; ++c)
      if (filled(r, c) && grid.cells[static_cast<std::size_t>(r)][static_cast<std::size_t>(c)].tone == Tone::Mark)
        lit_row[static_cast<std::size_t>(r)] = lit_column[static_cast<std::size_t>(c)] = true;
  for (int c = 0; c < static_cast<int>(grid.columns.size()); ++c) {
    canvas.Put(x_of(c) + 1 + pad, top - 1, RightAligned(grid.columns[static_cast<std::size_t>(c)], cell),
               lit_column[static_cast<std::size_t>(c)] ? theme::Mark() : theme::Dim(),
               lit_column[static_cast<std::size_t>(c)]);
  }
  // the lines: a corner joins whichever of the four boxes round it are there
  for (int r = 0; r <= rows; ++r) {
    for (int c = 0; c <= count; ++c) {
      const bool up = filled(r - 1, c - 1) || filled(r - 1, c), down = filled(r, c - 1) || filled(r, c);
      const bool before = filled(r - 1, c - 1) || filled(r, c - 1), after = filled(r - 1, c) || filled(r, c);
      if (up || down || before || after) canvas.Put(x_of(c), y_of(r), Joint(up, down, before, after), theme::Dim());
      if (after)
        for (int x = x_of(c) + 1; x < x_of(c + 1); ++x) canvas.Put(x, y_of(r), "─", theme::Dim());
      if (r < rows && (filled(r, c - 1) || filled(r, c)))
        for (int y = y_of(r) + 1; y < y_of(r + 1); ++y) canvas.Put(x_of(c), y, "│", theme::Dim());
    }
  }
  const std::string blank(static_cast<std::size_t>(pad), ' ');
  for (int r = 0; r < rows; ++r) {
    const int y = y_of(r) + 1 + pad / 2;
    if (r < static_cast<int>(grid.rows.size())) {
      const bool lit = lit_row[static_cast<std::size_t>(r)];
      canvas.Put(0, y, RightAligned(grid.rows[static_cast<std::size_t>(r)], names), lit ? theme::Mark() : theme::Dim(),
                 lit);
    }
    for (int c = 0; c < count; ++c) {
      if (!filled(r, c)) continue;
      const Cell& at = grid.cells[static_cast<std::size_t>(r)][static_cast<std::size_t>(c)];
      Put(canvas, x_of(c) + 1, y, blank + RightAligned(at.text, cell) + blank, at.tone);
    }
  }
  return canvas;
}

// At a zoom above 1 the columns move further apart and blank lines come between the rows, so a
// board stays as square as it was; lined, a table of short cells is drawn as boxes instead.
Canvas DrawGrid(const GridPanel& grid, int zoom, bool lined) {
  int cell = 1, count = static_cast<int>(grid.columns.size()), names = 0;
  for (const auto& row : grid.cells) {
    count = std::max(count, static_cast<int>(row.size()));
    for (const Cell& c : row) cell = std::max(cell, Glyphs(c.text));
  }
  for (const auto& name : grid.columns) cell = std::max(cell, Glyphs(name));
  for (const auto& name : grid.rows) names = std::max(names, Glyphs(name));
  if (lined && !grid.box && cell <= 5 && count >= 2) return DrawLinedGrid(grid, cell, count, names, zoom);
  const int rows = static_cast<int>(grid.cells.size());
  const int box = grid.box;
  const int gap = grid.gap + (zoom - 1) * (grid.gap + 1);
  const int left = names ? names + 1 + (zoom - 1) * (grid.gap + 1) : 0;
  const int top = (grid.title.empty() ? 0 : 1) + (grid.columns.empty() ? 0 : 1);
  const auto x_of = [&](int c) { return left + c * (cell + gap) + (box ? (gap + 1) * (c / box) : 0); };
  const auto y_of = [&](int r) { return top + r * zoom + (box ? zoom * (r / box) : 0); };
  const int width = std::max(count ? x_of(count - 1) + cell : left, Glyphs(grid.title));
  Canvas canvas(width, rows ? y_of(rows - 1) + 1 : top);
  Title(canvas, grid.title);

  // the names of the row and column of the current cell are lit, to read it off like a map
  std::vector<bool> lit_row(static_cast<std::size_t>(rows), false), lit_column(static_cast<std::size_t>(count), false);
  for (int r = 0; r < rows; ++r) {
    const auto& row = grid.cells[static_cast<std::size_t>(r)];
    for (int c = 0; c < static_cast<int>(row.size()); ++c) {
      if (row[static_cast<std::size_t>(c)].tone == Tone::Mark) lit_row[r] = lit_column[c] = true;
    }
  }
  for (int c = 0; c < static_cast<int>(grid.columns.size()); ++c) {
    canvas.Put(x_of(c), top - 1, RightAligned(grid.columns[static_cast<std::size_t>(c)], cell),
               lit_column[c] ? theme::Mark() : theme::Dim(), lit_column[c]);
  }
  for (int r = 0; r < rows; ++r) {
    if (r < static_cast<int>(grid.rows.size())) {
      canvas.Put(0, y_of(r), RightAligned(grid.rows[static_cast<std::size_t>(r)], names),
                 lit_row[r] ? theme::Mark() : theme::Dim(), lit_row[r]);
    }
    const auto& row = grid.cells[static_cast<std::size_t>(r)];
    for (int c = 0; c < static_cast<int>(row.size()); ++c) {
      const Cell& at = row[static_cast<std::size_t>(c)];
      Put(canvas, x_of(c), y_of(r), RightAligned(at.text, cell), at.tone);
    }
  }
  if (box) {  // the lines between the boxes of a sudoku, halfway between the rows and columns
    std::vector<int> across;
    for (int r = box; r < rows; r += box) across.push_back((y_of(r - 1) + y_of(r)) / 2);
    for (const int y : across) {
      for (int x = left; x < width; ++x) canvas.Put(x, y, "─", theme::Dim());
    }
    for (int c = box; c < count; c += box) {
      const int x = (x_of(c - 1) + cell - 1 + x_of(c)) / 2;
      for (int y = top; y < canvas.Height(); ++y) {
        const bool cross = std::find(across.begin(), across.end(), y) != across.end();
        canvas.Put(x, y, cross ? "┼" : "│", theme::Dim());
      }
    }
  }
  return canvas;
}

// ---- graphs ----

Canvas DrawGraph(const GraphPanel& graph, int width, int height) {
  Canvas canvas(width, height);
  Title(canvas, graph.title);
  const int top = graph.title.empty() ? 0 : 1;
  int label = 3;  // "(7)"
  for (const auto& node : graph.nodes) label = std::max(label, Glyphs(node.label) + 2);
  struct Spot {
    int x, y;
  };
  std::vector<Spot> at;
  for (const auto& node : graph.nodes) {
    at.push_back({label / 2 + static_cast<int>(std::lround(node.x * (width - label) / 100.0)),
                  top + static_cast<int>(std::lround(node.y * (height - top - 1) / 100.0))});
  }
  const auto on_node = [&](int x, int y) {
    for (const Spot& s : at)
      if (y == s.y && std::abs(x - s.x) <= label / 2) return true;
    return false;
  };

  std::vector<const GraphPanel::Edge*> edges;
  for (const auto& edge : graph.edges) edges.push_back(&edge);
  std::stable_sort(edges.begin(), edges.end(),
                   [](const GraphPanel::Edge* a, const GraphPanel::Edge* b) { return Rank(a->tone) < Rank(b->tone); });
  struct Arrow {
    int x, y;
    const char* glyph;
    Tone tone;
  };
  std::vector<Arrow> arrows;
  // A straight line of dots between two cell centres; a dot is 1/2 of a cell across and 1/4 down.
  const auto line = [](Spot a, Spot b, std::vector<Spot>& dots) {
    const int x0 = 2 * a.x, y0 = 4 * a.y + 1, x1 = 2 * b.x, y1 = 4 * b.y + 1;
    const int dx = std::abs(x1 - x0), dy = -std::abs(y1 - y0);
    const int sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1;
    for (int x = x0, y = y0, error = dx + dy;;) {
      dots.push_back({x, y});
      if (x == x1 && y == y1) break;
      const int twice = 2 * error;
      if (twice >= dy) { error += dy; x += sx; }
      if (twice <= dx) { error += dx; y += sy; }
    }
  };
  // Whether dots run behind a node other than the two a line joins: 0-2 drawn through 1 would
  // read as 0-1 and 1-2.
  const auto behind = [&](const std::vector<Spot>& dots, const GraphPanel::Edge& edge) {
    for (const Spot& d : dots)
      for (std::size_t k = 0; k < at.size(); ++k)
        if (static_cast<int>(k) != edge.from && static_cast<int>(k) != edge.to && d.y / 4 == at[k].y &&
            std::abs(d.x / 2 - at[k].x) <= label / 2)
          return true;
    return false;
  };
  // Such a line bends at a point near its middle instead, the nearest one that clears every node.
  std::vector<std::optional<Spot>> bends(graph.edges.size());
  for (std::size_t e = 0; e < graph.edges.size(); ++e) {
    const GraphPanel::Edge& edge = graph.edges[e];
    const Spot a = at[static_cast<std::size_t>(edge.from)], b = at[static_cast<std::size_t>(edge.to)];
    std::vector<Spot> dots;
    line(a, b, dots);
    if (!behind(dots, edge)) continue;
    std::vector<Spot> offsets;
    for (int oy = -4; oy <= 4; ++oy)
      for (int ox = -12; ox <= 12; ++ox) offsets.push_back({ox, oy});
    std::stable_sort(offsets.begin(), offsets.end(), [](Spot p, Spot q) {
      return p.x * p.x + 4 * p.y * p.y < q.x * q.x + 4 * q.y * q.y;  // a cell is about twice as tall as wide
    });
    for (const Spot o : offsets) {
      const Spot m{(a.x + b.x) / 2 + o.x, (a.y + b.y) / 2 + o.y};
      if (m.x < 0 || m.x >= width || m.y < top || m.y >= height || on_node(m.x, m.y)) continue;
      dots.clear();
      line(a, m, dots);
      line(m, b, dots);
      if (!behind(dots, edge)) {
        bends[e] = m;
        break;
      }
    }
  }
  for (const GraphPanel::Edge* edge : edges) {
    const std::optional<Spot> bend = bends[static_cast<std::size_t>(edge - graph.edges.data())];
    const Spot a = at[static_cast<std::size_t>(edge->from)], b = at[static_cast<std::size_t>(edge->to)];
    const Spot last = bend ? *bend : a;  // where the part of the line into b starts
    const Color colour = StyleOf(edge->tone).colour;
    std::vector<Spot> dots;
    line(a, last, dots);
    line(last, b, dots);
    for (const Spot& d : dots)
      if (!on_node(d.x / 2, d.y / 4)) canvas.Dot(d.x, d.y, colour);
    if (graph.directed) {  // an arrowhead just before the node it points at
      static constexpr const char* kArrows[] = {"→", "↘", "↓", "↙", "←", "↖", "↑", "↗"};
      const double angle = std::atan2(2.0 * (b.y - last.y), static_cast<double>(b.x - last.x));
      int sector = (static_cast<int>(std::lround(angle / (M_PI / 4))) + 8) % 8;
      // A slanted line's head goes in the row above or below its node, off any level line beside it.
      const bool slanted = last.x != b.x && last.y != b.y;
      if (slanted) sector = b.y > a.y ? (b.x > a.x ? 1 : 3) : (b.x > a.x ? 7 : 5);
      const auto place = [&](bool off_row) {
        for (auto it = dots.rbegin(); it != dots.rend(); ++it) {
          if (on_node(it->x / 2, it->y / 4) || (off_row && it->y / 4 == b.y)) continue;
          arrows.push_back({it->x / 2, it->y / 4, kArrows[sector], edge->tone});
          return true;
        }
        return false;
      };
      if (!(slanted && place(true))) place(false);
    }
  }
  // Weights go in the middle of their lines, or at the bend, unless that would touch another
  // weight, an arrowhead or a node: then the nearest cell of the line where none is in the way, or
  // failing that, one just above or below it. An arc drawn on the same line as its reverse keeps
  // to the half by its own head. Placed in the edges' own order, so a weight stays put as the
  // tones change from picture to picture.
  std::vector<std::string> used(static_cast<std::size_t>(height), std::string(static_cast<std::size_t>(width), ' '));
  for (const Arrow& arrow : arrows)
    if (arrow.y >= 0 && arrow.y < height && arrow.x >= 0 && arrow.x < width) used[arrow.y][arrow.x] = 'a';
  const auto room = [&](int x, int y, int n) {
    if (y < top || y >= height || x < 0 || x + n > width) return false;
    for (int c = std::max(x - 1, 0); c <= std::min(x + n, width - 1); ++c) {
      if (used[y][c] == 'w') return false;  // a weight there, or right beside it
      if (c >= x && c < x + n && (used[y][c] == 'a' || on_node(c, y))) return false;
    }
    return true;
  };
  std::vector<Spot> placed(graph.edges.size(), Spot{-1, -1});
  for (std::size_t e = 0; e < graph.edges.size(); ++e) {
    const GraphPanel::Edge& edge = graph.edges[e];
    if (edge.label.empty()) continue;
    const Spot a = at[static_cast<std::size_t>(edge.from)], b = at[static_cast<std::size_t>(edge.to)];
    const bool shared = graph.directed && std::any_of(graph.edges.begin(), graph.edges.end(), [&](const auto& other) {
                          return other.from == edge.to && other.to == edge.from;
                        });
    std::vector<Spot> dots, cells;
    line(a, bends[e] ? *bends[e] : a, dots);
    line(bends[e] ? *bends[e] : a, b, dots);
    for (const Spot& d : dots)
      if (cells.empty() || cells.back().x != d.x / 2 || cells.back().y != d.y / 4) cells.push_back({d.x / 2, d.y / 4});
    const Spot want = shared    ? Spot{a.x + 3 * (b.x - a.x) / 4, a.y + 3 * (b.y - a.y) / 4}
                      : bends[e] ? *bends[e]
                                 : Spot{(a.x + b.x) / 2, (a.y + b.y) / 2};
    const auto nearest = [&](std::vector<Spot> some) {
      std::stable_sort(some.begin(), some.end(), [&](Spot p, Spot q) {
        return (p.x - want.x) * (p.x - want.x) + 4 * (p.y - want.y) * (p.y - want.y) <
               (q.x - want.x) * (q.x - want.x) + 4 * (q.y - want.y) * (q.y - want.y);
      });
      return some;
    };
    const int n = Glyphs(edge.label), half = (n - 1) / 2;  // a weight is centred on the cell it is put at
    std::vector<Spot> starts{{want.x - half, want.y}};     // where the weight's first glyph would go
    const auto around = [&](const std::vector<Spot>& some) {
      for (const Spot& c : some) starts.push_back({c.x - half, c.y});  // on the line
      for (const Spot& c : some) starts.insert(starts.end(), {{c.x - half, c.y - 1}, {c.x - half, c.y + 1}});
      for (const Spot& c : some) starts.insert(starts.end(), {{c.x + 1, c.y}, {c.x - n, c.y}});  // beside it
      for (const Spot& c : some) starts.insert(starts.end(), {{c.x - half, c.y - 2}, {c.x - half, c.y + 2}});
    };
    if (shared) {  // the half by its own head first, then the rest
      const auto middle = cells.begin() + static_cast<std::ptrdiff_t>(cells.size() / 2);
      around(nearest({middle, cells.end()}));
      around(nearest({cells.begin(), middle}));
    } else {
      around(nearest(cells));
    }
    Spot& p = placed[e];
    p = {starts[0].x, on_node(starts[0].x, want.y) ? want.y - 1 : want.y};  // if no place is free
    for (const Spot& s : starts)
      if (room(s.x, s.y, n)) {
        p = s;
        break;
      }
    if (p.y >= 0 && p.y < height)
      for (int c = std::max(p.x, 0); c < std::min(p.x + n, width); ++c) used[p.y][c] = 'w';
  }
  for (const GraphPanel::Edge* edge : edges) {
    if (edge->label.empty()) continue;
    const Spot p = placed[static_cast<std::size_t>(edge - graph.edges.data())];
    canvas.Put(p.x, p.y, edge->label, StyleOf(edge->tone).colour, true);
  }
  for (const Arrow& arrow : arrows) {
    const Style style = StyleOf(arrow.tone);
    canvas.Put(arrow.x, arrow.y, arrow.glyph, style.colour, true);
  }
  for (std::size_t n = 0; n < graph.nodes.size(); ++n) {
    const auto& node = graph.nodes[n];
    const bool busy = node.tone == Tone::Mark || node.tone == Tone::Change;
    const std::string shown = busy ? " " + node.label + " " : "(" + node.label + ")";
    const Style style = StyleOf(node.tone);
    canvas.Put(at[n].x - Glyphs(shown) / 2, at[n].y, shown, style.colour, true, style.invert);
  }
  return canvas;
}

// ---- trees ----

// On its side, when it is too big to stand up: the root at the top left, children below it.
Canvas DrawTreeSideways(const TreePanel& tree) {
  std::vector<std::pair<std::string, int>> lines;  // prefix, node (-1: an empty place)
  const auto show = [&](const auto& self, int node, const std::string& prefix, const std::string& branch) -> void {
    lines.emplace_back(prefix + branch, node);
    if (node < 0) return;
    const auto& children = tree.nodes[static_cast<std::size_t>(node)].children;
    const bool any = std::any_of(children.begin(), children.end(), [](int c) { return c >= 0; });
    if (!any) return;
    const std::string below = prefix + (branch.empty() ? "" : branch == "└─ " ? "   " : "│  ");
    for (std::size_t k = 0; k < children.size(); ++k) {
      self(self, children[k], below, k + 1 == children.size() ? "└─ " : "├─ ");
    }
  };
  if (tree.root >= 0) show(show, tree.root, "", "");
  const int top = tree.title.empty() ? 0 : 1;
  int width = Glyphs(tree.title);
  for (const auto& [prefix, node] : lines) {
    width = std::max(width, Glyphs(prefix) + (node < 0 ? 1 : Glyphs(tree.nodes[static_cast<std::size_t>(node)].label)));
  }
  Canvas canvas(width, top + static_cast<int>(lines.size()));
  Title(canvas, tree.title);
  for (std::size_t k = 0; k < lines.size(); ++k) {
    const auto& [prefix, node] = lines[k];
    const int y = top + static_cast<int>(k);
    canvas.Put(0, y, prefix, theme::Dim());
    if (node < 0) canvas.Put(Glyphs(prefix), y, "·", theme::Dim());
    else Put(canvas, Glyphs(prefix), y, tree.nodes[static_cast<std::size_t>(node)].label,
             tree.nodes[static_cast<std::size_t>(node)].tone);
  }
  return canvas;
}

// Standing up, as in a textbook: each node centred over its children, which are joined to it by
// one line of ┌──┴──┐. A zoom above 1 spreads the places and lengthens the lines down to the
// children; zoomed, it stands up even where it does not fit, for the zoom to be turned down.
Canvas DrawTree(const TreePanel& tree, int width, int height, int zoom) {
  const int top = tree.title.empty() ? 0 : 1;
  if (tree.root < 0) {
    Canvas canvas(std::max(10, Glyphs(tree.title)), top + 1);
    Title(canvas, tree.title);
    canvas.Put(0, top, "empty tree", theme::Dim());
    return canvas;
  }
  const std::size_t count = tree.nodes.size();
  std::vector<int> span(count, 0), centre(count, 0), depth(count, 0);
  const auto label = [&](int node) { return Glyphs(tree.nodes[static_cast<std::size_t>(node)].label); };
  // Every place is a multiple of four wide, so the way from a parent to its children is the same
  // length on both sides, and a missing child keeps a place as wide as a two-digit one.
  const int unit = 4 * zoom, level = zoom + 1;  // across a place, and down from a node to its children
  const auto round = [&](int width) { return (width + unit - 1) / unit * unit; };
  const auto measure = [&](const auto& self, int node) -> int {
    if (node < 0) return unit;
    int sum = 0;
    for (int child : tree.nodes[static_cast<std::size_t>(node)].children) sum += self(self, child);
    return span[static_cast<std::size_t>(node)] = round(std::max(label(node) + 1, sum));
  };
  int deepest = 0;
  // returns the centre of the place, which an empty child has too
  const auto place = [&](const auto& self, int node, int x, int d) -> int {
    if (node < 0) return x + unit / 2;
    const auto n = static_cast<std::size_t>(node);
    depth[n] = d;
    deepest = std::max(deepest, d);
    const auto& children = tree.nodes[n].children;
    if (children.empty()) return centre[n] = x + span[n] / 2;
    int sum = 0;
    for (int child : children) sum += child < 0 ? unit : span[static_cast<std::size_t>(child)];
    int at = x + (span[n] - sum) / 2;
    std::vector<int> centres;
    for (int child : children) {
      centres.push_back(self(self, child, at, d + 1));
      at += child < 0 ? unit : span[static_cast<std::size_t>(child)];
    }
    // over the middle child if there is one, else halfway between the outer two
    const std::size_t k = centres.size();
    return centre[n] = k % 2 ? centres[k / 2] : (centres.front() + centres.back()) / 2;
  };
  const int total = measure(measure, tree.root);
  place(place, tree.root, 0, 0);
  if (zoom == 1 && (total > width || top + level * deepest + 1 > height)) return DrawTreeSideways(tree);

  Canvas canvas(std::max(total, Glyphs(tree.title)), top + level * deepest + 1);
  Title(canvas, tree.title);
  const auto draw = [&](const auto& self, int node) -> void {
    const auto n = static_cast<std::size_t>(node);
    const int y = top + level * depth[n];
    Put(canvas, centre[n] - (label(node) - 1) / 2, y, tree.nodes[n].label, tree.nodes[n].tone);
    std::vector<int> below;
    for (int child : tree.nodes[n].children) {
      if (child < 0) continue;
      below.push_back(centre[static_cast<std::size_t>(child)]);
      self(self, child);
    }
    if (below.empty()) return;
    const int from = std::min(centre[n], below.front()), to = std::max(centre[n], below.back());
    for (int x = from; x <= to; ++x) {
      const bool down = std::find(below.begin(), below.end(), x) != below.end();
      canvas.Put(x, y + 1, Joint(x == centre[n], down, x > from, x < to), theme::Dim());
      for (int under = y + 2; down && under < y + level; ++under) canvas.Put(x, under, "│", theme::Dim());
    }
  };
  draw(draw, tree.root);
  return canvas;
}

// ---- linked lists ----

// A zoom above 1 pads the boxes and lengthens the links, and keeps every node on one row of boxes.
Canvas DrawList(const ListPanel& list, int width, int height, int zoom) {
  const int top = list.title.empty() ? 0 : 1;
  const int count = static_cast<int>(list.nodes.size());
  if (count == 0) {
    Canvas canvas(std::max(10, Glyphs(list.title)), top + 1);
    Title(canvas, list.title);
    canvas.Put(0, top, "empty: NULL", theme::Dim());
    return canvas;
  }
  int widest = 2;
  for (const auto& node : list.nodes) widest = std::max(widest, Glyphs(node.label));
  const int pad = zoom - 1;               // blanks either side of a label
  const int inner = widest + 2 * pad;     // inside a box
  std::string arrow = list.link;          // "─▶", or "───▶" zoomed
  for (int k = 0; k < 2 * pad; ++k) arrow.insert(arrow.size() - std::string("▶").size(), "─");
  const int link_width = Glyphs(arrow);
  const int pitch = inner + 2 + link_width;  // the box, then the link to the next one
  const bool loop = list.back >= 0;
  const int end = loop ? 2 : 3;  // "─╮" or "─▶∅"
  const auto fit = [&](int ending) { return std::clamp((width - ending + link_width) / pitch, 1, count); };
  int per_row = zoom > 1 ? count : fit(end);
  // a loop on more than one row ends "─▶↺" and the label of the node it goes back to
  if (loop && per_row < count) per_row = fit(3 + Glyphs(list.nodes[static_cast<std::size_t>(list.back)].label));
  const int rows = (count + per_row - 1) / per_row;
  const bool drawn_loop = loop && rows == 1;  // a loop is drawn under a single row
  std::vector<bool> named(static_cast<std::size_t>(rows), false);
  for (int k = 0; k < count; ++k)
    if (!list.nodes[static_cast<std::size_t>(k)].names.empty()) named[static_cast<std::size_t>(k / per_row)] = true;
  const auto layout = [&](int box, std::vector<int>& at) {
    int y = top;
    at.clear();
    for (int r = 0; r < rows; ++r) {
      at.push_back(y + (named[static_cast<std::size_t>(r)] ? 1 : 0));
      y = at.back() + box;
    }
    return y + (drawn_loop ? (box == 3 ? 1 : 2) : 0);
  };
  std::vector<int> row_top;
  const bool boxed = zoom > 1 || layout(3, row_top) <= height;
  const int lines = layout(boxed ? 3 : 1, row_top);
  const int mid = boxed ? 1 : 0;
  int canvas_width =
      std::max(Glyphs(list.title), pitch * per_row - link_width + end + (loop && !drawn_loop ? 3 : 0));
  // a name over the last box of a row ("tail/curr") moves left rather than past the edge
  const int room = std::max(width, canvas_width);
  const auto name_x = [&](int k) {
    return std::max(0, std::min(pitch * (k % per_row), room - Glyphs(list.nodes[static_cast<std::size_t>(k)].names)));
  };
  for (int k = 0; k < count; ++k)
    canvas_width = std::max(canvas_width, name_x(k) + Glyphs(list.nodes[static_cast<std::size_t>(k)].names));
  Canvas canvas(canvas_width, lines);
  Title(canvas, list.title);

  for (int k = 0; k < count; ++k) {
    const auto& node = list.nodes[static_cast<std::size_t>(k)];
    const int x = pitch * (k % per_row), y = row_top[static_cast<std::size_t>(k / per_row)];
    const Style style = StyleOf(node.tone);
    const bool heavy = node.tone == Tone::Mark || node.tone == Tone::Change;
    const Color colour = style.colour;
    canvas.Put(name_x(k), y - 1, node.names, node.tone == Tone::Mark ? theme::Mark() : theme::Accent(), true);
    const std::string label = std::string(static_cast<std::size_t>(pad), ' ') + RightAligned(node.label, widest) +
                              std::string(static_cast<std::size_t>(pad), ' ');
    if (boxed) {
      const char* side = heavy ? "┃" : "│";
      std::string lid, bottom;
      for (int i = 0; i < inner; ++i) lid += heavy ? "━" : "─";
      canvas.Put(x, y, (heavy ? "┏" : "╭") + lid + (heavy ? "┓" : "╮"), colour, heavy);
      canvas.Put(x, y + 1, side, colour, heavy);
      canvas.Put(x + 1, y + 1, label, colour, node.tone != Tone::Dim);
      canvas.Put(x + 1 + inner, y + 1, side, colour, heavy);
      canvas.Put(x, y + 2, (heavy ? "┗" : "╰") + lid + (heavy ? "┛" : "╯"), colour, heavy);
    } else {
      canvas.Put(x, y, "[" + label + "]", colour, node.tone != Tone::Dim, heavy);
    }
    const int link = x + inner + 2;
    if (k + 1 < count && (k + 1) % per_row != 0) canvas.Put(link, y + mid, arrow, theme::Dim());
    else if (k + 1 < count) canvas.Put(link, y + mid, "─↵", theme::Dim());
    else if (drawn_loop) canvas.Put(link, y + mid, "─╮", theme::Dim());
    else if (loop)
      canvas.Put(link, y + mid, "─▶↺" + list.nodes[static_cast<std::size_t>(list.back)].label, theme::Dim());
    else canvas.Put(link, y + mid, "─▶∅", theme::Dim());
  }
  if (drawn_loop) {  // from the last node down, along the bottom and up into the one it points back to
    const int right = pitch * (count - 1) + inner + 3;
    const int into = pitch * list.back + (inner + 1) / 2;
    const int bottom = lines - 1;
    for (int y = row_top[0] + mid + 1; y < bottom; ++y) canvas.Put(right, y, "│", theme::Dim());
    canvas.Put(right, bottom, "╯", theme::Dim());
    for (int x = into + 1; x < right; ++x) canvas.Put(x, bottom, "─", theme::Dim());
    canvas.Put(into, bottom, "╰", theme::Dim());
    const int under = row_top[0] + (boxed ? 2 : 1);  // its bottom edge, or the line under it
    for (int y = under + 1; y < bottom; ++y) canvas.Put(into, y, "│", theme::Dim());
    canvas.Put(into, under, "▲", theme::Dim());
  }
  return canvas;
}

Canvas Draw(const Panel& panel, int width, int height, int zoom) {
  if (const auto* grid = std::get_if<GridPanel>(&panel)) return DrawGrid(*grid, Scale(zoom), Lined(zoom));
  if (const auto* graph = std::get_if<GraphPanel>(&panel)) return DrawGraph(*graph, width, height);
  if (const auto* tree = std::get_if<TreePanel>(&panel)) return DrawTree(*tree, width, height, Scale(zoom));
  return DrawList(std::get<ListPanel>(panel), width, height, Scale(zoom));
}

// A picture's panels drawn at a zoom, and how they sit. Only measuring, the graphs are not drawn:
// a graph is as big as the room it is given.
struct Layout {
  std::vector<std::optional<Canvas>> drawn;
  std::vector<std::pair<int, int>> room;  // across and down, for each graph
  bool side = false;                      // side by side, else one above the other
  int gap = 0;                            // columns between panels side by side, lines between the others
  int across = 0, down = 0;               // the whole picture
};

constexpr int kGraphWidth = 46;   // the most a graph is given across, unzoomed
constexpr int kGraphHeight = 13;  // and down

// Zoomed, a picture is laid out in less than all the room, to leave a margin round it.
int Across(int width, int zoom) { return zoom > 1 ? width * 4 / 5 : width; }
int Down(int height, int zoom) { return zoom > 1 ? height * 5 / 6 : height; }

Layout Lay(const Scene& scene, int full_width, int full_height, int zoom, bool draw_graphs) {
  const int width = Across(full_width, zoom), height = Down(full_height, zoom);
  constexpr int kGap = 3;           // columns between panels side by side
  constexpr int kGraphLeast = 28;   // across, to sit beside other panels
  constexpr int kGraphRoomy = 34;   // across, to sit beside panels of only a line or two
  // zoomed, a graph grows by half as much as the rest: its nodes and weights stay the same size
  const int graph_width = kGraphWidth * (Scale(zoom) + 1) / 2, graph_height = kGraphHeight * (Scale(zoom) + 1) / 2;
  const std::size_t count = scene.panels.size();
  Layout laid;
  laid.drawn.resize(count);
  laid.room.resize(count);
  laid.gap = kGap + 2 * (Scale(zoom) - 1);
  int across = 0, down = 0, graphs = 0, tallest = 0;
  for (std::size_t k = 0; k < count; ++k) {
    if (std::holds_alternative<GraphPanel>(scene.panels[k])) {
      ++graphs;
      continue;
    }
    laid.drawn[k] = Draw(scene.panels[k], width, height, zoom);
    across += laid.drawn[k]->Width();
    down += laid.drawn[k]->Height();
    tallest = std::max(tallest, laid.drawn[k]->Height());
  }
  const int gaps = count > 1 ? static_cast<int>(count) - 1 : 0;
  const int lines = Scale(zoom) * gaps;  // between panels one above the other
  // A graph goes beside a matrix, but above a row or two, where it can be wider.
  const int room = graphs ? (width - across - laid.gap * gaps) / graphs : 0;
  // zoomed, a graph that cannot sit beside the rest as big as it is unzoomed goes above them instead
  const int least = zoom > 1 ? kGraphWidth : kGraphLeast;
  laid.side = across + laid.gap * gaps + least * graphs <= width && (!graphs || tallest > 4 || room >= kGraphRoomy);
  laid.across = laid.side ? across + laid.gap * gaps : 0;
  laid.down = laid.side ? tallest : down + lines;
  for (std::size_t k = 0; k < count; ++k) {
    if (laid.drawn[k]) {
      if (!laid.side) laid.across = std::max(laid.across, laid.drawn[k]->Width());
      continue;
    }
    const int w = laid.side ? std::min(graph_width, room) : std::min(width, graph_width);
    const int h = laid.side ? std::min(height, graph_height)
                            : std::clamp((height - down - lines) / graphs, std::min(5, height), graph_height);
    laid.room[k] = {w, h};
    laid.across = laid.side ? laid.across + w : std::max(laid.across, w);
    laid.down = laid.side ? std::max(laid.down, h) : laid.down + h;
    if (draw_graphs) laid.drawn[k] = Draw(scene.panels[k], w, h, zoom);
  }
  return laid;
}

}  // namespace

int Zoom(const std::vector<Scene>& scenes, int width, int height) {
  constexpr int kMost = 4;  // past this the pieces drift too far apart to read as one picture
  if (scenes.empty()) return 1;
  for (int zoom = kMost; zoom > 1; --zoom) {
    // inside the margin, and with no graph smaller than it is unzoomed
    const bool fits = std::all_of(scenes.begin(), scenes.end(), [&](const Scene& scene) {
      const Layout laid = Lay(scene, width, height, zoom, false);
      const bool graphs_whole = std::all_of(laid.room.begin(), laid.room.end(), [](const std::pair<int, int>& r) {
        return r == std::pair<int, int>{} || (r.first >= kGraphWidth && r.second >= kGraphHeight);
      });
      return graphs_whole && laid.across <= Across(width, zoom) && laid.down <= Down(height, zoom);
    });
    if (fits) return zoom;
  }
  return 1;
}

Element SceneView(const Scene& scene, int width, int height, int zoom) {
  Layout laid = Lay(scene, width, height, zoom, true);
  Elements parts;
  for (std::size_t k = 0; k < laid.drawn.size(); ++k) {
    if (k) {
      if (laid.side) parts.push_back(text(std::string(static_cast<std::size_t>(laid.gap), ' ')));
      else for (int line = 0; line < Scale(zoom); ++line) parts.push_back(text(""));
    }
    Element part = laid.drawn[k]->Render();
    parts.push_back(laid.side ? vbox({filler(), std::move(part), filler()}) : std::move(part) | hcenter);
  }
  Element body = laid.side ? hbox(std::move(parts)) : vbox(std::move(parts));
  return vbox({filler(), std::move(body) | hcenter, filler()}) | flex;
}

}  // namespace algoviz
