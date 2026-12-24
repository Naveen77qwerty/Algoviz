// Your own problems for the six greedy programs that are not graphs.
#include <algorithm>
#include <functional>
#include <set>
#include <string>

#include "custom/form.hpp"
#include "custom/registry.hpp"
#include "recorders/greedy/greedy.hpp"

namespace algoviz {
namespace {

std::string S(int v) { return std::to_string(v); }
std::string S(std::size_t v) { return std::to_string(v); }
int Width(int v) { return static_cast<int>(S(v).size()); }

// The line each row of a table field is on, in order, as Form::Rows splits them.
std::vector<int> RowLines(const Form::Field& field) {
  std::vector<int> lines;
  for (const auto& t : field.tokens)
    if (lines.empty() || lines.back() != t.line) lines.push_back(t.line);
  return lines;
}

// A field with nothing after its key, or no field: the reader says which C line that breaks.
bool Empty(const Form& f, const char* key) {
  const Form::Field* field = f.Find(key);
  return field && field->tokens.empty();
}

// ---- activity selection ----

constexpr int kMostActivities = 13;  // a bar a line, between the ruler and "free from"
constexpr int kLatest = 37;          // the ruler runs from 0 to here, with room for its last number

std::string Pair(const Activity& a) { return "(" + S(a.start) + ", " + S(a.finish) + ")"; }

// What activitySelection() takes, ties in finish kept in the order given, or turned round.
std::vector<Activity> Selected(std::vector<Activity> acts, bool turned) {
  if (turned) std::reverse(acts.begin(), acts.end());
  std::stable_sort(acts.begin(), acts.end(), [](const Activity& a, const Activity& b) { return a.finish < b.finish; });
  std::vector<Activity> out;
  for (const auto& a : acts)
    if (out.empty() || a.start >= out.back().finish) out.push_back(a);
  return out;
}

Outcome RunActivities(const std::string& text) {
  Form f(text, {{"activities", "one activity a line: its start, then its finish, as 1 4"}});
  if (Empty(f, "activities")) {
    f.Refuse(f.Find("activities")->line, "activitySelection() prints activities[0] before it looks at n, so with "
                                         "none it reads past the array. Give at least one.");
    return f.Refused();
  }
  const auto rows = f.Rows("activities", 0, kLatest, "the time line starts at 0, and 37 is what fits across",
                           kMostActivities, 2, "a bar a line, and 13 fit down");
  if (!rows) return f.Refused();
  const std::vector<int> lines = RowLines(*f.Find("activities"));
  std::vector<Activity> acts;
  for (std::size_t r = 0; r < rows->size(); ++r) {
    const auto& row = (*rows)[r];
    if (row.size() != 2) {
      f.Refuse(lines[r], "Each line is one activity: its start, then its finish.");
      return f.Refused();
    }
    acts.push_back({row[0], row[1]});
    if (row[0] > row[1]) f.Refuse(lines[r], Pair(acts.back()) + " finishes before it starts: the start comes first.");
  }
  if (!f.Ok()) return f.Refused();
  for (std::size_t r = 0; r < acts.size(); ++r)
    if (acts[r].start == acts[r].finish) {
      f.Note(lines[r], Pair(acts[r]) + " takes no time: it is drawn as │ where it starts and ends.");
      break;
    }
  const auto kept = Selected(acts, false), turned = Selected(acts, true);
  for (std::size_t k = 0; k < std::min(kept.size(), turned.size()); ++k)
    if (kept[k].start != turned[k].start) {
      f.Note(0, Pair(kept[k]) + " and " + Pair(turned[k]) + " both finish at " + S(kept[k].finish) + ": qsort keeps "
                "no order for ties, so the C may take either. As many are taken both ways.");
      break;
    }
  return f.Run(FilmActivitySelection(acts));
}

std::string ActivityText(const std::vector<int>& input) {
  std::string text = "activities:";
  for (const auto& a : MakeActivities(input)) text += "\n" + S(a.start) + " " + S(a.finish);
  return text;
}

std::vector<Example> ActivityExamples() {
  return {{"ActivitySelection.c's own activities", "activities:\n1 2\n3 4\n0 6\n5 7\n8 9\n5 9"},
          {"starting first is not the trick", "activities:\n0 10\n1 2\n3 4\n5 6"},
          {"back to back: a start may equal a finish", "activities:\n0 3\n3 6\n6 9"},
          {"all overlapping: only one", "activities:\n0 5\n1 6\n2 7\n3 8"},
          {"finishing together: qsort picks", "activities:\n0 1\n2 4\n3 4\n4 6"},
          {"one that takes no time", "activities:\n0 2\n2 2\n2 5"},
          {"a single activity", "activities:\n4 7"},
          {"finishes before it starts (refused)", "activities:\n5 3\n1 4"},
          {"no activities (refused)", "activities:"},
          {"time 38 (refused)", "activities:\n0 38"},
          {"three numbers on a line (refused)", "activities:\n1 2 3"}};
}

// ---- coin change ----

constexpr int kCoinRoom = 45;  // 50 across, less the row names "coins", "left" and "used"

Outcome RunCoins(const std::string& text) {
  Form f(text, {{"coins", "the coins you may use, as 1 2 5 10"}, {"amount", "the amount to make"}});
  const auto coins = f.Ints("coins", -999, 999, "a coin is drawn at most three characters wide", 0, 22,
                            "22 one-digit coins is what fits across");
  const auto amount = f.Int("amount", -999, 999, "the amount is drawn at most three characters wide");
  if (!coins || !amount) return f.Refused();
  const int coins_line = f.Find("coins")->line, line = f.Find("amount")->line;
  for (int c : *coins)
    if (c <= 0) {
      f.Refuse(coins_line, c == 0 ? "A coin of 0 never brings the amount down: while (coins[i] <= amount) would "
                                    "take it for ever."
                                  : "A coin of " + S(c) + " makes the amount grow: while (coins[i] <= amount) would "
                                                          "never stop.");
      return f.Refused();
    }
  if (*amount < 0) {
    f.Refuse(line, "An amount below 0 can't be paid. The C would skip its loop and print \"Total coins: 0\" as if it "
                   "were done.");
    return f.Refused();
  }
  std::vector<int> sorted = *coins, used;
  std::sort(sorted.begin(), sorted.end(), std::greater<>());
  int left = *amount;
  for (std::size_t i = 0; i < sorted.size() && left > 0; ++i)
    while (sorted[i] <= left) left -= sorted[i], used.push_back(sorted[i]);
  int wide = Width(*amount);
  for (int c : *coins) wide = std::max(wide, Width(c));
  const int fit = kCoinRoom / (wide + 1);
  if (static_cast<int>(std::max(coins->size(), used.size())) > fit) {
    const std::string why = "; with numbers " + S(wide) + " wide, " + S(fit) + " fit across in a row.";
    if (used.size() > coins->size()) f.Refuse(line, "Greedy takes " + S(used.size()) + " coins here" + why);
    else f.Refuse(coins_line, "You give " + S(coins->size()) + " coins" + why);
    return f.Refused();
  }
  for (std::size_t k = 1; k < sorted.size(); ++k)
    if (sorted[k] == sorted[k - 1]) {
      f.Note(coins_line, S(sorted[k]) + " is given twice: the first " + S(sorted[k]) + " takes all it can, so the "
                         "second is never used.");
      break;
    }
  // the fewest coins any way at all, and one way to make it with them
  constexpr int kNone = 1 << 29;
  std::vector<int> best(static_cast<std::size_t>(*amount) + 1, kNone), last(best.size(), 0);
  best[0] = 0;
  for (std::size_t a = 1; a < best.size(); ++a)
    for (int c : *coins)
      if (static_cast<std::size_t>(c) <= a && best[a - static_cast<std::size_t>(c)] + 1 < best[a]) {
        best[a] = best[a - static_cast<std::size_t>(c)] + 1;
        last[a] = c;
      }
  std::vector<int> way;
  if (best.back() < kNone)
    for (std::size_t a = best.size() - 1; a > 0; a -= static_cast<std::size_t>(last[a])) way.push_back(last[a]);
  std::sort(way.begin(), way.end(), std::greater<>());
  if (*amount == 0)
    f.Note(line, "Nothing to pay: the loop stops at once, and the C prints \"Total coins: 0\".");
  else if (left > 0 && !way.empty())
    f.Note(line, "Greedy is left with " + S(left) + " and prints \"No solution\", yet " + Join(way) + " makes " +
                     S(*amount) + ": biggest first missed a way that is there.");
  else if (left > 0)
    f.Note(line, coins->empty() ? "With no coins, nothing but 0 can be made: \"No solution\" is right."
                                : "No mix of these coins makes " + S(*amount) + ", so \"No solution\" is right "
                                                                                 "this time.");
  else if (way.size() < used.size())
    f.Note(line, "Greedy takes " + S(used.size()) + " coins, " + Join(used) + ", but " + Join(way) + " is only " +
                     S(way.size()) + ": biggest first missed it. It is best only for some coin sets, like "
                                     "1 2 5 10.");
  return f.Run(FilmGreedyCoinChange({*coins, *amount}));
}

std::string CoinText(const std::vector<int>& input) {
  const Coins c = MakeGreedyCoins(input);
  return "coins: " + Join(c.coins) + "\namount: " + S(c.amount);
}

std::vector<Example> CoinExamples() {
  return {{"CoinChange.c's own coins", "coins: 1 2 5 10 20 50 100\namount: 93"},
          {"greedy is not the fewest: a wrong answer", "coins: 1 3 4\namount: 6"},
          {"greedy gets stuck, yet 3 3 3 works: a wrong answer", "coins: 5 3\namount: 9"},
          {"no way at all", "coins: 4 6\namount: 7"},
          {"a coin given twice", "coins: 5 5 1\namount: 12"},
          {"nothing to pay", "coins: 1 2 5\namount: 0"},
          {"a coin of 0 (refused)", "coins: 0 1 2\namount: 5"},
          {"a negative amount (refused)", "coins: 1 2 5\namount: -4"},
          {"too many coins to draw (refused)", "coins: 1\namount: 30"}};
}

// ---- fractional knapsack ----

constexpr int kMostItems = 7;  // a column each, up to five characters wide ("-99.0", "41/99"), after "per unit"

std::string Letter(int k) { return std::string(1, static_cast<char>('A' + k)); }

Outcome RunKnapsack(const std::string& text) {
  Form f(text, {{"items", "one item a line: its weight, then its value, as 10 60"},
                {"capacity", "how much the bag holds"}});
  const auto capacity = f.Int("capacity", 0, 999, "a bag holds from nothing up to 999, three characters wide");
  std::vector<Item> items;
  std::vector<int> lines;
  if (!Empty(f, "items")) {  // with no items the loop has nothing to take, which is fine
    const auto rows = f.Rows("items", -99, 999, "a number here is drawn at most three characters wide", kMostItems, 2,
                             "an item's column is up to five characters wide, and 7 fit across");
    if (!rows || !capacity) return f.Refused();
    lines = RowLines(*f.Find("items"));
    for (std::size_t r = 0; r < rows->size(); ++r) {
      const auto& row = (*rows)[r];
      if (row.size() != 2) {
        f.Refuse(lines[r], "Each line is one item: its weight, then its value.");
        return f.Refused();
      }
      const int w = row[0];
      if (w == 0)
        f.Refuse(lines[r], "A weight of 0 makes value / weight divide by 0: the ratio is inf, or NaN for 0 / 0, and "
                           "NaN breaks qsort's order.");
      else if (w < 0)
        f.Refuse(lines[r], "A weight of " + S(w) + " would make room in the bag as it is taken: weights start at 1.");
      else if (w > 99)
        f.Refuse(lines[r], "A weight of " + S(w) + ": up to 99 keeps \"taken\", like 41/99, five characters wide.");
      items.push_back({row[0], row[1]});
    }
  }
  if (!f.Ok() || !capacity) return f.Refused();
  const int n = static_cast<int>(items.size());
  const int capacity_line = f.Find("capacity")->line;
  const int items_line = f.Find("items") ? f.Find("items")->line : capacity_line;
  if (n == 0) f.Note(items_line, "No items: the loop has nothing to take, so the bag stays empty, worth 0.");
  for (int a = 0; a < n; ++a)
    for (int b = a + 1; b < n; ++b) {
      const Item &x = items[static_cast<std::size_t>(a)], &y = items[static_cast<std::size_t>(b)];
      if (x.value * y.weight != y.value * x.weight) continue;
      f.Note(items_line, Letter(a) + " and " + Letter(b) + " are worth the same per unit: qsort may take either first, "
                         "and the bag is worth the same.");
      a = b = n;
    }
  // what the loop takes, best per unit first, as the film sorts them
  std::vector<int> order(items.size());
  for (int k = 0; k < n; ++k) order[static_cast<std::size_t>(k)] = k;
  const auto ratio = [&](int k) {
    const Item& it = items[static_cast<std::size_t>(k)];
    return static_cast<double>(it.value) / it.weight;
  };
  std::stable_sort(order.begin(), order.end(), [&](int a, int b) { return ratio(a) > ratio(b); });
  int remaining = *capacity;
  for (std::size_t k = 0; k < order.size() && remaining > 0; ++k) {
    const Item& it = items[static_cast<std::size_t>(order[k])];
    if (it.value < 0) {
      f.Note(lines[static_cast<std::size_t>(order[k])],
             Letter(order[k]) + " is worth less than nothing, yet fractionalKnapsack() takes it while there is room: "
                              "it never checks a value.");
      break;
    }
    remaining -= std::min(remaining, it.weight);
  }
  return f.Run(FilmFractionalKnapsack({items, *capacity}));
}

std::string KnapsackText(const std::vector<int>& input) {
  const Bag bag = MakeBag(input);
  std::string text = "items:";
  for (const auto& it : bag.items) text += "\n" + S(it.weight) + " " + S(it.value);
  return text + "\ncapacity: " + S(bag.capacity);
}

std::vector<Example> KnapsackExamples() {
  return {{"FractionalKnapsack.c's own items", "items:\n10 60\n20 100\n30 120\ncapacity: 50"},
          {"an item worth less than nothing", "items:\n4 20\n3 -6\n5 10\ncapacity: 11"},
          {"worth the same per unit", "items:\n2 6\n4 12\n3 5\ncapacity: 5"},
          {"everything fits", "items:\n3 9\n2 4\ncapacity: 10"},
          {"a bag that holds nothing", "items:\n3 9\n2 4\ncapacity: 0"},
          {"no items", "items:\ncapacity: 5"},
          {"a weight of 0 (refused)", "items:\n0 10\n2 4\ncapacity: 5"},
          {"8 items (refused)", "items:\n1 1\n1 2\n1 3\n1 4\n1 5\n1 6\n1 7\n1 8\ncapacity: 5"},
          {"a weight with no value (refused)", "items:\n3\ncapacity: 5"}};
}

// ---- Kadane ----

constexpr int kMostValues = 15;   // columns two characters wide, after "best"
constexpr int kKadaneRoom = 46;   // 50 across, less the row names

Outcome RunKadane(const std::string& text) {
  Form f(text, {{"values", "the numbers, as -2 1 -3 4"}});
  const auto values = f.Ints("values", -999, 999, "a number is drawn at most four characters wide", 0, kMostValues,
                             "15 columns two characters wide is what fits across");
  if (!values) return f.Refused();
  const int line = f.Find("values")->line;
  const std::vector<int>& a = *values;
  if (a.empty()) {
    f.Refuse(line, "kadane() starts from arr[0] before it looks at n, so with no numbers it reads past the array.");
    return f.Refused();
  }
  // the widest number drawn, in its row: a value, or cur or best as they grow
  int widest = a[0], cur = a[0], best = a[0];
  std::string row = "a";
  const auto see = [&](int v, const char* name) {
    if (Width(v) > Width(widest)) widest = v, row = name;
  };
  for (std::size_t i = 1; i < a.size(); ++i) {
    cur = cur + a[i] > a[i] ? cur + a[i] : a[i];
    best = std::max(best, cur);
    see(a[i], "a");
    see(cur, "cur");
    see(best, "best");
  }
  const int n = static_cast<int>(a.size()), wide = std::max(Width(widest), Width(n - 1));
  if (n * (wide + 1) > kKadaneRoom) {
    f.Refuse(line, S(widest) + ", in row " + row + ", is " + S(wide) + " characters wide, and " +
                       S(kKadaneRoom / (wide + 1)) + " columns that wide fit across; these are " + S(n) + ".");
    return f.Refused();
  }
  if (std::all_of(a.begin(), a.end(), [](int v) { return v < 0; }))
    f.Note(line, "Every number is below 0, so the best is the largest alone, " + S(best) + ". A version that starts "
                 "best at 0 would say 0, the sum of nothing.");
  return f.Run(FilmKadane(a));
}

std::string KadaneText(const std::vector<int>& input) { return "values: " + Join(MakeGains(input)); }

std::vector<Example> KadaneExamples() {
  return {{"Kadane.c's own numbers", "values: -2 1 -3 4 -1 2 1 -5 4"},
          {"all below 0: the least bad one", "values: -3 -1 -4 -2"},
          {"all above 0: the whole array", "values: 2 3 1 4"},
          {"a dip worth crossing", "values: 5 -2 5"},
          {"a dip not worth crossing", "values: 3 -9 4"},
          {"one number", "values: 7"},
          {"no numbers (refused)", "values:"},
          {"sums too wide to draw (refused)", "values: 999 999 999 999 999 999 999 999 999 999"}};
}

// ---- Gale-Shapley ----

constexpr int kN = 4;  // #define N 4 in GaleShapley.c

// Asks made again: a man set free starts his list from the top, as the C has him.
int AsksAgain(const Preferences& prefer) {
  std::vector<int> partner(kN, -1);
  std::vector<bool> engaged(kN, false);
  std::set<std::pair<int, int>> asked;
  const auto rank = [&](int w, int m) {
    return static_cast<int>(std::find(prefer[static_cast<std::size_t>(kN + w)].begin(),
                                      prefer[static_cast<std::size_t>(kN + w)].end(), m) -
                            prefer[static_cast<std::size_t>(kN + w)].begin());
  };
  int again = 0;
  for (int free_count = kN; free_count > 0;) {
    int m = 0;
    while (engaged[static_cast<std::size_t>(m)]) ++m;
    for (int i = 0; i < kN && !engaged[static_cast<std::size_t>(m)]; ++i) {
      const int w = prefer[static_cast<std::size_t>(m)][static_cast<std::size_t>(i)];
      again += !asked.insert({m, w}).second;
      int& other = partner[static_cast<std::size_t>(w)];
      if (other < 0) {
        other = m;
        engaged[static_cast<std::size_t>(m)] = true;
        --free_count;
      } else if (rank(w, m) < rank(w, other)) {
        engaged[static_cast<std::size_t>(other)] = false;
        other = m;
        engaged[static_cast<std::size_t>(m)] = true;
      }
    }
  }
  return again;
}

Outcome RunGaleShapley(const std::string& text) {
  Form f(text, {{"men", "4 lines, a man's list of women 0 to 3, the one he likes best first"},
                {"women", "4 lines, a woman's list of men 0 to 3, the one she likes best first"}});
  const std::string why = "#define N 4 makes four of each, numbered 0 to 3";
  const auto men = f.Rows("men", 0, kN - 1, why, kN, kN, "GaleShapley.c is fixed at #define N 4");
  const auto women = f.Rows("women", 0, kN - 1, why, kN, kN, "GaleShapley.c is fixed at #define N 4");
  if (!men || !women) return f.Refused();
  Preferences prefer{};
  for (int side = 0; side < 2; ++side) {
    const auto& rows = side ? *women : *men;
    const char* key = side ? "women" : "men";
    const std::string who = side ? "w" : "m", whom = side ? "m" : "w";
    const std::vector<int> lines = RowLines(*f.Find(key));
    if (rows.size() != static_cast<std::size_t>(kN) || rows[0].size() != static_cast<std::size_t>(kN)) {
      f.Refuse(f.Find(key)->line, "GaleShapley.c is fixed at #define N 4: four lines, each naming all four of the "
                                  "other side once.");
      continue;
    }
    for (int r = 0; r < kN; ++r) {
      const auto& list = rows[static_cast<std::size_t>(r)];
      std::copy(list.begin(), list.end(), prefer[static_cast<std::size_t>(side * kN + r)].begin());
      std::vector<int> seen(kN, 0);
      for (int v : list) ++seen[static_cast<std::size_t>(v)];
      const auto missing = std::find(seen.begin(), seen.end(), 0);
      if (missing == seen.end()) continue;  // four names, none left out, so none twice
      const auto twice = std::find_if(seen.begin(), seen.end(), [](int c) { return c > 1; });
      const std::string left_out = whom + S(static_cast<int>(missing - seen.begin()));
      f.Refuse(lines[static_cast<std::size_t>(r)],
               who + S(r) + "'s list names " + whom + S(static_cast<int>(twice - seen.begin())) +
                   " more than once and leaves out " + left_out + ". " +
                   (side ? "wPrefersM1OverM() could not rank " + left_out + "."
                         : "Turned down by all he names, he stays free, and while (freeCount > 0) picks him "
                           "for ever."));
    }
  }
  if (!f.Ok()) return f.Refused();
  const int again = AsksAgain(prefer);
  if (again > 0)
    f.Note(f.Find("men")->line, "A man set free starts his list again from the top, and asks women who turned him "
                                "down before: the C keeps no next-to-ask, so " + S(again) +
                                    (again == 1 ? " ask is" : " asks are") + " spent again. The pairs come out the "
                                                                              "same.");
  return f.Run(FilmGaleShapley(prefer));
}

std::string GaleShapleyText(const std::vector<int>& input) {
  const Preferences prefer = MakePreferences(input);
  std::string text;
  for (int r = 0; r < 2 * kN; ++r) {
    if (r == 0) text += "men:";
    if (r == kN) text += "\nwomen:";
    std::vector<int> row(prefer[static_cast<std::size_t>(r)].begin(), prefer[static_cast<std::size_t>(r)].end());
    text += "\n" + Join(row);
  }
  return text;
}

std::vector<Example> GaleShapleyExamples() {
  return {{"GaleShapley.c's own lists",
           "men:\n0 1 2 3\n0 2 3 1\n1 0 3 2\n0 3 1 2\nwomen:\n0 1 2 3\n0 2 3 1\n1 0 3 2\n0 3 1 2"},
          {"every first choice is free", "men:\n0 1 2 3\n1 0 2 3\n2 0 1 3\n3 0 1 2\nwomen:\n0 1 2 3\n0 1 2 3\n"
                                         "0 1 2 3\n0 1 2 3"},
          {"everyone wants w0: asked again", "men:\n0 1 2 3\n0 1 2 3\n0 1 2 3\n0 1 2 3\nwomen:\n3 2 1 0\n3 2 1 0\n"
                                             "3 2 1 0\n3 2 1 0"},
          {"a woman named twice (refused)", "men:\n0 0 1 2\n0 1 2 3\n0 1 2 3\n0 1 2 3\nwomen:\n0 1 2 3\n0 1 2 3\n"
                                            "0 1 2 3\n0 1 2 3"},
          {"a fifth woman (refused)", "men:\n0 1 2 4\n0 1 2 3\n0 1 2 3\n0 1 2 3\nwomen:\n0 1 2 3\n0 1 2 3\n"
                                      "0 1 2 3\n0 1 2 3"},
          {"three men (refused)", "men:\n0 1 2 3\n0 1 2 3\n0 1 2 3\nwomen:\n0 1 2 3\n0 1 2 3\n0 1 2 3\n0 1 2 3"}};
}

// ---- Huffman ----

constexpr int kMostLetters = 7;  // leaves along the bottom of the tree, labels apart

Outcome RunHuffman(const std::string& text) {
  Form f(text, {{"letters", "the letters, as a b c"}, {"counts", "how often each letter appears, as 5 9 12"}});
  const auto typed = f.Texts("letters");
  if (!typed) return f.Refused();
  const int line = f.Find("letters")->line;
  Frequencies letters;
  for (const std::string& t : *typed) {
    const bool ascii = std::all_of(t.begin(), t.end(), [](char c) { return c >= ' ' && c <= '~'; });
    if (t.find_first_not_of(' ') == std::string::npos) {
      f.Refuse(line, "A space or nothing would be drawn as nothing in the tree: use _ in its place.");
      return f.Refused();
    } else if (t.size() == 1 && ascii) {
      if (letters.chars.find(t[0]) != std::string::npos) {
        f.Refuse(line, "`" + t + "` is given twice: each letter has one count, so add its counts together.");
        return f.Refused();
      }
      letters.chars += t[0];
    } else {
      f.Refuse(line, "`" + Shown(t) + "` is not one letter: chars[] holds one byte a letter" +
                         (ascii ? ", so put spaces between them." : ", and a letter like é takes two."));
      return f.Refused();
    }
  }
  const int n = static_cast<int>(letters.chars.size());
  if (n == 0) {
    f.Refuse(line, "With no letters the heap is empty, and huffmanCoding() still takes a root out of it: garbage, "
                   "then a crash.");
    return f.Refused();
  }
  if (n > kMostLetters) {
    f.Refuse(line, S(n) + " letters: the tree has a leaf for each along its bottom, and 7 fit across with their "
                          "labels apart.");
    return f.Refused();
  }
  const auto counts = f.Ints("counts", 1, 99, "a count is how often a letter appears, and up to 99 keeps each "
                                              "caption on its line", 0, kMostLetters, "7 letters fit across");
  if (!counts) return f.Refused();
  if (static_cast<int>(counts->size()) != n) {
    f.Refuse(f.Find("counts")->line, S(n) + (n == 1 ? " letter" : " letters") + " but " + S(counts->size()) +
                                         (counts->size() == 1 ? " count" : " counts") + ": each letter needs its own.");
    return f.Refused();
  }
  letters.counts = *counts;
  if (n == 1)
    f.Note(line, "One letter: the root is its leaf, so printCodes() prints \"" + std::string(1, letters.chars[0]) +
                     ": \" with an empty code. A real encoder would give it one bit.");
  // a tie that matters: the second and third smallest are equal, so which one is joined is the heap's choice
  std::multiset<int> heap(counts->begin(), counts->end());
  while (heap.size() > 1) {
    auto it = heap.begin();
    const int first = *it++, second = *it++;
    if (it != heap.end() && *it == second) {
      f.Note(f.Find("counts")->line, "Nodes tie at " + S(second) + " when the heap picks two: its order decides "
                                     "which is joined, so another program may give other codes, with the same total "
                                     "bits.");
      break;
    }
    heap.erase(heap.begin(), it);
    heap.insert(first + second);
  }
  return f.Run(FilmHuffman(letters));
}

std::string HuffmanText(const std::vector<int>& input) {
  const Frequencies letters = MakeFrequencies(input);
  std::string text = "letters:";
  for (char c : letters.chars) text += std::string(" ") + c;
  return text + "\ncounts: " + Join(letters.counts);
}

std::vector<Example> HuffmanExamples() {
  return {{"HuffmanCoding.c's own letters", "letters: a b c d e f\ncounts: 5 9 12 13 16 45"},
          {"all the same count: a balanced tree", "letters: a b c d\ncounts: 5 5 5 5"},
          {"doubling counts: a long thin tree", "letters: a b c d e f\ncounts: 1 2 4 8 16 32"},
          {"two letters: a bit each", "letters: x y\ncounts: 3 7"},
          {"one letter: an empty code", "letters: a\ncounts: 10"},
          {"a tie: the heap decides", "letters: a b c d\ncounts: 2 3 3 4"},
          {"no letters (refused)", "letters:\ncounts:"},
          {"a letter twice (refused)", "letters: a b a\ncounts: 1 2 3"},
          {"8 letters (refused)", "letters: a b c d e f g h\ncounts: 1 2 3 4 5 6 7 8"},
          {"a count of 0 (refused)", "letters: a b\ncounts: 0 4"},
          {"a count missing (refused)", "letters: a b c\ncounts: 1 2"}};
}

}  // namespace

void AddGreedy(Customs& all) {
  const std::string g = "Algorithms/Greedy/";
  all[g + "ActivitySelection"] = {"activities: one a line, start then finish, from 0 to 37; up to 13", ActivityText,
                                  RunActivities, ActivityExamples()};
  all[g + "CoinChange"] = {"coins: 1 to 999 each; amount: 0 to 999", CoinText, RunCoins, CoinExamples()};
  all[g + "FractionalKnapsack"] = {"items: one a line, weight 1 to 99 then value; up to 7 · capacity: 0 to 999",
                                   KnapsackText, RunKnapsack, KnapsackExamples()};
  all[g + "Kadane"] = {"values: up to 15 numbers, -999 to 999", KadaneText, RunKadane, KadaneExamples()};
  all[g + "GaleShapley"] = {"men: 4 lines, each 0 to 3 once · women: the same", GaleShapleyText, RunGaleShapley,
                            GaleShapleyExamples()};
  all[g + "HuffmanCoding"] = {"letters: up to 7, one character each · counts: 1 to 99 for each", HuffmanText,
                              RunHuffman, HuffmanExamples()};
}

}  // namespace algoviz
