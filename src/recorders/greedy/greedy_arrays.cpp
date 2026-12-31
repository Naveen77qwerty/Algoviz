#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <utility>

#include "recorders/film.hpp"
#include "recorders/greedy/greedy.hpp"

namespace algoviz {
namespace {

std::string S(int v) { return std::to_string(v); }
std::string Letter(int k) { return std::string(1, static_cast<char>('A' + k)); }
std::string Fixed(double v, int digits) {
  char text[32];
  std::snprintf(text, sizeof text, "%.*f", digits, v);
  return text;
}
// v[k] with an int index; decltype(auto) so vector<bool> hands back its proxy
template <class V>
decltype(auto) At(V& v, int k) { return v[static_cast<std::size_t>(k)]; }

}  // namespace

// ---- activity selection: earliest finish first ----

std::vector<Activity> MakeActivities(const std::vector<int>& input) {
  auto rng = Seeded(input);
  const int n = Sized(input, 5, 9), horizon = Sized(input, 12, 20);
  std::vector<Activity> out;
  std::vector<bool> ends(static_cast<std::size_t>(horizon) + 1, false);
  while (static_cast<int>(out.size()) < n) {
    const int length = 1 + static_cast<int>(rng() % static_cast<unsigned>(horizon / 3));
    const int start = static_cast<int>(rng() % static_cast<unsigned>(horizon - length + 1));
    if (At(ends, start + length)) continue;
    At(ends, start + length) = true;
    out.push_back({start, start + length});
  }
  return out;
}

Trace FilmActivitySelection(std::vector<Activity> acts, std::vector<int>* chosen) {
  Film film;
  if (acts.empty()) {
    film.Shot({}, "Done: no activities.");
    if (chosen) chosen->clear();
    return film.Take();
  }
  int horizon = 0;
  for (const auto& a : acts) horizon = std::max(horizon, a.finish);
  const int n = static_cast<int>(acts.size());
  enum class State { Waiting, Taken, Skipped };
  std::vector<State> state(acts.size(), State::Waiting);
  int here = -1, free_from = -1;
  // a bar per activity on a time line, one column per unit of time
  const auto picture = [&](const std::string& caption) {
    GridPanel grid;
    const int width = horizon + 3;  // room for the last number of the ruler
    std::string ruler(static_cast<std::size_t>(width), ' ');
    for (int t = 0; t <= horizon; t += 5) ruler.replace(static_cast<std::size_t>(t), S(t).size(), S(t));
    grid.columns = {ruler.substr(0, static_cast<std::size_t>(width))};
    for (int k = 0; k < n; ++k) {
      const auto& a = At(acts, k);
      const State s = At(state, k);
      grid.rows.push_back(std::string(k == here ? "▶ " : "  ") + "(" + S(a.start) + "," + S(a.finish) + ")" +
                          (s == State::Taken ? " ✓" : s == State::Skipped ? " ✗" : "  "));
      std::string bar(static_cast<std::size_t>(a.start), ' ');
      for (int t = a.start; t < a.finish; ++t) bar += "━";
      if (a.start == a.finish) bar += "│";  // takes no time, so a mark where it starts and ends
      bar += std::string(static_cast<std::size_t>(width - a.finish - (a.start == a.finish)), ' ');
      grid.cells.push_back({{bar, s == State::Taken ? Tone::Done : s == State::Skipped ? Tone::Dim
                                  : k == here                ? Tone::Look
                                                             : Tone::Plain}});
    }
    if (free_from >= 0) {
      grid.rows.push_back("free from");
      grid.cells.push_back({{std::string(static_cast<std::size_t>(free_from), ' ') + "▲" +
                                 std::string(static_cast<std::size_t>(width - 1 - free_from), ' '),
                             Tone::Look}});
    }
    film.Shot({grid}, caption);
  };
  const auto name = [&](int k) { return "(" + S(At(acts, k).start) + ", " + S(At(acts, k).finish) + ")"; };

  picture("Activities as given; a bar runs start to finish.");
  std::sort(acts.begin(), acts.end(), [](const Activity& a, const Activity& b) {
    return a.finish != b.finish ? a.finish < b.finish : a.start < b.start;
  });
  picture("Sorted by finish; at a tie, earlier start first.");
  std::vector<int> out;
  for (int k = 0; k < n; ++k) {
    here = k;
    const auto& a = At(acts, k);
    if (k == 0 || a.start >= free_from) {
      const std::string why = k == 0 ? " ends first" : " starts at " + S(a.start) + ", not before " + S(free_from);
      At(state, k) = State::Taken;
      free_from = a.finish;
      out.push_back(a.start);
      out.push_back(a.finish);
      ++film.Count("taken");
      picture(name(k) + why + ": take it.");
    } else {
      At(state, k) = State::Skipped;
      ++film.Count("skipped");
      picture(name(k) + " starts at " + S(a.start) + ", before " + S(free_from) + ": skip.");
    }
  }
  here = -1;
  const int taken = film.Count("taken");
  picture(taken == 1 ? "Done: 1 activity." : "Done: " + S(taken) + " activities, none overlapping.");
  if (chosen) *chosen = out;
  return film.Take();
}

// ---- coin change: the biggest coin that fits, again and again ----

Coins MakeGreedyCoins(const std::vector<int>& input) {
  auto rng = Seeded(input);
  static constexpr int kPool[] = {2, 3, 4, 5, 6, 7, 8, 10, 12, 15, 20, 25};
  Coins coins;
  coins.amount = Sized(input, 12, 40) + static_cast<int>(rng() % 5);
  // every coin at most half the amount, so it always takes a few coins to make
  std::vector<int> pool;
  for (int c : kPool)
    if (2 * c <= coins.amount) pool.push_back(c);
  const int k = 3 + static_cast<int>(rng() % 3);
  if (rng() % 3 != 0) coins.coins.push_back(1);  // without a 1, some amounts cannot be made
  while (static_cast<int>(coins.coins.size()) < k) {
    const int c = pool[rng() % pool.size()];
    if (std::find(coins.coins.begin(), coins.coins.end(), c) == coins.coins.end()) coins.coins.push_back(c);
  }
  std::shuffle(coins.coins.begin(), coins.coins.end(), rng);
  return coins;
}

Trace FilmGreedyCoinChange(const Coins& problem, std::vector<int>* used_out) {
  Film film;
  std::vector<int> coins = problem.coins;
  int amount = problem.amount, at = -1;
  std::vector<int> used;
  bool fresh = false;  // the last coin in `used` was just taken
  const auto picture = [&](const std::string& caption) {
    GridPanel grid;
    grid.rows = {"coins", "left", "used"};
    grid.cells.resize(3);
    for (int k = 0; k < static_cast<int>(coins.size()); ++k)
      grid.cells[0].push_back({S(At(coins, k)), k == at ? Tone::Mark : k < at ? Tone::Dim : Tone::Plain});
    grid.cells[1].push_back({S(amount), Tone::Plain});
    for (std::size_t k = 0; k < used.size(); ++k)
      grid.cells[2].push_back({S(used[k]), fresh && k + 1 == used.size() ? Tone::Change : Tone::Done});
    film.Shot({grid}, caption);
  };
  picture("Coins as given; make " + S(amount) + " from them.");
  std::sort(coins.begin(), coins.end(), std::greater<>());
  picture("Sorted biggest first.");
  for (at = 0; at < static_cast<int>(coins.size()) && amount > 0; ++at) {
    const int c = At(coins, at);
    if (c <= 0) {
      picture("Skip " + S(c) + ": only positive coins help.");
      continue;
    }
    while (c <= amount) {
      amount -= c;
      used.push_back(c);
      fresh = true;
      ++film.Count("coins");
      picture("Take " + S(c) + ": " + S(amount) + " left.");
    }
    fresh = false;
    if (amount > 0) {
      picture(S(c) + " is more than the " + S(amount) + " left: next coin.");
    }
  }
  const int count = static_cast<int>(used.size());
  at = -1;
  // the fewest coins any way at all, to show when greedy is not the best, or gave up too soon
  constexpr int kNone = 1 << 29;
  std::vector<int> best(static_cast<std::size_t>(problem.amount) + 1, kNone);
  best[0] = 0;
  for (int a = 1; a <= problem.amount; ++a)
    for (int c : coins)
      if (c > 0 && c <= a) At(best, a) = std::min(At(best, a), At(best, a - c) + 1);
  const int fewest = At(best, problem.amount);
  const auto coins_text = [](int c) { return S(c) + (c == 1 ? " coin" : " coins"); };
  if (amount > 0) {
    picture(fewest < kNone ? "Done: " + S(amount) + " left, no coin fits; " + coins_text(fewest) + " would do."
                           : "Done: " + S(amount) + " left and no coin fits: no solution.");
  } else {
    picture(fewest < count ? "Done: " + coins_text(count) + ", though " + S(fewest) + " would do."
                           : "Done: " + coins_text(count) + ", the fewest possible.");
  }
  if (used_out) {
    *used_out = used;
    used_out->push_back(amount > 0 ? -1 : count);
  }
  return film.Take();
}

// ---- fractional knapsack: the most value per unit first ----

Bag MakeBag(const std::vector<int>& input) {
  auto rng = Seeded(input);
  Bag bag;
  const int n = Sized(input, 3, 6);
  int total = 0;
  while (static_cast<int>(bag.items.size()) < n) {
    const Item item{1 + static_cast<int>(rng() % 9), 1 + static_cast<int>(rng() % 30)};
    bool tie = false;
    for (const Item& other : bag.items) tie = tie || item.value * other.weight == other.value * item.weight;
    if (tie) continue;
    bag.items.push_back(item);
    total += item.weight;
  }
  bag.capacity = total / 3 + static_cast<int>(rng() % static_cast<unsigned>(total - total / 3));  // < total
  return bag;
}

Trace FilmFractionalKnapsack(const Bag& bag, double* value_out) {
  Film film;
  const int n = static_cast<int>(bag.items.size());
  std::vector<int> order(bag.items.size());  // item letters stay with their items when sorted
  for (int k = 0; k < n; ++k) At(order, k) = k;
  std::vector<std::string> taken(bag.items.size());
  std::string inside;  // a letter per unit of the bag that is used
  double total = 0;
  int at = -1;
  const auto item = [&](int k) { return bag.items[static_cast<std::size_t>(At(order, k))]; };
  const auto picture = [&](const std::string& caption) {
    GridPanel grid;
    grid.rows = {"weight", "value", "per unit", "taken"};
    grid.cells.resize(4);
    for (int k = 0; k < n; ++k) {
      grid.columns.push_back(Letter(At(order, k)));
      const Tone tone = k == at ? Tone::Mark : At(taken, At(order, k)).empty() ? Tone::Plain : Tone::Done;
      grid.cells[0].push_back({S(item(k).weight), tone});
      grid.cells[1].push_back({S(item(k).value), tone});
      const Item it = item(k);
      const std::string ratio = it.weight == 0 ? "—" : Fixed(static_cast<double>(it.value) / it.weight, 1);
      grid.cells[2].push_back({ratio, tone});
      grid.cells[3].push_back({At(taken, At(order, k)), tone});
    }
    // a unit to a cell, or as many units a cell as it takes for the bag to fit across after its name
    GridPanel sack;
    sack.rows = {S(bag.capacity) + " units"};
    const int room = 49 - static_cast<int>(sack.rows[0].size());
    const int per = std::max(1, (bag.capacity + room - 1) / room);
    sack.title = "bag, worth " + Fixed(total, 2) + (per > 1 ? ", " + S(per) + " units a cell" : "");
    std::string cells;
    for (int u = 0; u < bag.capacity; u += per)
      cells += u < static_cast<int>(inside.size()) ? inside[static_cast<std::size_t>(u)] : '.';
    sack.cells.push_back({{cells, Tone::Done}});
    film.Shot({grid, sack}, caption);
  };
  picture("The items as given; the bag holds " + S(bag.capacity) + ".");
  std::stable_sort(order.begin(), order.end(), [&](int a, int b) {
    const Item &x = bag.items[static_cast<std::size_t>(a)], &y = bag.items[static_cast<std::size_t>(b)];
    if ((x.weight == 0) != (y.weight == 0)) return x.weight == 0;
    if (x.weight == 0) return x.value > y.value;
    return 1LL * x.value * y.weight > 1LL * y.value * x.weight;
  });
  picture("Zero weight first, then best value per unit.");
  int remaining = bag.capacity;
  for (at = 0; at < n; ++at) {
    const Item it = item(at);
    if (it.weight > 0 && remaining == 0) break;
    const std::string name = Letter(At(order, at));
    if (it.value < 0) {
      picture("Skip " + name + ": its value is below 0.");
      continue;
    }
    if (it.weight <= remaining) {
      total += it.value;
      remaining -= it.weight;
      At(taken, At(order, at)) = "all";
      inside += std::string(static_cast<std::size_t>(it.weight), name[0]);
      picture("Take all of " + name + ": " + S(it.weight) + " units, worth " + S(it.value) + ".");
    } else {
      const double part = it.value * (static_cast<double>(remaining) / it.weight);
      total += part;
      At(taken, At(order, at)) = S(remaining) + "/" + S(it.weight);
      inside += std::string(static_cast<std::size_t>(remaining), name[0]);
      picture("Only " + S(remaining) + " of " + name + "'s " + S(it.weight) + " fit: worth " + Fixed(part, 2) + ".");
      remaining = 0;
    }
    ++film.Count("items");
  }
  at = -1;
  picture(remaining > 0 ? "Done: " + S(remaining) + " units spare; worth " + Fixed(total, 2) + "."
                        : "Done: the bag is full, worth " + Fixed(total, 2) + ".");
  if (value_out) *value_out = total;
  return film.Take();
}

// ---- Kadane: the best sum ending here is this alone, or this added to the best ending before ----

std::vector<int> MakeGains(const std::vector<int>& input) {
  std::vector<int> gains;
  const int n = Sized(input, 8, 14);
  for (int k = 0; k < n; ++k) gains.push_back((input[static_cast<std::size_t>(k) % input.size()] % 19 + 19) % 19 - 9);
  return gains;
}

Trace FilmKadane(const std::vector<int>& a, int* best_out) {
  Film film;
  if (a.empty()) {
    film.Shot({}, "Done: no values, maximum sum 0.");
    if (best_out) *best_out = 0;
    return film.Take();
  }
  const int n = static_cast<int>(a.size());
  std::vector<std::string> cur_row(a.size()), best_row(a.size());
  int i = 0, run = 0, best_from = 0, best_to = 0;
  const auto picture = [&](const std::string& caption) {
    GridPanel grid;
    grid.rows = {"a", "cur", "best"};
    grid.cells.resize(3);
    for (int k = 0; k < n; ++k) {
      grid.columns.push_back(S(k));
      Tone tone = k >= best_from && k <= best_to ? Tone::Done : Tone::Plain;
      if (k >= run && k <= i) tone = Tone::Look;
      if (k == i) tone = Tone::Mark;
      grid.cells[0].push_back({S(At(a, k)), tone});
      grid.cells[1].push_back({At(cur_row, k), k == i ? Tone::Change : Tone::Plain});
      grid.cells[2].push_back({At(best_row, k), Tone::Plain});
    }
    film.Shot({grid}, caption);
  };
  int cur = a[0], best = a[0];
  cur_row[0] = best_row[0] = S(cur);
  picture("cur and best both start at a[0] = " + S(cur) + ".");
  for (i = 1; i < n; ++i) {
    const int x = At(a, i), sum = cur + x;
    std::string caption, brief;  // brief, for when big numbers make the caption too long
    if (sum > x) {
      cur = sum;
      caption = "cur + " + S(x) + " = " + S(sum) + ", more than " + S(x) + " alone.";
      brief = "cur + " + S(x) + " = " + S(sum) + ", more than " + S(x) + ".";
    } else {
      cur = x;
      run = i;
      caption = S(x) + " alone beats cur + " + S(x) + " = " + S(sum) + ": restart.";
      brief = S(x) + " alone beats " + S(sum) + ": restart.";
    }
    if (cur > best) {
      best = cur;
      best_from = run;
      best_to = i;
      caption += " Best " + S(best) + ".";
      brief += " Best " + S(best) + ".";
    }
    if (caption.size() > 49) caption = brief;
    At(cur_row, i) = S(cur);
    At(best_row, i) = S(best);
    ++film.Count("steps");
    picture(caption);
  }
  i = n;  // nothing current
  run = n;
  picture("Done: best sum " + S(best) + ", a[" + S(best_from) + ".." + S(best_to) + "].");
  if (best_out) *best_out = best;
  return film.Take();
}

// ---- Gale-Shapley: free men propose down their lists, women trade up ----

Preferences MakePreferences(const std::vector<int>& input) {
  auto rng = Seeded(input);
  Preferences prefer{};
  for (auto& row : prefer) {
    for (int k = 0; k < 4; ++k) row[static_cast<std::size_t>(k)] = k;
    std::shuffle(row.begin(), row.end(), rng);
  }
  return prefer;
}

Trace FilmGaleShapley(const Preferences& prefer, std::vector<int>* partner_out) {
  constexpr int N = 4;
  Film film;
  std::vector<int> partner(N, -1);  // each woman's man
  std::vector<bool> engaged(N, false);
  int asker = -1, asked = -1, choice = -1, other = -1, dumped = -1;
  const auto rank_of = [&](int w, int m) {  // where m is on w's list
    for (int i = 0; i < N; ++i)
      if (prefer[static_cast<std::size_t>(N + w)][static_cast<std::size_t>(i)] == m) return i;
    return N;
  };
  const auto picture = [&](const std::string& caption) {
    GraphPanel pairs;
    for (int k = 0; k < 2 * N; ++k) {
      const bool man = k < N;
      const int who = man ? k : k - N;
      Tone tone =
          man ? (At(engaged, who) ? Tone::Done : Tone::Plain) : (At(partner, who) >= 0 ? Tone::Done : Tone::Plain);
      if (man && who == dumped) tone = Tone::Look;
      if ((man && who == asker) || (!man && who == asked)) tone = Tone::Mark;
      pairs.nodes.push_back({(man ? "m" : "w") + S(who), man ? 0 : 100, who * 100 / (N - 1), tone});
    }
    for (int w = 0; w < N; ++w)
      if (At(partner, w) >= 0)
        pairs.edges.push_back(
            {At(partner, w), N + w, "", At(partner, w) == asker && w == asked ? Tone::Change : Tone::Done});
    if (asker >= 0 && At(partner, asked) != asker) pairs.edges.push_back({asker, N + asked, "", Tone::Look});
    GridPanel lists;
    lists.columns = {"1st", "2nd", "3rd", "4th"};
    for (int r = 0; r < 2 * N; ++r) {
      const bool man = r < N;
      lists.rows.push_back((man ? "m" : "w") + S(man ? r : r - N));
      lists.cells.emplace_back();
      for (int i = 0; i < N; ++i) {
        const int who = prefer[static_cast<std::size_t>(r)][static_cast<std::size_t>(i)];
        Tone tone = Tone::Plain;
        if (man && r == asker && i == choice) tone = Tone::Mark;
        if (!man && r - N == asked && (who == asker || who == other)) tone = Tone::Look;
        lists.cells.back().push_back({(man ? "w" : "m") + S(who), tone});
      }
    }
    film.Shot({pairs, lists}, caption);
  };
  picture("Each man asks down his list; women trade up.");
  int free_count = N;
  while (free_count > 0) {
    int m = 0;
    while (At(engaged, m)) ++m;  // the first free man, as the C file picks him
    for (int i = 0; i < N && !At(engaged, m); ++i) {
      const int w = prefer[static_cast<std::size_t>(m)][static_cast<std::size_t>(i)];
      asker = m;
      asked = w;
      choice = i;
      dumped = -1;
      other = At(partner, w);
      ++film.Count("proposals");
      const std::string ask = "m" + S(m) + " asks w" + S(w);
      if (other < 0) {
        At(partner, w) = m;
        At(engaged, m) = true;
        --free_count;
        picture(ask + ", who is free: they are engaged.");
      } else if (rank_of(w, other) < rank_of(w, m)) {
        picture(ask + ": she keeps m" + S(other) + ", ranked higher.");
      } else {
        At(partner, w) = m;
        At(engaged, m) = true;
        At(engaged, other) = false;
        dumped = other;
        picture(ask + ": she likes him more; m" + S(other) + " is free.");
      }
    }
  }
  asker = asked = choice = other = dumped = -1;
  picture("Done: no pair would rather have each other.");
  if (partner_out) *partner_out = partner;
  return film.Take();
}

// ---- Huffman: join the two rarest, again and again; the path to a letter is its code ----

Frequencies MakeFrequencies(const std::vector<int>& input) {
  Frequencies letters;
  const int n = Sized(input, 4, 6);  // six labelled leaves fit across the picture without touching
  for (int k = 0; k < n; ++k) {
    letters.chars += static_cast<char>('a' + k);
    letters.counts.push_back(1 + (input[static_cast<std::size_t>(k) % input.size()] % 25 + 25) % 25);
  }
  return letters;
}

Trace FilmHuffman(const Frequencies& letters, std::vector<std::string>* codes_out) {
  Film film;
  if (letters.chars.empty()) {
    film.Shot({}, "Done: no letters to encode.");
    if (codes_out) codes_out->clear();
    return film.Take();
  }
  struct Node {
    std::string label;
    int count = 0;
    int left = -1, right = -1;
  };
  std::vector<Node> nodes;
  std::vector<int> heap;
  const auto freq = [&](int k) { return At(nodes, At(heap, k)).count; };
  // the same heap as the C file, so ties come out in the same order
  const auto up = [&](int k) {
    while (k > 0 && freq((k - 1) / 2) > freq(k)) {
      std::swap(At(heap, k), At(heap, (k - 1) / 2));
      k = (k - 1) / 2;
    }
  };
  const auto down = [&](const auto& self, int k) -> void {
    int smallest = k;
    const int l = 2 * k + 1, r = 2 * k + 2, size = static_cast<int>(heap.size());
    if (l < size && freq(l) < freq(smallest)) smallest = l;
    if (r < size && freq(r) < freq(smallest)) smallest = r;
    if (smallest != k) {
      std::swap(At(heap, k), At(heap, smallest));
      self(self, smallest);
    }
  };
  const auto insert = [&](int node) {
    heap.push_back(node);
    up(static_cast<int>(heap.size()) - 1);
  };
  const auto extract = [&] {
    const int min = heap[0];
    heap[0] = heap.back();
    heap.pop_back();
    down(down, 0);
    return min;
  };

  // First the whole run, keeping what each picture shows; the tree is laid out once it is known.
  struct Moment {
    std::vector<int> heap;
    int made = 0;  // nodes that exist
    std::vector<int> look, path;
    int fresh = -1;
    std::vector<std::pair<char, std::string>> codes;
    std::string caption;
  };
  std::vector<Moment> moments;
  const auto name = [&](int k) {
    const Node& node = At(nodes, k);
    return node.left < 0 ? node.label + ":" + S(node.count) : S(node.count);
  };
  for (std::size_t k = 0; k < letters.chars.size(); ++k) {
    nodes.push_back({std::string(1, letters.chars[k]), letters.counts[k]});
    insert(static_cast<int>(k));
  }
  moments.push_back(
      {heap, static_cast<int>(nodes.size()), {}, {}, -1, {}, "Each letter and its count, in a min-heap."});
  while (heap.size() > 1) {
    const int left = extract(), right = extract();
    nodes.push_back({"", At(nodes, left).count + At(nodes, right).count, left, right});
    const int made = static_cast<int>(nodes.size()) - 1;
    insert(made);
    moments.push_back(
        {heap,
         made + 1,
         {left, right},
         {},
         made,
         {},
         "Join the two smallest, " + name(left) + " and " + name(right) + ", into " + S(nodes.back().count) + "."});
  }
  const int root = extract();
  std::vector<std::pair<char, std::string>> codes;
  int bits = 0, total = 0;
  const auto walk = [&](const auto& self, int k, std::vector<int> path, const std::string& code) -> void {
    path.push_back(k);
    const Node& node = At(nodes, k);
    if (node.left < 0) {
      codes.emplace_back(node.label[0], code);
      bits += node.count * static_cast<int>(code.size());
      total += node.count;
      moments.push_back({{}, static_cast<int>(nodes.size()), {}, path, -1, codes,
                         letters.chars.size() == 1 ? node.label + " is the lone letter: give it code 0."
                                                  : node.label + ": " + code + ", " + S(static_cast<int>(code.size())) +
                                                        " bits for each of " + S(node.count) + "."});
      return;
    }
    self(self, node.left, path, code + "0");
    self(self, node.right, path, code + "1");
  };
  walk(walk, root, {}, letters.chars.size() == 1 ? "0" : "");
  const int fixed = static_cast<int>(std::ceil(std::log2(static_cast<double>(letters.chars.size()))));
  moments.push_back({{}, static_cast<int>(nodes.size()), {}, {}, -1, codes,
                     letters.chars.size() == 1
                         ? "Done: one letter, one bit per occurrence."
                         : "Done: " + S(bits) + (bits < total * fixed ? " bits, not " + S(total * fixed) + " at "
                                                                      : " bits, as many as at ") +
                               S(fixed) + (fixed == 1 ? " bit a letter." : " bits a letter.")});

  // Layout: leaves along the bottom in the order of their codes, each join above the higher of its
  // two parts and halfway between them, so the tree grows upwards into place.
  std::vector<double> x(nodes.size(), 0);
  std::vector<int> height(nodes.size(), 0);
  int leaf = 0;
  const auto place = [&](const auto& self, int k) -> void {
    const Node& node = At(nodes, k);
    if (node.left < 0) {
      At(x, k) = leaf++;
      return;
    }
    self(self, node.left);
    self(self, node.right);
    At(x, k) = (At(x, node.left) + At(x, node.right)) / 2;
    At(height, k) = 1 + std::max(At(height, node.left), At(height, node.right));
  };
  place(place, root);
  const int tallest = std::max(1, At(height, root));

  for (const Moment& m : moments) {
    GraphPanel tree;
    for (int k = 0; k < m.made; ++k) {
      Tone tone = Tone::Plain;
      for (const auto& [ch, code] : m.codes)
        tone = At(nodes, k).left < 0 && At(nodes, k).label[0] == ch ? Tone::Done : tone;
      for (int p : m.path) tone = p == k ? Tone::Look : tone;
      for (int p : m.look) tone = p == k ? Tone::Look : tone;
      if (k == m.fresh || (!m.path.empty() && m.path.back() == k)) tone = Tone::Mark;
      tree.nodes.push_back({name(k), leaf > 1 ? static_cast<int>(At(x, k) * 100 / (leaf - 1)) : 50,
                            (tallest - At(height, k)) * 100 / tallest, tone});
    }
    for (int k = 0; k < m.made; ++k) {
      const Node& node = At(nodes, k);
      if (node.left < 0) continue;
      for (int side = 0; side < 2; ++side) {
        const int child = side ? node.right : node.left;
        bool on_path = false;
        for (std::size_t p = 0; p + 1 < m.path.size(); ++p)
          on_path = on_path || (m.path[p] == k && m.path[p + 1] == child);
        tree.edges.push_back({k, child, side ? "1" : "0", on_path ? Tone::Look : Tone::Plain});
      }
    }
    std::vector<Panel> panels{tree};
    if (!m.heap.empty()) {
      GridPanel row;
      row.rows = {"heap"};
      row.cells.emplace_back();
      for (int k : m.heap) row.cells.back().push_back({name(k), k == m.fresh ? Tone::Change : Tone::Plain});
      panels.push_back(row);
    }
    if (!m.codes.empty()) {
      GridPanel table;
      for (std::size_t k = 0; k < m.codes.size(); ++k) {
        table.rows.push_back(std::string(1, m.codes[k].first));
        table.cells.push_back(
            {{m.codes[k].second, k + 1 == m.codes.size() && !m.path.empty() ? Tone::Mark : Tone::Done}});
      }
      panels.push_back(table);
    }
    if (m.fresh >= 0) ++film.Count("joins");
    film.Shot(panels, m.caption);
  }
  if (codes_out) {
    codes_out->clear();
    for (const auto& [ch, code] : codes) codes_out->push_back(std::string(1, ch) + ": " + code);
  }
  return film.Take();
}

Trace RecordActivitySelection(std::vector<int> input) { return FilmActivitySelection(MakeActivities(input)); }
Trace RecordGreedyCoinChange(std::vector<int> input) { return FilmGreedyCoinChange(MakeGreedyCoins(input)); }
Trace RecordFractionalKnapsack(std::vector<int> input) { return FilmFractionalKnapsack(MakeBag(input)); }
Trace RecordKadane(std::vector<int> input) { return FilmKadane(MakeGains(input)); }
Trace RecordGaleShapley(std::vector<int> input) { return FilmGaleShapley(MakePreferences(input)); }
Trace RecordHuffman(std::vector<int> input) { return FilmHuffman(MakeFrequencies(input)); }

}  // namespace algoviz
