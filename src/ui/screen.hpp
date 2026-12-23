#pragma once
#include <ftxui/dom/elements.hpp>
#include <string>
#include <vector>

#include "core/catalog.hpp"
#include "core/input.hpp"
#include "core/player.hpp"
#include "custom/custom.hpp"
#include "ui/editor.hpp"

namespace algoviz {

inline constexpr int kMinWidth = 80;
inline constexpr int kMinHeight = 24;
inline constexpr int kSidebarWidth = 28;
inline constexpr int kMaxBars = 48;  // fits the right pane at the minimum width

enum class Page { Home, Library, Animation, CSource, CppSource, Edit };

// The edit page: your text, and what the last try taught.
struct EditView {
  const Editor& editor;
  const std::vector<Lesson>& refused;  // why the last run was refused
  const std::vector<Lesson>& notes;    // what to notice about the input running now
  std::string example = {};            // name of the example in the box, if one was picked
};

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
  const EditView* edit = nullptr;  // for Page::Edit
  bool yours = false;              // the animation runs your input, not a generated one
  std::vector<Lesson> notes = {};  // shown over a fresh run of your input
};

// The whole screen for a terminal of the given size.
// If `rows` is given, it receives the on-screen box of every list entry, for mouse clicks.
ftxui::Element RenderScreen(const View& view, int width, int height,
                            std::vector<ftxui::Box>* rows = nullptr);

}  // namespace algoviz
