#include "ui/screen.hpp"

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <ftxui/screen/box.hpp>

#include "ui/canvas.hpp"
#include "ui/scene_view.hpp"
#include "ui/theme.hpp"

namespace algoviz {
namespace {
using namespace ftxui;

std::string Repeat(const char* glyph, int count) {
  std::string out;
  for (int k = 0; k < count; ++k) out += glyph;
  return out;
}

// A rounded panel with a numbered, coloured title, btop style.
Element Panel(const std::string& title, Color colour, Element body) {
  return window(text(" " + title + " ") | bold | color(colour), std::move(body) | color(theme::Text())) |
         color(colour);
}

// One line of the bottom bar, as "[key] what it does", with related keys grouped.
using Hints = std::vector<std::vector<std::pair<const char*, const char*>>>;

Element KeyBar(const Hints& groups) {
  Elements line{text(" ")};
  for (const auto& group : groups) {
    if (line.size() > 1) line.push_back(text("  │  ") | color(theme::Dim()));
    for (std::size_t i = 0; i < group.size(); ++i) {
      if (i) line.push_back(text("  "));
      line.push_back(text("[" + std::string(group[i].first) + "]") | bold | color(theme::Accent()));
      line.push_back(text(std::string(" ") + group[i].second) | color(theme::Dim()));
    }
  }
  return hbox(std::move(line));
}

Element Sidebar(const View& view, std::vector<Box>* boxes) {
  if (boxes) boxes->assign(view.catalog.size(), Box{0, -1, 0, -1});
  Elements lines;
  std::string family;
  for (int index : Matches(view.catalog, view.searching ? view.query : "")) {
    const auto i = static_cast<std::size_t>(index);
    const Entry& entry = view.catalog[i];
    if (entry.family != family) {
      family = entry.family;
      lines.push_back(text("▾ " + family) | bold | color(theme::Accent()));
    }
    const bool chosen = static_cast<int>(i) == view.selected;
    Element line = hbox({
        text(" "),
        // only the chosen one is filled in; green means it has an animation
        text(chosen ? "● " : "○ ") |
            color(chosen ? theme::Mark() : entry.animation ? theme::Sorted() : theme::Dim()),
        paragraph(entry.name) | flex,  // a long name carries on below instead of being cut
    });
    if (chosen) line = line | bgcolor(theme::Selected()) | bold | focus;
    if (boxes) line = line | reflect((*boxes)[i]);
    lines.push_back(std::move(line));
  }
  if (lines.empty()) lines.push_back(text(" no match") | color(theme::Dim()));
  Element list = vbox(std::move(lines)) | vscroll_indicator | yframe | flex;
  if (view.searching) {
    list = vbox({text(" /" + view.query + "▏") | bold | color(theme::Mark()), separator(), list});
  }
  return Panel("¹ library", theme::ListBox(), list) |
         size(WIDTH, EQUAL, kSidebarWidth);
}

// As wide as the title (9 + " | " + 12); longer text carries on below with no key.
constexpr std::pair<const char*, const char*> kKeys[] = {
    {"↑↓ w s", "move, scroll"},     {"enter", "open library"},
    {"", "or program"},             {"tab", "show code"},
    {"k", "animation"},             {"PgUp PgDn", "scroll code"},
    {"space", "play / pause"},      {"← → a d", "back / next"},
    {"Home End", "start / end"},    {"r R", "new, restart"},
    {"+ -", "speed"},               {"[ ]", "bar count"},
    {"i", "input type"},            {"e", "your own input"},
    {"esc", "back"},
    {"/", "find"},              {"q", "quit"}};

// btop style: keys right-aligned, a bar, then what they do.
Element Keys() {
  Elements lines;
  for (const auto& [key, does] : kKeys) {
    lines.push_back(hbox({hbox({filler(), text(key) | color(theme::Accent())}) | size(WIDTH, EQUAL, 9),
                          text(" | ") | color(theme::Dim()), text(does) | size(WIDTH, EQUAL, 12)}));
  }
  return vbox(std::move(lines)) | bold;
}

// Shown before the library is opened: the name and every key, in the middle of the window.
Element Home() {
  Elements page;
  for (const char* line : {"▄▀█ █   █▀▀ █▀█ █ █ █ ▀█", "█▀█ █▄▄ █▄█ █▄█ ▀▄▀ █ █▄"}) {
    page.push_back(text(line) | bold | color(theme::Accent()) | hcenter);
  }
  page.push_back(text("DSA, step by step") | color(theme::Dim()) | hcenter);
  page.push_back(text(""));
  page.push_back(Keys() | hcenter);
  return vbox(std::move(page)) | center;
}

struct Slot {
  int value;  // kEmpty draws nothing
  Color colour;
  const char* mark;
};

// `rows` lines of bars, then a marker line under them.
Element Bars(const std::vector<Slot>& slots, int top, int width, int rows) {
  static constexpr const char* kEighths[] = {"▁", "▂", "▃", "▄", "▅", "▆", "▇", "█"};
  const int count = static_cast<int>(slots.size());
  if (count == 0) return text("");
  const int gap = width >= count * 2 ? 1 : 0;
  const int bar = std::clamp(width / count - gap, 1, 5);

  Elements columns;
  for (int i = 0; i < count; ++i) {
    const Slot& slot = slots[i];
    const int eighths =
        slot.value == kEmpty ? 0 : std::max(1, slot.value * rows * 8 / std::max(1, top));
    Elements column;
    for (int row = rows - 1; row >= 0; --row) {
      const int fill = std::clamp(eighths - row * 8, 0, 8);
      column.push_back(text(Repeat(fill ? kEighths[fill - 1] : " ", bar)));
    }
    column.push_back(text(Repeat(slot.mark, bar)));
    columns.push_back(vbox(std::move(column)) | color(slot.colour));
    if (gap && i + 1 < count) columns.push_back(text(" "));
  }
  return hbox(std::move(columns)) | hcenter;
}

// The array, and under it the second array for sorts that have one.
Element Charts(const Player& player, const char* aux_name, int width, int rows) {
  const auto& values = player.Values();
  const int count = static_cast<int>(values.size());
  if (count == 0) return text("");
  const Step* step = player.Current();
  int top = *std::max_element(values.begin(), values.end());
  for (int v : player.Aux()) top = std::max(top, v);

  std::vector<Slot> main, second;
  for (int i = 0; i < count; ++i) {
    bool touched = false, moving = false;
    if (step) {
      switch (step->op) {
        case Op::Compare:
        case Op::CompareValues: touched = i == step->i || i == step->j; break;
        case Op::Swap:
        case Op::Write:
        case Op::Take: touched = moving = i == step->i || i == step->j; break;
        case Op::Count: touched = i == step->i; break;
        case Op::Aux: touched = moving = i == step->j; break;  // where it came from
        default: break;
      }
    }
    const bool outside = player.RangeFirst() >= 0 && (i < player.RangeFirst() || i > player.RangeLast());
    Color colour = outside || values[i] == kEmpty ? theme::Dim() : theme::Bar(values[i]);
    if (player.IsSorted(i)) colour = theme::Sorted();
    if (i == player.Mark()) colour = theme::Mark();
    if (touched) colour = moving ? theme::Swap() : theme::Compare();
    const bool found = i == player.Found();
    if (found) colour = theme::Sorted();
    // shape as well as colour, for terminals and eyes without colour
    const char* mark = found                 ? "✓"
                       : touched             ? (moving ? "◆" : "▲")
                       : i == player.Mark()  ? "P"
                       : player.IsSorted(i)  ? "─"
                                             : " ";
    main.push_back({values[i], colour, mark});

    const bool placed = step && step->op == Op::Aux && i == step->i;
    const bool compared = step && step->op == Op::CompareAux && (i == step->i || i == step->i + 1);
    const int held = player.Aux()[i];
    second.push_back({held,
                      placed     ? theme::Swap()
                      : compared ? theme::Compare()
                                 : theme::Bar(held == kEmpty ? 0 : held),
                      placed ? "◆" : compared ? "▲" : " "});
  }
  if (!aux_name) return Bars(main, top, width, rows);
  const int upper = (rows - 2) / 2 + (rows - 2) % 2;  // a label and a second marker line
  return vbox({Bars(main, top, width, upper),
               text(std::string(" ") + aux_name) | color(theme::Dim()),
               Bars(second, top, width, rows - 2 - upper)});
}

// What the two ends of a list are called, and how its nodes are joined.
struct Ends {
  const char* head;
  const char* tail;
  const char* link;  // two cells between two nodes
};

Ends EndsOf(Shape shape) {
  switch (shape) {
    case Shape::Stack: return {"top", "", "─▶"};
    case Shape::Queue: return {"front", "back", "─▶"};
    case Shape::Ring: return {"head", "tail", "─▶"};
    case Shape::Deque: return {"front", "rear", "◀▶"};
    case Shape::Bars:
    case Shape::Tree:
    case Shape::Picture: break;
  }
  return {"", "", "─▶"};
}

std::string Padded(int value) { return (value < 10 ? " " : "") + std::to_string(value); }

// In the middle of the panel, both ways.
Element Centred(Element body) { return vbox({filler(), std::move(body) | hcenter, filler()}) | flex; }

// A linked list as boxed nodes in rows, with the pointers named above them. A node that was just
// taken out stays one step as a faded ghost; a ring draws its last link back to the head. A zoom
// above 1 pads the boxes and lengthens the links, all on one row.
Element Nodes(const Player& player, Shape shape, int width, int height, int zoom) {
  const Ends ends = EndsOf(shape);
  const Step* step = player.Current();
  const bool ring = shape == Shape::Ring;
  struct Item {
    int value;
    bool ghost;
  };
  std::vector<Item> items;
  for (int v : player.Values()) items.push_back({v, false});
  const bool removed = step && step->op == Op::Remove && player.Position() < player.Total();
  if (removed) items.insert(items.begin() + step->i, {step->value, true});
  const int count = static_cast<int>(items.size());
  if (count == 0) return Centred(text(ring ? "empty ring" : "empty: NULL") | color(theme::Dim()));

  // first and last real node, which get the names of the ends
  int first = 0, last = count - 1;
  if (removed && step->i == 0) first = std::min(1, count - 1);
  if (removed && step->i == count - 1) last = std::max(0, count - 2);

  // what each node is called, and how it is drawn
  struct Look {
    std::string label;
    Color label_colour;
    Color colour;
    bool heavy;
  };
  std::vector<Look> looks;
  for (int k = 0; k < count; ++k) {
    const Item& item = items[static_cast<std::size_t>(k)];
    const bool visiting = !item.ghost && k == player.Mark() + (removed && step->i <= player.Mark());
    const bool added = step && step->op == Op::Insert && k == step->i;
    Look look{"", theme::Accent(),
              item.ghost ? theme::Dim() : visiting ? theme::Mark() : added ? theme::Swap() : theme::Bar(item.value),
              visiting || added};
    if (item.ghost) {
      look.label = "out";
      look.label_colour = theme::Swap();
    } else {
      if (k == first) look.label = ends.head;
      if (k == last && *ends.tail) look.label += (look.label.empty() ? "" : "/") + std::string(ends.tail);
      if (visiting) {  // temp: the name Queue.c gives the pointer that walks to the end
        look.label += look.label.empty() ? "temp" : "·temp";
        look.label_colour = theme::Mark();
      } else if (added && look.label.empty()) {
        look.label = "new";
        look.label_colour = theme::Swap();
      }
    }
    looks.push_back(std::move(look));
  }

  const int margin = ring ? 2 : 0;  // room for the way back to the head
  const int tail = ring ? 2 : 3;    // "─╮" or "─▶∅" after the last node
  const int pad = zoom - 1;         // blanks either side of a value
  const int box = 4 + 2 * pad;
  std::string link = ends.link;
  for (int k = 0; k < 2 * pad; ++k) link.insert(link.size() - std::string("▶").size(), "─");
  const int pitch = box + 2 + 2 * pad;  // a box and the link after it
  const int per_row = zoom > 1 ? count : std::clamp((width - margin - tail + 2) / pitch, 1, count);
  const int rows = (count + per_row - 1) / per_row;
  // a row gets a line above it only if one of its nodes has a name
  std::vector<bool> named(static_cast<std::size_t>(rows), false);
  for (int k = 0; k < count; ++k) {
    if (!looks[static_cast<std::size_t>(k)].label.empty()) named[static_cast<std::size_t>(k / per_row)] = true;
  }
  const auto layout = [&](int box_height, std::vector<int>& top) {
    int y = 0;
    top.clear();
    for (int r = 0; r < rows; ++r) {
      top.push_back(y + (named[static_cast<std::size_t>(r)] ? 1 : 0));  // where the box starts
      y = top.back() + box_height;
    }
    return y + (ring ? 1 : 0);
  };
  std::vector<int> top;
  const bool boxed = zoom > 1 || layout(3, top) <= height;  // else one line a node
  const int lines = boxed ? layout(3, top) : layout(1, top);
  const int mid = boxed ? 1 : 0;  // the line of a box the links are on, from its top
  int canvas_width = margin + pitch * per_row - (pitch - box) + tail;
  for (int k = 0; k < count; ++k) {  // a long name may stick out past the last node
    const auto& label = looks[static_cast<std::size_t>(k)].label;
    const auto glyphs = std::count_if(label.begin(), label.end(), [](char c) { return (c & 0xC0) != 0x80; });
    canvas_width = std::max(canvas_width, margin + pitch * (k % per_row) + static_cast<int>(glyphs));
  }
  Canvas canvas(canvas_width, lines);

  for (int k = 0; k < count; ++k) {
    const int x = margin + pitch * (k % per_row);
    const int y = top[static_cast<std::size_t>(k / per_row)];
    const Item& item = items[static_cast<std::size_t>(k)];
    const Look& look = looks[static_cast<std::size_t>(k)];
    canvas.Put(x, y - 1, look.label, look.label_colour, true);
    if (boxed) {
      const char* side = look.heavy ? "┃" : item.ghost ? "╎" : "│";
      std::string lid;
      for (int i = 0; i < box - 2; ++i) lid += item.ghost ? "╌" : look.heavy ? "━" : "─";
      canvas.Put(x, y, (look.heavy ? "┏" : "╭") + lid + (look.heavy ? "┓" : "╮"), look.colour, look.heavy);
      canvas.Put(x, y + 1, side, look.colour, look.heavy);
      const std::string blank(static_cast<std::size_t>(pad), ' ');
      canvas.Put(x + 1, y + 1, blank + Padded(item.value) + blank, look.colour, !item.ghost);
      canvas.Put(x + box - 1, y + 1, side, look.colour, look.heavy);
      canvas.Put(x, y + 2, (look.heavy ? "┗" : "╰") + lid + (look.heavy ? "┛" : "╯"), look.colour, look.heavy);
    } else {
      canvas.Put(x, y, "[" + Padded(item.value) + "]", look.colour, !item.ghost, look.heavy);
    }
    if (k + 1 < count) canvas.Put(x + box, y + mid, link, theme::Dim());
    else canvas.Put(x + box, y + mid, ring ? "─╮" : "─▶∅", theme::Dim());
  }

  if (ring) {  // down from the last node, under everything, and up the left into the head
    const int x = margin + pitch * ((count - 1) % per_row) + box + 1;
    const int bottom = lines - 1, entry = top[0] + mid;
    for (int y = top[static_cast<std::size_t>((count - 1) / per_row)] + mid + 1; y < bottom; ++y) {
      canvas.Put(x, y, "│", theme::Dim());
    }
    canvas.Put(0, bottom, "╰", theme::Dim());
    for (int i = 1; i < x; ++i) canvas.Put(i, bottom, "─", theme::Dim());
    canvas.Put(x, bottom, "╯", theme::Dim());
    for (int y = entry + 1; y < bottom; ++y) canvas.Put(0, y, "│", theme::Dim());
    canvas.Put(0, entry, "╭▶", theme::Dim());
  }
  return Centred(canvas.Render());
}

// The node of the tree a step is about, and how to show it.
struct TreeFocus {
  int compared = -1;  // checked against the value going in
  int added = -1;     // just made or just linked in
};

TreeFocus FocusOf(const Step* step) {
  TreeFocus focus;
  if (!step) return focus;
  if (step->op == Op::CompareValues) focus.compared = step->i;
  if (step->op == Op::Grow) focus.added = step->i;
  if (step->op == Op::Link && step->old < 0) focus.added = step->j;
  return focus;
}

// When the tree is too tall to stand up: on its side, the root at the left, larger values above.
Element SidewaysTree(const Player& player) {
  enum class Side { Root, Right, Left };
  const auto& values = player.Values();
  const TreeFocus focus = FocusOf(player.Current());
  Elements lines;
  const auto show = [&](const auto& self, int node, const std::string& prefix, Side side) -> void {
    if (node < 0) return;
    const std::string below = side == Side::Root ? "" : prefix + (side == Side::Right ? "│   " : "    ");
    const std::string above = side == Side::Root ? "" : prefix + (side == Side::Left ? "│   " : "    ");
    self(self, player.Right(node), above, Side::Right);
    const int value = values[static_cast<std::size_t>(node)];
    const bool lit = node == player.Mark() || node == focus.compared || node == focus.added;
    const Color colour = node == player.Mark() ? theme::Mark()
                         : node == focus.compared ? theme::Compare()
                         : node == focus.added    ? theme::Swap()
                                                  : theme::Bar(value);
    const char* branch = side == Side::Root ? "" : side == Side::Right ? "┌── " : "└── ";
    Element number = text(Padded(value)) | bold | color(colour);
    if (lit) number = number | inverted;
    lines.push_back(hbox({text(prefix + branch) | color(theme::Dim()), number}));
    self(self, player.Left(node), below, Side::Left);
  };
  show(show, player.Root(), "", Side::Root);
  return Centred(vbox(std::move(lines)));
}

// A binary tree standing up, as in a textbook: each node above its children, every node in its own
// column in sorted order. The way down from the root to the node being looked at is lit. A zoom
// above 1 spreads the columns and lengthens the lines down to the children.
Element TreeView(const Player& player, int width, int height, int zoom) {
  if (player.Root() < 0) return Centred(text("empty tree") | color(theme::Dim()));
  const auto& values = player.Values();
  std::vector<int> column(values.size(), -1), depth(values.size(), -1), parent(values.size(), -1);
  int count = 0, deepest = 0;
  const auto place = [&](const auto& self, int node, int d) -> void {
    if (node < 0) return;
    const auto n = static_cast<std::size_t>(node);
    for (int child : {player.Left(node), player.Right(node)})
      if (child >= 0) parent[static_cast<std::size_t>(child)] = node;
    self(self, player.Left(node), d + 1);
    column[n] = count++;
    depth[n] = d;
    deepest = std::max(deepest, d);
    self(self, player.Right(node), d + 1);
  };
  place(place, player.Root(), 0);

  const int spacing = zoom > 1 ? 4 * zoom : count * 4 <= width ? 4 : 3;
  const int level = zoom + 1;  // lines from a node down to its children
  if (zoom == 1 && (2 * deepest + 1 > height || count * spacing > width)) return SidewaysTree(player);

  std::vector<bool> lit_path(values.size(), false);  // root to the node being looked at
  for (int node = player.Mark(); node >= 0; node = parent[static_cast<std::size_t>(node)]) {
    lit_path[static_cast<std::size_t>(node)] = true;
  }
  const TreeFocus focus = FocusOf(player.Current());
  const auto centre = [&](int node) { return column[static_cast<std::size_t>(node)] * spacing + 1; };

  Canvas canvas(count * spacing, level * deepest + 1);
  for (std::size_t n = 0; n < values.size(); ++n) {
    if (column[n] < 0) continue;  // taken out of the tree
    const int node = static_cast<int>(n), y = level * depth[n], x = centre(node);
    const bool lit = node == player.Mark() || node == focus.compared || node == focus.added;
    const Color colour = node == player.Mark() ? theme::Mark()
                         : node == focus.compared ? theme::Compare()
                         : node == focus.added    ? theme::Swap()
                                                  : theme::Bar(values[n]);
    canvas.Put(x - 1, y, Padded(values[n]), colour, true, lit);

    const int left = player.Left(node), right = player.Right(node);
    if (left < 0 && right < 0) continue;
    // the line under a node: ┌──┴──┐ out to its children
    const auto edge = [&](int child, const char* corner) {
      const bool on_path = lit_path[static_cast<std::size_t>(child)];
      const Color line = on_path ? theme::Mark() : theme::Dim();
      const int from = std::min(x, centre(child)), to = std::max(x, centre(child));
      for (int i = from; i <= to; ++i) canvas.Put(i, y + 1, "─", line, on_path);
      canvas.Put(centre(child), y + 1, corner, line, on_path);
      for (int down = y + 2; down < y + level; ++down) canvas.Put(centre(child), down, "│", line, on_path);
    };
    if (left >= 0) edge(left, "┌");
    if (right >= 0) edge(right, "┐");
    const bool down_lit = (left >= 0 && lit_path[static_cast<std::size_t>(left)]) ||
                          (right >= 0 && lit_path[static_cast<std::size_t>(right)]);
    canvas.Put(x, y + 1, left >= 0 && right >= 0 ? "┴" : left >= 0 ? "┘" : "└",
               down_lit ? theme::Mark() : theme::Dim(), down_lit);
  }
  return Centred(canvas.Render());
}

// which digit a radix pass is looking at
const char* Place(int exp) { return exp == 1 ? "ones " : exp == 10 ? "tens " : ""; }

// "front" or "back": which end of a list a step worked on
std::string EndName(Shape shape, bool at_head) {
  const Ends ends = EndsOf(shape);
  return at_head ? ends.head : ends.tail;
}

std::string Caption(const Player& player, const Animation& animation) {
  if (const Scene* scene = player.Picture()) return scene->caption;
  const Step* step = player.Current();
  if (!step) return "Press space to play, or → for one step.";
  if (player.Target() != kEmpty && player.Position() == player.Total()) {  // a finished search
    const std::string target = std::to_string(player.Target());
    return player.Found() >= 0
               ? "Found " + target + " at position " + std::to_string(player.Found() + 1) + "."
               : target + " is not in the array.";
  }
  if (player.Position() == player.Total()) {
    return animation.done ? animation.done : "Done: the array is sorted.";
  }
  const auto& v = player.Values();
  const auto at = [&](int i) { return std::to_string(v[i]); };
  switch (step->op) {
    case Op::Compare:
      return "Compare " + at(step->i) + " with " + at(step->j) + ".";
    case Op::CompareValues:
      return "Compare " + std::to_string(step->value) + " with " + std::to_string(step->old) + ".";
    case Op::Swap:
      return "Swap: " + at(step->i) + " and " + at(step->j) + " changed places.";
    case Op::Write:
      if (step->old == kEmpty) {
        return "Put " + std::to_string(step->value) + " in place " + std::to_string(step->i + 1) + ".";
      }
      if (step->value == kEmpty) {
        return "Place " + std::to_string(step->i + 1) + " is free again (it held " +
               std::to_string(step->old) + ").";
      }
      return "Write " + std::to_string(step->value) + " over " + std::to_string(step->old) + ".";
    case Op::Mark:
      if (step->i < 0) return std::string("Finished with this ") + animation.mark + ".";
      return at(step->i) + " is the " + animation.mark + ".";
    case Op::Range:
      if (step->i < 0) return "All parts are done.";
      return "Now working on positions " + std::to_string(step->i + 1) + " to " +
             std::to_string(step->j + 1) + ".";
    case Op::Sorted:
      return at(step->i) + " is in its final place.";
    case Op::Count:
      return at(step->i) + ": " + Place(step->j) + animation.key + " " + std::to_string(step->value) +
             " now counts " + std::to_string(step->old) + ".";
    case Op::Prefix:
      return std::string("Up to ") + Place(step->j) + animation.key + " " +
             std::to_string(step->value) + " fills the first " + std::to_string(step->old) +
             " places.";
    case Op::Aux:
      return std::string(step->j >= 0 ? "Put " : "Shift ") + std::to_string(step->value) + " into " +
             animation.aux + " position " + std::to_string(step->i + 1) + ".";
    case Op::CompareAux:
      return "Compare " + std::to_string(step->value) + " with " + std::to_string(step->old) + ".";
    case Op::Take:
      return "Copy " + std::to_string(step->value) + " back to position " +
             std::to_string(step->i + 1) + ".";
    case Op::Target:
      return "Looking for " + std::to_string(step->value) + ".";
    case Op::Found:
      return step->i >= 0 ? "Found it at position " + std::to_string(step->i + 1) + "."
                          : "It is not in the array.";
    case Op::Insert:
      return "Add " + std::to_string(step->value) + " at the " + EndName(animation.shape, step->i == 0) + ".";
    case Op::Remove:
      return "Take " + std::to_string(step->value) + " from the " +
             EndName(animation.shape, step->i == 0) + ".";
    case Op::Grow:
      return "Make a new node for " + std::to_string(step->value) + ".";
    case Op::Link: {
      const auto node = [&](int i) { return std::to_string(v[static_cast<std::size_t>(i)]); };
      if (step->old >= 0)
        return "Cut " + node(step->old) + " out" +
               (step->j >= 0 ? ", " + node(step->j) + " takes its place." : ".");
      if (step->i < 0) return node(step->j) + " is the root.";
      return "Put " + node(step->j) + " on the " + (step->value ? "right" : "left") + " of " +
             node(step->i) + ".";
    }
    case Op::Show: break;  // a picture has its own caption
  }
  return "";
}

// The zoom for a list or a tree: the biggest, up to 3, at which the most nodes and the deepest
// level any step of the film shows still leave a margin round them.
int NodesZoom(const Player& p, Shape shape, int width, int height) {
  Player copy = p;
  copy.ToStart();
  int most = 0, deepest = 0;
  const auto depth = [&](const auto& self, int node) -> int {
    return node < 0 ? -1 : 1 + std::max(self(self, copy.Left(node)), self(self, copy.Right(node)));
  };
  do {
    most = std::max(most, static_cast<int>(copy.Values().size()));
    if (shape == Shape::Tree) deepest = std::max(deepest, depth(depth, copy.Root()));
  } while (copy.Forward());
  for (int zoom = 3; zoom > 1; --zoom) {
    const bool fits = shape == Shape::Tree
                          ? most * 4 * zoom <= width * 4 / 5 && (zoom + 1) * deepest + 1 <= height * 5 / 6
                          : 2 + most * (4 * zoom + 2) + 3 <= width * 4 / 5;
    if (fits) return zoom;
  }
  return 1;
}

// The zoom of the film on show, worked out again only when the film or the room changes.
int ZoomFor(const Player& p, Shape shape, int width, int height) {
  static std::uint64_t film = 0;
  static int last_width = 0, last_height = 0, zoom = 1;
  if (p.Film() != film || width != last_width || height != last_height) {
    film = p.Film(), last_width = width, last_height = height;
    zoom = shape == Shape::Picture ? Zoom(p.Scenes(), width, height) : NodesZoom(p, shape, width, height);
  }
  return zoom;
}

Element AnimationPage(const View& view, int width, int height) {
  const Entry& entry = view.catalog[view.open];
  const Player& p = view.player;
  // height - footer(1) - info panel(5) - bars border(2) - marker(1)
  const Animation& animation = *entry.animation;
  const bool bars = animation.shape == Shape::Bars;
  const std::string looking =
      p.Target() == kEmpty ? "" : " · looking for " + std::to_string(p.Target());
  const std::string size = bars ? " · n=" + std::to_string(p.Values().size()) : "";
  // the panel holds height - 8 lines: what the bars and their marker line take
  const int zoom = bars ? 1 : ZoomFor(p, animation.shape, width - 2, height - 8);
  Element chart = animation.shape == Shape::Picture ? SceneView(*p.Picture(), width - 2, height - 8, zoom)
                  : animation.shape == Shape::Tree  ? TreeView(p, width - 2, height - 8, zoom)
                  : bars                            ? Charts(p, animation.aux, width - 2, height - 9)
                                                    : Nodes(p, animation.shape, width - 2, height - 8, zoom);
  const std::string input = view.yours ? "yours" : std::string(Name(view.input));
  Element bars_panel = Panel("² " + entry.name + size + " · " + input + looking,
                             theme::Accent(), std::move(chart)) |
                       flex;
  Element status = hbox({
      text(p.Playing() ? " ▶ " : " ‖ ") | color(p.Playing() ? theme::Sorted() : theme::Dim()),
      text(std::to_string(p.Position()) + "/" + std::to_string(p.Total())),
      filler(),
      text(std::to_string(p.Speed()) + " steps/s "),
  });
  Elements tally{text(" compares " + std::to_string(p.Compares())) | color(theme::Compare())};
  if (animation.shape == Shape::Picture) {  // the recorder keeps its own counts
    tally = {text(" " + p.Picture()->tally) | color(theme::Compare())};
  } else if (!bars) {  // a list or a tree: how many nodes, and how often a pointer changed
    if (animation.shape != Shape::Tree) {
      tally = {text(" nodes " + std::to_string(p.Values().size())) | color(theme::Compare())};
    }
    tally.push_back(text("  changes " + std::to_string(p.Writes())) | color(theme::Mark()));
  } else if (p.Target() == kEmpty) {  // a search only looks, so there is nothing to move or write
    tally.push_back(text("  swaps " + std::to_string(p.Swaps())) | color(theme::Swap()));
    tally.push_back(text("  writes " + std::to_string(p.Writes())) | color(theme::Mark()));
  }
  Element counts = hbox(std::move(tally));
  Element info = Panel(std::string("³ ") + animation.big_o + " · " + animation.traits,
                       theme::InfoBox(),
                       vbox({text(" " + Caption(p, animation)), status, counts}));
  Element page = vbox({bars_panel, info});
  if (view.notes.empty()) return page;
  // what to notice about your input, over the first frame until a key is pressed
  Elements lines;
  for (const Lesson& note : view.notes)
    lines.push_back(hbox({text(" ⚑ ") | color(theme::Compare()), paragraph(note.text) | flex}));
  lines.push_back(text(" any key: carry on   e: change it") | color(theme::Dim()));
  Element box = Panel("worth knowing", theme::Compare(), vbox(std::move(lines))) |
                ftxui::size(WIDTH, EQUAL, std::min(48, width - 4)) | clear_under | center;
  return dbox({page, box});
}

// The text, with line numbers, wrapped to the pane. Lines a lesson is about are numbered in red.
Element TextArea(const EditView& edit, int room) {
  std::set<int> marked;
  for (const Lesson& lesson : edit.refused) marked.insert(lesson.line);
  const auto& lines = edit.editor.Lines();
  Elements rows;
  for (int r = 0; r < static_cast<int>(lines.size()); ++r) {
    const std::string& line = lines[r];
    const int size = static_cast<int>(line.size());
    const bool here = r == edit.editor.Row();
    // the cursor may stand just after the last character, so it needs a cell of its own
    const int pieces = std::max(1, (size + (here ? 1 : 0) + room - 1) / room);
    for (int c = 0; c < pieces; ++c) {
      const std::string number = c == 0 ? std::to_string(r + 1) : "";
      Element gutter = text(std::string(3 - std::min<std::size_t>(3, number.size()), ' ') + number + " ") |
                       color(marked.count(r + 1) ? theme::Swap() : theme::Dim());
      const int from = c * room;
      const std::string piece = from < size ? line.substr(from, room) : "";
      const int column = edit.editor.Column();
      if (!here || column / room != c) {
        rows.push_back(hbox({gutter, text(piece)}));
        continue;
      }
      const int at = column - from;
      const std::string under = at < static_cast<int>(piece.size()) ? piece.substr(at, 1) : " ";
      const std::string after = at + 1 < static_cast<int>(piece.size()) ? piece.substr(at + 1) : "";
      rows.push_back(hbox({gutter, text(piece.substr(0, at)), text(under) | inverted, text(after)}) | focus);
    }
  }
  return vbox(std::move(rows)) | yframe | flex;
}

// Why the last run was refused, else what to notice about the one running now.
Element Lessons(const EditView& edit) {
  constexpr std::size_t kShown = 3;  // the rest wait until these are fixed
  const bool refused = !edit.refused.empty();
  const auto& list = refused ? edit.refused : edit.notes;
  Elements out;
  for (std::size_t i = 0; i < list.size() && i < kShown; ++i) {
    const std::string where = list[i].line > 0 ? "line " + std::to_string(list[i].line) + ": " : "";
    out.push_back(hbox({text(refused ? " ✗ " : " ⚑ ") | color(refused ? theme::Swap() : theme::Compare()),
                        paragraph(where + list[i].text) | flex}));
  }
  if (list.size() > kShown)
    out.push_back(text(" and " + std::to_string(list.size() - kShown) + " more") | color(theme::Dim()));
  if (list.empty())
    out.push_back(hbox({text(" "), paragraph("ctrl+s runs it. If it cannot run, the reason shows here.") | flex}) |
                  color(theme::Dim()));
  return vbox(std::move(out));
}

Element EditPage(const View& view, int width) {
  const Entry& entry = view.catalog[view.open];
  const EditView& edit = *view.edit;
  constexpr int kGutter = 4;
  Elements top{hbox({text(" "), paragraph(entry.custom->help) | flex}) | color(theme::Dim())};
  if (!edit.example.empty()) top.push_back(text(" example: " + edit.example) | color(theme::Accent()));
  const int room = std::max(8, width - 2 - kGutter);
  return Panel("² your input · " + entry.name, theme::Accent(),
               vbox({vbox(std::move(top)), separator(), TextArea(edit, room), separator(), Lessons(edit)})) |
         flex;
}

Element SourcePage(const View& view, int height) {
  const Entry& entry = view.catalog[view.open];
  const bool cpp = view.page == Page::CppSource;
  const int visible = height - 4;  // footer, border, note
  const int total = static_cast<int>(view.source.size());
  const int first = std::clamp(view.scroll, 0, std::max(0, total - visible));
  Elements lines;
  for (int i = first; i < total && i < first + visible; ++i) {
    const std::string number = std::to_string(i + 1);
    const bool comment = view.source[i].find_first_not_of(' ') != std::string::npos &&
                         view.source[i].compare(view.source[i].find_first_not_of(' '), 2, "//") == 0;
    lines.push_back(hbox({
        text(std::string(4 - std::min<std::size_t>(3, number.size()), ' ') + number + " ") |
            color(theme::Dim()),
        text(view.source[i]) | color(comment ? theme::Dim() : theme::Text()),
    }));
  }
  if (lines.empty()) {
    const bool there = std::filesystem::exists(cpp ? entry.cpp_file : entry.c_file);
    lines.push_back(text(there ? " This file is empty." : " Could not read the file."));
  }
  lines.push_back(filler());
  lines.push_back(text(entry.animation ? " k: back to the animation"
                                       : " No animation yet for this one: source only.") |
                  color(theme::InfoBox()));
  const auto file = (cpp ? entry.cpp_file : entry.c_file).filename().string();
  return Panel("² " + file, theme::Accent(), vbox(std::move(lines))) | flex;
}

Element Help() {
  return Panel("keys (? closes)", theme::Mark(), Keys()) | clear_under | center;
}

}  // namespace

Element RenderScreen(const View& view, int width, int height, std::vector<Box>* rows) {
  if (width < kMinWidth || height < kMinHeight) {
    return vbox({text("Make the window bigger") | bold | hcenter,
                 text("need " + std::to_string(kMinWidth) + "x" + std::to_string(kMinHeight) +
                      ", have " + std::to_string(width) + "x" + std::to_string(height)) |
                     hcenter,
                 text("q to quit") | hcenter}) |
           center;
  }
  if (view.page == Page::Home) {
    if (rows) rows->clear();  // no list on screen to click
    Element home = Home() | color(theme::Text());
    return view.help ? dbox({home, Help()}) : home;
  }
  const int pane = width - kSidebarWidth;
  Element right;
  std::vector<Hints> bar;
  const int body = height - 1;  // the bar takes two lines
  switch (view.page) {
    case Page::Home:  // handled above
    case Page::Library:
      right = text("Choose something from the library") | color(theme::Dim()) | center;
      bar = {{{{"w s", "choose"}, {"enter", "open"}, {"tab", "code"}, {"/", "find"}}},
             {{{"?", "keys"}, {"esc", "home"}, {"q", "quit"}}}};
      break;
    case Page::Animation: {
      right = AnimationPage(view, pane, body);
      std::vector<std::pair<const char*, const char*>> go{{"tab", "code"}, {"/", "find"}};
      if (view.catalog[view.open].custom) go.insert(go.begin() + 1, {"e", "edit"});
      bar = {{{{"space", "play"}, {"a d", "step"}, {"r", "new"}},
              {{"+ -", "speed"},
               {"[ ]", view.catalog[view.open].animation->shape == Shape::Bars ? "bars" : "size"},
               {"i", "input"}}},
             {go, {{"esc", "back"}, {"?", "keys"}, {"q", "quit"}}}};
      break;
    }
    case Page::Edit:
      right = EditPage(view, pane);
      bar = {{{{"ctrl+s", "run"}, {"tab", "example"}}, {{"esc", "cancel"}}},
             {{{"← → ↑ ↓", "move"}, {"enter", "new line"}}}};
      break;
    case Page::CSource:
    case Page::CppSource:
      right = SourcePage(view, body);
      bar = {{{{"w s", "scroll"}, {"PgUp PgDn", "page"}},
              {{"tab", "next view"}, {"/", "find"}}},
             {{{"esc", "back"}, {"q", "quit"}}}};
      break;
  }
  if (view.searching) {
    const auto typing = text(" type a name or category") | color(theme::Dim());
    bar = {{{{"↑↓", "choose"}, {"enter", "open"}}, {{"esc", "cancel"}}}};
    right = vbox({std::move(right) | flex, typing});
  }
  Elements footer;
  for (const Hints& line : bar) footer.push_back(KeyBar(line));
  Element screen = vbox({
                       hbox({Sidebar(view, rows), right | flex}) | flex,
                       vbox(std::move(footer)),
                   }) |
                   color(theme::Text());
  return view.help ? dbox({screen, Help()}) : screen;
}

}  // namespace algoviz
