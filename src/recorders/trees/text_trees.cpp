#include "recorders/trees/text_trees.hpp"

#include <algorithm>
#include <array>
#include <functional>
#include <map>

#include "recorders/film.hpp"

namespace algoviz {
namespace {

std::string S(int v) { return std::to_string(v); }
std::string Quoted(const std::string& s) { return "\"" + s + "\""; }

}  // namespace

// ---- Patricia: a trie whose single-child chains are squeezed into one edge ----

WordScript MakeWordScript(const std::vector<int>& input) {
  // families with shared starts, so that edges have to split
  static const std::vector<std::string> pool{"tea", "team", "tear", "ten",  "tend", "test",  "to",  "toe",
                                             "rom", "roman", "romp", "rub", "ruby", "rubber", "run", "rung"};
  auto rng = Seeded(input);
  WordScript script;
  std::vector<std::string> left = pool;
  for (int k = 0; k < Sized(input, 4, 7); ++k) {
    const auto pick = static_cast<std::size_t>(input[static_cast<std::size_t>(k) % input.size()]) % left.size();
    script.words.push_back(left[pick]);
    left.erase(left.begin() + static_cast<long>(pick));
  }
  const std::string& some = script.words[rng() % script.words.size()];
  script.queries = {some, some.substr(0, 2), left[rng() % left.size()]};
  return script;
}

Trace FilmPatricia(const WordScript& script, std::string* printed) {
  struct Node {
    std::string label;
    bool word = false;
    std::array<int, 26> child{};
  };
  Film film;
  std::vector<Node> nodes(1);  // node 0 is the root, with an empty label
  nodes[0].child.fill(-1);
  std::map<int, Tone> tones;
  const auto add = [&](const std::string& label, bool word) {
    nodes.push_back({label, word, {}});
    nodes.back().child.fill(-1);
    return static_cast<int>(nodes.size()) - 1;
  };
  const auto slot = [&](int node, char c) -> int& {
    return nodes[static_cast<std::size_t>(node)].child[static_cast<std::size_t>(c - 'a')];
  };
  const auto at = [&](int k) -> Node& { return nodes[static_cast<std::size_t>(k)]; };
  const auto picture = [&](const std::string& caption) {
    TreePanel panel{"", {}, 0};
    for (int k = 0; k < static_cast<int>(nodes.size()); ++k) {
      std::vector<int> children;
      for (int c : at(k).child)
        if (c >= 0) children.push_back(c);
      const std::string label = k == 0 ? "·" : at(k).label + (at(k).word ? "*" : "");
      panel.nodes.push_back({label, tones.count(k) ? tones[k] : Tone::Plain, children});
    }
    film.Shot({panel}, caption);
    tones.clear();
  };
  picture("Each edge holds a run of letters; * ends a word.");
  for (const std::string& word : script.words) {
    const std::string call = "insert(" + word + ")";
    int node = 0;
    for (std::size_t pos = 0; pos < word.size();) {
      const int ch = slot(node, word[pos]);
      const std::string rest = word.substr(pos);
      if (ch < 0) {  // no edge starts with this letter: the rest is one new edge
        const int fresh = add(rest, true);
        slot(node, word[pos]) = fresh;
        tones[fresh] = Tone::Change;
        picture(call + ": no '" + word[pos] + "' edge, so a new one.");
        break;
      }
      ++film.Count("edges");
      std::size_t i = 0;
      while (i < at(ch).label.size() && i < rest.size() && rest[i] == at(ch).label[i]) ++i;
      if (i == at(ch).label.size()) {  // the whole edge matches: go down it
        pos += i;
        node = ch;
        tones[ch] = Tone::Look;
        if (pos == word.size()) {
          const bool again = at(ch).word;
          at(ch).word = true;
          tones[ch] = again ? Tone::Done : Tone::Change;
          picture(call + (again ? ": already a word; no change." : ": ends here; now a word."));
        }
        continue;
      }
      // it leaves the edge partway: a new node at the split, the old one hangs below
      const std::string head = at(ch).label.substr(0, i);
      const int split = add(head, false);
      slot(node, word[pos]) = split;
      at(ch).label = at(ch).label.substr(i);
      slot(split, at(ch).label[0]) = ch;
      pos += i;
      if (pos == word.size()) at(split).word = true;
      else {
        const int fresh = add(word.substr(pos), true);
        slot(split, word[pos]) = fresh;
      }
      tones[split] = Tone::Change;
      if (pos < word.size()) tones[slot(split, word[pos])] = Tone::Change;
      ++film.Count("splits");
      picture(call + ": split after " + Quoted(head) + ".");
      break;
    }
  }
  std::string out;
  const std::function<void(int, int)> display = [&](int node, int depth) {
    for (int ch : at(node).child) {
      if (ch < 0) continue;
      out += std::string(static_cast<std::size_t>(depth) * 2, ' ') + at(ch).label + (at(ch).word ? " *" : "") + "\n";
      display(ch, depth + 1);
    }
  };
  display(0, 0);
  for (const std::string& word : script.queries) {
    const std::string call = "search(" + word + ")";
    int node = 0;
    bool found = true;
    for (std::size_t pos = 0; pos < word.size() && found;) {
      const int ch = slot(node, word[pos]);
      if (ch < 0 || word.compare(pos, at(ch).label.size(), at(ch).label) != 0) {
        found = false;
        if (ch >= 0) tones[ch] = Tone::Look;
        picture(call + (ch < 0 ? ": no edge for '" + std::string(1, word[pos]) + "'; not there."
                               : ": leaves this edge; not there."));
        break;
      }
      pos += at(ch).label.size();
      node = ch;
      tones[ch] = Tone::Look;
    }
    if (found) {
      found = at(node).word;
      tones[node] = found ? Tone::Done : Tone::Look;
      picture(call + (found ? ": found, and marked a word." : ": the letters are there, no *."));
    }
    out += word + " " + S(found) + "\n";
  }
  picture("Done: " + S(static_cast<int>(script.words.size())) + " words on " + S(static_cast<int>(nodes.size()) - 1) +
          " edges.");
  if (printed) *printed = out;
  return film.Take();
}

// ---- rope: a long string kept as a tree of short pieces ----

RopeScript MakeRopeScript(const std::vector<int>& input) {
  static const std::vector<std::vector<std::string>> words{{"the ", "a ", "one ", "my ", "our "},
                                                           {"big ", "red ", "old ", "shy ", "odd "},
                                                           {"fox", "cat", "owl", "dog", "yak"},
                                                           {"very ", "tiny ", "calm ", "wild "}};
  auto rng = Seeded(input);
  std::vector<std::string> picked;
  for (const auto& choices : words) picked.push_back(choices[rng() % choices.size()]);
  RopeScript script;
  script.pieces = {picked[0], picked[1], picked[2]};
  const int length = static_cast<int>(picked[0].size() + picked[1].size() + picked[2].size());
  script.at = static_cast<int>(rng() % static_cast<unsigned>(length));
  script.inserted = picked[3];
  script.insert_at = static_cast<int>(picked[0].size());  // "the very big fox"
  // a few letters from anywhere, so the cuts mostly fall inside a leaf and split it
  const int total = length + static_cast<int>(picked[3].size());
  script.erase_at = static_cast<int>(rng() % static_cast<unsigned>(total - 2));
  script.erase_length = std::min(2 + static_cast<int>(rng() % 3), total - script.erase_at);
  return script;
}

Trace FilmRope(const RopeScript& script, std::string* printed) {
  struct Node {
    int left = -1, right = -1;
    bool leaf = false;
    std::string text = {};
    int weight = 0;  // a leaf: its length; inside: the length of the left side
  };
  Film film;
  std::vector<Node> nodes;
  const auto at = [&](int k) -> Node& { return nodes[static_cast<std::size_t>(k)]; };
  const auto leaf = [&](const std::string& s) {
    nodes.push_back({-1, -1, true, s, static_cast<int>(s.size())});
    return static_cast<int>(nodes.size()) - 1;
  };
  const std::function<int(int)> length = [&](int r) {
    return r < 0 ? 0 : at(r).leaf ? at(r).weight : at(r).weight + length(at(r).right);
  };
  const auto concat = [&](int a, int b) {
    if (a < 0) return b;
    if (b < 0) return a;
    nodes.push_back({a, b, false, "", length(a)});
    ++film.Count("concats");
    return static_cast<int>(nodes.size()) - 1;
  };
  const std::function<std::string(int)> text = [&](int r) -> std::string {
    return r < 0 ? "" : at(r).leaf ? at(r).text : text(at(r).left) + text(at(r).right);
  };
  std::map<int, Tone> tones;
  int lit = -1;  // the character charAt is after, lit in the text
  const auto shown = [](std::string s) {  // spaces drawn as _, so a leaf shows where it ends
    std::replace(s.begin(), s.end(), ' ', '_');
    return s;
  };
  // ropes side by side, each with a title; an empty one is left out, so the rest fit beside each other
  const auto picture = [&](const std::vector<std::pair<int, std::string>>& all, const std::string& caption) {
    std::vector<std::pair<int, std::string>> ropes;
    for (const auto& rope : all)
      if (rope.first >= 0 || all.size() == 1) ropes.push_back(rope);
    std::vector<Panel> panels;
    std::string whole;
    for (const auto& [root, title] : ropes) {
      TreePanel panel{title, {}, root};
      for (int k = 0; k < static_cast<int>(nodes.size()); ++k) {
        const Node& n = at(k);
        const std::vector<int> children = n.leaf ? std::vector<int>{} : std::vector<int>{n.left, n.right};
        panel.nodes.push_back(
            {n.leaf ? shown(n.text) : S(n.weight), tones.count(k) ? tones[k] : Tone::Plain, children});
      }
      panels.push_back(panel);
      whole += text(root);
    }
    GridPanel row;  // the whole text, under a single rope; pieces sit side by side without it
    row.cells.emplace_back();
    for (int i = 0; i < static_cast<int>(whole.size()); ++i)
      row.cells.back().push_back(
          {std::string(1, whole[static_cast<std::size_t>(i)] == ' ' ? '_' : whole[static_cast<std::size_t>(i)]),
           i == lit ? Tone::Mark : Tone::Plain});
    if (ropes.size() == 1) panels.push_back(row);
    film.Shot(panels, caption);
    tones.clear();
    lit = -1;
  };
  std::string out;
  int r = leaf(script.pieces[0]);
  picture({{r, ""}}, "Leaves hold text; _ is a space.");
  for (std::size_t k = 1; k < script.pieces.size(); ++k) {
    r = concat(r, leaf(script.pieces[k]));
    tones[r] = Tone::Change;
    picture({{r, ""}}, k == 1 ? "concat: a new node over both, weight " + S(at(r).weight) + "."
                              : "concat again: weight = the left's length, " + S(at(r).weight) + ".");
  }
  out += text(r) + "\n" + S(length(r)) + "\n";
  // charAt(): left if the index is under the weight, else right with the weight taken off
  int i = script.at, node = r;
  while (!at(node).leaf) {
    tones[node] = Tone::Look;
    const bool left = i < at(node).weight;
    const std::string said = "charAt(" + S(script.at) + "): " + S(i) + (left ? " < " : " >= ") + S(at(node).weight);
    if (left) {
      picture({{r, ""}}, said + ", go left.");
      node = at(node).left;
    } else {
      picture({{r, ""}}, said + ", go right with " + S(i - at(node).weight) + ".");
      i -= at(node).weight;
      node = at(node).right;
    }
  }
  const char found = at(node).text[static_cast<std::size_t>(i)];
  tones[node] = Tone::Done;
  lit = script.at;
  picture({{r, ""}},
          "Leaf " + Quoted(shown(at(node).text)) + ": index " + S(i) + " is '" + (found == ' ' ? '_' : found) + "'.");
  out += std::string(1, found) + "\n";
  // split(): cut a rope at index i into what comes before and what comes after
  const std::function<std::pair<int, int>(int, int)> split = [&](int rope, int cut) -> std::pair<int, int> {
    if (rope < 0) return {-1, -1};
    if (at(rope).leaf) {
      if (cut <= 0) return {-1, rope};
      if (cut >= at(rope).weight) return {rope, -1};
      const std::string whole = at(rope).text;
      const int a = leaf(whole.substr(0, static_cast<std::size_t>(cut)));
      const int b = leaf(whole.substr(static_cast<std::size_t>(cut)));
      return {a, b};
    }
    const int left = at(rope).left, right = at(rope).right, weight = at(rope).weight;
    if (cut < weight) {
      const auto [a, b] = split(left, cut);
      return {a, concat(b, right)};
    }
    const auto [a, b] = split(right, cut - weight);
    return {concat(left, a), b};
  };
  {  // insert(): split, then join the left part, the new leaf and the right part
    const auto [a, b] = split(r, script.insert_at);
    picture({{a, "before " + S(script.insert_at)}, {b, "from " + S(script.insert_at)}},
            a < 0   ? "insert: at the start, so nothing goes before it."
            : b < 0 ? "insert: at the end, so nothing comes after it."
                    : "insert: split at " + S(script.insert_at) + ".");
    const int piece = leaf(script.inserted);
    r = concat(concat(a, piece), b);
    tones[piece] = Tone::Change;
    picture({{r, ""}}, "insert: join the left, " + Quoted(shown(script.inserted)) + ", and the right.");
    out += text(r) + "\n";
  }
  {  // erase(): split twice and drop the middle
    const auto [a, b] = split(r, script.erase_at);
    const auto [middle, c] = split(b, script.erase_length);
    tones[middle] = Tone::Dim;
    picture({{a, "keep"}, {middle, "drop"}, {c, "keep"}},
            middle < 0 ? "erase: nothing from " + S(script.erase_at) + " on to drop."
                       : "erase: split at " + S(script.erase_at) + ", then " + S(script.erase_length) + " on.");
    r = concat(a, c);
    tones[r] = Tone::Change;
    picture({{r, ""}}, "erase: join what is kept.");
    out += text(r) + "\n";
  }
  const std::function<std::string(int)> shape = [&](int k) -> std::string {
    if (k < 0) return "";
    return at(k).leaf ? Quoted(at(k).text)
                      : "(" + S(at(k).weight) + " " + shape(at(k).left) + " " + shape(at(k).right) + ")";
  };
  out += shape(r) + "\n";
  picture({{r, ""}}, "Done: " + Quoted(text(r)) + ", never copied whole.");
  if (printed) *printed = out;
  return film.Take();
}

Trace RecordPatricia(std::vector<int> input) { return FilmPatricia(MakeWordScript(input)); }
Trace RecordRope(std::vector<int> input) { return FilmRope(MakeRopeScript(input)); }

}  // namespace algoviz
