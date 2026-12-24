// Your own problems for the dynamic programming tables: each plain file and its Variants file read
// the same text, with the limits of their own pictures. (Bellman-Ford and Floyd-Warshall take graphs,
// in weighted_graphs.cpp.)
#include <algorithm>
#include <cctype>
#include <optional>
#include <string>

#include "custom/form.hpp"
#include "custom/registry.hpp"
#include "recorders/dp/dp.hpp"
#include "recorders/film.hpp"

namespace algoviz {
namespace {

std::string S(long long v) { return std::to_string(v); }
int Width(long long v) { return static_cast<int>(S(v).size()); }

enum class Way { Table, Variants };  // the plain file's table, or the Variants file's other ways

// The first value given twice, if any.
std::optional<int> Twice(std::vector<int> values) {
  std::sort(values.begin(), values.end());
  const auto at = std::adjacent_find(values.begin(), values.end());
  if (at == values.end()) return std::nullopt;
  return *at;
}

// ---- Fibonacci ----

template <Way kWay>
Outcome RunFibonacci(const std::string& text) {
  Form f(text, {{"n", "which Fibonacci number, as 20"}});
  const auto n = f.Int("n", -999, 999, "n is a whole number of up to three digits");
  if (!n) return f.Refused();
  const int line = f.Find("n")->line;
  if (*n < 0) {
    f.Refuse(line, "The sequence starts at F(0). The C returns n itself for any n <= 1, so F(" + S(*n) +
                       ") would come out as " + S(*n) + ".");
  } else if (*n > 92) {
    f.Refuse(line, "F(" + S(*n) + ") is too big for a long long: F(92) is the last that fits, and past it the "
                   "sum overflows.");
  } else if (kWay == Way::Variants && *n > 91) {
    f.Refuse(line, "memo[] holds F(0) to F(91) (#define MAX_N 91), so topDown(92) would write past its end.");
  } else if (kWay == Way::Table && *n > 20) {
    f.Refuse(line, "dp[] has a cell for each of 0 to n, nine a row, and up to F(20) = 6765 the cells fit across.");
  } else if (kWay == Way::Variants && *n > 6) {
    f.Refuse(line, "The call tree has a level for each of n down to 1, and 6 levels fit down beside the memo.");
  }
  if (!f.Ok()) return f.Refused();
  if (kWay == Way::Table && *n <= 1)
    f.Note(line, "fibonacci() returns n before it makes dp[], so for n <= 1 there is no table to fill.");
  return f.Run(kWay == Way::Table ? FilmFibonacci(*n) : FilmFibonacciVariants(*n));
}

std::string FibonacciText(const std::vector<int>& input) { return "n: " + S(Sized(input, 6, 16)); }
std::string FibonacciVariantsText(const std::vector<int>& input) { return "n: " + S(Sized(input, 4, 6)); }

// ---- coin change: the fewest coins ----

template <Way kWay>
Outcome RunCoins(const std::string& text) {
  Form f(text, {{"coins", "the coins you may use, as 1 3 4"}, {"amount", "the amount to make"}});
  const auto coins = f.Ints("coins", -99, 99, "a coin is drawn at most two characters wide", 0, 12,
                            "12 coins fit across");
  const auto amount = f.Int("amount", -99, 99, "an amount is drawn at most two characters wide");
  if (!coins || !amount) return f.Refused();
  const int coins_line = f.Find("coins")->line, line = f.Find("amount")->line;
  const int most = kWay == Way::Table ? 15 : 14;
  for (int c : *coins) {
    if (c < 0) {
      f.Refuse(coins_line, "A coin of " + S(c) + " would look at the amount " + S(-c) + " above the one being made, "
                           "past what is worked out so far.");
      return f.Refused();
    }
    if (c == 0 && kWay == Way::Variants) {
      f.Refuse(coins_line, "A coin of 0 never brings the amount down: topDown() would call itself on the same "
                           "amount for ever.");
      return f.Refused();
    }
  }
  if (*amount < 0) {
    f.Refuse(line, kWay == Way::Table ? "int dp[amount + 1] needs a size of 1 or more, so the amount starts at 0."
                                      : "bfs() would start at dist[amount], before the start of the array.");
    return f.Refused();
  }
  if (*amount > most) {
    f.Refuse(line, std::string(kWay == Way::Table ? "dp[]" : "memo[]") + " has a cell for each amount from 0, and " +
                       S(most + 1) + " fit across: 0 to " + S(most) + ".");
    return f.Refused();
  }
  if (std::find(coins->begin(), coins->end(), 0) != coins->end())
    f.Note(coins_line, "A coin of 0 leaves the amount as it was: dp[i] would be made from dp[i] itself, not known "
                       "yet, so it never helps.");
  if (const auto twice = Twice(*coins))
    f.Note(coins_line, S(*twice) + " is given twice: the second " + S(*twice) + " only tries what the first did.");
  std::vector<bool> made(static_cast<std::size_t>(*amount) + 1, false);
  made[0] = true;
  for (int a = 1; a <= *amount; ++a)
    for (int c : *coins)
      if (c > 0 && c <= a && made[static_cast<std::size_t>(a - c)]) made[static_cast<std::size_t>(a)] = true;
  if (*amount == 0)
    f.Note(line, "Nothing to make: 0 takes no coins, and the answer is there before any coin is tried.");
  else if (!made.back())
    f.Note(line, "No mix of these coins makes " + S(*amount) + (kWay == Way::Table
                                                                    ? ", so coinChange() returns -1 and main prints "
                                                                      "\"No combination of coins can make the amount\"."
                                                                    : ", so both ways return -1."));
  const Coins problem{*coins, *amount};
  return f.Run(kWay == Way::Table ? FilmCoinChange(problem) : FilmCoinChangeVariants(problem));
}

std::string CoinText(const std::vector<int>& input) {
  const Coins c = MakeCoins(input);
  return "coins: " + Join(c.coins) + "\namount: " + S(c.amount);
}

// ---- 0/1 knapsack ----

template <Way kWay>
Outcome RunKnapsack(const std::string& text) {
  Form f(text, {{"weights", "each item's weight, as 1 3 4 5"},
                {"values", "each item's value, in the same order, as 1 4 5 7"},
                {"capacity", "how much the bag holds"}});
  const int most = kWay == Way::Table ? 7 : 5;
  const std::string why_most = kWay == Way::Table ? "a row for each item, and 7 fit down"
                                                  : "a memo row for each item, and 5 fit down with the calls below";
  const auto weights = f.Ints("weights", -99, 99, "a weight is drawn at most two characters wide", 0, most, why_most);
  // as many values as weights, which is checked below, so the limit on items is said once
  const auto values = f.Ints("values", -99, 99, "a value is drawn at most two characters wide", 0, 99, why_most);
  const auto capacity = f.Int("capacity", -99, 99, "the room is drawn at most two characters wide");
  if (!weights || !values || !capacity) return f.Refused();
  const int weights_line = f.Find("weights")->line, values_line = f.Find("values")->line;
  const int line = f.Find("capacity")->line;
  const int n = static_cast<int>(weights->size());
  if (values->size() != weights->size()) {
    f.Refuse(values_line, S(n) + (n == 1 ? " weight" : " weights") + " but " + S(values->size()) +
                              (values->size() == 1 ? " value" : " values") + ": item i is weights[i] and values[i].");
    return f.Refused();
  }
  for (int w : *weights)
    if (w < 0) {
      f.Refuse(weights_line, "A weight of " + S(w) + " would make room as it is taken: w - weight would point past "
                             "the room the table has.");
      return f.Refused();
    }
  if (*capacity < 0) {
    f.Refuse(line, "The bag's room starts at 0: the table has a column for each room from 0 to the capacity.");
    return f.Refused();
  }
  // the best value, the largest number in the table, as the one-row way finds it
  std::vector<long long> dp(static_cast<std::size_t>(*capacity) + 1, 0);
  for (int i = 0; i < n; ++i)
    for (int w = *capacity; w >= (*weights)[static_cast<std::size_t>(i)]; --w)
      dp[static_cast<std::size_t>(w)] =
          std::max(dp[static_cast<std::size_t>(w)],
                   dp[static_cast<std::size_t>(w - (*weights)[static_cast<std::size_t>(i)])] +
                       (*values)[static_cast<std::size_t>(i)]);
  const int wide = std::max(Width(dp.back()), Width(*capacity)), fit = 48 / (wide + 1);
  if (*capacity + 1 > fit) {
    f.Refuse(line, "Numbers here are up to " + S(wide) + " characters wide, and " + S(fit) + " columns that wide fit "
                   "across: room 0 to " + S(*capacity) + " is " + S(*capacity + 1) + ".");
    return f.Refused();
  }
  for (int i = 0; i < n; ++i) {
    const std::string item = "Item " + S(kWay == Way::Table ? i + 1 : i);
    const int w = (*weights)[static_cast<std::size_t>(i)], v = (*values)[static_cast<std::size_t>(i)];
    if (w == 0 && v > 0) {
      f.Note(weights_line, item + " weighs nothing, so it goes in even with no room: column 0 is not all 0 here.");
      break;
    }
  }
  for (int i = 0; i < n; ++i)
    if ((*values)[static_cast<std::size_t>(i)] < 0) {
      f.Note(values_line, "Item " + S(kWay == Way::Table ? i + 1 : i) + " is worth less than nothing: max() always "
                          "leaves it out.");
      break;
    }
  if (n == 0) f.Note(weights_line, "No items: the best value is 0 for any room.");
  const Knapsack problem{*weights, *values, *capacity};
  return f.Run(kWay == Way::Table ? FilmKnapsack(problem) : FilmKnapsackVariants(problem));
}

std::string KnapsackText(const std::vector<int>& input) {
  const Knapsack k = MakeKnapsack(input);
  return "weights: " + Join(k.weights) + "\nvalues: " + Join(k.values) + "\ncapacity: " + S(k.capacity);
}

// ---- subset sum ----

template <Way kWay>
Outcome RunSubset(const std::string& text) {
  Form f(text, {{"set", "the values, as 3 34 4 12 5 2"}, {"sum", "the sum to make from some of them"}});
  const int most = kWay == Way::Table ? 12 : 7;
  const auto set = f.Ints("set", -99, 99, "a value is drawn at most two characters wide", 0, most,
                          kWay == Way::Table ? "a row for each value, and 12 fit down"
                                             : "a memo row for each value, and 7 fit down with the calls below");
  const auto sum = f.Int("sum", -99, 99, "a sum is drawn at most two characters wide");
  if (!set || !sum) return f.Refused();
  const int set_line = f.Find("set")->line, line = f.Find("sum")->line;
  for (int v : *set)
    if (v < 0) {
      f.Refuse(set_line, "A value of " + S(v) + " would look at the sum " + S(-v) + " above the one being made, past "
                         "the table.");
      return f.Refused();
    }
  if (*sum < 0) {
    f.Refuse(line, "The table has a column for each sum from 0, so the sum starts at 0.");
    return f.Refused();
  }
  if (*sum > 15) {
    f.Refuse(line, "The table has a column for each sum from 0, and 16 fit across: 0 to 15.");
    return f.Refused();
  }
  if (*sum == 0) f.Note(line, "The empty subset makes 0, so the answer is yes before any value is looked at.");
  for (int v : *set)
    if (*sum > 0 && v > *sum) {
      f.Note(set_line, S(v) + " is more than the sum, " + S(*sum) + ": it can never be used.");
      break;
    }
  if (std::find(set->begin(), set->end(), 0) != set->end())
    f.Note(set_line, "0 is in the set: taking it or leaving it makes the same sums.");
  const Subset problem{*set, *sum};
  return f.Run(kWay == Way::Table ? FilmSubsetSum(problem) : FilmSubsetSumVariants(problem));
}

std::string SubsetText(const std::vector<int>& input) {
  const Subset s = MakeSubset(input);
  return "set: " + Join(s.set) + "\nsum: " + S(s.sum);
}

// ---- edit distance and LCS ----

enum class Pair { Edits, Lcs };

std::string Quoted(const std::string& s) {
  return s.empty() || s.find_first_of(" ,#") != std::string::npos ? "\"" + s + "\"" : s;
}

template <Pair kPair, Way kWay>
Outcome RunWords(const std::string& text) {
  const char* function = kPair == Pair::Edits ? "levenshtein" : "lcs";
  Form f(text, {{"a", "the first string; quote it to keep spaces, as \"a cat\""}, {"b", "the second string"}});
  const auto a = f.One("a", function);
  const auto b = f.One("b", function);
  if (!a || !b) return f.Refused();
  const int a_line = f.Find("a")->line, b_line = f.Find("b")->line;
  const int most_a = kWay == Way::Table ? 12 : 10, most_b = kWay == Way::Table ? 15 : 14;
  if (static_cast<int>(a->size()) > most_a)
    f.Refuse(a_line, "a has " + S(a->size()) + " letters; the table has a row for each, and " + S(most_a) +
                         " fit down.");
  if (static_cast<int>(b->size()) > most_b)
    f.Refuse(b_line, "b has " + S(b->size()) + " letters; the table has a column for each, and " + S(most_b) +
                         " fit across.");
  if (!f.Ok()) return f.Refused();
  if (a->empty() || b->empty())
    f.Note(a->empty() ? a_line : b_line,
           kPair == Pair::Edits ? "An empty string: the answer is the other's length, a letter inserted for each."
                                : "An empty string has nothing in common with anything: the LCS is 0.");
  else if (*a == *b)
    f.Note(b_line, kPair == Pair::Edits ? "The same string: 0 edits, straight down the diagonal."
                                        : "The same string: the LCS is all of it, straight down the diagonal.");
  const auto lower = [](std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
  };
  if (*a != *b && lower(*a) == lower(*b))
    f.Note(b_line, "They differ only in case, and C compares bytes: 'S' (83) and 's' (115) are different letters.");
  if ((*a + *b).find(' ') != std::string::npos) f.Note(a_line, "Spaces are letters here too, drawn as ␣.");
  const Words words{*a, *b};
  if (kPair == Pair::Edits)
    return f.Run(kWay == Way::Table ? FilmLevenshtein(words) : FilmLevenshteinVariants(words));
  return f.Run(kWay == Way::Table ? FilmLcs(words) : FilmLcsVariants(words));
}

std::string WordsText(const Words& w) { return "a: " + Quoted(w.a) + "\nb: " + Quoted(w.b); }
std::string EditsText(const std::vector<int>& input) { return WordsText(MakeWords(input)); }
std::string LcsText(const std::vector<int>& input) { return WordsText(MakeLetters(input)); }

// ---- longest increasing subsequence ----

constexpr int kLisRoom = 46;  // 50 across, less the row names

template <Way kWay>
Outcome RunLis(const std::string& text) {
  Form f(text, {{"values", "the numbers, as 10 9 2 5 3 7 101 18"}});
  const auto values = f.Ints("values", -999, 999, "a value is drawn at most four characters wide", 0, 15,
                             "15 columns two characters wide is what fits across");
  if (!values) return f.Refused();
  const int line = f.Find("values")->line, n = static_cast<int>(values->size());
  if (n == 0 && kWay == Way::Table) {
    f.Refuse(line, "int dp[n] with n = 0 is not allowed in C, and maxLen starts at 1, so it would say 1 for "
                   "nothing.");
    return f.Refused();
  }
  int wide = Width(n), widest = 0;
  for (int v : *values)
    if (Width(v) > wide) wide = Width(v), widest = v;
  if (n * (wide + 1) > kLisRoom) {
    f.Refuse(line, (widest ? S(widest) + " is " : "These are ") + S(wide) + " characters wide, and " +
                       S(kLisRoom / (wide + 1)) + " columns that wide fit across; these are " + S(n) + ".");
    return f.Refused();
  }
  if (n == 0) f.Note(line, "No values: both ways return 0.");
  if (Twice(*values))
    f.Note(line, "Equal values don't make a run longer: arr[j] < arr[i] is strict, so a repeat starts no longer "
                 "run.");
  return f.Run(kWay == Way::Table ? FilmLis(*values) : FilmLisVariants(*values));
}

std::string LisText(const std::vector<int>& input) { return "values: " + Join(MakeSequence(input)); }

// ---- matrix chain ----

template <Way kWay>
Outcome RunChain(const std::string& text) {
  Form f(text, {{"sizes", "matrix i is sizes[i-1] × sizes[i], as 40 20 30 10 30 for four"}});
  const auto sizes = f.Ints("sizes", -99, 99, "a size is drawn at most two characters wide", 0, 7,
                            "7 sizes make 6 matrices, and that is what fits across");
  if (!sizes) return f.Refused();
  const int line = f.Find("sizes")->line;
  if (sizes->size() < 2) {
    f.Refuse(line, "Matrix i is sizes[i-1] × sizes[i], so even one matrix needs 2 sizes. With fewer, the answer, "
                   "dp[1][n-1], is outside the table.");
    return f.Refused();
  }
  for (int s : *sizes)
    if (s < 1) {
      f.Refuse(line, "A size of " + S(s) + ": a matrix has at least one row and one column.");
      return f.Refused();
    }
  if (sizes->size() == 2) f.Note(line, "One matrix: there is nothing to multiply, so the answer is 0.");
  return f.Run(kWay == Way::Table ? FilmMatrixChain(*sizes) : FilmMatrixChainVariants(*sizes));
}

std::string ChainText(const std::vector<int>& input) { return "sizes: " + Join(MakeDims(input)); }

// ---- examples ----

std::vector<Example> FibonacciExamples() {
  return {{"Fibonacci.c's own n", "n: 20"},
          {"the first two are given", "n: 1"},
          {"n = 0", "n: 0"},
          {"F(21) is too wide (refused)", "n: 21"},
          {"a negative n (refused)", "n: -3"},
          {"past a long long (refused)", "n: 93"}};
}

std::vector<Example> FibonacciVariantsExamples() {
  return {{"a small tree", "n: 5"},
          {"the most that fits", "n: 6"},
          {"a base case", "n: 1"},
          {"FibonacciVariants.c's own n = 50 (refused)", "n: 50"},
          {"a negative n (refused)", "n: -1"},
          {"past memo[] (refused)", "n: 92"}};
}

std::vector<Example> CoinExamples(Way way) {
  if (way == Way::Table)
    return {{"CoinChange.c's own coins", "coins: 1 3 4\namount: 6"},
            {"no way to make it", "coins: 5 10\namount: 3"},
            {"nothing to make", "coins: 1 2\namount: 0"},
            {"a coin of 0", "coins: 0 1 3\namount: 5"},
            {"a coin twice", "coins: 2 2 5\namount: 9"},
            {"a negative coin (refused)", "coins: -2 3\namount: 5"},
            {"amount 16 (refused)", "coins: 1\namount: 16"}};
  return {{"CoinChangeVariants.c's own coins, for 11", "coins: 1 5 6 9\namount: 11"},
          {"the same, for 13", "coins: 1 5 6 9\namount: 13"},
          {"{5, 10} can't make 3", "coins: 5 10\namount: 3"},
          {"nothing to make", "coins: 1 5 6 9\namount: 0"},
          {"a coin of 0 (refused)", "coins: 0 1\namount: 3"},
          {"amount 15 (refused)", "coins: 1\namount: 15"}};
}

std::vector<Example> KnapsackExamples(Way way) {
  std::vector<Example> all = {
      {way == Way::Table ? "Knapsack01.c's own items" : "Knapsack01Variants.c's own items",
       "weights: 1 3 4 5\nvalues: 1 4 5 7\ncapacity: 7"},
      {"an item that weighs nothing", "weights: 0 2\nvalues: 5 3\ncapacity: 2"},
      {"too heavy to take", "weights: 9 2\nvalues: 20 3\ncapacity: 5"},
      {"worth less than nothing", "weights: 1 2\nvalues: -5 3\ncapacity: 2"},
      {"a bag of 0", "weights: 1 2\nvalues: 3 4\ncapacity: 0"},
      {"no items", "weights:\nvalues:\ncapacity: 3"},
      {"3 weights, 2 values (refused)", "weights: 1 2 3\nvalues: 4 5\ncapacity: 5"},
      {"a negative weight (refused)", "weights: -1 2\nvalues: 4 5\ncapacity: 5"}};
  if (way == Way::Table)
    all.push_back({"8 items (refused)", "weights: 1 1 1 1 1 1 1 1\nvalues: 1 2 3 4 5 6 7 8\ncapacity: 4"});
  else
    all.push_back({"6 items (refused)", "weights: 1 1 1 1 1 1\nvalues: 1 2 3 4 5 6\ncapacity: 4"});
  return all;
}

std::vector<Example> SubsetExamples(Way way) {
  std::vector<Example> all;
  if (way == Way::Table)
    all = {{"SubsetSum.c's own set", "set: 3 34 4 12 5 2\nsum: 9"}, {"no subset makes it", "set: 2 4 6\nsum: 5"}};
  else
    all = {{"SubsetSumVariants.c's own set, for 9", "set: 3 34 4 12 5 2\nsum: 9"},
           {"the same, for 13", "set: 3 34 4 12 5 2\nsum: 13"},
           {"the same, for 30 (refused)", "set: 3 34 4 12 5 2\nsum: 30"}};
  const std::vector<Example> more = {{"a sum of 0", "set: 3 5\nsum: 0"},
                                     {"0 in the set", "set: 0 3 4\nsum: 7"},
                                     {"no values", "set:\nsum: 4"},
                                     {"a negative value (refused)", "set: -3 5\nsum: 2"},
                                     {"a sum of 16 (refused)", "set: 8 8\nsum: 16"}};
  all.insert(all.end(), more.begin(), more.end());
  return all;
}

std::vector<Example> EditsExamples(Way way) {
  std::vector<Example> all;
  if (way == Way::Table)
    all = {{"Levenshtein.c's own words", "a: sunday\nb: saturday"}};
  else
    all = {{"LevenshteinVariants.c's own words", "a: kitten\nb: sitting"}};
  const std::vector<Example> more = {{"an empty word", "a: \"\"\nb: abc"},
                                     {"a letter in other case", "a: Sunday\nb: sunday"},
                                     {"the same word", "a: book\nb: book"},
                                     {"with spaces", "a: \"a cat\"\nb: \"a hat\""},
                                     {"spaces without quotes (refused)", "a: a cat\nb: hat"},
                                     {"a letter like é (refused)", "a: café\nb: cafe"},
                                     {"too long to draw (refused)", "a: abcdefghijklmnop\nb: a"}};
  all.insert(all.end(), more.begin(), more.end());
  return all;
}

std::vector<Example> LcsExamples(Way way) {
  return {{way == Way::Table ? "LongestCommonSubsequence.c's own strings"
                             : "LongestCommonSubsequenceVariants.c's own strings",
           "a: AGGTAB\nb: GXTXAYB"},
          {"nothing in common", "a: ABC\nb: XYZ"},
          {"one inside the other", "a: ACE\nb: ABCDE"},
          {"an empty string", "a: ABC\nb: \"\""},
          {"the same string", "a: ABAB\nb: ABAB"},
          {"a letter like é (refused)", "a: été\nb: et"},
          {"too long to draw (refused)", "a: ABCDABCDABCDABCD\nb: AB"}};
}

std::vector<Example> LisExamples(Way way) {
  std::vector<Example> all = {{way == Way::Table ? "LongestIncreasingSubsequence.c's own values"
                                                 : "LongestIncreasingSubsequenceVariants.c's own values",
                               "values: 10 9 2 5 3 7 101 18"},
                              {"already increasing", "values: 1 2 3 4 5"},
                              {"decreasing: runs of 1", "values: 5 4 3 2 1"},
                              {"equal values", "values: 3 3 3 3"},
                              {"one value", "values: 7"},
                              {"16 values (refused)", "values: 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16"}};
  all.push_back(way == Way::Table ? Example{"no values (refused)", "values:"} : Example{"no values", "values:"});
  return all;
}

std::vector<Example> ChainExamples(Way way) {
  return {{way == Way::Table ? "MatrixChainMultiplication.c's own sizes"
                             : "MatrixChainMultiplicationVariants.c's own sizes",
           "sizes: 40 20 30 10 30"},
          {"the order matters a lot", "sizes: 10 30 5 60"},
          {"one matrix", "sizes: 4 5"},
          {"all square", "sizes: 5 5 5 5"},
          {"one size (refused)", "sizes: 5"},
          {"a size of 0 (refused)", "sizes: 4 0 3"},
          {"8 sizes (refused)", "sizes: 2 3 4 5 6 7 8 9"}};
}

}  // namespace

void AddDynamicProgramming(Customs& all) {
  const std::string d = "Algorithms/DP/";
  all[d + "Fibonacci"] = {"n: 0 to 20", FibonacciText, RunFibonacci<Way::Table>, FibonacciExamples()};
  all[d + "FibonacciVariants"] = {"n: 0 to 6", FibonacciVariantsText, RunFibonacci<Way::Variants>,
                                  FibonacciVariantsExamples()};
  all[d + "CoinChange"] = {"coins: up to 12, 0 to 99 · amount: 0 to 15", CoinText, RunCoins<Way::Table>,
                           CoinExamples(Way::Table)};
  all[d + "CoinChangeVariants"] = {"coins: up to 12, 1 to 99 · amount: 0 to 14", CoinText, RunCoins<Way::Variants>,
                                   CoinExamples(Way::Variants)};
  all[d + "Knapsack01"] = {"weights, values: up to 7 items · capacity: up to 15", KnapsackText,
                           RunKnapsack<Way::Table>, KnapsackExamples(Way::Table)};
  all[d + "Knapsack01Variants"] = {"weights, values: up to 5 items · capacity: up to 15", KnapsackText,
                                   RunKnapsack<Way::Variants>, KnapsackExamples(Way::Variants)};
  all[d + "SubsetSum"] = {"set: up to 12 values, 0 to 99 · sum: 0 to 15", SubsetText, RunSubset<Way::Table>,
                          SubsetExamples(Way::Table)};
  all[d + "SubsetSumVariants"] = {"set: up to 7 values, 0 to 99 · sum: 0 to 15", SubsetText,
                                  RunSubset<Way::Variants>, SubsetExamples(Way::Variants)};
  all[d + "Levenshtein"] = {"a: up to 12 letters · b: up to 15; quote to keep spaces", EditsText,
                            RunWords<Pair::Edits, Way::Table>, EditsExamples(Way::Table)};
  all[d + "LevenshteinVariants"] = {"a: up to 10 letters · b: up to 14; quote to keep spaces", EditsText,
                                    RunWords<Pair::Edits, Way::Variants>, EditsExamples(Way::Variants)};
  all[d + "LongestCommonSubsequence"] = {"a: up to 12 letters · b: up to 15; quote to keep spaces", LcsText,
                                         RunWords<Pair::Lcs, Way::Table>, LcsExamples(Way::Table)};
  all[d + "LongestCommonSubsequenceVariants"] = {"a: up to 10 letters · b: up to 14; quote to keep spaces", LcsText,
                                                 RunWords<Pair::Lcs, Way::Variants>, LcsExamples(Way::Variants)};
  all[d + "LongestIncreasingSubsequence"] = {"values: 1 to 15 numbers, -999 to 999", LisText, RunLis<Way::Table>,
                                             LisExamples(Way::Table)};
  all[d + "LongestIncreasingSubsequenceVariants"] = {"values: up to 15 numbers, -999 to 999", LisText,
                                                     RunLis<Way::Variants>, LisExamples(Way::Variants)};
  all[d + "MatrixChainMultiplication"] = {"sizes: 2 to 7, each 1 to 99", ChainText, RunChain<Way::Table>,
                                          ChainExamples(Way::Table)};
  all[d + "MatrixChainMultiplicationVariants"] = {"sizes: 2 to 7, each 1 to 99", ChainText, RunChain<Way::Variants>,
                                                  ChainExamples(Way::Variants)};
}

}  // namespace algoviz
