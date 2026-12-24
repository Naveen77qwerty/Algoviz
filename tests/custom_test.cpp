// Your own input: the text it is read from, the editor it is typed in, and every program that takes it.
#include <gtest/gtest.h>

#include <algorithm>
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
