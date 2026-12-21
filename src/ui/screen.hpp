#pragma once
#include <ftxui/dom/elements.hpp>
#include <string>
#include <vector>

#include "core/catalog.hpp"
#include "core/input.hpp"
#include "core/player.hpp"

namespace algoviz {

inline constexpr int kMinWidth = 80;
inline constexpr int kMinHeight = 24;
inline constexpr int kSidebarWidth = 28;
inline constexpr int kMaxBars = 48;  // fits the right pane at the minimum width

enum class Page { Home, Library, Animation, CSource, CppSource };

struct View {
  const std::vector<Entry>& catalog;
  int selected;  // row highlighted in the list
  int open;      // entry shown on the right
  Page page;
  const Player& player;
  InputKind input;
  const std::vector<std::string>& source;  // lines of the open file
  int scroll;
  bool help;
  bool searching = false;  // typing into the find box
  std::string query = {};
};

// The whole screen for a terminal of the given size.
// If `rows` is given, it receives the on-screen box of every list entry, for mouse clicks.
ftxui::Element RenderScreen(const View& view, int width, int height,
                            std::vector<ftxui::Box>* rows = nullptr);

}  // namespace algoviz
