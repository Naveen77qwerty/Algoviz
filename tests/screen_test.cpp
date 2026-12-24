#include <gtest/gtest.h>

#include <algorithm>

#include <ftxui/screen/screen.hpp>

#include <filesystem>
#include <map>
#include <regex>

#include "recorders/structures/structures.hpp"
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

// For what a small film draws zoomed: " *" and "(?:─)+" take whatever the zoom puts there. A
// glyph is more than one byte, so it is grouped before it is repeated.
bool Shows(const std::string& out, const char* pattern) { return std::regex_search(out, std::regex(pattern)); }

TEST(Catalog, ListsEveryProgramInBothLanguages) {
  ASSERT_EQ(Catalog().size(), 113u);
  int animated = 0;
  for (const auto& entry : Catalog()) {
    EXPECT_TRUE(std::filesystem::exists(entry.cpp_file)) << entry.cpp_file;
    EXPECT_FALSE(ReadLines(entry.c_file).empty()) << entry.c_file;
    animated += entry.animation != nullptr;
  }
  EXPECT_EQ(animated, 113);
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
  EXPECT_TRUE(Has(out, Catalog().back().animation ? "back to the animation" : "source only"));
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

// The seven stacks, queues and priority queues.
const char* const kStructureNames[] = {"Stack",  "Queue",
                                       "Circular Queue", "Deque",
                                       "Array Priority Queue", "Heap Priority Queue",
                                       "BST Priority Queue"};

// The line of `out` that holds `needle`, or "" if none does.
std::string LineWith(const std::string& out, const char* needle) {
  const auto at = out.find(needle);
  if (at == std::string::npos) return "";
  const auto begin = out.rfind('\n', at) + 1;
  return out.substr(begin, out.find('\n', at) - begin);
}

TEST(Screen, ListsAreBoxedNodesWithTheirEndsNamedInTheMiddle) {
  using Kind = Action::Kind;
  const int entry = Find("Queue");
  ASSERT_GE(entry, 0);
  Player p;
  p.Load(QueueRun({{Kind::Add, 4}, {Kind::Add, 17}, {Kind::Add, 9}}));
  p.ToEnd();
  const auto out = Draw(Page::Animation, entry, p);
  const std::string row = LineWith(out, "─▶∅");
  ASSERT_TRUE(Shows(row, "│ *4 *│(?:─)+▶│ *17 *│(?:─)+▶│ *9 *│─▶∅")) << out;
  EXPECT_TRUE(Shows(out, "╭(?:─)+╮ +╭(?:─)+╮ +╭(?:─)+╮"));
  EXPECT_TRUE(Has(LineWith(out, "front"), "back"));
  // centred: well away from the panel's left edge, and not on the top line of the panel
  EXPECT_GT(row.find("│ ", row.find("││") + 6) - row.find("││"), 12u);
  EXPECT_FALSE(Has(LineWith(out, "² Queue"), "front"));
  EXPECT_TRUE(Has(out, "nodes 3"));
  EXPECT_FALSE(Has(out, "compares"));  // nothing is compared in a list
}

TEST(Screen, ATakenNodeFadesOutAndTheQueueWalkShowsTemp) {
  using Kind = Action::Kind;
  const int entry = Find("Queue");
  Player p;
  p.Load(QueueRun({{Kind::Add, 4}, {Kind::Add, 17}, {Kind::Add, 9}, {Kind::Remove}}));
  while (p.Forward() && !(p.Current()->op == Op::Mark && p.Mark() == 1)) {}
  EXPECT_TRUE(Has(Draw(Page::Animation, entry, p), "back·temp"));  // walked to the end
  EXPECT_TRUE(Shows(Draw(Page::Animation, entry, p), "┃ *17 *┃"));  // and in heavy lines
  Player q;
  q.Load(QueueRun({{Kind::Add, 4}, {Kind::Add, 17}, {Kind::Remove}, {Kind::Add, 9}}));
  while (q.Forward() && q.Current()->op != Op::Remove) {}
  const auto out = Draw(Page::Animation, entry, q);
  EXPECT_TRUE(Shows(out, "╎ *4 *╎")) << out;  // the ghost of what was taken
  EXPECT_TRUE(Has(out, "out"));
  EXPECT_TRUE(Has(LineWith(out, "out"), "front"));  // and the next node is the front now
}

TEST(Screen, ARingLoopsBackToItsHeadAndADequeIsLinkedBothWays) {
  using Kind = Action::Kind;
  Player ring, deque;
  ring.Load(CircularQueueRun({{Kind::Add, 4}, {Kind::Add, 17}, {Kind::Remove}, {Kind::Add, 9}}));
  ring.ToEnd();
  deque.Load(DequeRun({{Kind::Add, 4}, {Kind::Add, 17}, {Kind::Add, 9, true}}));
  deque.ToEnd();
  const auto out = Draw(Page::Animation, Find("Circular Queue"), ring);
  EXPECT_TRUE(Shows(out, "╭▶│ *17 *│(?:─)+▶┃ *9 *┃─╮")) << out;  // 9 was just added: heavy lines
  EXPECT_TRUE(Shows(out, "╰(?:─){12,}╯")) << out;                  // the way back, under the nodes
  EXPECT_TRUE(Shows(Draw(Page::Animation, Find("Deque"), deque), "┃ *9 *┃◀(?:─)*▶│ *4 *│◀(?:─)*▶│ *17 *│─▶∅"));
}

TEST(Screen, LongListsStayBoxedInTheSmallestWindow) {
  for (const char* name : {"Stack", "Circular Queue"}) {
    const int entry = Find(name);
    Player p;
    p.Load(Catalog()[entry].animation->record(MakeInput(InputKind::Random, kMaxBars, 6)));
    p.ToEnd();  // 32 nodes
    const auto out = Draw(Page::Animation, entry, p);
    EXPECT_TRUE(Has(out, "╭──╮")) << name << "\n" << out;
    EXPECT_TRUE(Has(out, "nodes 32")) << name;
  }
}

TEST(Screen, ATreeStandsUpWithEachNodeAboveItsChildren) {
  using Kind = Action::Kind;
  Player p;  // 5 with 3 on its left and 8 on its right
  p.Load(BstPriorityQueueRun({{Kind::Add, 5}, {Kind::Add, 3}, {Kind::Add, 8}}));
  p.ToEnd();
  const auto out = Draw(Page::Animation, Find("BST Priority Queue"), p);
  const std::string root = LineWith(out, " 5 "), branches = LineWith(out, "┴"),
                    leaves = LineWith(out, " 3 ");
  ASSERT_FALSE(branches.empty()) << out;
  EXPECT_TRUE(Shows(branches, "┌((?:─)+)┴\\1┐"));  // as far to each side
  EXPECT_TRUE(Has(leaves, " 8"));  // the children share a line
  EXPECT_LT(out.find(root), out.find(branches));
  EXPECT_LT(out.find(branches), out.find(leaves));
}

TEST(Screen, ASmallListOrTreeSpreadsOutOnABigScreen) {
  using Kind = Action::Kind;
  Player queue, tree;
  queue.Load(QueueRun({{Kind::Add, 4}, {Kind::Add, 17}, {Kind::Add, 9}}));
  queue.ToEnd();
  tree.Load(BstPriorityQueueRun({{Kind::Add, 5}, {Kind::Add, 3}, {Kind::Add, 8}}));
  tree.ToEnd();
  // three times as far apart: two blanks either side of a value, and a link of six
  EXPECT_TRUE(Has(Draw(Page::Animation, Find("Queue"), queue, 160, 45), "│   4  │─────▶│  17  │")) << "queue";
  EXPECT_TRUE(Has(Draw(Page::Animation, Find("BST Priority Queue"), tree, 160, 45), "┌───────────┴───────────┐"));
}

TEST(Screen, ATreeTooTallToStandLiesOnItsSide) {
  std::vector<int> ascending(12);
  for (int i = 0; i < 12; ++i) ascending[static_cast<std::size_t>(i)] = i + 1;
  const int entry = Find("BST Priority Queue");
  Player p;
  p.Load(RecordBstPriorityQueue(ascending));
  while (p.Forward() && p.Current()->op != Op::CompareValues) {}
  while (p.Forward() && !(p.Current()->op == Op::Link && p.Current()->j == 11)) {}  // all twelve in
  const auto small = Draw(Page::Animation, entry, p);  // a chain of 12 needs 23 lines standing
  EXPECT_TRUE(Has(small, "└── 12") || Has(small, "┌── 12")) << small;
  const auto big = Draw(Page::Animation, entry, p, 120, 40);
  EXPECT_TRUE(Has(big, "└───┐")) << big;  // room to stand up
}

TEST(Screen, FreeSlotsOfAQueueAreBlankAndTheFirstFrameDraws) {
  for (const char* name : {"Array Priority Queue", "Heap Priority Queue"}) {
    const int entry = Find(name);
    Player p;
    p.Load(Catalog()[entry].animation->record(MakeInput(InputKind::Random, 12, 1)));
    EXPECT_TRUE(Has(Draw(Page::Animation, entry, p), name)) << name;  // all twelve slots free
    p.Forward();
    const auto out = Draw(Page::Animation, entry, p);
    EXPECT_TRUE(Has(out, "Put ")) << name;
    EXPECT_TRUE(Has(out, "◆")) << name;  // marks the slot that was written
  }
}

TEST(Screen, FinishedStructuresSayWhatTheyDid) {
  for (const char* name : kStructureNames) {
    const int entry = Find(name);
    ASSERT_GE(entry, 0) << name;
    Player p;
    p.Load(Catalog()[entry].animation->record(MakeInput(InputKind::Random, 24, 2)));
    p.ToEnd();
    const auto out = Draw(Page::Animation, entry, p);
    EXPECT_TRUE(Has(out, "Done: ")) << name;
    EXPECT_FALSE(Has(out, "the array is sorted")) << name;  // that is what a sort says
    EXPECT_TRUE(Has(out, Catalog()[entry].animation->done)) << name;  // not cut off
  }
}

TEST(Screen, InfoPanelTitlesOfTheStructuresAreNotCut) {
  for (const char* name : kStructureNames) {
    const int entry = Find(name);
    const auto& animation = *Catalog()[entry].animation;
    Player p;
    p.Load(animation.record(MakeInput(InputKind::Random, 24, 2)));
    const std::string title = std::string("³ ") + animation.big_o + " · " + animation.traits + " ─";
    EXPECT_TRUE(Has(Draw(Page::Animation, entry, p), title.c_str())) << title;
  }
}

TEST(Screen, StructuresDrawAtEveryStageInTheSmallestWindow) {
  for (const char* name : kStructureNames) {
    const int entry = Find(name);
    for (auto kind : {InputKind::Random, InputKind::NearlySorted}) {
      Player p;
      p.Load(Catalog()[entry].animation->record(MakeInput(kind, kMaxBars, 4)));
      for (bool more = true; more; more = p.Forward()) {
        if (p.Position() % 31 == 0 || p.Position() == p.Total()) {  // drawing is slow under the sanitizers
          EXPECT_TRUE(Has(Draw(Page::Animation, entry, p), "[q] quit")) << name << " step " << p.Position();
        }
      }
    }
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
  EXPECT_EQ(names("merge so"),
            (std::vector<std::string>{"Bottom Up Merge Sort", "Merge Sort", "Multithreaded Merge Sort"}));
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
