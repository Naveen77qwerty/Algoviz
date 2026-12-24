#include "recorders/trees/bsp_tree.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "recorders/film.hpp"

namespace algoviz {
namespace {

constexpr int kSide = 8;  // the map is kSide by kSide cells, 0 to kSide - 1 each way
constexpr double kEps = 1e-9;

std::string S(int v) { return std::to_string(v); }
std::string S(double v) { return S(static_cast<int>(std::lround(v))); }
template <class V>
decltype(auto) At(V& v, int k) { return v[static_cast<std::size_t>(k)]; }

struct Seg {
  double x1 = 0, y1 = 0, x2 = 0, y2 = 0;
  char name = 'A';
};

// side(): > 0 in front of the wall (on its left), < 0 behind it, 0 on its line
double Side(const Seg& s, double x, double y) { return (s.x2 - s.x1) * (y - s.y1) - (s.y2 - s.y1) * (x - s.x1); }

std::string Printed(const Seg& s) {  // as backToFront() prints it, without the indent
  char line[96];
  std::snprintf(line, sizeof line, "%c (%.1f,%.1f)->(%.1f,%.1f)", s.name, s.x1, s.y1, s.x2, s.y2);
  return line;
}

std::vector<std::pair<int, int>> Cells(const Seg& s) {
  const int x1 = static_cast<int>(std::lround(s.x1)), y1 = static_cast<int>(std::lround(s.y1));
  const int x2 = static_cast<int>(std::lround(s.x2)), y2 = static_cast<int>(std::lround(s.y2));
  const int dx = (x2 > x1) - (x2 < x1), dy = (y2 > y1) - (y2 < y1);
  std::vector<std::pair<int, int>> cells;
  for (int x = x1, y = y1;; x += dx, y += dy) {
    cells.emplace_back(x, y);
    if (x == x2 && y == y2) break;
  }
  return cells;
}

struct Piece {
  Seg seg = {};
  bool alive = true;  // false once it is cut in two
  int node = -1;      // its place in the tree, once it has split
};

struct Parts {
  std::vector<int> front = {}, back = {};
  std::vector<std::pair<int, int>> cuts = {};  // where walls were cut
  std::string cut = {};                         // the names of the walls cut
};

// One call of build(): the pieces in `rest` go in front of `splitter`'s line or behind it, and one
// across it is cut in two new pieces, a piece going each way.
Parts Partition(std::vector<Piece>& pieces, int splitter, const std::vector<int>& rest) {
  const Seg line = At(pieces, splitter).seg;
  Parts parts;
  for (int id : rest) {
    const Seg s = At(pieces, id).seg;
    const double d1 = Side(line, s.x1, s.y1), d2 = Side(line, s.x2, s.y2);
    if (d1 >= -kEps && d2 >= -kEps) {
      parts.front.push_back(id);  // also a piece on the line itself
    } else if (d1 <= kEps && d2 <= kEps) {
      parts.back.push_back(id);
    } else {
      const double t = d1 / (d1 - d2);
      const double ix = s.x1 + t * (s.x2 - s.x1), iy = s.y1 + t * (s.y2 - s.y1);
      At(pieces, id).alive = false;
      const int a = static_cast<int>(pieces.size());
      pieces.push_back({{s.x1, s.y1, ix, iy, s.name}});
      pieces.push_back({{ix, iy, s.x2, s.y2, s.name}});
      (d1 > 0 ? parts.front : parts.back).push_back(a);
      (d1 > 0 ? parts.back : parts.front).push_back(a + 1);
      parts.cuts.emplace_back(static_cast<int>(std::lround(ix)), static_cast<int>(std::lround(iy)));
      if (parts.cut.find(s.name) == std::string::npos) parts.cut += s.name;
    }
  }
  return parts;
}

// How many pieces build() makes, and how wide its tree is drawn, in places a leaf wide: an empty
// side under a splitter takes a place too.
struct Growth {
  int pieces = 0;
  int places = 0;
};
Growth Grow(std::vector<Piece>& pieces, const std::vector<int>& ids) {
  if (ids.size() < 2) return {static_cast<int>(ids.size()), 1};
  const Parts parts = Partition(pieces, ids[0], {ids.begin() + 1, ids.end()});
  const Growth front = Grow(pieces, parts.front), back = Grow(pieces, parts.back);
  return {1 + front.pieces + back.pieces, front.places + back.places};
}

std::vector<Piece> PiecesOf(const std::vector<BspWall>& walls) {
  std::vector<Piece> pieces;
  for (const BspWall& w : walls) pieces.push_back({{double(w.x1), double(w.y1), double(w.x2), double(w.y2), w.name}});
  return pieces;
}

// How busy a tone is: the busier piece shows where two meet.
int Rank(Tone tone) {
  switch (tone) {
    case Tone::Dim: return 0;
    case Tone::Plain: return 1;
    case Tone::Done: return 2;
    case Tone::Look: return 3;
    case Tone::Mark: return 4;
    case Tone::Change: return 5;
  }
  return 0;
}

std::string Ordinal(int k) { return S(k) + (k == 1 ? "st" : k == 2 ? "nd" : k == 3 ? "rd" : "th"); }

}  // namespace

BspSize SizeOf(const std::vector<BspWall>& walls) {
  std::vector<Piece> pieces = PiecesOf(walls);
  std::vector<int> ids(walls.size());
  for (std::size_t k = 0; k < ids.size(); ++k) ids[k] = static_cast<int>(k);
  const Growth grown = Grow(pieces, ids);
  return {grown.pieces, grown.places};
}

BspScript MakeBspScript(const std::vector<int>& input) {
  auto rng = Seeded(input);
  const auto n = static_cast<std::size_t>(Sized(input, 3, 5));
  const auto pick = [&](int below) { return static_cast<int>(rng() % static_cast<unsigned>(below)); };
  BspScript script;
  std::vector<std::pair<int, int>> front, back;
  // Walls that do not touch, until the splits make a cut or two and the tree is at most seven
  // leaves wide, so it stands beside the map on an 80 by 24 screen.
  for (int attempt = 0; attempt < 200; ++attempt) {
    script.walls.clear();
    std::vector<std::vector<bool>> used(kSide, std::vector<bool>(kSide, false));
    while (script.walls.size() < n) {
      const int length = 2 + pick(3);
      const bool level = pick(2);
      const int x = pick(kSide - (level ? length : 0)), y = pick(kSide - (level ? 0 : length));
      BspWall w{x, y, level ? x + length : x, level ? y : y + length, static_cast<char>('A' + script.walls.size())};
      if (pick(2)) std::swap(w.x1, w.x2), std::swap(w.y1, w.y2);
      const auto cells = Cells(PiecesOf({w})[0].seg);
      if (std::any_of(cells.begin(), cells.end(), [&](auto c) { return At(At(used, c.first), c.second); })) continue;
      for (auto [cx, cy] : cells) At(At(used, cx), cy) = true;
      script.walls.push_back(w);
    }
    // viewers stand off every wall's line, so each is clearly on one side of every splitter
    front.clear(), back.clear();
    const Seg first = PiecesOf(script.walls)[0].seg;
    for (int x = 0; x < kSide; ++x)
      for (int y = 0; y < kSide; ++y) {
        const bool on_line = std::any_of(script.walls.begin(), script.walls.end(), [&](const BspWall& w) {
          return (w.x1 == w.x2 && x == w.x1) || (w.y1 == w.y2 && y == w.y1);
        });
        if (!on_line) (Side(first, x, y) > 0 ? front : back).emplace_back(x, y);
      }
    std::vector<Piece> pieces = PiecesOf(script.walls);
    std::vector<int> ids(n);
    for (std::size_t k = 0; k < n; ++k) ids[k] = static_cast<int>(k);
    const Growth grown = Grow(pieces, ids);
    if (grown.pieces > static_cast<int>(n) && grown.places <= 7 && !front.empty() && !back.empty()) break;
  }
  if (front.empty()) front = back;  // only if no walls in 200 tries left room on both sides
  if (back.empty()) back = front;
  script.views = {At(front, pick(static_cast<int>(front.size()))), At(back, pick(static_cast<int>(back.size())))};
  return script;
}

Trace FilmBsp(const BspScript& script, std::string* printed) {
  Film film;
  std::vector<Piece> pieces = PiecesOf(script.walls);
  std::vector<Tone> tone(pieces.size(), Tone::Plain);
  TreePanel tree;
  tree.title = "front ◀ tree ▶ back";
  std::vector<int> piece_of;  // tree node -> piece
  int splitter = -1;          // its line is drawn across the map, and only the cells in front keep their dots
  std::vector<std::pair<int, int>> cut_cells;
  std::pair<int, int> viewer{-1, -1};

  const auto map = [&] {
    GridPanel grid;
    grid.title = "map";
    for (int x = 0; x < kSide; ++x) grid.columns.push_back(S(x));
    const auto cell = [&](int x, int y) -> Cell& { return At(At(grid.cells, kSide - 1 - y), x); };
    for (int y = kSide - 1; y >= 0; --y) {
      grid.rows.push_back(S(y));
      grid.cells.emplace_back();
      for (int x = 0; x < kSide; ++x) grid.cells.back().push_back({"·", Tone::Dim});
    }
    if (splitter >= 0) {
      const Seg& s = At(pieces, splitter).seg;
      for (int x = 0; x < kSide; ++x)
        for (int y = 0; y < kSide; ++y) {
          const double side = Side(s, x, y);
          if (side == 0) cell(x, y) = {s.y1 == s.y2 ? "─" : "│", Tone::Plain};
          else if (side > 0) cell(x, y).tone = Tone::Look;
          else cell(x, y).text = " ";
        }
    }
    std::vector<int> drawn;
    for (int id = 0; id < static_cast<int>(pieces.size()); ++id)
      if (At(pieces, id).alive) drawn.push_back(id);
    std::stable_sort(drawn.begin(), drawn.end(), [&](int a, int b) { return Rank(At(tone, a)) < Rank(At(tone, b)); });
    for (int id : drawn)
      for (auto [x, y] : Cells(At(pieces, id).seg))
        cell(x, y) = {std::string(1, At(pieces, id).seg.name), At(tone, id)};
    for (auto [x, y] : cut_cells) cell(x, y).tone = Tone::Change;
    if (viewer.first >= 0) cell(viewer.first, viewer.second) = {"V", Tone::Mark};
    return grid;
  };
  const auto picture = [&](const std::string& caption) {
    TreePanel shown = tree;
    for (std::size_t k = 0; k < shown.nodes.size(); ++k) {
      auto& node = shown.nodes[k];
      node.tone = At(tone, piece_of[k]);
      if (node.children[0] < 0 && node.children[1] < 0) node.children.clear();  // a leaf
    }
    film.Shot({map(), shown}, caption);
  };
  const auto name = [&](int id) { return std::string(1, At(pieces, id).seg.name); };
  const auto where = [&](int id) {  // pieces of one wall share its name, so they are told apart by their ends
    const Seg& s = At(pieces, id).seg;
    return name(id) + " (" + S(s.x1) + "," + S(s.y1) + ")→(" + S(s.x2) + "," + S(s.y2) + ")";
  };
  const auto names = [&](const std::vector<int>& ids) {
    std::string s;
    for (int id : ids) s += (s.empty() ? "" : " ") + name(id);
    return s.empty() ? std::string("none") : s;
  };

  picture(S(static_cast<int>(script.walls.size())) + " walls. A BSP tree sorts them by side.");
  // build(): the first piece splits the rest by its line, then each side is built the same way
  const auto build = [&](const auto& self, const std::vector<int>& ids, int parent, int side) -> void {
    if (ids.empty()) return;
    const int id = ids[0];
    const int node = static_cast<int>(tree.nodes.size());
    tree.nodes.push_back({name(id), Tone::Mark, {-1, -1}});
    (parent < 0 ? tree.root : At(At(tree.nodes, parent).children, side)) = node;
    At(pieces, id).node = node;
    piece_of.push_back(id);
    tone.assign(pieces.size(), Tone::Dim);  // only this side of the earlier splits is in play
    for (std::size_t k = 0; k < pieces.size(); ++k)
      if (pieces[k].node >= 0) tone[k] = Tone::Done;
    for (int k : ids) At(tone, k) = Tone::Plain;
    At(tone, id) = Tone::Mark;
    if (ids.size() == 1) {
      picture("Only " + where(id) + " is left here: a leaf.");
      return;
    }
    const Seg s = At(pieces, id).seg;
    splitter = id;
    picture(name(id) + " splits on " + (s.y1 == s.y2 ? "y = " + S(s.y1) : "x = " + S(s.x1)) + ". Its front is dotted.");
    const Parts parts = Partition(pieces, id, {ids.begin() + 1, ids.end()});
    ++film.Count("splits");
    film.Count("cuts") += static_cast<int>(parts.cuts.size());
    tone.resize(pieces.size(), Tone::Dim);
    for (int k : parts.front) At(tone, k) = Tone::Look;
    for (int k : parts.back) At(tone, k) = Tone::Plain;
    cut_cells = parts.cuts;
    std::string caption = "In front: " + names(parts.front) + ". Behind: " + names(parts.back) + ".";
    if (!parts.cut.empty()) caption += " Cut: " + parts.cut + ".";
    if (caption.size() > 49)
      caption = S(static_cast<int>(parts.front.size())) + " in front, " + S(static_cast<int>(parts.back.size())) +
                " behind, " + S(static_cast<int>(parts.cuts.size())) + " cut.";
    picture(caption);
    cut_cells.clear();
    splitter = -1;
    self(self, parts.front, node, 0);
    self(self, parts.back, node, 1);
  };
  std::vector<int> all(script.walls.size());
  for (std::size_t k = 0; k < all.size(); ++k) all[k] = static_cast<int>(k);
  build(build, all, -1, 0);
  const int total = static_cast<int>(tree.nodes.size());
  for (std::size_t k = 0; k < pieces.size(); ++k)
    if (pieces[k].alive) tone[k] = Tone::Done;
  picture("Built: " + S(total) + " pieces from " + S(static_cast<int>(script.walls.size())) + " walls.");

  if (printed) {
    const auto shape = [&](const auto& self, int node) -> std::string {
      if (node < 0) return "-";
      const auto& children = At(tree.nodes, node).children;
      return "(" + Printed(At(pieces, At(piece_of, node)).seg) + " " + self(self, children[0]) + " " +
             self(self, children[1]) + ")";
    };
    *printed = shape(shape, tree.root) + "\n";
  }
  // backToFront(): at each splitter, the side away from the viewer first, then the splitter, then
  // the viewer's side, so nearer walls are painted over farther ones
  for (std::size_t v = 0; v < script.views.size(); ++v) {
    const int vx = script.views[v].first, vy = script.views[v].second;
    const std::string at = "(" + S(vx) + "," + S(vy) + ")";
    viewer = {vx, vy};
    for (Tone& t : tone) t = Tone::Plain;
    if (printed) *printed += "Draw order viewed from (" + S(vx) + ", " + S(vy) + "):\n";
    picture("Viewer V at " + at + ": paint the farthest first.");
    int count = 0;
    std::string order;
    const auto settle = [&] { std::replace(tone.begin(), tone.end(), Tone::Change, Tone::Done); };
    const auto walk = [&](const auto& self, int node) -> void {
      if (node < 0) return;
      const int id = At(piece_of, node);
      const Seg& s = At(pieces, id).seg;
      const bool in_front = Side(s, vx, vy) >= 0;
      const auto children = At(tree.nodes, node).children;
      if (children[0] >= 0 || children[1] >= 0) {
        At(tone, id) = Tone::Look;
        picture(in_front ? "V is in front of " + name(id) + ", so its back is farther."
                         : "V is behind " + name(id) + ", so its front is farther.");
        At(tone, id) = Tone::Plain;
      }
      self(self, in_front ? children[1] : children[0]);
      settle();
      At(tone, id) = Tone::Change;
      ++film.Count("painted");
      order += (order.empty() ? "" : " ") + name(id);
      if (printed) *printed += "  " + Printed(s) + "\n";
      picture("Paint " + where(id) + ": " + Ordinal(++count) + " of " + S(total) + ".");
      self(self, in_front ? children[0] : children[1]);
    };
    walk(walk, tree.root);
    settle();
    const std::string from = (v + 1 == script.views.size() ? "Done: from " : "From ") + at + ": ";
    const std::string said = from + order + ", far to near.";
    picture(said.size() <= 49 ? said : from + S(count) + " pieces, far to near.");
  }
  return film.Take();
}

Trace RecordBsp(std::vector<int> input) { return FilmBsp(MakeBspScript(input)); }

}  // namespace algoviz
