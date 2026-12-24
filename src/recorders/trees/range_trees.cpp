#include "recorders/trees/range_trees.hpp"

#include <functional>
#include <map>
#include <string>

#include "recorders/film.hpp"

namespace algoviz {
namespace {

std::string S(int v) { return std::to_string(v); }
template <class V>
decltype(auto) At(V& v, int k) { return v[static_cast<std::size_t>(k)]; }

std::string Binary(int v) {
  std::string out;
  for (; v > 0; v /= 2) out.insert(out.begin(), static_cast<char>('0' + v % 2));
  return out;
}

std::string Span(int lo, int hi) { return lo == hi ? "[" + S(lo) + "]" : "[" + S(lo) + ".." + S(hi) + "]"; }

}  // namespace

RangeScript MakeRangeScript(const std::vector<int>& input) {
  auto rng = Seeded(input);
  RangeScript script;
  const int n = Sized(input, 6, 9);
  for (int k = 0; k < n; ++k)
    script.values.push_back((At(input, k % static_cast<int>(input.size())) % 13 + 13) % 13 - 3);
  script.first = static_cast<int>(rng() % static_cast<unsigned>(n));
  script.low = static_cast<int>(rng() % static_cast<unsigned>(n - 1));
  script.high = script.low + 1 + static_cast<int>(rng() % static_cast<unsigned>(n - 1 - script.low));
  script.at = script.low + static_cast<int>(rng() % static_cast<unsigned>(script.high - script.low + 1));
  script.amount = 1 + static_cast<int>(rng() % 9);
  return script;
}

// ---- Fenwick: slot i holds the sum of the (i & -i) values ending at it ----

Trace FilmFenwick(const RangeScript& script, std::vector<int>* out) {
  Film film;
  std::vector<int> arr = script.values;
  const int n = static_cast<int>(arr.size());
  std::vector<int> tree(static_cast<std::size_t>(n) + 1, 0);
  std::map<int, Tone> slot_tones, value_tones;  // by slot, 1-based; by value, 0-based
  const auto picture = [&](const std::string& caption) {
    GridPanel grid;  // columns are slots, 1-based; slot i sits over arr[i-1]
    grid.rows = {"arr", "tree"};
    grid.cells.resize(2);
    for (int i = 1; i <= n; ++i) {
      grid.columns.push_back(S(i));
      grid.cells[0].push_back({S(At(arr, i - 1)), value_tones.count(i - 1) ? value_tones[i - 1] : Tone::Plain});
      grid.cells[1].push_back({S(At(tree, i)), slot_tones.count(i) ? slot_tones[i] : Tone::Plain});
    }
    film.Shot({grid}, caption);
    slot_tones.clear();
    value_tones.clear();
  };
  const auto cover = [&](int slot) {  // the values a slot adds up, lit
    for (int k = slot - (slot & -slot); k < slot; ++k) value_tones[k] = Tone::Look;
  };
  // update(): from slot i+1, keep adding the lowest set bit
  const auto update = [&](int i, int delta, bool step_by_step) {
    const std::string call = "update(" + S(i) + ", " + S(delta) + ")";
    std::string slots;
    for (int slot = i + 1; slot <= n; slot += slot & -slot) {
      At(tree, slot) += delta;
      ++film.Count("writes");
      slots += (slots.empty() ? "" : ", ") + S(slot);
      slot_tones[slot] = Tone::Change;
      if (!step_by_step) continue;
      cover(slot);
      const int next = slot + (slot & -slot);
      picture("Slot " + S(slot) + " (" + Binary(slot) + ") += " + S(delta) +
              (next <= n ? "; next " + S(next) + "." : "; past the end."));
    }
    if (!step_by_step) {
      value_tones[i] = Tone::Mark;
      picture(call + ": slots " + slots + " add it.");
    }
  };
  // prefixSum(): from slot i+1, keep taking the lowest set bit away
  const auto prefix = [&](int i) {
    int sum = 0;
    for (int slot = i + 1; slot > 0; slot -= slot & -slot) {
      sum += At(tree, slot);
      ++film.Count("reads");
      for (int k = slot + 1; k <= i + 1; ++k) slot_tones.emplace(k, Tone::Dim);
      slot_tones[slot] = Tone::Mark;
      cover(slot);
      picture("Slot " + S(slot) + " (" + Binary(slot) + ") adds arr" + Span(slot - (slot & -slot), slot - 1) +
              ": sum " + S(sum) + ".");
    }
    return sum;
  };
  picture("Slot i adds up the (i & -i) values ending at i.");
  for (int i = 0; i < n; ++i) update(i, At(arr, i), false);
  std::vector<int> result;
  result.push_back(prefix(script.first));
  picture("Sum of [0.." + S(script.first) + "]: " + S(result.back()));
  const auto range = [&](const std::string& said) {
    const int upto = prefix(script.high);
    const int before = script.low > 0 ? prefix(script.low - 1) : 0;
    for (int k = script.low; k <= script.high; ++k) value_tones[k] = Tone::Done;
    result.push_back(upto - before);
    picture(said + Span(script.low, script.high) + ": " + S(upto) + " - " + S(before) + " = " + S(result.back()));
  };
  range("Sum of ");
  At(arr, script.at) += script.amount;
  value_tones[script.at] = Tone::Change;
  picture("update(" + S(script.at) + ", " + S(script.amount) + "): arr[" + S(script.at) + "] goes up by " +
          S(script.amount) + ".");
  update(script.at, script.amount, true);
  range("Now the sum of ");
  result.insert(result.end(), tree.begin() + 1, tree.end());
  picture("Done: each call touched at most " + S(Binary(n).size()) + " slots.");
  if (out) *out = result;
  return film.Take();
}

// ---- segment tree: each node holds the sum of a slice; children split it in half ----

Trace FilmSegmentTree(const RangeScript& script, std::vector<int>* out) {
  Film film;
  std::vector<int> arr = script.values;
  const int n = static_cast<int>(arr.size());
  std::vector<int> tree(4 * static_cast<std::size_t>(n), 0);
  std::vector<bool> built(tree.size(), false), summed(tree.size(), false);
  std::vector<std::pair<int, int>> span(tree.size(), {0, 0});
  std::map<int, Tone> tones;
  const auto picture = [&](const std::string& caption) {
    TreePanel panel{"", {}, built[0] ? 0 : -1};
    for (int k = 0; k < static_cast<int>(tree.size()); ++k) {
      std::vector<int> children;
      const int l = 2 * k + 1, r = 2 * k + 2;
      if (r < static_cast<int>(tree.size()) && (At(built, l) || At(built, r)))
        children = {At(built, l) ? l : -1, At(built, r) ? r : -1};
      const Tone tone = tones.count(k) ? tones[k] : At(summed, k) ? Tone::Plain : Tone::Dim;
      panel.nodes.push_back({At(summed, k) ? S(At(tree, k)) : "?", tone, children});
    }
    GridPanel grid;
    grid.rows = {"arr"};
    grid.cells.emplace_back();
    for (int i = 0; i < n; ++i) {
      grid.columns.push_back(S(i));
      Tone tone = Tone::Plain;
      for (const auto& [k, t] : tones)  // the slice of the node most in view
        if (At(span, k).first <= i && i <= At(span, k).second && t != Tone::Dim) tone = t;
      grid.cells.back().push_back({S(At(arr, i)), tone});
    }
    film.Shot({panel, grid}, caption);
    tones.clear();
  };
  const std::function<void(int, int, int)> build = [&](int node, int lo, int hi) {
    At(built, node) = true;
    At(span, node) = {lo, hi};
    if (lo == hi) {
      At(tree, node) = At(arr, lo);
      At(summed, node) = true;
      tones[node] = Tone::Change;
      picture("build: a leaf, arr[" + S(lo) + "] = " + S(At(arr, lo)) + ".");
      return;
    }
    const int mid = lo + (hi - lo) / 2;
    build(2 * node + 1, lo, mid);
    build(2 * node + 2, mid + 1, hi);
    At(tree, node) = At(tree, 2 * node + 1) + At(tree, 2 * node + 2);
    At(summed, node) = true;
    tones[node] = Tone::Change;
    picture("build: " + Span(lo, hi) + " = " + S(At(tree, 2 * node + 1)) + " + " + S(At(tree, 2 * node + 2)) + " = " +
            S(At(tree, node)) + ".");
  };
  picture("Each node will hold the sum of a slice of arr.");
  build(0, 0, n - 1);
  const std::function<int(int, int, int)> query = [&](int node, int lo, int hi) {
    ++film.Count("visits");
    if (script.high < lo || hi < script.low) {
      tones[node] = Tone::Dim;
      picture(Span(lo, hi) + " is outside the range: adds 0.");
      return 0;
    }
    if (script.low <= lo && hi <= script.high) {
      tones[node] = Tone::Done;
      picture(Span(lo, hi) + " is inside the range: take " + S(At(tree, node)) + ".");
      return At(tree, node);
    }
    tones[node] = Tone::Look;
    picture(Span(lo, hi) + " is partly in: ask both halves.");
    const int mid = lo + (hi - lo) / 2;
    return query(2 * node + 1, lo, mid) + query(2 * node + 2, mid + 1, hi);
  };
  std::vector<int> result;
  const std::string range = Span(script.low, script.high);
  result.push_back(query(0, 0, n - 1));
  picture("Sum of " + range + ": " + S(result.back()));
  const std::function<void(int, int, int)> update = [&](int node, int lo, int hi) {
    if (lo == hi) {
      At(tree, node) = script.amount;
      tones[node] = Tone::Change;
      picture("Its leaf becomes " + S(script.amount) + "; now the sums above.");
      return;
    }
    const int mid = lo + (hi - lo) / 2;
    if (script.at <= mid) update(2 * node + 1, lo, mid);
    else update(2 * node + 2, mid + 1, hi);
    At(tree, node) = At(tree, 2 * node + 1) + At(tree, 2 * node + 2);
    ++film.Count("writes");
    tones[node] = Tone::Change;
    picture(Span(lo, hi) + " = " + S(At(tree, 2 * node + 1)) + " + " + S(At(tree, 2 * node + 2)) + " = " +
            S(At(tree, node)) + ".");
  };
  At(arr, script.at) = script.amount;
  update(0, 0, n - 1);
  result.push_back(query(0, 0, n - 1));
  picture("After arr[" + S(script.at) + "] = " + S(script.amount) + ", sum of " + range + ": " + S(result.back()));
  result.insert(result.end(), tree.begin(), tree.end());
  picture("Done: a query or an update visits O(log n) nodes.");
  if (out) *out = result;
  return film.Take();
}

Trace RecordFenwick(std::vector<int> input) { return FilmFenwick(MakeRangeScript(input)); }
Trace RecordSegmentTree(std::vector<int> input) { return FilmSegmentTree(MakeRangeScript(input)); }

}  // namespace algoviz
