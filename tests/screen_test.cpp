#include <gtest/gtest.h>

#include <algorithm>

#include <ftxui/screen/screen.hpp>

#include <filesystem>
#include <map>
#include <regex>

#include "ui/screen.hpp"

namespace algoviz {
namespace {

const std::vector<Entry>& Catalog() {
  static const auto catalog = LoadCatalog(ALGOVIZ_SOURCE_DIR);
  return catalog;
}

int Find(const std::string& name) {
  for (std::size_t i = 0; i < Catalog().size(); ++i)
    if (Catalog()[i].name == name) return static_cast<int>(i);
  return -1;
}

std::string Draw(Page page, int open, const Player& player, int width = 80, int height = 24,
                 bool help = false) {
  const auto source = ReadLines(Catalog()[open].c_file);
  auto screen = ftxui::Screen::Create(ftxui::Dimension::Fixed(width), ftxui::Dimension::Fixed(height));
  ftxui::Render(screen, RenderScreen({Catalog(), open, open, page, player, InputKind::Random, source,
                                      0, help},
                                     width, height));
  // drop colour codes so symbols can be matched next to each other
  return std::regex_replace(screen.ToString(), std::regex("\x1b\\[[0-9;]*m"), "");
}

bool Has(const std::string& out, const char* needle) { return out.find(needle) != std::string::npos; }

TEST(Catalog, ListsEveryProgramInBothLanguages) {
  ASSERT_EQ(Catalog().size(), 113u);
  int animated = 0;
  for (const auto& entry : Catalog()) {
    EXPECT_TRUE(std::filesystem::exists(entry.cpp_file)) << entry.cpp_file;
    EXPECT_FALSE(ReadLines(entry.c_file).empty()) << entry.c_file;
    animated += entry.animation != nullptr;
  }
  EXPECT_EQ(animated, 20);
}

TEST(Catalog, NamesAreSplitIntoWords) {
  std::vector<std::string> names;
  for (const auto& entry : Catalog()) names.push_back(entry.name);
  for (const char* wanted : {"Knapsack01 Variants", "BSP Tree", "AVL Tree", "N Queens Bitmask",
                             "Longest Common Subsequence Variants", "Topological Sort DFS"}) {
    EXPECT_NE(std::find(names.begin(), names.end(), wanted), names.end()) << wanted;
  }
}

TEST(Screen, LongNamesWrapInsteadOfBeingCut) {
  const std::vector<std::string> source;
  const Player player;
  const int open = Find("Longest Common Subsequence Variants");
  auto screen = ftxui::Screen::Create(ftxui::Dimension::Fixed(80), ftxui::Dimension::Fixed(24));
  ftxui::Render(screen, RenderScreen({Catalog(), open, open, Page::Library, player,
                                      InputKind::Random, source, 0, false},
                                     80, 24));
  const auto out = std::regex_replace(screen.ToString(), std::regex("\x1b\\[[0-9;]*m"), "");
  EXPECT_TRUE(Has(out, "Subsequence Variants"));  // the end of the name is on screen
}

TEST(Screen, HomeShowsOnlyTheNameAndKeys) {
  const auto out = Draw(Page::Home, 0, Player{});
  EXPECT_TRUE(Has(out, "DSA, step by step"));
  EXPECT_TRUE(Has(out, "open library"));
  EXPECT_TRUE(Has(out, "q | quit"));  // the last key is not cut off
  EXPECT_FALSE(Has(out, "library ─"));
}

TEST(Screen, LibraryAsksForAChoice) {
  const auto out = Draw(Page::Library, 0, Player{});
  EXPECT_TRUE(Has(out, "¹ library"));
  EXPECT_TRUE(Has(out, "Choose something from the library"));
  EXPECT_TRUE(Has(out, "[enter] open"));
}

TEST(Screen, ListScrollsToTheSelection) {
  const auto out = Draw(Page::CSource, static_cast<int>(Catalog().size()) - 1, Player{});
  EXPECT_TRUE(Has(out, ("● " + Catalog().back().name).c_str()));
  EXPECT_TRUE(Has(out, "source only"));
}

TEST(Screen, BarsMoveAfterASwap) {
  const int bubble = Find("Bubble Sort");
  ASSERT_GE(bubble, 0);
  Player p;
  p.Load(Catalog()[bubble].animation->record({99, 1}));
  p.Forward();
  const auto before = Draw(Page::Animation, bubble, p);
  EXPECT_TRUE(Has(before, "▲"));
  p.Forward();
  const auto after = Draw(Page::Animation, bubble, p);
  EXPECT_TRUE(Has(after, "◆"));
  EXPECT_TRUE(Has(after, "[q] quit"));
}

TEST(Screen, SecondArrayIsDrawn) {
  for (const char* name : {"Counting Sort", "Radix Sort", "Bucket Sort"}) {
    const int entry = Find(name);
    ASSERT_GE(entry, 0) << name;
    Player p;
    p.Load(Catalog()[entry].animation->record(MakeInput(InputKind::Random, kMaxBars, 1)));
    while (p.Forward() && p.Current()->op != Op::Aux) {}
    const auto out = Draw(Page::Animation, entry, p);
    EXPECT_TRUE(Has(out, "Put ")) << name;
    EXPECT_TRUE(Has(out, "◆")) << name;
    EXPECT_TRUE(Has(out, "[q] quit")) << name;
  }
}

TEST(Screen, AnEmptyFileIsSaidToBeEmptyNotUnreadable) {
  const int entry = Find("Deque");  // Deque.cpp has nothing in it
  ASSERT_GE(entry, 0);
  const std::vector<std::string> nothing;
  auto screen = ftxui::Screen::Create(ftxui::Dimension::Fixed(80), ftxui::Dimension::Fixed(24));
  ftxui::Render(screen, RenderScreen({Catalog(), entry, entry, Page::CppSource, Player{},
                                      InputKind::Random, nothing, 0, false},
                                     80, 24));
  const auto out = std::regex_replace(screen.ToString(), std::regex("\x1b\\[[0-9;]*m"), "");
  EXPECT_TRUE(Has(out, "This file is empty."));
  EXPECT_FALSE(Has(out, "Could not read"));
}

TEST(Catalog, FindsByNameOrCategory) {
  const auto names = [](const std::string& query) {
    std::vector<std::string> out;
    for (int i : Matches(Catalog(), query)) out.push_back(Catalog()[i].name);
    return out;
  };
  EXPECT_EQ(names("merge so"), (std::vector<std::string>{"Bottom Up Merge Sort", "Merge Sort", "Multithreaded Merge Sort"}));
  EXPECT_EQ(names("SORTING").size(), 14u);  // a category brings all of its entries
  EXPECT_EQ(names("").size(), Catalog().size());
  EXPECT_TRUE(names("zzz").empty());
}

TEST(Screen, FindFiltersTheList) {
  const std::vector<std::string> source;
  const Player player;
  const auto draw = [&](const std::string& query) {
    auto screen = ftxui::Screen::Create(ftxui::Dimension::Fixed(80), ftxui::Dimension::Fixed(24));
    ftxui::Render(screen, RenderScreen({Catalog(), Find("Merge Sort"), 0, Page::Library, player,
                                        InputKind::Random, source, 0, false, true, query},
                                       80, 24));
    return std::regex_replace(screen.ToString(), std::regex("\x1b\\[[0-9;]*m"), "");
  };
  const auto out = draw("merge");
  EXPECT_TRUE(Has(out, "/merge"));
  EXPECT_TRUE(Has(out, "Merge Sort"));
  EXPECT_FALSE(Has(out, "Bubble Sort"));
  EXPECT_TRUE(Has(draw("zzz"), "no match"));
}

TEST(Screen, TooSmallAndHelp) {
  EXPECT_TRUE(Has(Draw(Page::Home, 0, Player{}, 60, 15), "Make the window bigger"));
  EXPECT_TRUE(Has(Draw(Page::Home, 0, Player{}, 80, 24, true), "tab | show code"));
}

}  // namespace
}  // namespace algoviz
