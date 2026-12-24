// Your own problems for the five branch and bound programs.
#include <algorithm>
#include <optional>
#include <string>
#include <utility>

#include "custom/form.hpp"
#include "custom/net_text.hpp"
#include "custom/registry.hpp"
#include "recorders/branch_bound/branch_bound.hpp"

namespace algoviz {
namespace {

std::string S(int v) { return std::to_string(v); }
std::string Spot(std::pair<int, int> cell) { return "(" + S(cell.first) + "," + S(cell.second) + ")"; }

// The usual ways to write a grid elsewhere, refused once with what this C file wants instead:
// `blank` is what it holds for an empty cell, `cells` what the C calls them. Where each cell is one
// digit (`digits`), a longer number is the digits of a row run together.
bool Unspaced(Form& f, const Form::Field& field, const char* blank, const char* cells, bool digits) {
  for (const Form::Token& t : field.tokens) {
    if (t.text.find_first_not_of(".#_-*") == std::string::npos) {
      f.Refuse(t.line, "`" + Shown(t.text) + "`: write " + blank + ", as " + cells + ".");
      return true;
    }
    if (digits && t.text.size() > 1 && t.text.find_first_not_of("0123456789") == std::string::npos) {
      std::string spaced;
      for (char c : t.text) spaced += (spaced.empty() ? "" : " ") + std::string(1, c);
      f.Refuse(t.line, "`" + Shown(t.text) + "`: put a space between the numbers, as " + Shown(spaced) + ".");
      return true;
    }
  }
  return false;
}

// ---- A* ----

constexpr int kMostMazeRows = 14;     // under the column numbers
constexpr int kMostMazeColumns = 12;  // even with an f of three digits in every column

// `start: 0 0`: a row then a column, inside the grid; `otherwise` when the field is not there.
std::optional<std::pair<int, int>> Cell(Form& f, const char* key, std::pair<int, int> otherwise, int rows, int cols) {
  const Form::Field* field = f.Find(key);
  if (!field) return otherwise;
  if (field->tokens.size() != 2) {
    f.Refuse(field->line, "`" + std::string(key) + "` takes a row and then a column, as " + key + ": 0 0.");
    return std::nullopt;
  }
  const auto r = f.Number(field->tokens[0], 0, rows - 1, "the grid's rows are 0 to " + S(rows - 1) +
                                                             ", and aStar() would read gScore past them");
  const auto c = f.Number(field->tokens[1], 0, cols - 1, "the grid's columns are 0 to " + S(cols - 1) +
                                                             ", and aStar() would read gScore past them");
  if (!r || !c) return std::nullopt;
  return std::pair{*r, *c};
}

Outcome RunAStar(const std::string& text) {
  Form f(text, {{"grid", "the rows of the grid, 0 for an open cell and 1 for a wall"},
                {"start", "where the way starts: a row, then a column", false},
                {"goal", "where it ends: a row, then a column", false}});
  const Form::Field* field = f.Need("grid");
  if (!field || Unspaced(f, *field, "0 for an open cell and 1 for a wall", "AStar.c's grid does", true))
    return f.Refused();
  const auto rows = f.Rows("grid", 0, 1, "0 is an open cell and 1 a wall, and isValid() walks only where it finds 0",
                           kMostMazeRows, kMostMazeColumns,
                           "the most that fit with an f of up to three digits in every column");
  if (!rows) return f.Refused();
  Maze maze;
  maze.cells = *rows;
  const int r = static_cast<int>(rows->size()), c = static_cast<int>(rows->front().size());
  const auto start = Cell(f, "start", {0, 0}, r, c);
  const auto goal = Cell(f, "goal", {r - 1, c - 1}, r, c);
  if (!start || !goal) return f.Refused();
  maze.start = *start;
  maze.goal = *goal;
  if (r != 5 || c != 5)
    f.Note(field->line, "AStar.c is fixed at #define ROWS 5 and COLS 5: for this " + S(r) + " by " + S(c) +
                            " grid, change them to " + S(r) + " and " + S(c) + ".");
  const auto wall = [&](std::pair<int, int> at) {
    return maze.cells[static_cast<std::size_t>(at.first)][static_cast<std::size_t>(at.second)] != 0;
  };
  const int start_line = f.Find("start") ? f.Find("start")->line : field->line;
  const int goal_line = f.Find("goal") ? f.Find("goal")->line : field->line;
  if (maze.start == maze.goal)
    f.Note(goal_line, "The start is the goal: the first cell aStar() opens is the goal, and it prints that cell "
                      "alone, at a cost of 0.");
  else if (wall(maze.goal))
    f.Note(goal_line, "The goal " + Spot(maze.goal) + " is a wall: isValid() never lets the search into it, so "
                      "aStar() prints No path found.");
  if (wall(maze.start) && maze.start != maze.goal)
    f.Note(start_line, "The start " + Spot(maze.start) + " is a wall, yet aStar() never checks it: it sets gScore "
                       "there to 0 and walks out of it.");
  return f.Run(FilmAStar(maze));
}

std::string AStarText(const std::vector<int>& input) {
  const Maze maze = MakeMaze(input);
  std::string text = "grid:";
  for (const auto& row : maze.cells) {
    text += "\n";
    for (std::size_t k = 0; k < row.size(); ++k) text += (k ? " " : "") + S(row[k]);
  }
  return text + "\nstart: " + S(maze.start.first) + " " + S(maze.start.second) + "\ngoal: " + S(maze.goal.first) +
         " " + S(maze.goal.second);
}

std::vector<Example> AStarExamples() {
  return {{"AStar.c's own grid", "grid:\n0 0 0 0 1\n1 1 0 1 0\n0 0 0 0 0\n0 1 1 1 0\n0 0 0 0 0"},
          {"no way through", "grid:\n0 0 1 0 0\n0 0 1 0 0\n1 1 1 0 0\n0 0 0 0 0\n0 0 0 0 0"},
          {"a long way round",
           "grid:\n0 0 0 0 0 0 0\n1 1 1 1 1 1 0\n0 0 0 0 0 0 0\n0 1 1 1 1 1 1\n0 0 0 0 0 0 0\nstart: 0 0\ngoal: 4 6"},
          {"open ground: ties in f", "grid:\n0 0 0 0 0\n0 0 0 0 0\n0 0 0 0 0\n0 0 0 0 0\n0 0 0 0 0"},
          {"from the middle out",
           "grid:\n0 0 0 0 0\n0 1 1 1 0\n0 1 0 0 0\n0 1 1 1 0\n0 0 0 0 0\nstart: 2 2\ngoal: 0 0"},
          {"the start is a wall", "grid:\n1 0 0\n0 0 0\n0 0 0"},
          {"the goal is a wall", "grid:\n0 0 0\n0 0 0\n0 0 1"},
          {"the start is the goal", "grid:\n0 0\n0 0\nstart: 1 1\ngoal: 1 1"},
          {"a goal off the grid (refused)", "grid:\n0 0 0\n0 0 0\ngoal: 2 2"},
          {"dots and hashes (refused)", "grid:\n. . #\n. # .\n. . ."},
          {"a 2 (refused)", "grid:\n0 2\n0 0"}};
}

// ---- job assignment ----

constexpr int kMostWorkers = 5;  // the live list, under the costs, has a column for each

Outcome RunJobs(const std::string& text) {
  Form f(text, {{"costs", "a row for each worker: what each job costs if that worker does it"}});
  const Form::Field* field = f.Need("costs");
  if (!field || Unspaced(f, *field, "a cost for each job", "costMatrix in JobAssignmentProblem.c", false))
    return f.Refused();
  const auto rows = f.Rows("costs", 0, 99, "a cost is drawn at most two digits wide", kMostWorkers, kMostWorkers,
                           "the live list under the costs has a column for each worker, and " + S(kMostWorkers) +
                               " fit");
  if (!rows) return f.Refused();
  const int workers = static_cast<int>(rows->size()), jobs = static_cast<int>(rows->front().size());
  if (workers != jobs) {
    f.Refuse(field->line, S(workers) + (workers == 1 ? " worker and " : " workers and ") + S(jobs) +
                              (jobs == 1 ? " job" : " jobs") + ": jobAssignment() gives each worker one job and each "
                              "job one worker, so the costs are N by N (#define N 4).");
    return f.Refused();
  }
  if (workers != 4)
    f.Note(field->line, "JobAssignmentProblem.c is fixed at #define N 4: for " +
                            (workers == 1 ? std::string("this 1 worker") : "these " + S(workers) + " workers") +
                            ", change it to #define N " + S(workers) + ".");
  return f.Run(FilmJobAssignment(*rows));
}

std::string JobsText(const std::vector<int>& input) {
  std::string text = "costs:";
  for (const auto& row : MakeJobCosts(input)) {
    text += "\n";
    for (std::size_t k = 0; k < row.size(); ++k) text += (k ? " " : "") + S(row[k]);
  }
  return text;
}

std::vector<Example> JobsExamples() {
  return {{"JobAssignmentProblem.c's own costs", "costs:\n9 2 7 8\n6 4 3 7\n5 8 1 8\n7 6 9 4"},
          {"every worker wants job 0", "costs:\n1 9 9 9\n1 9 9 9\n1 9 9 9\n1 9 9 9"},
          {"all the same: any way will do", "costs:\n5 5 5\n5 5 5\n5 5 5"},
          {"5 workers", "costs:\n7 3 9 4 8\n5 8 2 6 3\n4 6 7 2 9\n8 2 5 9 4\n3 9 4 5 2"},
          {"one worker", "costs:\n7"},
          {"3 workers, 4 jobs (refused)", "costs:\n1 2 3 4\n5 6 7 8\n9 1 2 3"},
          {"6 workers (refused)", "costs:\n1 1 1 1 1 1\n1 1 1 1 1 1\n1 1 1 1 1 1\n1 1 1 1 1 1\n1 1 1 1 1 1\n"
                                  "1 1 1 1 1 1"}};
}

// ---- 0/1 knapsack ----

constexpr int kMostBranchItems = 7;  // a column each beside "per unit", and a ✓ or ✗ each naming a node

// The most the bag can be worth, every subset tried.
int Best(const Bag& bag) {
  const std::size_t n = bag.items.size();
  int best = 0;
  for (std::size_t set = 0; set < (std::size_t{1} << n); ++set) {
    int weight = 0, value = 0;
    for (std::size_t k = 0; k < n; ++k)
      if (set >> k & 1) weight += bag.items[k].weight, value += bag.items[k].value;
    if (weight <= bag.capacity) best = std::max(best, value);
  }
  return best;
}

Outcome RunBranchKnapsack(const std::string& text) {
  Form f(text, {{"items", "one item a line: its weight, then its value, as 10 60"},
                {"capacity", "how much the bag holds"}});
  const auto capacity = f.Int("capacity", -999, 999, "a bag holds up to 999, three characters wide");
  if (capacity && *capacity < 0)
    f.Refuse(f.Find("capacity")->line, "A bag can't hold less than nothing: bound() would find every node over the "
                                       "top at once.");
  Bag bag;
  std::vector<int> lines;
  const Form::Field* field = f.Find("items");
  if (field && !field->tokens.empty()) {  // with no items the root is already the last level
    const auto rows = f.Rows("items", -99, 999, "a number here is drawn at most three characters wide",
                             kMostBranchItems, 2, "an item's column is up to five characters wide, and 7 fit across");
    if (!rows) return f.Refused();
    for (const auto& t : field->tokens)
      if (lines.empty() || lines.back() != t.line) lines.push_back(t.line);
    for (std::size_t r = 0; r < rows->size(); ++r) {
      const auto& row = (*rows)[r];
      if (row.size() != 2) {
        f.Refuse(lines[r], "Each line is one item: its weight, then its value.");
        return f.Refused();
      }
      if (row[0] == 0)
        f.Refuse(lines[r], "A weight of 0 makes sortItems() divide by 0: value / 0 is inf, and 0 / 0 is NaN, which "
                           "no comparison puts in order.");
      else if (row[0] < 0)
        f.Refuse(lines[r],
                 "A weight of " + S(row[0]) + " would make room in the bag as it is taken: weights start at 1.");
      else if (row[0] > 99)
        f.Refuse(lines[r], "A weight of " + S(row[0]) + ": up to 99 keeps a node's weight in its column.");
      bag.items.push_back({row[0], row[1]});
    }
  } else if (!field) {
    f.Need("items");
  }
  if (!f.Ok() || !capacity) return f.Refused();
  bag.capacity = *capacity;
  const int line = field ? field->line : f.Find("capacity")->line;
  if (bag.items.empty())
    f.Note(line, "No items: the root's level, -1, is already n - 1, so knapsack() returns 0 at once.");
  else if (bag.capacity == 0)
    f.Note(f.Find("capacity")->line, "With room for 0, every node weighs at least the capacity, so bound() gives it 0 "
                                     "and nothing is queued: knapsack() returns 0.");
  int profit = 0;
  Trace trace = FilmKnapsackBranchAndBound(bag, &profit);
  const auto negative = std::find_if(bag.items.begin(), bag.items.end(), [](const Item& it) { return it.value < 0; });
  if (negative != bag.items.end()) {
    const int k = static_cast<int>(negative - bag.items.begin());
    const std::string name(1, static_cast<char>('A' + k));
    const int best = Best(bag);
    f.Note(lines[static_cast<std::size_t>(k)],
           "Item " + name + " is worth less than nothing, yet bound() adds any item that fits, so a bound can fall "
                            "below the best" +
               (best > profit ? ": here knapsack() missed " + S(best) + " and returns " + S(profit) + "."
                              : ". Here it still finds the best, " + S(best) + "."));
  }
  return f.Run(std::move(trace));
}

std::string BranchKnapsackText(const std::vector<int>& input) {
  const Bag bag = MakeBranchBag(input);
  std::string text = "items:";
  for (const auto& it : bag.items) text += "\n" + S(it.weight) + " " + S(it.value);
  return text + "\ncapacity: " + S(bag.capacity);
}

std::vector<Example> BranchKnapsackExamples() {
  return {{"KnapsackBranchAndBound.c's own items", "items:\n10 60\n20 100\n30 120\ncapacity: 50"},
          {"everything fits", "items:\n2 3\n3 4\n4 5\ncapacity: 20"},
          {"the best per unit is not in the best bag", "items:\n5 10\n6 11\n6 11\ncapacity: 12"},
          {"a negative value: wrong answer", "items:\n1 10\n1 4\n1 -5\ncapacity: 3"},
          {"room for nothing", "items:\n1 5\n2 3\ncapacity: 0"},
          {"no items", "items:\ncapacity: 10"},
          {"a weight of 0 (refused)", "items:\n0 5\n2 3\ncapacity: 4"},
          {"8 items (refused)", "items:\n1 1\n1 1\n1 1\n1 1\n1 1\n1 1\n1 1\n1 1\ncapacity: 4"}};
}

// ---- N queens with used flags ----

Outcome RunBranchQueens(const std::string& text) {
  Form f(text, {{"n", "how many queens, on an n by n board"}});
  const auto n = f.Int("n", -999, 999, "NQueensBranchAndBound.c's arrays are sized by #define N 8");
  if (!n) return f.Refused();
  const int line = f.Find("n")->line;
  if (*n > 8)
    f.Refuse(line, "NQueensBranchAndBound.c's arrays are sized by #define N 8: with n = " + S(*n) + ", colUsed[" +
                       S(*n - 1) + "] and diag1Used[" + S(2 * *n - 2) + "] run past them.");
  if (*n == 0)
    f.Refuse(line, "With n = 0, solveNQueens() returns 1 at once, row 0 being past the last: there is no board to "
                   "show.");
  if (*n < 0)
    f.Refuse(line, "A board can't be " + S(*n) + " squares across: the loop over columns would never run, and main "
                   "would print No solution exists.");
  if (!f.Ok()) return f.Refused();
  if (*n == 2 || *n == 3)
    f.Note(line, "No way exists to place " + S(*n) + " queens on " + S(*n) + " by " + S(*n) + ": solveNQueens() " +
                     "finds every column of row 0 blocked further down, and main prints No solution exists.");
  return f.Run(FilmNQueensBranchAndBound(*n));
}

std::string BranchQueensText(const std::vector<int>& input) { return "n: " + S(BranchQueensFor(input)); }

std::vector<Example> BranchQueensExamples() {
  return {{"NQueensBranchAndBound.c's own 8", "n: 8"},
          {"4 queens", "n: 4"},
          {"6: a long way back", "n: 6"},
          {"1 queen", "n: 1"},
          {"2: no way", "n: 2"},
          {"9 (refused)", "n: 9"},
          {"0 (refused)", "n: 0"}};
}

// ---- travelling salesman ----

constexpr int kMostCities = 5;  // a ring of 5 keeps every road's cost readable

Outcome RunSalesman(const std::string& text) {
  NetRules rules;
  rules.most_nodes = kMostCities;
  rules.why_most = "a tour needs a city, and 5 on a ring keep every road's cost readable";
  rules.loop = "cost[i][i] must stay 0: firstMin() would take it as a road out of the city.";
  rules.weighted = true;
  rules.lightest = 1;
  rules.heaviest = 99;
  rules.why_weight = "a cost is drawn at most two digits wide";
  rules.why_light = "TravelingSalesmanProblem.c's matrix holds 0 where there is no road, so a road costs 1 or more";
  Form f(text, NetKeys(rules));
  const std::optional<Net> net = ReadNet(f, rules);
  if (!net) return f.Refused();
  const int n = net->n;
  const int line = f.Find("edges")->line;
  Costs cost(static_cast<std::size_t>(n), std::vector<int>(static_cast<std::size_t>(n), 0));
  std::vector<int> roads(static_cast<std::size_t>(n), 0);
  for (const auto& arc : net->arcs) {
    cost[static_cast<std::size_t>(arc.from)][static_cast<std::size_t>(arc.to)] =
        cost[static_cast<std::size_t>(arc.to)][static_cast<std::size_t>(arc.from)] = arc.weight;
    ++roads[static_cast<std::size_t>(arc.from)], ++roads[static_cast<std::size_t>(arc.to)];
  }
  const auto few = std::find_if(roads.begin(), roads.end(), [](int k) { return k < 2; });
  if (few != roads.end()) {
    const int city = static_cast<int>(few - roads.begin());
    f.Refuse(line, "City " + S(city) + " has " + (*few ? "1 road" : "no roads") + ": a tour comes into each city and " +
                       "leaves it, which takes 2, and with fewer " + (*few ? "secondMin()" : "firstMin()") +
                       " returns INT_MAX, which overflows the bound.");
    return f.Refused();
  }
  if (n != 4)
    f.Note(f.Find("nodes")->line, "TravelingSalesmanProblem.c is fixed at #define N 4: for these " + S(n) +
                                      " cities, change it to #define N " + S(n) + ".");
  std::vector<int> answer;
  Trace trace = FilmTravelingSalesman(cost, &answer);
  if (answer.size() < 2)
    f.Note(line, "No tour visits every city once: finalRes stays INT_MAX, so main prints a minimum cost of "
                 "2147483647 and a path of zeros.");
  return f.Run(std::move(trace));
}

std::string SalesmanText(const std::vector<int>& input) {
  const Costs cost = MakeDistances(input);
  Net net;
  net.n = static_cast<int>(cost.size());
  net.weighted = true;
  for (int i = 0; i < net.n; ++i)
    for (int j = i + 1; j < net.n; ++j)
      if (cost[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)])
        net.arcs.push_back({i, j, cost[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)]});
  return NetText(net);
}

std::vector<Example> SalesmanExamples() {
  return {{"TravelingSalesmanProblem.c's own map", "nodes: 4\nedges: 0-1:10 0-2:15 0-3:20 1-2:35 1-3:25 2-3:30"},
          {"the map the old bound got wrong", "nodes: 4\nedges: 0-1:10 0-2:3 0-3:22 1-2:4 1-3:22 2-3:13"},
          {"a road missing", "nodes: 4\nedges: 0-1:10 0-2:15 1-3:25 2-3:30 1-2:35"},
          {"all the same: the first tour stays", "nodes: 4\nedges: 0-1:5 0-2:5 0-3:5 1-2:5 1-3:5 2-3:5"},
          {"5 cities", "nodes: 5\nedges: 0-1:12 0-2:10 0-3:19 0-4:8 1-2:3 1-3:7 1-4:2 2-3:6 2-4:20 3-4:4"},
          {"5 cities and no tour", "nodes: 5\nedges: 0-1:3 1-2:4 2-0:5 0-3:6 3-4:7 4-0:8"},
          {"3 cities: one tour each way", "nodes: 3\nedges: 0-1:4 1-2:5 2-0:6"},
          {"a city with one road (refused)", "nodes: 4\nedges: 0-1:10 1-2:35 2-0:15 2-3:30"},
          {"a road of 0 (refused)", "nodes: 4\nedges: 0-1:0 0-2:15 0-3:20 1-2:35 1-3:25 2-3:30"}};
}

}  // namespace

void AddBranchAndBound(Customs& all) {
  const std::string b = "Algorithms/BranchAndBound/";
  all[b + "AStar"] = {"grid: rows of 0 open, 1 wall; up to 14 by 12 · start, goal: row column", AStarText, RunAStar,
                      AStarExamples()};
  all[b + "JobAssignmentProblem"] = {"costs: a row a worker, a cost 0 to 99 a job; up to 5 by 5", JobsText, RunJobs,
                                     JobsExamples()};
  all[b + "KnapsackBranchAndBound"] = {"items: one a line, weight 1 to 99 then value; up to 7 · capacity: 0 to 999",
                                       BranchKnapsackText, RunBranchKnapsack, BranchKnapsackExamples()};
  all[b + "NQueensBranchAndBound"] = {"n: 1 to 8, the queens on an n by n board", BranchQueensText, RunBranchQueens,
                                      BranchQueensExamples()};
  all[b + "TravelingSalesmanProblem"] = {"nodes: up to 5 cities; edges: 0-1:10, costing 1 to 99", SalesmanText,
                                         RunSalesman, SalesmanExamples()};
}

}  // namespace algoviz
