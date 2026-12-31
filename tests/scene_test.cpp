#include <gtest/gtest.h>

#include <regex>
#include <set>
#include <sstream>
#include <string>

#include <ftxui/screen/screen.hpp>

#include "core/player.hpp"
#include "fits.hpp"
#include "recorders/film.hpp"
#include "recorders/sorting/sorts.hpp"
#include "ui/scene_view.hpp"

namespace algoviz {
namespace {

std::string Render(const Scene& scene, int width = 50, int height = 16, int zoom = 1) {
  auto screen = ftxui::Screen::Create(ftxui::Dimension::Fixed(width), ftxui::Dimension::Fixed(height));
  ftxui::Render(screen, SceneView(scene, width, height, zoom));
  return std::regex_replace(screen.ToString(), std::regex("\x1b\\[[0-9;]*m"), "");
}

bool Has(const std::string& out, const std::string& needle) { return out.find(needle) != std::string::npos; }

// the line of `out` that has `needle` in it
std::string LineWith(const std::string& out, const std::string& needle) {
  std::istringstream in(out);
  for (std::string line; std::getline(in, line);)
    if (Has(line, needle)) return line;
  return "";
}

TEST(Film, TheFirstShotIsShownAtTheStartAndEachLaterOneIsAStep) {
  Film film;
  ++film.Count("compares");
  film.Shot({}, "start");
  film.Shot({}, "one");
  ++film.Count("writes");
  film.Shot({}, "two");
  Player p;
  p.Load(film.Take());
  EXPECT_EQ(p.Total(), 2u);
  ASSERT_NE(p.Picture(), nullptr);
  EXPECT_EQ(p.Picture()->caption, "start");
  EXPECT_EQ(p.Picture()->tally, "compares 1");
  p.ToEnd();
  EXPECT_EQ(p.Picture()->caption, "two");
  EXPECT_EQ(p.Picture()->tally, "compares 1  writes 1");
  p.Back();
  EXPECT_EQ(p.Picture()->caption, "one");
  p.ToStart();
  EXPECT_EQ(p.Picture()->caption, "start");
}

TEST(Film, ProblemsGrowWithTheInputAndTheSameInputGivesTheSameProblem) {
  EXPECT_EQ(Sized(std::vector<int>(4), 3, 9), 3);
  EXPECT_EQ(Sized(std::vector<int>(24), 3, 9), 6);
  EXPECT_EQ(Sized(std::vector<int>(48), 3, 9), 9);
  EXPECT_EQ(Seeded({5, 6, 7})(), Seeded({5, 6, 7})());
  EXPECT_NE(Seeded({5, 6, 7})(), Seeded({5, 6, 8})());
}

TEST(Film, ProgramsDrawnAsOneArrayHaveNoPicture) {
  Player p;
  p.Load(RecordBubbleSort({3, 1, 2}));
  EXPECT_EQ(p.Picture(), nullptr);
}

TEST(SceneView, ATableLinesItsCellsUpUnderTheNamesOfTheColumns) {
  GridPanel grid{"dp", {"", "A", "B", "C"}, {"", "A", "C"}, {}};
  grid.cells = {{{"0"}, {"0"}, {"0"}, {"0"}},
                {{"0"}, {"1"}, {"1"}, {"1"}},
                {{"0"}, {"1"}, {"1"}, {"2", Tone::Mark}}};
  const auto out = Render({{grid}, "", ""});
  EXPECT_TRUE(Has(out, "    A B C"));
  EXPECT_TRUE(Has(out, "C 0 1 1 2"));
  EXPECT_TRUE(Has(out, "dp"));
}

TEST(SceneView, ASudokuHasLinesBetweenItsBoxes) {
  GridPanel grid{"", {}, {}, {}, 3};
  for (int r = 0; r < 9; ++r) {
    grid.cells.emplace_back();
    for (int c = 0; c < 9; ++c) grid.cells.back().push_back({std::to_string((r + c) % 9 + 1)});
  }
  const auto out = Render({{grid}, "", ""});
  EXPECT_TRUE(Has(out, "1 2 3 │ 4 5 6 │ 7 8 9"));
  EXPECT_TRUE(Has(out, "──────┼───────┼──────"));
}

GraphPanel Square(bool directed) {
  GraphPanel graph;
  graph.nodes = {{"0", 0, 0}, {"1", 100, 0}, {"2", 0, 100}, {"3", 100, 100, Tone::Mark}};
  graph.edges = {{0, 1, "4"}, {0, 2, "7"}, {1, 3, ""}, {2, 3, "", Tone::Done}};
  graph.directed = directed;
  return graph;
}

TEST(SceneView, AGraphJoinsItsNodesWithDottedLinesAndPutsTheWeightOnThem) {
  const auto out = Render({{Square(false)}, "", ""});
  const auto top = LineWith(out, "(0)");
  EXPECT_TRUE(Has(top, "(0)⠒⠒")) << out;
  EXPECT_TRUE(Has(top, "4"));
  EXPECT_TRUE(Has(top, "⠒(1)"));
  EXPECT_TRUE(Has(out, "⡇"));  // down from 0 to 2
  EXPECT_TRUE(Has(out, "7"));
}

TEST(SceneView, TheNodeBeingWorkedOnLosesItsBracketsToStandOut) {
  const auto out = Render({{Square(false)}, "", ""});
  EXPECT_TRUE(Has(LineWith(out, "(2)"), "⠒ 3 ")) << out;
}

TEST(SceneView, AnEdgeOfADirectedGraphEndsInAnArrow) {
  const auto out = Render({{Square(true)}, "", ""});
  EXPECT_TRUE(Has(out, "→(1)")) << out;
  EXPECT_TRUE(Has(out, "↓"));
}

// 0, 1 and 2 in a row, joined as given.
GraphPanel Row(const std::vector<std::pair<int, int>>& pairs) {
  GraphPanel graph;
  for (int k = 0; k < 3; ++k) graph.nodes.push_back({std::to_string(k), 50 * k, 50});
  for (auto [a, b] : pairs) graph.edges.push_back({a, b});
  return graph;
}

TEST(SceneView, ALineGoesRoundANodeInItsWaySoItCannotBeReadAsTwoEdges) {
  const auto chain = Render({{Row({{0, 1}, {1, 2}})}, "", ""});
  EXPECT_TRUE(Has(LineWith(chain, "(1)"), "⠒(1)⠒")) << chain;
  const auto skip = Render({{Row({{0, 2}})}, "", ""});
  const auto row = LineWith(skip, "(1)");
  EXPECT_FALSE(Has(row, "⠒(1)") || Has(row, "(1)⠒")) << skip;  // 0-2 does not run behind 1
  EXPECT_NE(std::regex_replace(skip, std::regex("[ ()012\n]"), ""), "") << skip;  // but it is drawn
}

// Every number drawn that is not a node: the weights, as they can be read.
std::multiset<std::string> Weights(const std::string& out) {
  std::multiset<std::string> found;
  static const std::regex number("\\(?-?[0-9]+\\)?");
  for (auto it = std::sregex_iterator(out.begin(), out.end(), number); it != std::sregex_iterator(); ++it)
    if (it->str().front() != '(') found.insert(it->str());
  return found;
}

TEST(SceneView, EveryWeightCanBeReadWhereLinesCrossOrShareALine) {
  // a square and both its diagonals, which cross where both their middles are
  const GraphPanel square{"", {{"0", 0, 0}, {"1", 100, 0}, {"2", 0, 100}, {"3", 100, 100}},
                          {{0, 3, "11"}, {1, 2, "22"}, {0, 1, "33"}, {2, 3, "44"}, {0, 2, "55"}, {1, 3, "66"}}};
  const auto out = Render({{square}, "", ""}, 30, 7);
  EXPECT_EQ(Weights(out), (std::multiset<std::string>{"11", "22", "33", "44", "55", "66"})) << out;
  // arcs both ways share one line: each weight is on the half by its own head
  const GraphPanel pair{"", {{"0", 0, 50}, {"1", 100, 50}}, {{0, 1, "12"}, {1, 0, "34"}}, true};
  const auto both = LineWith(Render({{pair}, "", ""}), "(0)");
  EXPECT_EQ(Weights(both), (std::multiset<std::string>{"12", "34"})) << both;
  EXPECT_LT(both.find("34"), both.find("12")) << both;  // 1>0 weighs 34, and its head is at 0
}

TEST(SceneView, ATreeStandsUpWithEachNodeOverItsChildren) {
  TreePanel tree{"", {{"50", Tone::Plain, {1, 2}}, {"30", Tone::Plain, {3, -1}}, {"70", Tone::Plain, {-1, 4}},
                      {"20"}, {"80"}}, 0};
  const auto out = Render({{tree}, "", ""});
  EXPECT_TRUE(Has(out, "┌───┴───┐")) << out;
  EXPECT_TRUE(Has(out, "30      70"));
  EXPECT_TRUE(Has(out, "┌─┘       └─┐"));  // a lone child keeps its side
}

TEST(SceneView, ANodeWithManyChildrenIsJoinedToAllOfThemAndTheyKeepApart) {
  TreePanel tree{"", {{"[20 40]", Tone::Plain, {1, 2, 3}}, {"[5]"}, {"[25 30]"}, {"[50 60]"}}, 0};
  const auto out = Render({{tree}, "", ""});
  EXPECT_TRUE(Has(out, "[5] [25 30] [50 60]")) << out;
  EXPECT_TRUE(Has(out, "┌─────┼───────┐")) << out;
}

TEST(SceneView, ATreeTooTallToStandUpLiesOnItsSide) {
  TreePanel tree{"", {{"50", Tone::Plain, {1, 2}}, {"30", Tone::Plain, {3, -1}}, {"70"}, {"20"}}, 0};
  const auto out = Render({{tree}, "", ""}, 50, 4);
  EXPECT_TRUE(Has(out, "├─ 30")) << out;
  EXPECT_TRUE(Has(out, "│  ├─ 20"));
}

TEST(SceneView, AListThatLoopsBackPointsUpIntoTheNodeItLoopsTo) {
  ListPanel list{"", {{"1", Tone::Plain, "head"}, {"2"}, {"3", Tone::Mark, "slow"}, {"4"}}, "─▶", 2};
  const auto out = Render({{list}, "", ""});
  EXPECT_TRUE(Has(out, "│ 1│─▶│ 2│─▶┃ 3┃─▶│ 4│─╮")) << out;
  EXPECT_TRUE(Has(out, "┗▲━┛"));
  EXPECT_TRUE(Has(out, "╰─────────╯"));
}

TEST(SceneView, AListTooLongForOneRowCarriesOnBelow) {
  ListPanel list{"", {}, "◀▶", -1};
  for (int k = 1; k <= 10; ++k) list.nodes.push_back({std::to_string(k)});
  const auto out = Render({{list}, "", ""});
  EXPECT_TRUE(Has(out, "│ 8│─↵")) << out;
  EXPECT_TRUE(Has(out, "│ 9│◀▶│10│─▶∅"));
}

TEST(SceneView, PanelsSitSideBySideWhenTheyFitAndOneAboveTheOtherWhenNot) {
  const GridPanel small{"", {}, {"a"}, {{{"1"}, {"2"}}}};
  EXPECT_TRUE(Has(LineWith(Render({{small, small}, "", ""}), "a"), "a 1 2   a 1 2"));
  GridPanel wide{"", {}, {"b"}, {{}}};
  for (int k = 0; k < 15; ++k) wide.cells[0].push_back({"9"});
  const auto out = Render({{wide, wide}, "", ""});
  EXPECT_EQ(LineWith(out, "b").find("b", LineWith(out, "b").find("b") + 1), std::string::npos);
}

TEST(SceneView, ZoomedATableOfShortCellsIsDrawnAsBoxesRoundTheCellsThatHoldSomething) {
  GridPanel grid;
  grid.columns = {"0", "1", "2"};
  grid.rows = {"a", "b"};
  grid.cells = {{{"1"}, {"2", Tone::Mark}, {"3"}}, {{"4"}, {""}}};  // b holds nothing past its first
  const std::string out = Render({{grid}, ""}, 90, 27, 3);
  EXPECT_TRUE(Has(out, "┌───┬───┬───┐")) << out;
  EXPECT_TRUE(Has(LineWith(out, " a "), "│ 1 │ 2 │ 3 │")) << out;
  EXPECT_TRUE(Has(out, "├───┼───┴───┘")) << out;  // b's row stops where its cells do
  EXPECT_TRUE(Has(LineWith(out, " b "), "│ 4 │")) << out;
  const std::string zoomed = Render({{grid}, ""}, 90, 27, 4);  // three blanks either side, three lines inside
  EXPECT_TRUE(Has(LineWith(zoomed, " a "), "│   1   │   2   │   3   │")) << zoomed;
}

TEST(SceneView, ZoomedATreeSpreadsOutAndAListGetsLongerLinks) {
  TreePanel tree;
  tree.nodes = {{"5", Tone::Plain, {1, 2}}, {"3"}, {"8"}};
  tree.root = 0;
  ListPanel list;
  list.nodes = {{"1"}, {"2"}};
  const std::string out = Render({{tree, list}, ""}, 90, 27, 2);
  EXPECT_TRUE(Has(out, "┌───┴───┐")) << out;  // each child a place of 8 away, not 4
  EXPECT_TRUE(Has(out, "│  1 │───▶│  2 │")) << out;
}

TEST(SceneView, ZoomKeepsTwoPanelsAndTheirGapWithinTheMargin) {
  GridPanel grid;
  grid.cells = {{{"1"}, {"2"}, {"3"}}};
  const Scene scene{{grid, grid}, ""};
  constexpr int width = 45, height = 12;
  const int zoom = Zoom({scene}, width, height);
  EXPECT_EQ(zoom, 3);
  EXPECT_LE(Extent(scene, width, height, zoom).first, width * 4 / 5);
}

TEST(SceneView, AFilmIsZoomedAsMuchAsItsBiggestPictureAllows) {
  GridPanel small, big;
  small.cells = {{{"1"}, {"2"}}};
  big.cells = {std::vector<Cell>(20, Cell{"9"})};
  EXPECT_EQ(Zoom({{{small}, ""}}, 50, 15), 4);
  EXPECT_EQ(Zoom({{{small}, ""}, {{big}, ""}}, 50, 15), 1);  // 20 boxes or 20 spread cells are too wide
  EXPECT_EQ(Zoom({}, 50, 15), 1);
}

}  // namespace
}  // namespace algoviz
