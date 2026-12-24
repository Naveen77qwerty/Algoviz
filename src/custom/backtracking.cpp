// Your own problems for the five backtracking programs.
#include <algorithm>
#include <string>

#include "custom/form.hpp"
#include "custom/net_text.hpp"
#include "custom/registry.hpp"
#include "recorders/backtracking/backtracking.hpp"

namespace algoviz {
namespace {

std::string S(int v) { return std::to_string(v); }

// The C fixes the graph's size with #define V; another size runs once that line is changed.
void SizeNote(Form& f, const Net& net, const char* file, int fixed, const char* what) {
  if (net.n != fixed)
    f.Note(f.Find("nodes")->line, std::string(file) + " is fixed at #define V " + S(fixed) + ": to " + what +
                                      (net.n == 1 ? " this 1 node" : " these " + S(net.n) + " nodes") +
                                      " there, change it to #define V " + S(net.n) + ".");
}

// ---- graph colouring ----

constexpr int kMostColors = 6;  // a letter for each: R G B Y P O

Outcome RunColoring(const std::string& text) {
  NetRules rules;
  rules.why_most = "a graph needs a node, and 14 fit on the screen";
  rules.loop = "GraphColoring.c would not see it: color[v] is still 0 while v is tried, so isSafe() never "
               "finds the clash.";
  std::vector<Form::Key> keys = NetKeys(rules);
  keys.push_back({"colors", "how many colours there are, m in GraphColoring.c"});
  Form f(text, keys);
  const std::optional<Net> net = ReadNet(f, rules);
  const auto m = f.Int("colors", -999, 999, "14 nodes never need that many colours");
  if (m && *m < 0)
    f.Refuse(f.Find("colors")->line, S(*m) + " colours is fewer than none: for (c = 1; c <= m; c++) would try no "
                                         "colour, as with 0.");
  if (m && *m > kMostColors)
    f.Refuse(f.Find("colors")->line, S(*m) + " colours is more than the picture has letters for: " + S(kMostColors) +
                                         ", R G B Y P O (red, green, blue, yellow, purple, orange).");
  if (!net || !f.Ok()) return f.Refused();
  SizeNote(f, *net, "GraphColoring.c", 4, "colour");
  if (*m == 0)
    f.Note(f.Find("colors")->line, "With 0 colours, for (c = 1; c <= m; c++) never runs: vertex 0 gets no colour, "
                                   "and main prints No solution exists with 0 colors.");
  const Coloring problem{*net, *m};
  if (ColoringSteps(problem, kMostSteps) > kMostSteps)
    return f.TooLong("Each colour tried at a vertex is a step, and a vertex out of colours sends graphColoring() "
                     "back to try the next colour of the one before.");
  return f.Run(FilmGraphColoring(problem));
}

std::string ColoringText(const std::vector<int>& input) {
  const Coloring problem = MakeColoring(input);
  return NetText(problem.net) + "\ncolors: " + S(problem.colors);
}

std::vector<Example> ColoringExamples() {
  return {{"GraphColoring.c's own graph", "nodes: 4\nedges: 0-1 0-2 0-3 1-2 2-3\ncolors: 3"},
          {"the same with 2 colours: not enough", "nodes: 4\nedges: 0-1 0-2 0-3 1-2 2-3\ncolors: 2"},
          {"a dead end: 1 is coloured again", "nodes: 4\nedges: 0-2 1-3 2-3\ncolors: 2"},
          {"a ring of 6: 2 colours do", "nodes: 6\nedges: 0-1 1-2 2-3 3-4 4-5 5-0\ncolors: 2"},
          {"a ring of 5: 2 colours don't", "nodes: 5\nedges: 0-1 1-2 2-3 3-4 4-0\ncolors: 2"},
          {"no edges: 1 colour does", "nodes: 5\nedges:\ncolors: 1"},
          {"0 colours", "nodes: 4\nedges: 0-1\ncolors: 0"},
          {"7 joined to each other, 6 colours (refused)",
           "nodes: 7\nedges: 0-1 0-2 0-3 0-4 0-5 0-6 1-2 1-3 1-4 1-5 1-6 2-3 2-4 2-5 2-6 3-4 3-5 3-6 4-5 4-6 5-6\n"
           "colors: 6"},
          {"a loop (refused)", "nodes: 4\nedges: 0-1 2-2\ncolors: 3"},
          {"7 colours (refused)", "nodes: 4\nedges: 0-1\ncolors: 7"}};
}

// ---- Hamiltonian cycle ----

Outcome RunHamiltonian(const std::string& text) {
  NetRules rules;
  rules.loop = "HamiltonianCycle.c would never use it: a path never visits a vertex twice in a row.";
  Form f(text, NetKeys(rules));
  std::optional<Net> net = ReadNet(f, rules);
  if (!net) return f.Refused();
  Ring(*net);
  SizeNote(f, *net, "HamiltonianCycle.c", 5, "look through");
  const int line = f.Find("edges")->line;
  std::vector<int> degree(static_cast<std::size_t>(net->n));
  for (const auto& arc : net->arcs)
    ++degree[static_cast<std::size_t>(arc.from)], ++degree[static_cast<std::size_t>(arc.to)];
  std::vector<int> unreached;
  const auto next = net->Next();
  std::vector<int> seen{0};
  for (std::size_t k = 0; k < seen.size(); ++k)
    for (int v : next[static_cast<std::size_t>(seen[k])])
      if (std::find(seen.begin(), seen.end(), v) == seen.end()) seen.push_back(v);
  for (int v = 0; v < net->n; ++v)
    if (std::find(seen.begin(), seen.end(), v) == seen.end()) unreached.push_back(v);
  const auto thin = std::find_if(degree.begin(), degree.end(), [](int d) { return d < 2; });
  if (net->n == 1) {
    f.Note(line, "With 1 vertex, hamCycle() asks graph[0][0] for an edge back to 0: that is a loop, which there "
                 "isn't, so it finds no cycle.");
  } else if (net->n == 2 && !net->arcs.empty()) {
    f.Note(line, "With 2 vertices, hamCycle() calls 0 1 0 a cycle, though it goes there and back on the one edge "
                 "0-1. A cycle needs 3 vertices or more.");
  } else if (net->n > 2 && thin != degree.end()) {
    const int v = static_cast<int>(thin - degree.begin());
    f.Note(line, "Node " + S(v) + " has " + (*thin ? "1 edge" : "no edges") + ": a cycle comes into each vertex and " +
                     "goes out again, which takes 2. No cycle exists, yet hamCycle() tries every path from 0 first.");
  } else if (!unreached.empty()) {
    f.Note(line, "No path from 0 reaches " + Names(unreached) + ", so no cycle passes through every vertex, yet " +
                     "hamCycle() tries every path from 0 first.");
  }
  if (HamiltonianSteps(*net, kMostSteps) > kMostSteps)
    return f.TooLong("Each move along a path is a step, and hamCycle() tries every path from 0 until one closes "
                     "into a cycle.");
  return f.Run(FilmHamiltonianCycle(*net));
}

std::string HamiltonianText(const std::vector<int>& input) { return NetText(MakeHamiltonian(input)); }

std::vector<Example> HamiltonianExamples() {
  return {{"HamiltonianCycle.c's own graph", "nodes: 5\nedges: 0-1 0-3 1-2 1-3 1-4 2-4 3-4"},
          {"without 3-4: 2 edges each, no cycle", "nodes: 5\nedges: 0-1 0-3 1-2 1-3 1-4 2-4"},
          {"the Petersen graph: 3 edges each, no cycle",
           "nodes: 10\nedges: 0-1 1-2 2-3 3-4 4-0 0-5 1-6 2-7 3-8 4-9 5-7 7-9 9-6 6-8 8-5"},
          {"a ring of 8, and one chord", "nodes: 8\nedges: 0-1 1-2 2-3 3-4 4-5 5-6 6-7 7-0 0-4"},
          {"a node with one edge", "nodes: 5\nedges: 0-1 1-2 2-3 3-0 3-4"},
          {"in two pieces", "nodes: 6\nedges: 0-1 1-2 2-0 3-4 4-5 5-3"},
          {"2 nodes: there and back", "nodes: 2\nedges: 0-1"},
          {"1 node", "nodes: 1\nedges:"},
          {"a loop (refused)", "nodes: 3\nedges: 0-1 1-2 2-0 1-1"},
          {"an arc (refused)", "nodes: 3\nedges: 0>1 1-2 2-0"}};
}

// ---- N queens, on the board and with bitmasks ----

Outcome RunQueens(const std::string& text) {
  Form f(text, {{"n", "how many queens, on an n by n board"}});
  const auto n = f.Int("n", -999, 999, "NQueens.c's board[8][8] has room for 8");
  if (!n) return f.Refused();
  const int line = f.Find("n")->line;
  if (*n > 8)
    f.Refuse(line, "NQueens.c's board[8][8] has room for 8: with n = " + S(*n) + ", board[r][8] runs past each row, "
                   "and row 8 past the board.");
  if (*n == 0)
    f.Refuse(line, "With n = 0, solveNQueens() returns 1 at once, row 0 being past the last: there is no board to "
                   "show.");
  if (*n < 0)
    f.Refuse(line, "A board can't be " + S(*n) + " squares across: the loop over columns would never run, and main "
                   "would print No solution exists.");
  if (!f.Ok()) return f.Refused();
  if (*n == 2 || *n == 3)
    f.Note(line, "No way exists to place " + S(*n) + " queens on " + S(*n) + " by " + S(*n) + ": solveNQueens() " +
                     "backs up from every column of row 0, and main prints No solution exists.");
  return f.Run(FilmNQueens(*n));
}

constexpr int kMostBitmaskQueens = 8;  // 9 take 11330 steps to count every way

Outcome RunBitmaskQueens(const std::string& text) {
  Form f(text, {{"n", "how many queens, on an n by n board"}});
  const auto n = f.Int("n", -999, 999, "an int has 32 bits, one a column");
  if (!n) return f.Refused();
  const int line = f.Find("n")->line;
  if (*n >= 31)
    f.Refuse(line, "(1 << n) - 1 needs n below 31 to fit an int, so mask can't hold " + S(*n) + " columns.");
  else if (*n > kMostBitmaskQueens)
    f.Refuse(line, "solve() counts every way, and from 9 queens on that takes more than " + S(kMostSteps) +
                       " steps, the most a run keeps.");
  if (*n == 0)
    f.Refuse(line, "With n = 0, solve() returns 1 at once: the empty board counts as one way, and there is no board "
                   "to show.");
  if (*n < 0) f.Refuse(line, "1 << n is undefined in C for n below 0, so mask could be anything.");
  if (!f.Ok()) return f.Refused();
  if (*n == 2 || *n == 3)
    f.Note(line, "No way exists to place " + S(*n) + " queens on " + S(*n) + " by " + S(*n) + ", so solve() counts 0.");
  return f.Run(FilmNQueensBitmask(*n));
}

std::string QueensText(const std::vector<int>& input) { return "n: " + S(QueensFor(input)); }
std::string BitmaskQueensText(const std::vector<int>& input) { return "n: " + S(BitmaskQueensFor(input)); }

std::vector<Example> QueensExamples() {
  return {{"NQueens.c's own 8", "n: 8"},
          {"4 queens", "n: 4"},
          {"6: a long way back", "n: 6"},
          {"1 queen", "n: 1"},
          {"3: no way", "n: 3"},
          {"9 (refused)", "n: 9"},
          {"0 (refused)", "n: 0"}};
}

std::vector<Example> BitmaskQueensExamples() {
  return {{"4 queens: 2 ways", "n: 4"},
          {"6 queens: only 4 ways", "n: 6"},
          {"8 queens: 92 ways", "n: 8"},
          {"1 queen: 1 way", "n: 1"},
          {"2: no way", "n: 2"},
          {"9 (refused)", "n: 9"},
          {"31 (refused)", "n: 31"},
          {"-1 (refused)", "n: -1"}};
}

// ---- sudoku ----

Outcome RunSudoku(const std::string& text) {
  Form f(text, {{"grid", "9 rows of 9 digits, 0 for an empty cell"}});
  const Form::Field* grid = f.Need("grid");
  if (!grid) return f.Refused();
  for (const Form::Token& t : grid->tokens) {  // the usual ways to write a grid elsewhere, said once
    const bool blank = t.text.find_first_not_of("._-*") == std::string::npos;
    const bool dotted = t.text.find_first_of("._") != std::string::npos;  // 10 is a number too big, not a run
    const bool run = (t.text.size() > 2 || dotted) && t.text.find_first_not_of("0123456789._") == std::string::npos;
    if (blank) {
      f.Refuse(t.line, "`" + Shown(t.text) + "`: write 0 for an empty cell, as SudokuSolver.c's grid does.");
      return f.Refused();
    }
    if (run) {
      std::string spaced;
      for (char c : t.text) spaced += (spaced.empty() ? "" : " ") + std::string(1, c == '.' || c == '_' ? '0' : c);
      f.Refuse(t.line, "`" + Shown(t.text) + "`: put a space between the digits, and 0 for an empty cell, as " +
                           Shown(spaced) + ".");
      return f.Refused();
    }
  }
  const auto rows = f.Rows("grid", 0, 9, "a cell holds a digit from 1 to 9, or 0 where it is empty", 9, 9,
                           "SudokuSolver.c's grid is 9 by 9 (#define N 9)");
  if (!rows) return f.Refused();
  if (rows->size() != 9 || rows->front().size() != 9) {
    const int count = static_cast<int>(rows->size()), width = static_cast<int>(rows->front().size());
    f.Refuse(grid->line, S(count) + (count == 1 ? " row of " : " rows of ") + S(width) + " is too small: " +
                             "SudokuSolver.c's grid is 9 rows of 9 (#define N 9).");
    return f.Refused();
  }
  Sudoku puzzle{};
  bool empty = false;
  for (std::size_t r = 0; r < 9; ++r)
    for (std::size_t c = 0; c < 9; ++c) empty |= (puzzle[r][c] = (*rows)[r][c]) == 0;
  if (SudokuTries(puzzle, kMostSteps - 1) > kMostSteps - 1)
    return f.TooLong("solveSudoku() tries 1 to 9 in order at each empty cell and backs up when one runs out, so "
                     "this takes long. Give it more digits.");
  Sudoku solved{};
  Trace trace = FilmSudoku(puzzle, &solved);
  const bool found = std::all_of(solved.begin(), solved.end(),
                                 [](const auto& row) { return std::find(row.begin(), row.end(), 0) == row.end(); });
  const std::string clash = SudokuClash(puzzle);
  if (!clash.empty())
    f.Note(grid->line, "In the digits given, " + clash + ". solveSudoku() checks only the digits it places, " +
                           (found ? "so the grid it fills breaks the rules all the same."
                                  : "not these, and here it finds no solution."));
  else if (!empty)
    f.Note(grid->line, "No cell is 0: solveSudoku() finds nothing to fill and returns 1 at once.");
  return f.Run(std::move(trace));
}

std::string SudokuText(const std::vector<int>& input) {
  const Sudoku puzzle = MakeSudoku(input);
  std::string text = "grid:";
  for (const auto& row : puzzle) {
    text += "\n";
    for (std::size_t c = 0; c < 9; ++c) text += (c ? " " : "") + S(row[c]);
  }
  return text;
}

std::vector<Example> SudokuExamples() {
  return {{"SudokuSolver.c's own grid (refused)",
           "grid:\n5 3 0 0 7 0 0 0 0\n6 0 0 1 9 5 0 0 0\n0 9 8 0 0 0 0 6 0\n8 0 0 0 6 0 0 0 3\n4 0 0 8 0 3 0 0 1\n"
           "7 0 0 0 2 0 0 0 6\n0 6 0 0 0 0 2 8 0\n0 0 0 4 1 9 0 0 5\n0 0 0 0 8 0 0 7 9"},
          {"the same, with row 0 filled in",
           "grid:\n5 3 4 6 7 8 9 1 2\n6 0 0 1 9 5 0 0 0\n0 9 8 0 0 0 0 6 0\n8 0 0 0 6 0 0 0 3\n4 0 0 8 0 3 0 0 1\n"
           "7 0 0 0 2 0 0 0 6\n0 6 0 0 0 0 2 8 0\n0 0 0 4 1 9 0 0 5\n0 0 0 0 8 0 0 7 9"},
          {"an empty grid", "grid:\n0 0 0 0 0 0 0 0 0\n0 0 0 0 0 0 0 0 0\n0 0 0 0 0 0 0 0 0\n0 0 0 0 0 0 0 0 0\n"
                            "0 0 0 0 0 0 0 0 0\n0 0 0 0 0 0 0 0 0\n0 0 0 0 0 0 0 0 0\n0 0 0 0 0 0 0 0 0\n"
                            "0 0 0 0 0 0 0 0 0"},
          {"3 given twice: filled in all the same",
           "grid:\n3 3 4 6 7 8 9 1 2\n6 7 2 1 9 5 3 4 8\n1 9 8 3 4 2 5 6 7\n8 5 9 7 6 1 4 2 3\n4 2 6 8 5 3 7 9 1\n"
           "7 1 3 9 2 4 8 5 6\n9 6 1 5 3 7 2 8 4\n2 8 7 4 1 9 6 3 5\n3 4 5 2 8 6 0 0 0"},
          {"no digit left for a cell", "grid:\n1 2 3 4 5 6 7 8 0\n0 0 0 0 0 0 0 0 9\n0 0 0 0 0 0 0 0 0\n"
                                       "0 0 0 0 0 0 0 0 0\n0 0 0 0 0 0 0 0 0\n0 0 0 0 0 0 0 0 0\n"
                                       "0 0 0 0 0 0 0 0 0\n0 0 0 0 0 0 0 0 0\n0 0 0 0 0 0 0 0 0"},
          {"a full grid: nothing to do",
           "grid:\n5 3 4 6 7 8 9 1 2\n6 7 2 1 9 5 3 4 8\n1 9 8 3 4 2 5 6 7\n8 5 9 7 6 1 4 2 3\n4 2 6 8 5 3 7 9 1\n"
           "7 1 3 9 2 4 8 5 6\n9 6 1 5 3 7 2 8 4\n2 8 7 4 1 9 6 3 5\n3 4 5 2 8 6 1 7 9"},
          {"dots for empty cells (refused)", "grid:\n5 3 . . 7 . . . ."},
          {"digits run together (refused)", "grid:\n530070000"},
          {"8 rows (refused)", "grid:\n0 0 0 0 0 0 0 0 0\n0 0 0 0 0 0 0 0 0\n0 0 0 0 0 0 0 0 0\n0 0 0 0 0 0 0 0 0\n"
                               "0 0 0 0 0 0 0 0 0\n0 0 0 0 0 0 0 0 0\n0 0 0 0 0 0 0 0 0\n0 0 0 0 0 0 0 0 0"},
          {"a 10 (refused)", "grid:\n10 0 0 0 0 0 0 0 0\n0 0 0 0 0 0 0 0 0\n0 0 0 0 0 0 0 0 0\n0 0 0 0 0 0 0 0 0\n"
                             "0 0 0 0 0 0 0 0 0\n0 0 0 0 0 0 0 0 0\n0 0 0 0 0 0 0 0 0\n0 0 0 0 0 0 0 0 0\n"
                             "0 0 0 0 0 0 0 0 0"}};
}

}  // namespace

void AddBacktracking(Customs& all) {
  const std::string b = "Algorithms/Backtracking/";
  all[b + "GraphColoring"] = {"nodes: up to 14; edges: 0-1 · colors: 0 to 6", ColoringText, RunColoring,
                              ColoringExamples()};
  all[b + "HamiltonianCycle"] = {"nodes: up to 14; edges: 0-1", HamiltonianText, RunHamiltonian,
                                 HamiltonianExamples()};
  all[b + "NQueens"] = {"n: 1 to 8, the queens on an n by n board", QueensText, RunQueens, QueensExamples()};
  all[b + "NQueensBitmask"] = {"n: 1 to 8, the queens on an n by n board", BitmaskQueensText, RunBitmaskQueens,
                               BitmaskQueensExamples()};
  all[b + "SudokuSolver"] = {"grid: 9 rows of 9 digits, 0 for an empty cell", SudokuText, RunSudoku,
                             SudokuExamples()};
}

}  // namespace algoviz
