// Your own input: the text it is read from, the editor it is typed in, and every program that takes it.
#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <random>
#include <regex>
#include <string>

#include <ftxui/screen/screen.hpp>

#include "custom/form.hpp"
#include "custom/registry.hpp"
#include "fits.hpp"
#include "ui/canvas.hpp"
#include "ui/editor.hpp"
#include "ui/screen.hpp"

namespace algoviz {

void PrintTo(const Lesson& l, std::ostream* os) { *os << "{line " << l.line << ": " << l.text << "}"; }

namespace {

const std::vector<Entry>& Catalog() {
  static const auto catalog = LoadCatalog(ALGOVIZ_SOURCE_DIR);
  return catalog;
}

std::vector<int> WithCustom() {
  std::vector<int> found;
  for (std::size_t i = 0; i < Catalog().size(); ++i)
    if (Catalog()[i].custom) found.push_back(static_cast<int>(i));
  return found;
}

int Find(const std::string& name) {
  for (std::size_t i = 0; i < Catalog().size(); ++i)
    if (Catalog()[i].name == name) return static_cast<int>(i);
  return -1;
}

bool Has(const std::string& out, const std::string& needle) { return out.find(needle) != std::string::npos; }

std::string Lessons(const std::vector<Lesson>& lessons) {
  std::string out;
  for (const Lesson& l : lessons) out += "[line " + std::to_string(l.line) + "] " + l.text + "\n";
  return out;
}

// ---- the form ----

std::string Try(const std::string& name, const std::string& text, bool* ran = nullptr) {
  const int i = Find(name);
  EXPECT_GE(i, 0) << name;
  if (i < 0) return "";
  const Outcome o = Catalog()[i].custom->run(text);
  if (ran) *ran = o.trace.has_value();
  return Lessons(o.refused) + Lessons(o.notes);
}

TEST(Form, ReadsKeysValuesCommentsAndValuesCarriedOnToTheNextLines) {
  Form f("# a comment\nvalues: 5 3,8 # and one here\n  1\n\nfind: 3\n", {{"values", "numbers"}, {"find", "one"}});
  EXPECT_EQ(f.Ints("values", 0, 99, "why", 1, 9, "why"), (std::vector<int>{5, 3, 8, 1}));
  EXPECT_EQ(f.Int("find", 0, 99, "why"), 3);
  EXPECT_EQ(f.Find("values")->line, 2);
  EXPECT_TRUE(f.Ok());
}

TEST(Form, KeysIgnoreCaseAndSpacesBeforeTheColon) {
  Form f("  Values : 1 2", {{"values", "numbers"}});
  EXPECT_EQ(f.Ints("values", 0, 99, "why", 1, 9, "why"), (std::vector<int>{1, 2}));
}

TEST(Form, SaysWhichLineIsWrongAndWhy) {
  const auto refused = [](const std::string& text) {
    Form f(text, {{"values", "the numbers to sort"}, {"find", "the number to look for", false}});
    f.Ints("values", 0, 99, "bars are drawn 0 to 99 tall", 1, 4, "4 fit");
    return f.Refused().refused;
  };
  EXPECT_EQ(refused("values: 5 x 7"), (std::vector<Lesson>{{1, "`x` is not a number."}}));
  EXPECT_EQ(refused("values: 5 2.5"),
            (std::vector<Lesson>{{1, "`2.5` is not a whole number. Only whole numbers are used here."}}));
  EXPECT_EQ(refused("values: 5\n -3"),
            (std::vector<Lesson>{{2, "-3 is not between 0 and 99: bars are drawn 0 to 99 tall."}}));
  EXPECT_EQ(refused("values: 99999999999"),
            (std::vector<Lesson>{{1, "99999999999 is not between 0 and 99: bars are drawn 0 to 99 tall."}}));
  EXPECT_EQ(refused("values: 1 2 3 4 5"), (std::vector<Lesson>{{1, "5 values given, at most 4 allowed: 4 fit."}}));
  EXPECT_EQ(refused("values:"), (std::vector<Lesson>{{1, "`values` is empty: give at least 1 value."}}));
  EXPECT_EQ(refused(""), (std::vector<Lesson>{{0, "Add a line `values: ...` with the numbers to sort."}}));
  EXPECT_EQ(refused("5 3 8"), (std::vector<Lesson>{{1, "`5 3 8` has no name in front. Start the line with one, "
                                                       "like `values: 5 3 8`."},
                                                   {0, "Add a line `values: ...` with the numbers to sort."}}));
  EXPECT_EQ(refused("values: 1\nvalue: 2").front(),
            (Lesson{2, "`value` is not something this program reads. It reads: values, find."}));
  EXPECT_EQ(refused("values: 1\nvalues: 2").front(),
            (Lesson{2, "`values` was already given on line 1. Keep one of them."}));
}

TEST(Form, ReportsEachBadNumberOncePerFieldAtItsFirstLine) {
  Form f("first: x 101\n x 101 y\nsecond: x 101", {{"first", "numbers"}, {"second", "numbers"}});
  EXPECT_FALSE(f.Ints("first", 0, 99, "why", 1, 9, "why"));
  EXPECT_FALSE(f.Ints("second", 0, 99, "why", 1, 9, "why"));
  EXPECT_EQ(f.Refused().refused,
            (std::vector<Lesson>{{1, "`x` is not a number."}, {1, "101 is not between 0 and 99: why."},
                                 {2, "`y` is not a number."}, {3, "`x` is not a number."},
                                 {3, "101 is not between 0 and 99: why."}}));
}

TEST(Form, ReportsEveryRowWhoseLengthDiffersFromTheFirst) {
  Form f("table: 1 2\n3\n4 5 6\n7 8\n9", {{"table", "a table"}});
  EXPECT_FALSE(f.Rows("table", 0, 99, "why", 10, 10, "why"));
  EXPECT_EQ(f.Refused().refused,
            (std::vector<Lesson>{
                {2, "This row has 1 numbers but the first has 2. Every row must be as long as the first."},
                {3, "This row has 3 numbers but the first has 2. Every row must be as long as the first."},
                {5, "This row has 1 numbers but the first has 2. Every row must be as long as the first."}}));
}

TEST(Form, AWrongKeyDoesNotAlsoComplainAboutTheLinesUnderIt) {
  Form f("valuez: 1\n 2\n 3\nvalues: 4", {{"values", "numbers"}});
  f.Ints("values", 0, 99, "why", 1, 9, "why");
  EXPECT_EQ(f.Refused().refused.size(), 1u) << Lessons(f.Refused().refused);
}

TEST(Form, ReadsQuotedTextWithItsSpaces) {
  const auto read = [](const std::string& text, const char* counts_bytes = nullptr) {
    Form f(text, {{"pieces", "the text"}});
    const auto got = f.Texts("pieces", counts_bytes);
    return std::pair{got.value_or(std::vector<std::string>{"(refused)"}), f.Refused().refused};
  };
  EXPECT_EQ(read("pieces: \"Hello, \" world,fox \"\"").first,
            (std::vector<std::string>{"Hello, ", "world", "fox", ""}));
  EXPECT_EQ(read("pieces: a\n  \"b c\"").first, (std::vector<std::string>{"a", "b c"}));
  EXPECT_EQ(read("pieces: \"open").second,
            (std::vector<Lesson>{{1, "A quote is not closed. (A # starts a comment, so it cannot be inside one.)"}}));
  EXPECT_EQ(read("pieces: café").first, (std::vector<std::string>{"café"}));
  EXPECT_EQ(read("pieces: café", "Rope.c").second,
            (std::vector<Lesson>{{1, "`café` is not plain ASCII. Rope.c counts bytes, and a letter like é is two of "
                                     "them, so its lengths and indices would not match the letters you see."}}));
}

TEST(Form, RefusesHugeTextAtOnce) {
  Form f(std::string(100000, '1'), {{"values", "numbers"}});
  EXPECT_FALSE(f.Ok());
}

// ---- the editor ----

TEST(Editor, TypesSplitsAndJoinsLines) {
  Editor e;
  e.Set("ab");
  e.Type('c');
  EXPECT_EQ(e.Text(), "abc");
  e.Left();
  e.Enter();
  EXPECT_EQ(e.Text(), "ab\nc");
  EXPECT_EQ(e.Row(), 1);
  EXPECT_EQ(e.Column(), 0);
  e.Backspace();  // joins them again
  EXPECT_EQ(e.Text(), "abc");
  EXPECT_EQ(e.Column(), 2);
  e.End();
  e.Enter();
  e.Type('d');
  e.Up();
  e.End();
  e.Delete();  // pulls the line below up
  EXPECT_EQ(e.Text(), "abcd");
}

TEST(Editor, ArrowsWrapAtTheEndsOfLinesAndStopAtTheEndsOfTheText) {
  Editor e;
  e.Set("ab\nc");
  e.Home();
  e.Left();  // to the end of the line above
  EXPECT_EQ(e.Row(), 0);
  EXPECT_EQ(e.Column(), 2);
  e.Right();
  EXPECT_EQ(e.Row(), 1);
  EXPECT_EQ(e.Column(), 0);
  e.Down();
  EXPECT_EQ(e.Column(), 1);  // the last line: to its end
  e.Up();
  e.Up();
  EXPECT_EQ(e.Column(), 0);  // the first line: to its start
  e.Backspace();             // nothing before the start
  EXPECT_EQ(e.Text(), "ab\nc");
}

TEST(Editor, TakesOnlyPlainCharacters) {
  Editor e;
  EXPECT_FALSE(e.Type('\t'));
  EXPECT_FALSE(e.Type('\x7f'));
  EXPECT_FALSE(e.Type(static_cast<char>(0xc3)));
  EXPECT_TRUE(e.Type('#'));
  e.Set("a\tb\r\nc");
  EXPECT_EQ(e.Text(), "ab\nc");
}

// ---- every program that takes your input ----

std::vector<std::vector<int>> Inputs() {
  std::vector<std::vector<int>> all;
  for (auto kind : {InputKind::Random, InputKind::Reversed, InputKind::NearlySorted, InputKind::FewUnique})
    for (int size : {4, 12, 24, 48})
      for (std::uint32_t seed : {1u, 2u, 3u})
        all.push_back(MakeInput(kind, size, seed * 7 + static_cast<std::uint32_t>(size)));
  return all;
}

// What any run must look like, whatever was typed.
// `measure` also draws about 40 of the stages and checks each fits its pane; drawing is slow, so only the examples do.
void ExpectSound(const Entry& entry, const std::string& text, const Outcome& outcome, bool measure = false) {
  const int lines = static_cast<int>(std::count(text.begin(), text.end(), '\n')) + 1;
  ASSERT_NE(outcome.trace.has_value(), !outcome.refused.empty()) << entry.name << "\n" << text;
  for (const auto* list : {&outcome.refused, &outcome.notes}) {
    for (const Lesson& l : *list) {
      EXPECT_FALSE(l.text.empty()) << entry.name;
      EXPECT_LE(l.text.size(), 220u) << entry.name << ": " << l.text;
      EXPECT_GE(l.line, 0) << entry.name;
      EXPECT_LE(l.line, lines) << entry.name << ": " << l.text << "\n" << text;
    }
  }
  if (!outcome.trace) return;
  const Trace& trace = *outcome.trace;
  Player p;
  p.Load(trace);
  EXPECT_LE(p.Total(), 4000u) << entry.name << "\n" << text;
  if (entry.animation->shape == Shape::Picture) {
    ASSERT_NE(p.Picture(), nullptr) << entry.name;
    const std::size_t every = std::max<std::size_t>(1, p.Total() / 40);
    for (bool more = true; more; more = p.Forward()) {
      EXPECT_LE(Glyphs(p.Picture()->caption), 49) << entry.name << ": " << p.Picture()->caption;
      EXPECT_FALSE(p.Picture()->caption.empty()) << entry.name;
      std::string why;
      if (measure && (p.Position() % every == 0 || p.Position() == p.Total())) {
        EXPECT_TRUE(Fits(*p.Picture(), &why)) << entry.name << " step " << p.Position() << ": " << why << "\n" << text;
      }
    }
    EXPECT_EQ(p.Picture()->caption.rfind("Done", 0), 0u) << entry.name << " ends on: " << p.Picture()->caption;
  } else {
    p.ToEnd();
  }
}

TEST(Custom, EveryProgramTakesYourOwnInput) {
  EXPECT_EQ(Catalog().size(), 113u);
  for (const Entry& entry : Catalog()) {
    EXPECT_NE(entry.animation, nullptr) << entry.c_file;
    EXPECT_NE(entry.custom, nullptr) << entry.c_file;
  }
}

TEST(Custom, TheTextOfAnyProblemPlaysTheSameAnimation) {
  for (int i : WithCustom()) {
    const Entry& entry = Catalog()[i];
    for (const auto& input : Inputs()) {
      const std::string text = entry.custom->text(input);
      const Outcome outcome = entry.custom->run(text);
      ASSERT_TRUE(outcome.trace) << entry.name << "\n" << text << "\n" << Lessons(outcome.refused);
      EXPECT_TRUE(*outcome.trace == entry.animation->record(input)) << entry.name << "\n" << text;
    }
  }
}

TEST(Custom, ExamplesRunUnlessTheyAreMeantToBeRefused) {
  for (int i : WithCustom()) {
    const Entry& entry = Catalog()[i];
    EXPECT_GE(entry.custom->examples.size(), 3u) << entry.name;
    for (const Example& example : entry.custom->examples) {
      const Outcome outcome = entry.custom->run(example.text);
      const bool meant = std::string(example.name).ends_with("(refused)");
      EXPECT_EQ(!outcome.trace, meant) << entry.name << ": " << example.name << "\n" << Lessons(outcome.refused);
      if (std::string(example.name).find("wrong answer") != std::string::npos) {  // and says so
        EXPECT_TRUE(Has(Lessons(outcome.notes), "missed")) << entry.name << ": " << example.name << "\n"
                                                             << Lessons(outcome.notes);
      }
      ExpectSound(entry, example.text, outcome, true);
    }
  }
}

// Text a learner might type: the problem on screen with some of it broken.
std::string Mutated(std::string text, std::mt19937& rng) {
  static const std::string kTyped = "0123456789-+.,: #\nabxyz";
  static const char* kNumbers[] = {"0", "-1", "-999999", "100", "1000", "2147483647", "99999999999", "1.5", "007"};
  const int changes = 1 + static_cast<int>(rng() % 4);
  for (int k = 0; k < changes; ++k) {
    const std::size_t at = text.empty() ? 0 : rng() % (text.size() + 1);
    switch (rng() % 7) {
      case 0: if (!text.empty() && at < text.size()) text.erase(at, 1); break;
      case 1: text.insert(at, 1, kTyped[rng() % kTyped.size()]); break;
      case 2: text.insert(at, std::string(" ") + kNumbers[rng() % std::size(kNumbers)] + " "); break;
      case 3: {  // drop a line
        const auto start = text.rfind('\n', at == 0 ? 0 : at - 1);
        const auto from = start == std::string::npos ? 0 : start;
        const auto end = text.find('\n', at);
        text.erase(from, (end == std::string::npos ? text.size() : end) - from);
        break;
      }
      case 4: text += "\n" + text.substr(0, rng() % (text.size() + 1)); break;  // a line twice
      case 5: text = text.substr(0, at); break;                                // cut short
      case 6: text.insert(at, "\nnope: 1\n"); break;
    }
  }
  return text;
}

TEST(Custom, AnythingTypedRunsOrIsRefusedWithAReason) {
  for (int i : WithCustom()) {
    const Entry& entry = Catalog()[i];
    std::mt19937 rng(static_cast<std::uint32_t>(i));
    for (int k = 0; k < 150; ++k) {
      const auto input = MakeInput(static_cast<InputKind>(k % 4), 4 + static_cast<int>(rng() % 45), rng());
      const std::string text = Mutated(entry.custom->text(input), rng);
      ExpectSound(entry, text, entry.custom->run(text));
    }
    for (const char* text : {"", "\n\n", "# only a comment", ":", "::::", "x:", "-", "\x7f"})
      ExpectSound(entry, text, entry.custom->run(text));
  }
}

std::string TryPath(const char* path, const std::string& text, bool* ran = nullptr) {
  const Custom* custom = CustomFor(path);
  EXPECT_NE(custom, nullptr) << path;
  if (!custom) return "";
  const Outcome o = custom->run(text);
  if (ran) *ran = o.trace.has_value();
  return Lessons(o.refused) + Lessons(o.notes);
}

TEST(Graphs, AnEdgeTypedWrongSaysHowToWriteIt) {
  const char* bfs = "Algorithms/Traversal/BFS";
  const char* kahn = "Algorithms/Traversal/TopologicalSort";
  EXPECT_TRUE(Has(TryPath(bfs, "nodes: 3\nedges: 0 - 1\nstart: 0"),
                  "`0 - 1`: write an edge with no spaces in it, as 0-1."));
  EXPECT_TRUE(Has(TryPath(bfs, "nodes: 3\nedges: 0 1 1 2\nstart: 0"),
                  "`0 1`: join the two nodes of an edge with a dash"));
  EXPECT_TRUE(Has(TryPath(bfs, "nodes: 4\nedges: 0-1-2-3\nstart: 0"),
                  "is a path, not one edge: write each of its edges, as 0-1 1-2 2-3."));
  EXPECT_TRUE(Has(TryPath(bfs, "nodes: 3\nedges: 0-1:4\nstart: 0"),
                  "has a weight, but these edges have none: write 0-1."));
  EXPECT_TRUE(Has(TryPath(bfs, "nodes: 5\nedges: 0-5\nstart: 0"),
                  "there is no node 5; with nodes: 5 they are 0 to 4."));
  EXPECT_TRUE(Has(TryPath(bfs, "nodes: 3\nedges: 0-1 1-0\nstart: 0"), "`1-0` is the edge 0-1 again"));
  EXPECT_TRUE(Has(TryPath(kahn, "nodes: 3\nedges: 0>1 0>1"), "`0>1` is given twice"));
  // an edge copied from a program of the other kind is said once, however many there are
  const std::string arcs = TryPath(bfs, "nodes: 4\nedges: 0>1 1>2 2>3\nstart: 0");
  EXPECT_TRUE(Has(arcs, "`0>1` and 2 more have a direction, but these edges go both ways: write each with a dash"))
      << arcs;
  EXPECT_EQ(std::count(arcs.begin(), arcs.end(), '\n'), 1) << arcs;
  EXPECT_TRUE(Has(TryPath(kahn, "nodes: 3\nedges: 0-1"),
                  "`0-1` has no direction, but these arcs go one way: write 0>1"));
  // a loop says what it would mean to this C file, and that before its direction
  const std::string loop = TryPath("Algorithms/Traversal/BipartiteCheck", "nodes: 3\nedges: 1>1");
  EXPECT_TRUE(Has(loop, "no graph with a loop is bipartite")) << loop;
  EXPECT_FALSE(Has(loop, "direction")) << loop;
}

TEST(Graphs, AWeightTypedWrongSaysWhatAWeightMustBe) {
  const char* list = "data_structures/non-linear/Graphs/WeightedAdjacencyListGraph";
  EXPECT_TRUE(Has(TryPath(list, "nodes: 3\nedges: 0-1"), "`0-1` has no weight: write it after a colon, as 0-1:1."));
  EXPECT_TRUE(Has(TryPath(list, "nodes: 3\nedges: 0-1:x"), "the weight after the colon must be a whole number"));
  EXPECT_TRUE(Has(TryPath(list, "nodes: 3\nedges: 0-1:-10"),
                  "the weight -10 is not between -9 and 99: a weight is drawn at most two characters wide."));
  bool ran = false;
  TryPath(list, "nodes: 3\nedges: 0-1:-9 1-2:0", &ran);
  EXPECT_TRUE(ran);
  const std::string wide = TryPath(list, "nodes: 8\nedges: 0-1:11 0-2:12 0-3:13 0-4:14 0-5:15 0-6:16 0-7:17");
  EXPECT_TRUE(Has(wide, "0's list holds 7 pairs like (1,11): a row 52 cells wide")) << wide;
}

TEST(Graphs, ANoteSaysWhatTheCDoesThatYouMightNotExpect) {
  bool ran = false;
  const std::string bfs = TryPath("Algorithms/Traversal/BFS", "nodes: 5\nedges: 0-1 0-2 3-4\nstart: 0", &ran);
  EXPECT_TRUE(ran);
  EXPECT_TRUE(Has(bfs, "so 0 tries 2 and 1 in that order: the last given first.")) << bfs;
  EXPECT_TRUE(Has(bfs, "3 and 4 can't be reached from 0")) << bfs;
  EXPECT_TRUE(Has(TryPath("Algorithms/Traversal/Kosaraju", "nodes: 2\nedges: 0>1 1>0"), "a cycle of two"));
  EXPECT_TRUE(Has(TryPath("Algorithms/Traversal/TopologicalSortDFS", "nodes: 2\nedges: 0>1 1>0"),
                  "the C prints an order anyway"));
}

TEST(WeightedGraphs, ANegativeWeightSaysWhyDijkstraCantTakeIt) {
  const std::string why = TryPath("Algorithms/Greedy/Dijkstra", "nodes: 3\nedges: 0-1:4 1-2:-2\nstart: 0");
  EXPECT_TRUE(Has(why, "Dijkstra settles the nearest node for good")) << why;
  EXPECT_TRUE(Has(why, "Bellman-Ford takes negative weights")) << why;
  bool ran = false;  // where negative weights are fine, they run
  for (const char* path : {"Algorithms/Greedy/Prim", "Algorithms/Greedy/Kruskal", "Algorithms/Greedy/Boruvka"}) {
    EXPECT_TRUE(Has(TryPath(path, "nodes: 3\nedges: 0-1:4 1-2:-2", &ran), "Negative weights are fine")) << path;
    EXPECT_TRUE(ran) << path;
  }
  TryPath("Algorithms/DP/BellmanFord", "nodes: 3\nedges: 0>1:4 1>2:-2", &ran);
  EXPECT_TRUE(ran);
}

TEST(WeightedGraphs, ANoteSaysWhatTheCWillDoWithThisGraph) {
  const char* dijkstra = "Algorithms/Greedy/Dijkstra";
  EXPECT_TRUE(Has(TryPath(dijkstra, "nodes: 4\nedges: 0-1:4 2-3:1\nstart: 0"),
                  "2 and 3 can't be reached from 0: the C prints 2147483647, INT_MAX, as their distance."));
  EXPECT_TRUE(Has(TryPath(dijkstra, "nodes: 4\nedges: 0-1:5 0-2:5 1-3:1 2-3:1"),
                  "1 and 2 are equally near, at 5: minDistance's <= takes the last of equals, so 2 is settled first."));
  EXPECT_TRUE(Has(TryPath("Algorithms/Greedy/Boruvka", "nodes: 4\nedges: 0-1:2 2-3:1"), "used to loop for ever"));
  EXPECT_TRUE(Has(TryPath("Algorithms/Greedy/Kruskal", "nodes: 3\nedges: 0-1:1 1-2:1 0-2:1"), "qsort"));
  EXPECT_TRUE(Has(TryPath("Algorithms/Greedy/Prim", "nodes: 4\nedges: 0-1:2 2-3:1"), "so 2 and 3 stay out"));
  const char* bellman = "Algorithms/DP/BellmanFord";
  EXPECT_TRUE(Has(TryPath(bellman, "nodes: 3\nedges: 0>1:2 1>2:-3 2>1:1"), "finds it on its extra pass"));
  EXPECT_TRUE(Has(TryPath(bellman, "nodes: 4\nedges: 0>1:5 2>3:-2 3>2:1"), "so bellmanFord() never sees it"));
  EXPECT_TRUE(Has(TryPath(bellman, "nodes: 2\nedges: 0>1:4 1>0:7"), "each weight on the half by its own head"));
  const char* floyd = "Algorithms/DP/FloydWarshall";
  EXPECT_TRUE(Has(TryPath(floyd, "nodes: 5\nedges: 0>1:1"), "change it to #define V 5"));
  EXPECT_FALSE(Has(TryPath(floyd, "nodes: 4\nedges: 0>1:1"), "#define V"));
  EXPECT_TRUE(Has(TryPath(floyd, "nodes: 4\nedges: 0>1:1 1>0:-2"), "dist[0][0] ends below 0"));
}

TEST(WeightedGraphs, LimitsSayWhatTheyKeepReadable) {
  EXPECT_TRUE(Has(TryPath("Algorithms/DP/FloydWarshall", "nodes: 7\nedges: 0>1:1"),
                  "the table of every pair fits beside 6"));
  std::string edges, arcs;
  for (int a = 0; a < 7; ++a)
    for (int b = a + 1; b < 7; ++b) edges += " " + std::to_string(a) + "-" + std::to_string(b) + ":1";
  for (int a = 0; a < 6; ++a)
    for (int b = 0; b < 6; ++b)
      if (a != b) arcs += " " + std::to_string(a) + ">" + std::to_string(b) + ":1";
  EXPECT_TRUE(Has(TryPath("Algorithms/Greedy/Kruskal", "nodes: 7\nedges:" + edges),
                  "21 edges; 18 is the most that keeps every weight readable"));
  EXPECT_TRUE(Has(TryPath("Algorithms/DP/BellmanFord", "nodes: 6\nedges:" + arcs),
                  "30 arcs; 24 is the most that keeps every weight readable"));
  bool ran = false;
  TryPath("Algorithms/Greedy/Dijkstra", "nodes: 7\nedges:" + edges, &ran);  // its picture has room for them all
  EXPECT_TRUE(ran);
}

TEST(Matching, TextTypedWrongOrOutOfReachSaysWhy) {
  const char* kmp = "Algorithms/Strings/KMP";
  EXPECT_TRUE(Has(TryPath(kmp, "text: GEEKS FOR GEEKS\npattern: GEEK"),
                  "`text` holds 3 pieces: put it in quotes to keep its spaces, as \"GEEKS FOR GEEKS\"."));
  EXPECT_TRUE(Has(TryPath(kmp, "text: café\npattern: f"), "kmpSearch counts bytes"));
  EXPECT_TRUE(Has(TryPath(kmp, "text: ABABABABABABAB\npattern: ABABABABABA"), "10 letters keep each to one digit"));
  EXPECT_TRUE(Has(TryPath(kmp, "text: ABCDEFGHIJKLMNOPQRSTUVWXYZABCDEFGH\npattern: ABCDEFGHIJ"),
                  "hang m-1 past the text's end"));
  EXPECT_TRUE(Has(TryPath("Algorithms/Strings/BoyerMoore", "text: ABABABABABABABABABAB\npattern: ABABABABABABABABA"),
                  "16 letters is what fits across"));
  bool ran = false;
  TryPath(kmp, "text: \"GEEKS FOR GEEKS\"\npattern: GEEK", &ran);
  EXPECT_TRUE(ran);
}

TEST(Matching, ANoteSaysWhatTheCWillDoWithTheseStrings) {
  const char* rk = "Algorithms/Strings/RabinKarp";
  EXPECT_TRUE(Has(TryPath(rk, "text: ABC\npattern: \"\""), "rabinKarp returns 0 when m == 0"));
  EXPECT_TRUE(Has(TryPath(rk, "text: AB\npattern: ABC"), "returns 0 before it looks"));
  EXPECT_TRUE(Has(TryPath(rk, "text: \"hello world\"\npattern: World"), "'a' (97) is not 'A' (65)"));
  EXPECT_TRUE(Has(TryPath(rk, "text: \"BAG OF CATS\"\npattern: CAT"), "1 window has the pattern's hash, 97"));
  EXPECT_TRUE(Has(TryPath("Algorithms/Strings/KMP", "text: AAAA\npattern: AA"), "j = lps[m-1] keeps its border"));
}

// Every frame of what this text runs, drawn in the room the screen gives it; false if it is refused.
bool RunsAndFits(const char* path, const std::string& text) {
  const Outcome o = CustomFor(path)->run(text);
  if (!o.trace) {
    ADD_FAILURE() << path << " refused:\n" << Lessons(o.refused) << text;
    return false;
  }
  Player p;
  p.Load(*o.trace);
  std::string why;
  for (bool more = true; more; more = p.Forward())
    if (!Fits(*p.Picture(), &why) || Glyphs(p.Picture()->caption) > 49) {
      ADD_FAILURE() << path << " step " << p.Position() << ": " << p.Picture()->caption << "\n" << why << text;
      return false;
    }
  return true;
}

std::string Repeated(const std::string& value, int times) {
  std::string out;
  for (int k = 0; k < times; ++k) out += " " + value;
  return out;
}

TEST(GreedyInput, EachLimitFitsAtItsEdgeAndSaysWhyPastIt) {
  const char* activities = "Algorithms/Greedy/ActivitySelection";
  std::string rows;
  for (int k = 0; k < 13; ++k) rows += "\n" + std::to_string(k * 2) + " 37";
  EXPECT_TRUE(RunsAndFits(activities, "activities:" + rows));
  EXPECT_TRUE(Has(TryPath(activities, "activities:" + rows + "\n30 31"), "a bar a line, and 13 fit down"));

  const char* coins = "Algorithms/Greedy/CoinChange";
  EXPECT_TRUE(RunsAndFits(coins, "coins: 1\namount: 15"));
  EXPECT_TRUE(Has(TryPath(coins, "coins: 1\namount: 16"), "Greedy takes 16 coins here; with numbers 2 wide, 15 fit"));
  EXPECT_TRUE(RunsAndFits(coins, "coins:" + Repeated("9", 21) + " 1\namount: 9"));
  EXPECT_TRUE(Has(TryPath(coins, "coins:" + Repeated("9", 23) + "\namount: 9"), "22 one-digit coins"));

  const char* bag = "Algorithms/Greedy/FractionalKnapsack";
  const std::string items = "items:\n1 999\n1 -99\n99 1\n98 2\n97 3\n96 4\n95 5";
  EXPECT_TRUE(RunsAndFits(bag, items + "\ncapacity: 100"));
  EXPECT_TRUE(RunsAndFits(bag, items + "\ncapacity: 999"));  // drawn more than a unit a cell
  EXPECT_TRUE(Has(TryPath(bag, items + "\n1 1\ncapacity: 5"), "7 fit across"));

  const char* kadane = "Algorithms/Greedy/Kadane";
  EXPECT_TRUE(RunsAndFits(kadane, "values:" + Repeated("-9 9", 7) + " -9"));
  EXPECT_TRUE(RunsAndFits(kadane, "values:" + Repeated("90", 11)));
  EXPECT_TRUE(Has(TryPath(kadane, "values:" + Repeated("80", 12)),
                  "160, in row cur, is 3 characters wide, and 11 columns that wide fit across; these are 12."));
  EXPECT_TRUE(Has(TryPath(kadane, "values:" + Repeated("1", 16)), "15 columns two characters wide"));

  const char* huffman = "Algorithms/Greedy/HuffmanCoding";
  EXPECT_TRUE(RunsAndFits(huffman, "letters: a b c d e f g\ncounts: 1 2 4 8 16 32 64"));
  EXPECT_TRUE(RunsAndFits(huffman, "letters: a b c d e f g\ncounts: 99 99 99 99 99 99 99"));
  EXPECT_TRUE(Has(TryPath(huffman, "letters: a b c d e f g h\ncounts: 1 1 1 1 1 1 1 1"), "7 fit across"));
}

TEST(GreedyInput, WrongInputSaysWhatTheCWouldDoWithIt) {
  const char* coins = "Algorithms/Greedy/CoinChange";
  EXPECT_TRUE(Has(TryPath(coins, "coins: 1 2\namount: -4"), "as if it were done"));
  const char* bag = "Algorithms/Greedy/FractionalKnapsack";
  EXPECT_TRUE(Has(TryPath(bag, "items:\n-2 10\ncapacity: 5"), "make room in the bag"));
  EXPECT_TRUE(Has(TryPath(bag, "items:\n120 10\ncapacity: 5"), "five characters wide"));
  const char* activities = "Algorithms/Greedy/ActivitySelection";
  EXPECT_TRUE(Has(TryPath(activities, "activities:\n5 3"), "(5, 3) finishes before it starts"));
  const char* gale = "Algorithms/Greedy/GaleShapley";
  const std::string all = "\n0 1 2 3\n0 1 2 3\n0 1 2 3";
  EXPECT_TRUE(Has(TryPath(gale, "men:\n0 0 0 2" + all + "\nwomen:\n0 1 2 3" + all),
                  "m0's list names w0 more than once and leaves out w1"));
  EXPECT_TRUE(Has(TryPath(gale, "men:\n0 1 2 3" + all + "\nwomen:" + all + "\n1 1 2 3"), "could not rank m0"));
  EXPECT_TRUE(Has(TryPath(gale, "men:" + all + "\nwomen:\n0 1 2 3" + all), "fixed at #define N 4"));
  const char* huffman = "Algorithms/Greedy/HuffmanCoding";
  EXPECT_TRUE(Has(TryPath(huffman, "letters: ab\ncounts: 1"), "put spaces between them"));
  EXPECT_TRUE(Has(TryPath(huffman, "letters: é\ncounts: 1"), "takes two"));
  EXPECT_TRUE(Has(TryPath(huffman, "letters: \" \" a\ncounts: 1 2"), "use _ in its place"));
  EXPECT_TRUE(Has(TryPath(huffman, "letters:\ncounts: 1"), "0 letters but 1 count"));
  EXPECT_TRUE(Has(TryPath(huffman, "letters: a b c\ncounts: 1 2"), "each letter needs its own"));
}

TEST(GreedyInput, ANoteSaysWhatTheCWillDoWithThisInput) {
  const char* activities = "Algorithms/Greedy/ActivitySelection";
  EXPECT_TRUE(Has(TryPath(activities, "activities:\n0 1\n2 4\n3 4\n4 6"),
                  "(2, 4) and (3, 4) finish together: the earlier start is tried first"));
  EXPECT_TRUE(Has(TryPath(activities, "activities:\n0 2\n2 2"), "(2, 2) takes no time"));
  const char* coins = "Algorithms/Greedy/CoinChange";
  EXPECT_TRUE(Has(TryPath(coins, "coins: 1 3 4\namount: 6"), "Greedy takes 3 coins, 4 1 1, but 3 3 is only 2"));
  EXPECT_TRUE(Has(TryPath(coins, "coins: 5 3\namount: 9"), "left with 1 and prints \"No solution\", yet 3 3 3"));
  EXPECT_TRUE(Has(TryPath(coins, "coins: 4 6\namount: 7"), "\"No solution\" is right this time"));
  EXPECT_TRUE(Has(TryPath(coins, "coins: 5 1 5\namount: 7"), "5 is given twice"));
  EXPECT_EQ(TryPath(coins, "coins: 1 2 5 10\namount: 18"), "");  // greedy is right here: nothing to add
  const char* bag = "Algorithms/Greedy/FractionalKnapsack";
  EXPECT_TRUE(Has(TryPath(bag, "items:\n4 20\n3 -6\ncapacity: 6"), "B is worth less than nothing, so it is skipped"));
  EXPECT_TRUE(Has(TryPath(bag, "items:\n2 6\n3 5\n4 12\ncapacity: 5"), "A and C are worth the same per unit"));
  EXPECT_TRUE(Has(TryPath("Algorithms/Greedy/Kadane", "values: -3 -1 -4"), "the largest alone, -1"));
  const char* gale = "Algorithms/Greedy/GaleShapley";
  EXPECT_TRUE(Has(TryPath(gale, "men:" + Repeated("\n0 1 2 3", 4) + "\nwomen:" + Repeated("\n3 2 1 0", 4)),
                  "so 10 asks are spent again"));
  EXPECT_EQ(TryPath(gale, "men:\n0 1 2 3\n1 0 2 3\n2 0 1 3\n3 0 1 2\nwomen:" + Repeated("\n0 1 2 3", 4)), "");
  const char* huffman = "Algorithms/Greedy/HuffmanCoding";
  EXPECT_TRUE(Has(TryPath(huffman, "letters: a\ncounts: 10"), "One letter: it gets the one-bit code 0"));
  EXPECT_TRUE(Has(TryPath(huffman, "letters: a b c d\ncounts: 2 3 3 4"), "Nodes tie at 3"));
  EXPECT_FALSE(Has(TryPath(huffman, "letters: a b c d\ncounts: 2 2 3 3"), "tie"));  // both 2s join, then both 3s
}

TEST(GreedyInput, AcceptsEmptyInputsAndSkipsUnusableCoinsAndItems) {
  const auto accepts = [](const char* path, const char* input, const char* note) {
    EXPECT_TRUE(RunsAndFits(path, input));
    EXPECT_TRUE(Has(TryPath(path, input), note));
  };
  accepts("Algorithms/Greedy/ActivitySelection", "activities:", "No activities");
  accepts("Algorithms/Greedy/Kadane", "values:", "maximum sum is 0");
  accepts("Algorithms/Greedy/CoinChange", "coins: 0 -3 1\namount: 5", "Coins of 0 or less are skipped");
  accepts("Algorithms/Greedy/FractionalKnapsack", "items:\n0 10\ncapacity: 0", "taken whole even at capacity 0");
  accepts("Algorithms/Greedy/HuffmanCoding", "letters:\ncounts:", "no codes to print");
}

std::string Same(char c, int times) { return std::string(static_cast<std::size_t>(times), c); }

TEST(DynamicProgrammingInput, EachLimitFitsAtItsEdgeAndSaysWhyPastIt) {
  const std::string dp = "Algorithms/DP/";
  const auto fits = [&](const std::string& name, const std::string& text) {
    return RunsAndFits((dp + name).c_str(), text);
  };
  const auto refused = [&](const std::string& name, const std::string& text, const std::string& why) {
    return Has(TryPath((dp + name).c_str(), text), why);
  };
  EXPECT_TRUE(fits("Fibonacci", "n: 20"));
  EXPECT_TRUE(refused("Fibonacci", "n: 21", "up to F(20) = 6765 the cells fit across"));
  EXPECT_TRUE(fits("FibonacciVariants", "n: 6"));
  EXPECT_TRUE(refused("FibonacciVariants", "n: 7", "6 levels fit down"));

  const std::string coins = "coins: 88 89 90 91 92 93 94 95 96 97 98 99";
  EXPECT_TRUE(fits("CoinChange", coins + "\namount: 15"));
  EXPECT_TRUE(refused("CoinChange", coins + "\namount: 16", "16 fit across: 0 to 15"));
  EXPECT_TRUE(fits("CoinChangeVariants", "coins: 1 2 3 4 5 6 7 8 9 10 11 12\namount: 14"));
  EXPECT_TRUE(refused("CoinChangeVariants", "coins: 1\namount: 15", "15 fit across: 0 to 14"));

  // values of 99 make the best value three characters wide, so 12 columns fit: room 0 to 11
  const std::string heavy = "weights: 1 1 1 1 1\nvalues: 99 99 99 99 99";
  for (const char* name : {"Knapsack01", "Knapsack01Variants"}) {
    EXPECT_TRUE(fits(name, heavy + "\ncapacity: 11")) << name;
    EXPECT_TRUE(refused(name, heavy + "\ncapacity: 12", "12 columns that wide fit across: room 0 to 12 is 13"))
        << name;
    EXPECT_TRUE(fits(name, "weights: 1 2 3 4 5\nvalues: 1 2 3 4 5\ncapacity: 15")) << name;
  }
  EXPECT_TRUE(fits("Knapsack01", "weights: 1 2 3 4 5 6 7\nvalues: 9 9 9 9 9 9 9\ncapacity: 15"));
  EXPECT_TRUE(refused("Knapsack01Variants", "weights: 1 1 1 1 1 1\nvalues: 1 1 1 1 1 1\ncapacity: 3", "5 fit down"));

  EXPECT_TRUE(fits("SubsetSum", "set:" + Repeated("99", 12) + "\nsum: 15"));
  EXPECT_TRUE(refused("SubsetSum", "set:" + Repeated("1", 13) + "\nsum: 15", "12 fit down"));
  EXPECT_TRUE(fits("SubsetSumVariants", "set: 1 2 3 4 5 6 7\nsum: 15"));
  EXPECT_TRUE(refused("SubsetSumVariants", "set: 1 2 3 4 5 6 7 8\nsum: 15", "7 fit down"));

  // the widest numbers (all different: every cell an edit) and the deepest calls (no letter alike)
  for (const char* name : {"Levenshtein", "LongestCommonSubsequence"}) {
    EXPECT_TRUE(fits(name, "a: " + Same('a', 12) + "\nb: " + Same('b', 15))) << name;
    EXPECT_TRUE(fits(name, "a: " + Same('a', 12) + "\nb: " + Same('a', 15))) << name;
    EXPECT_TRUE(refused(name, "a: " + Same('a', 13) + "\nb: a", "12 fit down")) << name;
    EXPECT_TRUE(refused(name, "a: a\nb: " + Same('a', 16), "15 fit across")) << name;
  }
  for (const char* name : {"LevenshteinVariants", "LongestCommonSubsequenceVariants"}) {
    EXPECT_TRUE(fits(name, "a: " + Same('a', 10) + "\nb: " + Same('b', 14))) << name;
    EXPECT_TRUE(fits(name, "a: abcdefghij\nb: klmnopqrstuvwx")) << name;
    EXPECT_TRUE(refused(name, "a: " + Same('a', 11) + "\nb: a", "10 fit down")) << name;
    EXPECT_TRUE(refused(name, "a: a\nb: " + Same('a', 15), "14 fit across")) << name;
  }

  for (const char* name : {"LongestIncreasingSubsequence", "LongestIncreasingSubsequenceVariants"}) {
    EXPECT_TRUE(fits(name, "values:" + Repeated("-9 9", 7) + " -9")) << name;
    EXPECT_TRUE(fits(name, "values:" + Repeated("-99", 11))) << name;
    EXPECT_TRUE(refused(name, "values:" + Repeated("-99", 12), "-99 is 3 characters wide, and 11 columns")) << name;
    EXPECT_TRUE(fits(name, "values:" + Repeated("-999", 9))) << name;
  }
  for (const char* name : {"MatrixChainMultiplication", "MatrixChainMultiplicationVariants"}) {
    EXPECT_TRUE(fits(name, "sizes:" + Repeated("99", 7))) << name;
    EXPECT_TRUE(fits(name, "sizes: 99 1 99 1 99 1 99")) << name;
  }
}

TEST(DynamicProgrammingInput, WrongInputSaysWhatTheCWouldDoWithIt) {
  const std::string dp = "Algorithms/DP/";
  const auto says = [&](const std::string& name, const std::string& text, const std::string& why) {
    return Has(TryPath((dp + name).c_str(), text), why);
  };
  EXPECT_TRUE(says("Fibonacci", "n: -3", "rejects negative indices"));
  EXPECT_TRUE(says("Fibonacci", "n: 93", "F(92) is the last that fits"));
  EXPECT_TRUE(says("FibonacciVariants", "n: 92", "variants reject indices past 91"));
  EXPECT_TRUE(says("CoinChange", "coins: 1\namount: -1", "negative amount is not supported"));
  EXPECT_TRUE(says("CoinChangeVariants", "coins: 1\namount: -1", "negative amount is not supported"));
  EXPECT_TRUE(says("Knapsack01", "weights: 1 2\nvalues: 3\ncapacity: 4", "2 weights but 1 value"));
  EXPECT_TRUE(says("Knapsack01Variants", "weights: -1\nvalues: 3\ncapacity: 4", "is skipped by the C code"));
  EXPECT_TRUE(says("Knapsack01", "weights: 1\nvalues: 3\ncapacity: -1", "The bag's room starts at 0"));
  EXPECT_TRUE(says("SubsetSum", "set: -3 5\nsum: 2", "is skipped by the C code"));
  EXPECT_TRUE(says("SubsetSumVariants", "set: 3\nsum: -2", "so the sum starts at 0"));
  EXPECT_TRUE(says("Levenshtein", "a: café\nb: cafe", "levenshtein counts bytes"));
  EXPECT_TRUE(says("LongestCommonSubsequence", "a: AB CD\nb: B", "put it in quotes to keep its spaces"));
  EXPECT_TRUE(says("MatrixChainMultiplicationVariants", "sizes: 5", "even one matrix needs 2 sizes"));
  EXPECT_TRUE(says("MatrixChainMultiplicationVariants", "sizes: 4 0 3", "at least one row and one column"));
}

TEST(DynamicProgrammingInput, ANoteSaysWhatTheCWillDoWithThisInput) {
  const std::string dp = "Algorithms/DP/";
  const auto says = [&](const std::string& name, const std::string& text, const std::string& note) {
    return Has(TryPath((dp + name).c_str(), text), note);
  };
  EXPECT_TRUE(says("Fibonacci", "n: 1", "returns n before it makes dp[]"));
  EXPECT_TRUE(says("CoinChange", "coins: 5 10\namount: 3", "coinChange() returns -1"));
  EXPECT_TRUE(says("CoinChange", "coins: 0 1\namount: 3", "coinChange() skips coins of 0 or less"));
  EXPECT_TRUE(says("CoinChangeVariants", "coins: 2 2 5\namount: 9", "2 is given twice"));
  EXPECT_TRUE(says("Knapsack01", "weights: 0 2\nvalues: 5 3\ncapacity: 2", "Item 1 weighs nothing"));
  EXPECT_TRUE(says("Knapsack01Variants", "weights: 0 2\nvalues: 5 3\ncapacity: 2", "Item 0 weighs nothing"));
  EXPECT_TRUE(says("Knapsack01", "weights: 1 2\nvalues: -5 3\ncapacity: 2", "max() always leaves it out"));
  EXPECT_TRUE(says("SubsetSum", "set: 3 34 4 12 5 2\nsum: 9", "34 is more than the sum, 9"));
  EXPECT_FALSE(says("SubsetSum", "set: 3 5\nsum: 0", "more than the sum"));  // the empty subset says it all
  EXPECT_TRUE(says("Levenshtein", "a: Sunday\nb: sunday", "'S' (83) and 's' (115)"));
  EXPECT_TRUE(says("LongestCommonSubsequenceVariants", "a: \"a b\"\nb: ab", "drawn as ␣"));
  const Outcome spaced = CustomFor((dp + "Levenshtein").c_str())->run("a: \"a b\"\nb: ab");
  ASSERT_TRUE(spaced.trace);
  const auto& names = std::get<GridPanel>(spaced.trace->scenes.at(0).panels.at(0)).rows;
  EXPECT_NE(std::find(names.begin(), names.end(), "␣"), names.end());  // and it is, in the table
  EXPECT_TRUE(says("LongestIncreasingSubsequence", "values: 3 3 3", "arr[j] < arr[i] is strict"));
  EXPECT_TRUE(says("MatrixChainMultiplication", "sizes: 4 5", "nothing to multiply"));
  EXPECT_EQ(TryPath("Algorithms/DP/Knapsack01", "weights: 1 3 4 5\nvalues: 1 4 5 7\ncapacity: 7"), "");
}

TEST(DynamicProgrammingInput, AcceptsEmptySequencesEmptyChainsAndNonpositiveCoinsInVariants) {
  const auto accepts = [](const char* path, const char* input, const char* note) {
    EXPECT_TRUE(RunsAndFits(path, input));
    EXPECT_TRUE(Has(TryPath(path, input), note));
  };
  accepts("Algorithms/DP/LongestIncreasingSubsequence", "values:", "No values: both ways return 0");
  accepts("Algorithms/DP/MatrixChainMultiplication", "sizes: 5", "No matrices: the answer is 0");
  accepts("Algorithms/DP/MatrixChainMultiplication", "sizes:", "No matrices: the answer is 0");
  accepts("Algorithms/DP/CoinChange", "coins: 0 -2 1\namount: 3", "coinChange() skips coins of 0 or less");
  accepts("Algorithms/DP/CoinChangeVariants", "coins: 0 -2 1\namount: 3", "Both ways skip coins of 0 or less");
}

TEST(BacktrackingInput, EachLimitFitsAtItsEdgeAndSaysWhyPastIt) {
  const std::string bt = "Algorithms/Backtracking/";
  const auto fits = [&](const std::string& name, const std::string& text) {
    return RunsAndFits((bt + name).c_str(), text);
  };
  const auto refused = [&](const std::string& name, const std::string& text, const std::string& why) {
    return Has(TryPath((bt + name).c_str(), text), why);
  };
  const auto ring = [](int n) {
    std::string edges;
    for (int v = 0; v < n; ++v) edges += " " + std::to_string(v) + "-" + std::to_string((v + 1) % n);
    return "nodes: " + std::to_string(n) + "\nedges:" + edges;
  };
  const auto every = [](int n) {  // every pair joined
    std::string edges;
    for (int a = 0; a < n; ++a)
      for (int b = a + 1; b < n; ++b) edges += " " + std::to_string(a) + "-" + std::to_string(b);
    return edges;
  };
  EXPECT_TRUE(fits("GraphColoring", ring(14) + "\ncolors: 6"));
  EXPECT_TRUE(fits("GraphColoring", "nodes: 6\nedges:" + every(6) + "\ncolors: 6"));
  EXPECT_TRUE(refused("GraphColoring", ring(15) + "\ncolors: 2", "14 fit on the screen"));
  EXPECT_TRUE(refused("GraphColoring", ring(4) + "\ncolors: 7", "letters for: 6"));
  EXPECT_TRUE(refused("GraphColoring", "nodes: 7\nedges:" + every(7) + "\ncolors: 6", "Each colour tried"));
  EXPECT_TRUE(fits("HamiltonianCycle", ring(14)));
  EXPECT_TRUE(refused("HamiltonianCycle", ring(15), "14 fit on the screen"));
  // all of 0 to 7 joined, and 8 hanging off 7: every path from 0 is tried, and none closes
  EXPECT_TRUE(refused("HamiltonianCycle", "nodes: 9\nedges:" + every(8) + " 7-8", "tries every path from 0"));
  EXPECT_TRUE(fits("NQueens", "n: 8"));
  EXPECT_TRUE(refused("NQueens", "n: 9", "room for 8"));
  EXPECT_TRUE(fits("NQueensBitmask", "n: 8"));
  EXPECT_TRUE(refused("NQueensBitmask", "n: 9", "more than 4000 steps"));
  const std::string own =  // SudokuSolver.c's grid: 8366 steps
      "grid:\n5 3 0 0 7 0 0 0 0\n6 0 0 1 9 5 0 0 0\n0 9 8 0 0 0 0 6 0\n8 0 0 0 6 0 0 0 3\n4 0 0 8 0 3 0 0 1\n"
      "7 0 0 0 2 0 0 0 6\n0 6 0 0 0 0 2 8 0\n0 0 0 4 1 9 0 0 5\n0 0 0 0 8 0 0 7 9";
  EXPECT_TRUE(refused("SudokuSolver", own, "Give it more digits"));
  std::string helped = own;  // and with row 0 filled in, 1384
  helped.replace(helped.find("5 3 0 0 7 0 0 0 0"), 17, "5 3 4 6 7 8 9 1 2");
  EXPECT_TRUE(fits("SudokuSolver", helped));
}

TEST(BacktrackingInput, WrongInputSaysWhatTheCWouldDoWithIt) {
  const std::string bt = "Algorithms/Backtracking/";
  const auto says = [&](const std::string& name, const std::string& text, const std::string& why) {
    bool ran = true;
    const std::string out = TryPath((bt + name).c_str(), text, &ran);
    return !ran && Has(out, why);
  };
  EXPECT_TRUE(says("GraphColoring", "nodes: 3\nedges: 0-1 1-1\ncolors: 2", "color[v] is still 0"));
  EXPECT_TRUE(says("GraphColoring", "nodes: 3\nedges: 0-1\ncolors: -1", "fewer than none"));
  EXPECT_TRUE(says("HamiltonianCycle", "nodes: 3\nedges: 0-1 2-2", "never visits a vertex twice in a row"));
  EXPECT_TRUE(says("NQueens", "n: 0", "returns 1 at once"));
  EXPECT_TRUE(says("NQueens", "n: -3", "loop over columns would never run"));
  EXPECT_TRUE(says("NQueens", "n: 12", "board[r][8] runs past each row"));
  EXPECT_TRUE(says("NQueensBitmask", "n: 0", "the empty board counts as one way"));
  EXPECT_TRUE(says("NQueensBitmask", "n: -1", "rejects a board size below 0"));
  EXPECT_TRUE(says("NQueensBitmask", "n: 40", "needs n below 31"));
  const std::string blank = "\n0 0 0 0 0 0 0 0 0";
  std::string eight;
  for (int r = 0; r < 8; ++r) eight += blank;
  EXPECT_TRUE(says("SudokuSolver", "grid:\n5 3 . . 7 . . . .", "write 0 for an empty cell"));
  EXPECT_TRUE(says("SudokuSolver", "grid:\n53..7....", "put a space between the digits"));
  EXPECT_TRUE(says("SudokuSolver", "grid:" + eight, "9 rows of 9 (#define N 9)"));
  EXPECT_TRUE(says("SudokuSolver", "grid:" + eight + "\n0 0 0 0 0 0 0 0 10", "a cell holds a digit"));
  EXPECT_TRUE(says("SudokuSolver", "grid:" + eight + "\n0 0 0 0 0 0 0 0", "Every row must be as long"));
}

TEST(BacktrackingInput, ANoteSaysWhatTheCWillDoWithThisInput) {
  const std::string bt = "Algorithms/Backtracking/";
  const auto says = [&](const std::string& name, const std::string& text, const std::string& note) {
    return Has(TryPath((bt + name).c_str(), text), note);
  };
  EXPECT_TRUE(says("GraphColoring", "nodes: 6\nedges: 0-1\ncolors: 2", "change it to #define V 6"));
  EXPECT_TRUE(says("GraphColoring", "nodes: 4\nedges: 0-1\ncolors: 0", "for (c = 1; c <= m; c++) never runs"));
  EXPECT_EQ(TryPath("Algorithms/Backtracking/GraphColoring", "nodes: 4\nedges: 0-1 0-2 0-3 1-2 2-3\ncolors: 3"), "");
  EXPECT_TRUE(says("HamiltonianCycle", "nodes: 1\nedges:", "this 1 node there"));
  EXPECT_TRUE(says("HamiltonianCycle", "nodes: 2\nedges: 0-1", "there and back on the one edge"));
  EXPECT_TRUE(says("HamiltonianCycle", "nodes: 1\nedges:", "A cycle needs 3 vertices or more: with 1"));
  EXPECT_TRUE(says("HamiltonianCycle", "nodes: 5\nedges: 0-1 1-2 2-3 3-0 3-4", "Node 4 has 1 edge"));
  EXPECT_TRUE(says("HamiltonianCycle", "nodes: 5\nedges: 0-1 1-2 2-3 3-0", "Node 4 has no edges"));
  EXPECT_TRUE(says("HamiltonianCycle", "nodes: 6\nedges: 0-1 1-2 2-0 3-4 4-5 5-3", "reaches 3, 4 and 5"));
  EXPECT_EQ(TryPath("Algorithms/Backtracking/HamiltonianCycle", "nodes: 5\nedges: 0-1 0-3 1-2 1-3 1-4 2-4 3-4"), "");
  EXPECT_TRUE(says("NQueens", "n: 2", "No way exists to place 2 queens"));
  EXPECT_TRUE(says("NQueensBitmask", "n: 3", "so solve() counts 0"));
  const std::string full =
      "5 3 4 6 7 8 9 1 2\n6 7 2 1 9 5 3 4 8\n1 9 8 3 4 2 5 6 7\n8 5 9 7 6 1 4 2 3\n4 2 6 8 5 3 7 9 1\n"
      "7 1 3 9 2 4 8 5 6\n9 6 1 5 3 7 2 8 4\n2 8 7 4 1 9 6 3 5\n3 4 5 2 8 6 1 7 9";
  EXPECT_TRUE(says("SudokuSolver", "grid:\n" + full, "No cell is 0"));
  std::string clash = "grid:\n3" + full.substr(1);  // row 0 starts 3 3, and the last three cells are empty
  clash.replace(clash.size() - 5, 5, "0 0 0");
  EXPECT_TRUE(says("SudokuSolver", clash, "row 0 has 3 twice"));
  EXPECT_TRUE(says("SudokuSolver", clash, "validGrid() finds that before any search"));
  // 1 twice in column 0, and (0,8) can't be 9, which column 8 has
  EXPECT_TRUE(says("SudokuSolver", "grid:\n1 2 3 4 5 6 7 8 0\n1 0 0 0 0 0 0 0 9" + std::string(
                                       "\n0 0 0 0 0 0 0 0 0\n0 0 0 0 0 0 0 0 0\n0 0 0 0 0 0 0 0 0\n0 0 0 0 0 0 0 0 0"
                                       "\n0 0 0 0 0 0 0 0 0\n0 0 0 0 0 0 0 0 0\n0 0 0 0 0 0 0 0 0"),
                   "column 0 has 1 twice: validGrid() finds that before any search, so solveSudoku() returns 0"));
}

TEST(BranchAndBoundInput, EachLimitFitsAtItsEdgeAndSaysWhyPastIt) {
  const std::string bb = "Algorithms/BranchAndBound/";
  const auto fits = [&](const std::string& name, const std::string& text) {
    return RunsAndFits((bb + name).c_str(), text);
  };
  const auto refused = [&](const std::string& name, const std::string& text, const std::string& why) {
    return Has(TryPath((bb + name).c_str(), text), why);
  };
  // a snake down the columns: the longest way there is, so f reaches three digits
  const auto snake = [](int rows, int cols) {
    std::string text = "grid:";
    for (int r = 0; r < rows; ++r) {
      text += "\n";
      for (int c = 0; c < cols; ++c) {
        const bool gap = c % 2 == 0 || r == ((c / 2) % 2 ? 0 : rows - 1);
        text += (c ? " " : "") + std::string(gap ? "0" : "1");
      }
    }
    return text;
  };
  EXPECT_TRUE(fits("AStar", snake(14, 12) + "\ngoal: 0 11"));  // 89 steps away
  EXPECT_TRUE(refused("AStar", snake(15, 12), "at most 14 rows of 12"));
  EXPECT_TRUE(refused("AStar", snake(14, 13), "at most 14 rows of 12"));
  const std::string five = "costs:\n99 98 97 99 98\n97 99 98 99 97\n98 97 99 97 99\n99 99 98 98 97\n97 98 99 97 98";
  EXPECT_TRUE(fits("JobAssignmentProblem", five));
  EXPECT_TRUE(refused("JobAssignmentProblem", "costs:" + Repeated("\n1 1 1 1 1 1", 6).substr(0), "5 fit"));
  const std::string seven = "items:\n99 999\n98 998\n97 997\n96 996\n95 995\n94 994\n93 993";
  EXPECT_TRUE(fits("KnapsackBranchAndBound", seven + "\ncapacity: 999"));
  EXPECT_TRUE(fits("KnapsackBranchAndBound", seven + "\ncapacity: 300"));
  EXPECT_TRUE(refused("KnapsackBranchAndBound", seven + "\n1 1\ncapacity: 9", "7 fit across"));
  EXPECT_TRUE(fits("NQueensBranchAndBound", "n: 8"));
  EXPECT_TRUE(refused("NQueensBranchAndBound", "n: 9", "sized by #define N 8"));
  EXPECT_TRUE(fits("TravelingSalesmanProblem",
                   "nodes: 5\nedges: 0-1:99 0-2:98 0-3:97 0-4:96 1-2:95 1-3:94 1-4:93 2-3:92 2-4:91 3-4:90"));
  EXPECT_TRUE(refused("TravelingSalesmanProblem", "nodes: 6\nedges: 0-1:1", "5 on a ring"));
}

TEST(BranchAndBoundInput, WrongInputSaysWhatTheCWouldDoWithIt) {
  const std::string bb = "Algorithms/BranchAndBound/";
  const auto says = [&](const std::string& name, const std::string& text, const std::string& why) {
    bool ran = true;
    const std::string out = TryPath((bb + name).c_str(), text, &ran);
    return !ran && Has(out, why);
  };
  EXPECT_TRUE(says("AStar", "grid:\n0 0\n0 0\nstart: 0 2", "would read gScore past them"));
  EXPECT_TRUE(says("AStar", "grid:\n0 0\n0 0\ngoal: 1", "takes a row and then a column"));
  EXPECT_TRUE(says("AStar", "grid:\n0 3\n0 0", "isValid() walks only where it finds 0"));
  EXPECT_TRUE(says("AStar", "grid:\n..#\n...", "write 0 for an open cell and 1 for a wall"));
  EXPECT_TRUE(says("AStar", "grid:\n0010\n0000", "put a space between the numbers"));
  EXPECT_TRUE(says("JobAssignmentProblem", "costs:\n1 2 3\n4 5 6", "the costs are N by N"));
  EXPECT_TRUE(says("JobAssignmentProblem", "costs:\n1 2\n3 100", "two digits wide"));
  EXPECT_TRUE(says("KnapsackBranchAndBound", "items:\n-2 5\ncapacity: 4", "make room in the bag"));
  EXPECT_TRUE(says("KnapsackBranchAndBound", "items:\n2 5\ncapacity: -1", "less than nothing"));
  EXPECT_TRUE(says("NQueensBranchAndBound", "n: 0", "returns 1 at once"));
  EXPECT_TRUE(says("NQueensBranchAndBound", "n: -2", "loop over columns would never run"));
  EXPECT_TRUE(says("TravelingSalesmanProblem", "nodes: 3\nedges: 0-1:0 1-2:5 2-0:5", "holds 0 where there is no road"));
  EXPECT_TRUE(says("TravelingSalesmanProblem", "nodes: 3\nedges: 0-1:4 1-2:5 2-0:5 1-1:2", "cost[i][i] must stay 0"));
  EXPECT_TRUE(says("TravelingSalesmanProblem", "nodes: 3\nedges: 0>1:4 1-2:5 2-0:5", "go both ways"));
}

TEST(BranchAndBoundInput, ANoteSaysWhatTheCWillDoWithThisInput) {
  const std::string bb = "Algorithms/BranchAndBound/";
  const auto says = [&](const std::string& name, const std::string& text, const std::string& note) {
    return Has(TryPath((bb + name).c_str(), text), note);
  };
  EXPECT_EQ(TryPath("Algorithms/BranchAndBound/AStar", "grid:\n0 0 0 0 1\n1 1 0 1 0\n0 0 0 0 0\n0 1 1 1 0\n0 0 0 0 0"),
            "");
  EXPECT_TRUE(says("AStar", "grid:\n0 0 0\n0 0 0", "change them to 2 and 3"));
  EXPECT_TRUE(says("AStar", "grid:\n1 0\n0 0", "checks that before it searches"));
  EXPECT_TRUE(says("AStar", "grid:\n0 0\n0 1", "never lets the search into it"));
  EXPECT_TRUE(says("AStar", "grid:\n0 0\n0 0\nstart: 1 0\ngoal: 1 0", "at a cost of 0"));
  EXPECT_TRUE(says("JobAssignmentProblem", "costs:\n7", "for this 1 worker"));
  EXPECT_TRUE(says("JobAssignmentProblem", "costs:\n1 2 3\n4 5 6\n7 8 9", "change it to #define N 3"));
  EXPECT_TRUE(says("KnapsackBranchAndBound", "items:\n1 10\n1 4\n1 -5\ncapacity: 3", "Item C is worth less"));
  EXPECT_TRUE(says("KnapsackBranchAndBound", "items:\n0 5\n2 3\ncapacity: 4", "Item A weighs 0, so it always fits"));
  // the item worth something gets the note, not the first that weighs nothing
  EXPECT_TRUE(says("KnapsackBranchAndBound", "items:\n4 6\n0 0\n0 2\ncapacity: 4", "Item C weighs 0"));
  EXPECT_TRUE(says("KnapsackBranchAndBound", "items:\n1 10\ncapacity: 0", "nothing that weighs anything fits"));
  EXPECT_TRUE(says("KnapsackBranchAndBound", "items:\ncapacity: 5", "already n - 1"));
  EXPECT_TRUE(says("NQueensBranchAndBound", "n: 3", "No way exists to place 3 queens"));
  EXPECT_TRUE(says("TravelingSalesmanProblem", "nodes: 3\nedges: 0-1:4 1-2:5 2-0:6", "change it to #define N 3"));
  EXPECT_TRUE(says("TravelingSalesmanProblem", "nodes: 5\nedges: 0-1:3 1-2:4 2-0:5 0-3:6 3-4:7 4-0:8",
                   "though each has 2 roads"));
  EXPECT_TRUE(says("TravelingSalesmanProblem", "nodes: 4\nedges: 0-1:5 1-2:5 2-0:5 2-3:5", "City 3 has 1 road"));
  EXPECT_TRUE(says("TravelingSalesmanProblem", "nodes: 3\nedges: 0-1:5 1-2:5", "tsp() stops before it searches"));
  EXPECT_TRUE(says("TravelingSalesmanProblem", "nodes: 1\nedges:", "City 0 has no roads"));
}

TEST(DivideAndConquerInput, EachLimitFitsAtItsEdgeAndSaysWhyPastIt) {
  const std::string dc = "Algorithms/DivideAndConquer/";
  const auto fits = [&](const std::string& name, const std::string& text) {
    return RunsAndFits((dc + name).c_str(), text);
  };
  const auto refused = [&](const std::string& name, const std::string& text, const std::string& why) {
    return Has(TryPath((dc + name).c_str(), text), why);
  };
  // the widest numbers in every column of the table, and the most columns
  EXPECT_TRUE(fits("ClosestPairOfPoints", "points:" + Repeated("999 -99,", 11) + " -99 999"));
  EXPECT_TRUE(refused("ClosestPairOfPoints", "points:" + Repeated("1 1", 13), "and 12 fit"));
  EXPECT_TRUE(refused("ClosestPairOfPoints", "points: 0 0, 1000 1", "three places wide"));
  EXPECT_TRUE(refused("ClosestPairOfPoints", "points: 0 0, -100 1", "three places wide"));
  for (const char* numbers : {"x: 99999\ny: 99999", "x: -99999\ny: 99999", "x: 10000\ny: 99999", "x: 98765\ny: 9"})
    EXPECT_TRUE(fits("Karatsuba", numbers));
  EXPECT_TRUE(refused("Karatsuba", "x: 100000\ny: 2", "5 digits fit"));
  EXPECT_TRUE(refused("Karatsuba", "x: 2\ny: -100000", "5 digits fit"));
  // 15 corners: every point is on the hull, and the last caption names them all
  std::string ring = "points:";
  for (int k = 0; k < 15; ++k) {
    const double a = 2 * 3.14159265358979 * k / 15;
    ring += " " + std::to_string(std::lround(9999 * std::cos(a)));
    ring += " " + std::to_string(std::lround(9999 * std::sin(a)));
  }
  EXPECT_TRUE(fits("QuickHull", ring));
  EXPECT_TRUE(refused("QuickHull", ring + " 0 0", "15 fit"));
  EXPECT_TRUE(refused("QuickHull", "points: 0 0, 10000 0, 0 1", "4 digits are plenty"));
  // the widest numbers there are: the products reach 78408 and -42768, and C reaches 39204
  const std::string wide = "99 99 99 99\n-9 99 -9 99\n99 99 99 99\n-9 99 -9 99";
  EXPECT_TRUE(fits("StrassenMatrixMultiplication", "a:\n" + wide + "\nb:\n" + wide));
  const std::string nines = "99 99 99 99\n99 99 99 99\n99 99 99 99\n99 99 99 99";
  EXPECT_TRUE(fits("StrassenMatrixMultiplication", "a:\n" + nines + "\nb:\n" + wide));
  EXPECT_TRUE(refused("StrassenMatrixMultiplication", "a:\n-10 0\n0 0\nb:\n0 0\n0 0", "two places wide"));
  EXPECT_TRUE(refused("StrassenMatrixMultiplication",
                      "a:\n" + Repeated(Repeated("1", 9) + "\n", 9) + "b:\n" + Repeated(Repeated("1", 9) + "\n", 9),
                      "at most 8 rows of 8"));
}

TEST(DivideAndConquerInput, WrongInputSaysWhatTheCWouldDoWithIt) {
  const std::string dc = "Algorithms/DivideAndConquer/";
  const auto says = [&](const std::string& name, const std::string& text, const std::string& why) {
    bool ran = true;
    const std::string out = TryPath((dc + name).c_str(), text, &ran);
    return !ran && Has(out, why);
  };
  EXPECT_TRUE(says("ClosestPairOfPoints", "points: 3 4", "340282346638528859811704183484516925440.0000"));
  EXPECT_TRUE(says("ClosestPairOfPoints", "points:", "No points make no pair"));
  EXPECT_TRUE(says("ClosestPairOfPoints", "points: 2 3, 12", "`12` is an x with no y after it"));
  EXPECT_TRUE(says("ClosestPairOfPoints", "points: (2, 3), (4, x)", "`x` is not a number"));
  EXPECT_TRUE(says("Karatsuba", "x: 12.5\ny: 4", "not a whole number"));
  EXPECT_TRUE(says("Karatsuba", "x: 12\n", "the second number"));
  EXPECT_TRUE(says("QuickHull", "points: 0 0, 5 5", "requires at least 3 points"));
  EXPECT_TRUE(says("QuickHull", "points: 0 0", "1 point: quickHull() prints"));
  EXPECT_TRUE(says("StrassenMatrixMultiplication", "a:\n1 2 3\n4 5 6\n7 8 9\nb:\n1 2 3\n4 5 6\n7 8 9",
                   "padding to a power of 2"));
  EXPECT_TRUE(says("StrassenMatrixMultiplication",
                   "a:" + Repeated(Repeated("1", 6) + "\n", 6) + "b:" + Repeated(Repeated("1", 6) + "\n", 6),
                   "6 by 6 is more than the picture holds"));
  EXPECT_TRUE(says("StrassenMatrixMultiplication", "a:\n1 2\n3 4\nb:\n5 6\n7 8", "top-left corners of 4 by 4"));
  EXPECT_TRUE(says("StrassenMatrixMultiplication", "a:\n7\nb:\n6", "strassen() takes 1 by 1 too"));
  EXPECT_TRUE(says("StrassenMatrixMultiplication",
                   "a:" + Repeated(Repeated("1", 8) + "\n", 8) + "b:" + Repeated(Repeated("1", 8) + "\n", 8),
                   "8 by 8 is more than the picture holds"));
  EXPECT_TRUE(says("StrassenMatrixMultiplication", "a:\n1 2 3 4\n5 6 7 8\nb:\n1 2\n3 4", "A is 2 rows of 4"));
  EXPECT_TRUE(says("StrassenMatrixMultiplication", "a:\n1 2\n3 4\nb:\n1 2 3\n4 5 6\n7 8 9", "takes one n for both"));
}

TEST(DivideAndConquerInput, ANoteSaysWhatTheCWillDoWithThisInput) {
  const std::string dc = "Algorithms/DivideAndConquer/";
  const auto says = [&](const std::string& name, const std::string& text, const std::string& note) {
    return Has(TryPath((dc + name).c_str(), text), note);
  };
  EXPECT_EQ(TryPath("Algorithms/DivideAndConquer/ClosestPairOfPoints", "points: 0 0, 5 1, 9 7"), "");
  EXPECT_TRUE(says("ClosestPairOfPoints", "points: 5 5, 1 9, 5 5", "B and C are the same point, (5, 5)"));
  EXPECT_TRUE(says("ClosestPairOfPoints", "points: 4 7, 0 0, 4 3", "B and C share x = 4"));
  // pasted as the C file writes it
  EXPECT_TRUE(says("ClosestPairOfPoints", "points: {{2, 3}, {12, 30}, {40, 50}, {5, 1}, {12, 10}, {3, 4}}",
                   "D and E share x = 12"));
  EXPECT_EQ(TryPath("Algorithms/DivideAndConquer/Karatsuba", "x: 1234\ny: 5678"), "");
  EXPECT_TRUE(says("Karatsuba", "x: 12\ny: -3", "-3 is below 10"));
  EXPECT_EQ(TryPath("Algorithms/DivideAndConquer/QuickHull", "points: 0 0, 9 0, 4 6, 4 2"), "");
  EXPECT_TRUE(says("QuickHull", "points: 3 5, 3 0, 3 9", "its two ends, C and B"));
  EXPECT_TRUE(says("QuickHull", "points: 1 1, 1 1, 1 1", "Every point is (1, 1), so the hull is that one point"));
  EXPECT_TRUE(says("QuickHull", "points: 0 0, 2 1, 4 2", "its two ends, C and A"));
  EXPECT_TRUE(says("QuickHull", "points: 0 0, 2 0, 4 0, 2 3", "B is on the edge from C to A, not a corner"));
  // a straight side through the leftmost, the rightmost or the farthest: its middle is not a corner
  EXPECT_TRUE(says("QuickHull", "points: 0 2, 0 0, 0 4, 4 0, 4 4", "A is on the edge"));
  EXPECT_TRUE(says("QuickHull", "points: 4 2, 4 0, 4 4, 0 0, 0 4", "A is on the edge"));
  EXPECT_TRUE(says("QuickHull", "points: 0 0, 4 0, 2 4, 1 4, 3 4", "C is on the edge"));
  EXPECT_TRUE(says("QuickHull", "points: 0 0, 6 0, 3 5, 3 5", "C and D are the same point"));
}

// ---- on screen ----

std::string Draw(const View& view) {
  auto screen = ftxui::Screen::Create(ftxui::Dimension::Fixed(80), ftxui::Dimension::Fixed(24));
  ftxui::Render(screen, RenderScreen(view, 80, 24));
  return std::regex_replace(screen.ToString(), std::regex("\x1b\\[[0-9;]*m"), "");
}

TEST(Structures, TakingFromEmptyRunsAndSaysWhatTheCDoes) {
  bool ran = false;
  const std::string out = Try("Stack", "ops: pop, pop, push 3", &ran);
  EXPECT_TRUE(ran);
  EXPECT_TRUE(Has(out, "[line 1] `pop` on an empty stack (2 times): Stack.c returns NULL")) << out;
  EXPECT_TRUE(Has(Try("Array Priority Queue", "ops: peekMax"), "prints \"Queue is empty\" and returns -1"));
}

TEST(Structures, AWordFromAnotherStructureIsRefusedWithThisOnesWords) {
  EXPECT_TRUE(Has(Try("Queue", "ops: enqueue 1\npush 5"),
                  "[line 2] `push` is what a stack does. Queue.c has: enqueue v, dequeue."));
  EXPECT_TRUE(Has(Try("Stack", "ops: push 5 pop 5"), "pop takes no value, so `5` is left over"));
  EXPECT_TRUE(Has(Try("Deque", "ops: insertRear deleteFront"), "`insertRear` needs a value after it"));
  EXPECT_TRUE(Has(Try("Stack", "ops: push x"), "`x` is not a number."));
}

TEST(Structures, TooManyValuesOrStepsSayWhatLimitsThem) {
  std::string many = "ops:";
  for (int k = 0; k < 13; ++k) many += " insert 1";
  EXPECT_TRUE(Has(Try("BST Priority Queue", many), "12 nodes at once is what fits"));
  std::string slow = "ops:";
  for (int k = 0; k < 48; ++k) slow += " insert 9";
  for (int k = 0; k < 200; ++k) slow += " peekMax";
  const std::string out = Try("Array Priority Queue", slow);
  EXPECT_TRUE(Has(out, "a run keeps at most 4000. Each peekMax and extractMax scans the whole array, O(n).")) << out;
}

// Every example that runs draws at 80 by 24. One frame each, halfway, where marks and ghosts are
// drawn too; a frame takes a while under the sanitizers.
TEST(CustomScreen, EveryExampleDraws) {
  const std::vector<std::string> source;
  for (int i : WithCustom()) {
    for (const Example& example : Catalog()[i].custom->examples) {
      const Outcome outcome = Catalog()[i].custom->run(example.text);
      if (!outcome.trace) continue;
      Player player;
      player.Load(*outcome.trace);
      while (player.Position() < player.Total() / 2 && player.Forward()) {
      }
      const std::string out = Draw(
          {Catalog(), i, i, Page::Animation, player, InputKind::Random, source, 0, false, false, "", nullptr, true});
      EXPECT_TRUE(Has(out, "· yours")) << Catalog()[i].name << ": " << example.name << "\n" << out;
    }
  }
}

// 16 nodes take three rows, so the loop cannot be drawn under one: the last node names where it
// goes back to, and that name must not be cut off at the edge.
TEST(CustomScreen, ALoopOnSeveralRowsNamesTheNodeItGoesBackTo) {
  const int open = Find("Floyd Cycle Detection");
  ASSERT_GE(open, 0);
  const Outcome outcome =
      Catalog()[open].custom->run("values: 10 15 20 25 30 35 40 45 50 55 60 65 70 75 80 85\nback: 3");
  ASSERT_TRUE(outcome.trace);
  Player player;
  player.Load(*outcome.trace);
  const std::vector<std::string> source;
  const std::string out = Draw(
      {Catalog(), open, open, Page::Animation, player, InputKind::Random, source, 0, false, false, "", nullptr, true});
  EXPECT_TRUE(Has(out, "─▶↺25")) << out;
}

TEST(CustomScreen, TheEditPageShowsTheTextTheRulesAndWhyItWasRefused) {
  const int open = Find("Bubble Sort");
  ASSERT_GE(open, 0);
  Editor editor;
  editor.Set("values: 5 -3 8");
  const std::vector<Lesson> refused = Catalog()[open].custom->run(editor.Text()).refused;
  const std::vector<Lesson> notes;
  const EditView edit{editor, refused, notes, "already sorted"};
  Player player;
  const std::vector<std::string> source;
  const std::string out =
      Draw({Catalog(), open, open, Page::Edit, player, InputKind::Random, source, 0, false, false, "", &edit});
  EXPECT_TRUE(Has(out, "your input · Bubble Sort")) << out;
  EXPECT_TRUE(Has(out, "values: 1 to 48 numbers, each 0 to 99")) << out;
  EXPECT_TRUE(Has(out, "example: already sorted")) << out;
  EXPECT_TRUE(Has(out, "  1 values: 5 -3 8")) << out;
  EXPECT_TRUE(Has(out, "✗ line 1: -3 is not between 0 and 99")) << out;
  EXPECT_TRUE(Has(out, "[ctrl+s] run")) << out;
  EXPECT_TRUE(Has(out, "[esc] cancel")) << out;
}

TEST(CustomScreen, LongLinesWrapAndTheCursorLineStaysInView) {
  const int open = Find("Bubble Sort");
  Editor editor;
  std::string text = "values:";
  for (int k = 0; k < 48; ++k) text += " " + std::to_string(10 + k);
  for (int k = 0; k < 30; ++k) text += "\n# line " + std::to_string(k + 2);
  editor.Set(text);  // the cursor is on the last line
  const std::vector<Lesson> none;
  const EditView edit{editor, none, none};
  Player player;
  const std::vector<std::string> source;
  const std::string out =
      Draw({Catalog(), open, open, Page::Edit, player, InputKind::Random, source, 0, false, false, "", &edit});
  EXPECT_TRUE(Has(out, " 31 # line 31")) << out;
  EXPECT_FALSE(Has(out, "  1 values")) << out;  // scrolled away
}

TEST(CustomScreen, YourRunIsCalledYoursAndItsNotesShowOverTheFirstFrame) {
  const int open = Find("Quick Sort");
  ASSERT_GE(open, 0);
  const Outcome outcome = Catalog()[open].custom->run("values: 1 2 3 4 5 6");
  ASSERT_TRUE(outcome.trace);
  ASSERT_FALSE(outcome.notes.empty());
  Player player;
  player.Load(*outcome.trace);
  const std::vector<std::string> source;
  const std::string out = Draw({Catalog(), open, open, Page::Animation, player, InputKind::Random, source, 0, false,
                                false, "", nullptr, true, outcome.notes});
  EXPECT_TRUE(Has(out, "· yours")) << out;
  EXPECT_TRUE(Has(out, "worth knowing")) << out;
  EXPECT_TRUE(Has(out, "worst case")) << out;
  EXPECT_TRUE(Has(out, "[e] edit")) << out;
}

}  // namespace
}  // namespace algoviz
