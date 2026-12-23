// Your own numbers and target for the searches, and your own matrix for the two matrix searches.
// A search that needs sorted values still runs on values that are not, and says what went wrong.
#include <algorithm>

#include "custom/form.hpp"
#include "custom/registry.hpp"
#include "recorders/searching/matrix_search.hpp"
#include "recorders/searching/searches.hpp"

namespace algoviz {
namespace {

constexpr int kMostBars = 48;  // what fits across the screen at 80 columns (kMaxBars)

// Where the search ended: an index, or -1.
int FoundAt(const Trace& trace) {
  for (auto step = trace.steps.rbegin(); step != trace.steps.rend(); ++step)
    if (step->op == Op::Found) return step->i;
  return -1;
}

// What happened when the values were not in the order the search needs.
std::string Result(const std::vector<int>& v, int target, int found) {
  const auto at = std::find(v.begin(), v.end(), target);
  if (found >= 0) return " It found " + std::to_string(target) + " anyway, by luck.";
  if (at == v.end()) return "";
  return " So it missed " + std::to_string(target) + ", which is at index " + std::to_string(at - v.begin()) + ".";
}

std::string Pair(const std::vector<int>& v, std::size_t i) {
  return std::to_string(v[i]) + " comes before " + std::to_string(v[i + 1]);
}

// Values that go up, as binary and jump search need.
void NeedsUp(Form& f, const std::vector<int>& v, int target, int found) {
  if (std::is_sorted(v.begin(), v.end())) return;
  if (std::is_sorted(v.rbegin(), v.rend())) {
    f.Note(0, "Sorted largest first, but this search expects smallest first, so it turns the wrong way at "
              "each step." + Result(v, target, found));
    return;
  }
  const auto i = static_cast<std::size_t>(std::is_sorted_until(v.begin(), v.end()) - v.begin()) - 1;
  f.Note(0, "Not sorted (" + Pair(v, i) + "), but this search assumes it is." + Result(v, target, found));
}

// Values that go up or down, as the order-agnostic search needs.
void NeedsOneWay(Form& f, const std::vector<int>& v, int target, int found) {
  if (std::is_sorted(v.begin(), v.end()) || std::is_sorted(v.rbegin(), v.rend())) return;
  f.Note(0, "Neither going up nor down. It reads the direction from the first and last values alone, "
            "then halves as if sorted." + Result(v, target, found));
}

void Repeats(Form& f, const std::vector<int>& v, int target, int found, bool halving) {
  const auto count = std::count(v.begin(), v.end(), target);
  if (count < 2 || found < 0) return;
  const std::string times = std::to_string(target) + " is there " + std::to_string(count) + " times.";
  f.Note(0, halving ? times + " Halving stops at whichever it lands on first (index " + std::to_string(found) +
                          "), not always the first one."
                    : times + " Linear search stops at the first, index " + std::to_string(found) + ".");
}

using Make = SearchProblem (*)(std::vector<int>);
using Search = Trace (*)(std::vector<int>, int);
enum class Needs { Nothing, Up, OneWay };

template <Make Make>
std::string Text(const std::vector<int>& input) {
  const auto [array, target] = Make(input);
  return "values: " + Join(array) + "\nfind: " + std::to_string(target);
}

template <Search Search, Needs Needs>
Outcome Run(const std::string& text) {
  Form f(text, {{"values", "the numbers to search"}, {"find", "the number to look for"}});
  const auto values = f.Ints("values", 0, 99, "bars are drawn 0 to 99 tall", 1, kMostBars,
                             "48 bars fill the screen at 80 columns");
  const auto target = f.Int("find", -999, 999, "the title has room for three digits");
  if (!values || !target) return f.Refused();
  Trace trace = Search(*values, *target);
  const int found = FoundAt(trace);
  if (Needs == Needs::Up) NeedsUp(f, *values, *target, found);
  if (Needs == Needs::OneWay) NeedsOneWay(f, *values, *target, found);
  Repeats(f, *values, *target, found, Needs != Needs::Nothing);
  return f.Run(std::move(trace));
}

const char* kHelp = "values: 1 to 48 numbers, 0 to 99 · find: the number to look for";

std::vector<Example> Halving() {
  return {{"found", "values: 4 8 15 16 23 42 57 61\nfind: 42"},
          {"not there", "values: 4 8 15 16 23 42 57 61\nfind: 20"},
          {"smaller than everything", "values: 4 8 15 16 23 42 57 61\nfind: 1"},
          {"one value", "values: 5\nfind: 5"},
          {"many the same: which one?", "values: 1 3 3 3 3 3 9\nfind: 3"},
          {"not sorted: a wrong answer", "values: 9 2 7 4 1 8\nfind: 9"},
          {"sorted the other way", "values: 50 40 30 20 10\nfind: 40"},
          {"nothing to find (refused)", "values: 1 2 3"}};
}

// ---- matrices ----

constexpr int kMostRows = 6, kMostCols = 7;  // the largest the animation draws at 80x24

template <Matrix (*Make)(const std::vector<int>&)>
std::string MatrixText(const std::vector<int>& input) {
  const Matrix m = Make(input);
  std::string out = "matrix:";
  for (int r = 0; r < m.rows; ++r) {
    out += "\n";
    for (int c = 0; c < m.cols; ++c) out += (c ? " " : "") + std::to_string(m.at(r, c));
  }
  return out + "\nfind: " + std::to_string(m.target);
}

// Each row and each column going up, as the staircase needs; or every value bigger than the one
// before it, row after row, as the binary search over the whole matrix needs.
void MatrixNotes(Form& f, const Matrix& m, const std::vector<int>& found, bool whole) {
  std::string broken;
  for (int r = 0; r < m.rows && broken.empty(); ++r)
    for (int c = 0; c < m.cols && broken.empty(); ++c) {
      const int v = m.at(r, c);
      if (whole) {
        if (r * m.cols + c > 0 && m.cells[static_cast<std::size_t>(r * m.cols + c - 1)] >= v)
          broken = std::to_string(m.cells[static_cast<std::size_t>(r * m.cols + c - 1)]) + " then " +
                   std::to_string(v) + " (row " + std::to_string(r) + ")";
      } else if (c > 0 && m.at(r, c - 1) > v) {
        broken = "row " + std::to_string(r) + " goes down at " + std::to_string(v);
      } else if (r > 0 && m.at(r - 1, c) > v) {
        broken = "column " + std::to_string(c) + " goes down at " + std::to_string(v);
      }
    }
  if (broken.empty()) return;
  const auto at = std::find(m.cells.begin(), m.cells.end(), m.target);
  std::string result;
  if (found[0] < 0 && at != m.cells.end()) {
    const int k = static_cast<int>(at - m.cells.begin());
    result = " So it missed " + std::to_string(m.target) + " at [" + std::to_string(k / m.cols) + "][" +
             std::to_string(k % m.cols) + "].";
  }
  f.Note(0, (whole ? "Not one sorted run, row after row: " : "Not sorted both ways: ") + broken +
                (whole ? ". Binary search treats the matrix as one sorted array." : ". The staircase rules out a "
                                                                                     "row or column per compare.") +
                result);
}

template <Trace (*Film)(const Matrix&, std::vector<int>*), bool Whole>
Outcome MatrixRun(const std::string& text) {
  Form f(text, {{"matrix", "the rows of numbers, one row per line"}, {"find", "the number to look for"}});
  const auto rows = f.Rows("matrix", -99, 999, "a cell has room for three characters", kMostRows, kMostCols,
                           "the largest that fits beside the captions");
  const auto target = f.Int("find", -99, 999, "a cell has room for three characters");
  if (!rows || !target) return f.Refused();
  Matrix m{static_cast<int>(rows->size()), static_cast<int>((*rows)[0].size()), {}, *target};
  for (const auto& row : *rows) m.cells.insert(m.cells.end(), row.begin(), row.end());
  std::vector<int> found;
  Trace trace = Film(m, &found);
  MatrixNotes(f, m, found, Whole);
  return f.Run(std::move(trace));
}

}  // namespace

void AddSearching(Customs& all) {
  const std::string s = "Searching_algorithms/";
  all[s + "LinearSearch"] = {kHelp, Text<AsItIs>, Run<LinearSearchFor, Needs::Nothing>,
                             {{"found near the end", "values: 4 8 15 16 23 42\nfind: 42"},
                              {"not there: every value is looked at", "values: 4 8 15 16 23 42\nfind: 5"},
                              {"the first value: found at once", "values: 4 8 15 16 23 42\nfind: 4"},
                              {"three of them: which one?", "values: 7 3 7 9 7\nfind: 7"},
                              {"unsorted is fine here", "values: 9 2 7 4 1 8\nfind: 1"},
                              {"nothing to find (refused)", "values: 1 2 3"}}};
  all[s + "BinarySearch"] = {kHelp, Text<SortedUp>, Run<BinarySearchFor, Needs::Up>, Halving()};
  all[s + "RecursiveSearch"] = {kHelp, Text<SortedUp>, Run<RecursiveBinarySearchFor, Needs::Up>, Halving()};
  all["Algorithms/DivideAndConquer/BinarySearch"] = all[s + "RecursiveSearch"];
  auto jump = Halving();
  jump.insert(jump.begin() + 1, {"blocks of √9 = 3", "values: 1 2 3 4 5 6 7 8 9\nfind: 8"});
  all[s + "JumpSearch"] = {kHelp, Text<SortedUp>, Run<JumpSearchFor, Needs::Up>, jump};
  all[s + "OrderAgnosticBinarySearch"] = {
      kHelp, Text<SortedEitherWay>, Run<OrderAgnosticSearchFor, Needs::OneWay>,
      {{"going up", "values: 10 30 50 70 90\nfind: 70"},
       {"going down", "values: 90 70 50 30 10\nfind: 30"},
       {"not there", "values: 90 70 50 30 10\nfind: 60"},
       {"one value", "values: 5\nfind: 5"},
       {"neither way: a wrong answer", "values: 5 9 1 7 3\nfind: 9"},
       {"nothing to find (refused)", "values: 1 2 3"}}};

  const char* matrix_help = "matrix: up to 6 rows of up to 7 numbers · find: a number";
  all[s + "RowColMatrixSearch"] = {
      matrix_help, MatrixText<MakeRowColSorted>, MatrixRun<FilmStaircaseSearch, false>,
      {{"found", "matrix:\n1 4 7 11\n2 5 8 12\n3 6 9 16\n10 13 14 17\nfind: 9"},
       {"not there", "matrix:\n1 4 7 11\n2 5 8 12\n3 6 9 16\n10 13 14 17\nfind: 15"},
       {"one row", "matrix:\n1 3 5 7\nfind: 5"},
       {"a row going down: a wrong answer", "matrix:\n1 4 7\n2 5 3\n6 8 9\nfind: 3"},
       {"rows of different lengths (refused)", "matrix:\n1 2 3\n4 5\nfind: 4"}}};
  all[s + "MatrixBinarySearch"] = {
      matrix_help, MatrixText<MakeStrictlySorted>, MatrixRun<FilmMatrixBinarySearch, true>,
      {{"found", "matrix:\n1 3 5 7\n10 11 16 20\n23 30 34 60\nfind: 16"},
       {"not there", "matrix:\n1 3 5 7\n10 11 16 20\n23 30 34 60\nfind: 12"},
       {"one column", "matrix:\n2\n4\n6\nfind: 6"},
       {"sorted each way, not row after row: a wrong answer", "matrix:\n1 5 9\n2 6 10\n3 7 11\nfind: 2"},
       {"too wide (refused)", "matrix:\n1 2 3 4 5 6 7 8\nfind: 3"}}};
}

}  // namespace algoviz
