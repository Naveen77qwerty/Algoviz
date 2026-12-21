#include "ui/screen.hpp"

#include <algorithm>
#include <string>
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

Element Sidebar(const View& view, std::vector<Box>* boxes) {
  if (boxes) boxes->assign(view.catalog.size(), Box{0, -1, 0, -1});
  Elements lines;
  std::string family;
  for (std::size_t i = 0; i < view.catalog.size(); ++i) {
    const Entry& entry = view.catalog[i];
    if (entry.family != family) {
      family = entry.family;
      lines.push_back(text("▾ " + family) | bold | color(theme::Accent()));
    }
    const bool chosen = static_cast<int>(i) == view.selected;
    Element line = hbox({
        text(chosen ? "▸" : " ") | color(theme::Accent()),
        text(entry.animation ? "● " : "○ ") | color(entry.animation ? theme::Sorted() : theme::Dim()),
        text(entry.name) | flex,
    });
    if (chosen) line = line | bgcolor(theme::Selected()) | bold | focus;
    if (boxes) line = line | reflect((*boxes)[i]);
    lines.push_back(std::move(line));
  }
  return Panel("¹ library", theme::ListBox(), vbox(std::move(lines)) | vscroll_indicator | yframe) |
         size(WIDTH, EQUAL, kSidebarWidth);
}

Element Home(const View& view, int height) {
  Elements families;
  int ready_total = 0;
  for (std::size_t i = 0; i < view.catalog.size();) {
    const std::string& family = view.catalog[i].family;
    int total = 0, ready = 0;
    for (; i < view.catalog.size() && view.catalog[i].family == family; ++i, ++total) {
      ready += view.catalog[i].animation != nullptr;
    }
    ready_total += ready;
    families.push_back(hbox({
        text(" " + family) | size(WIDTH, EQUAL, 21),
        gauge(static_cast<float>(ready) / total) | color(theme::Sorted()) | bgcolor(theme::Selected()) | flex,
        text(" " + std::to_string(ready) + "/" + std::to_string(total) + " ") |
            size(WIDTH, EQUAL, 6),
    }));
  }
  Elements logo;
  for (const char* line : {"▄▀█ █   █▀▀ █▀█ █ █ █ █ ▀█", "█▀█ █▄▄ █▄█ █▄█ ▀▄▀ █ █▄"}) {
    logo.push_back(text(line) | bold | color(theme::Accent()) | hcenter);
  }
  logo.push_back(text("your DSA code, step by step") | color(theme::Dim()) | hcenter);

  Element stats = Panel("² animated " + std::to_string(ready_total) + " of " +
                            std::to_string(view.catalog.size()),
                        theme::InfoBox(), vbox(std::move(families)));
  Element start = Panel("³ start", theme::Mark(),
                        vbox({text(" ↑↓ choose   enter open   q quit"),
                              text(" ● animated  ○ source only   ? keys") | color(theme::Dim())}));
  Elements page{vbox(std::move(logo)), stats, start};
  if (height > 30) page.push_back(filler());
  return vbox(std::move(page));
}

// `rows` lines of bars, then a marker line under them.
Element Bars(const Player& player, int width, int rows) {
  static constexpr const char* kEighths[] = {"▁", "▂", "▃", "▄", "▅", "▆", "▇", "█"};
  const auto& values = player.Values();
  const int count = static_cast<int>(values.size());
  if (count == 0) return text("");
  const int gap = width >= count * 2 ? 1 : 0;
  const int bar = std::clamp(width / count - gap, 1, 5);
  const Step* step = player.Current();
  const int top = *std::max_element(values.begin(), values.end());

  Elements columns;
  for (int i = 0; i < count; ++i) {
    const bool touched = step && step->op != Op::Sorted && step->op != Op::Range &&
                         step->op != Op::Mark && (i == step->i || i == step->j);
    const bool moving = touched && (step->op == Op::Swap || step->op == Op::Write);
    const bool outside = player.RangeFirst() >= 0 && (i < player.RangeFirst() || i > player.RangeLast());
    Color colour = outside ? theme::Dim() : theme::Bar(values[i]);
    if (player.IsSorted(i)) colour = theme::Sorted();
    if (i == player.Mark()) colour = theme::Mark();
    if (touched) colour = moving ? theme::Swap() : theme::Compare();

    const int eighths = std::max(1, values[i] * rows * 8 / std::max(1, top));
    Elements column;
    for (int row = rows - 1; row >= 0; --row) {
      const int fill = std::clamp(eighths - row * 8, 0, 8);
      column.push_back(text(Repeat(fill ? kEighths[fill - 1] : " ", bar)));
    }
    // shape as well as colour, for terminals and eyes without colour
    const char* mark = touched               ? (moving ? "◆" : "▲")
                       : i == player.Mark()  ? "P"
                       : player.IsSorted(i)  ? "─"
                                             : " ";
    column.push_back(text(Repeat(mark, bar)));
    columns.push_back(vbox(std::move(column)) | color(colour));
    if (gap && i + 1 < count) columns.push_back(text(" "));
  }
  return hbox(std::move(columns)) | hcenter;
}

std::string Caption(const Player& player, const Animation& animation) {
  const Step* step = player.Current();
  if (!step) return "Press space to play, or → for one step.";
  if (player.Position() == player.Total()) return "Done: the array is sorted.";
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
  }
  return "";
}

Element AnimationPage(const View& view, int width, int height) {
  const Entry& entry = view.catalog[view.open];
  const Player& p = view.player;
  // height - footer(1) - info panel(5) - bars border(2) - marker(1)
  Element bars = Panel("² " + entry.name + " · n=" + std::to_string(p.Values().size()) + " · " +
                           std::string(Name(view.input)),
                       theme::Accent(), Bars(p, width - 2, height - 9)) |
                 flex;
  Element status = hbox({
      text(p.Playing() ? " ▶ " : " ‖ ") | color(p.Playing() ? theme::Sorted() : theme::Dim()),
      text(std::to_string(p.Position()) + "/" + std::to_string(p.Total())),
      filler(),
      text(std::to_string(p.Speed()) + " steps/s "),
  });
  Element counts = hbox({
      text(" compares " + std::to_string(p.Compares())) | color(theme::Compare()),
      text("  swaps " + std::to_string(p.Swaps())) | color(theme::Swap()),
      text("  writes " + std::to_string(p.Writes())) | color(theme::Mark()),
  });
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
  if (lines.empty()) lines.push_back(text(" Could not read the file."));
  lines.push_back(filler());
  lines.push_back(text(entry.animation ? " a: back to the animation"
                                       : " No animation yet for this one: source only.") |
                  color(theme::InfoBox()));
  const auto file = (cpp ? entry.cpp_file : entry.c_file).filename().string();
  return Panel("² " + file, theme::Accent(), vbox(std::move(lines))) | flex;
}

Element Help() {
  Elements lines;
  for (const char* line :
       {"↑↓ j k     choose in the list", "enter      open it", "c          C / C++ / animation",
        "a          animation", "PgUp PgDn  scroll the source", "space      play / pause",
        "← → h l    step back / forward", "Home End   jump to start / end",
        "r R        new input / restart", "+ -        speed", "[ ]        fewer / more bars",
        "i          input type", "esc        home", "q          quit"}) {
    lines.push_back(text(line));
  }
  return Panel("keys (? closes)", theme::Mark(), vbox(std::move(lines))) | clear_under | center;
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
  const int pane = width - kSidebarWidth;
  Element right;
  const char* keys = " ↑↓ choose  enter open  ? keys  q quit";
  switch (view.page) {
    case Page::Home:
      right = Home(view, height);
      break;
    case Page::Animation:
      right = AnimationPage(view, pane, height);
      keys = " space play ←→ step r new +- speed [] size i input c code esc home ? q quit";
      break;
    case Page::CSource:
    case Page::CppSource:
      right = SourcePage(view, height);
      keys = " ↑↓ choose  enter open  PgUp/PgDn scroll  c next view  esc home  q quit";
      break;
  }
  Element screen = vbox({
      hbox({Sidebar(view, rows), right | flex}) | flex,
      text(keys) | color(theme::Dim()),
  }) | color(theme::Text());
  return view.help ? dbox({screen, Help()}) : screen;
}

}  // namespace algoviz
