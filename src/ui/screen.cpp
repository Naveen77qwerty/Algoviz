#include "ui/screen.hpp"

#include <algorithm>
#include <filesystem>
#include <string>
#include <utility>
#include <vector>

#include <ftxui/screen/box.hpp>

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
    {"i", "input type"},            {"esc", "back"},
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
    case Shape::Tree: break;
  }
  return {"", "", "─▶"};
}

// which digit a radix pass is looking at
const char* Place(int exp) { return exp == 1 ? "ones " : exp == 10 ? "tens " : ""; }

// "front" or "back": which end of a list a step worked on
std::string EndName(Shape shape, bool at_head) {
  const Ends ends = EndsOf(shape);
  return at_head ? ends.head : ends.tail;
}

std::string Caption(const Player& player, const Animation& animation) {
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
  }
  return "";
}

Element AnimationPage(const View& view, int width, int height) {
  const Entry& entry = view.catalog[view.open];
  const Player& p = view.player;
  // height - footer(1) - info panel(5) - bars border(2) - marker(1)
  const std::string looking =
      p.Target() == kEmpty ? "" : " · looking for " + std::to_string(p.Target());
  Element bars = Panel("² " + entry.name + " · n=" + std::to_string(p.Values().size()) + " · " +
                           std::string(Name(view.input)) + looking,
                       theme::Accent(), Charts(p, entry.animation->aux, width - 2, height - 9)) |
                 flex;
  Element status = hbox({
      text(p.Playing() ? " ▶ " : " ‖ ") | color(p.Playing() ? theme::Sorted() : theme::Dim()),
      text(std::to_string(p.Position()) + "/" + std::to_string(p.Total())),
      filler(),
      text(std::to_string(p.Speed()) + " steps/s "),
  });
  Elements tally{text(" compares " + std::to_string(p.Compares())) | color(theme::Compare())};
  if (p.Target() == kEmpty) {  // a search only looks, so there is nothing to move or write
    tally.push_back(text("  swaps " + std::to_string(p.Swaps())) | color(theme::Swap()));
    tally.push_back(text("  writes " + std::to_string(p.Writes())) | color(theme::Mark()));
  }
  Element counts = hbox(std::move(tally));
  Element info = Panel(std::string("³ ") + entry.animation->big_o + " · " + entry.animation->traits,
                       theme::InfoBox(),
                       vbox({text(" " + Caption(p, *entry.animation)), status, counts}));
  return vbox({bars, info});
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
    case Page::Animation:
      right = AnimationPage(view, pane, body);
      bar = {{{{"space", "play"}, {"a d", "step"}, {"r", "new"}},
              {{"+ -", "speed"}, {"[ ]", "bars"}, {"i", "input"}}},
             {{{"tab", "code"}, {"/", "find"}},
              {{"esc", "back"}, {"?", "keys"}, {"q", "quit"}}}};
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
