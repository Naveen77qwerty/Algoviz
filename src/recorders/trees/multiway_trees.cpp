#include "recorders/trees/multiway_trees.hpp"

#include <algorithm>
#include <functional>
#include <map>
#include <string>

#include "recorders/film.hpp"

namespace algoviz {
namespace {

std::string S(int v) { return std::to_string(v); }

// `count` distinct two-digit values from the input, in its order.
std::vector<int> Keys(const std::vector<int>& input, std::size_t count) {
  std::vector<int> out;
  for (std::size_t k = 0; out.size() < count; ++k) {
    int v = 10 + (input[k % input.size()] % 90 + 90) % 90;
    while (std::find(out.begin(), out.end(), v) != out.end()) v = 10 + (v - 9) % 90;
    out.push_back(v);
  }
  return out;
}

int Index(const std::vector<int>& keys, std::vector<int>::const_iterator at) {
  return static_cast<int>(at - keys.begin());
}

// Nodes with several keys each. A node taken out of the tree stays here, unlinked.
struct Pool {
  struct Node {
    std::vector<int> keys = {};
    std::vector<int> kids = {};  // empty in a leaf
    bool leaf = true;
    int next = -1;  // the next leaf, in a B+ tree
  };
  std::vector<Node> nodes;
  int root = -1;

  int Add(bool leaf) {
    nodes.push_back({{}, {}, leaf, -1});
    return static_cast<int>(nodes.size()) - 1;
  }
  Node& N(int k) { return nodes[static_cast<std::size_t>(k)]; }
  static std::string Label(const Node& node) {
    std::string out;
    for (int key : node.keys) out += (out.empty() ? "" : "·") + S(key);  // a space is between nodes
    return out;
  }
  TreePanel Draw(const std::map<int, Tone>& tones, const std::string& title = "") const {
    TreePanel panel{title, {}, root};
    for (int k = 0; k < static_cast<int>(nodes.size()); ++k) {
      const auto found = tones.find(k);
      const Node& node = nodes[static_cast<std::size_t>(k)];
      panel.nodes.push_back({Label(node), found == tones.end() ? Tone::Plain : found->second, node.kids});
    }
    return panel;
  }
  void Write(int k, std::vector<int>& out) {
    out.push_back(static_cast<int>(N(k).keys.size()));
    out.insert(out.end(), N(k).keys.begin(), N(k).keys.end());
    for (int kid : N(k).kids) Write(kid, out);
  }
};

}  // namespace

// ---- B-tree: every node but the root holds 2 to 5 keys; full nodes split on the way down ----

BTreeScript MakeBTreeScript(const std::vector<int>& input) {
  auto rng = Seeded(input);
  BTreeScript script;
  script.keys = Keys(input, static_cast<std::size_t>(Sized(input, 7, 12)));
  std::vector<int> built;
  FilmBTree(script, &built);
  script.removed = {built[1]};  // the root's first key: deleting it inside the tree is the hard case
  while (script.removed.size() < 3) {
    const int key = script.keys[rng() % script.keys.size()];
    if (std::find(script.removed.begin(), script.removed.end(), key) == script.removed.end())
      script.removed.push_back(key);
  }
  return script;
}

Trace FilmBTree(const BTreeScript& script, std::vector<int>* out, std::string* printed) {
  constexpr std::size_t kT = 3;  // the minimum degree, T in the C
  Film film;
  Pool p;
  std::map<int, Tone> tones;
  std::vector<int> path;  // nodes passed on the way down, lit in the next picture
  const auto picture = [&](const std::string& caption) {
    for (int k : path) tones.emplace(k, Tone::Look);
    path.clear();
    film.Shot({p.Draw(tones)}, caption);
    tones.clear();
  };
  // splitChild(): the full child's middle key moves up, its back half becomes a new sibling
  const auto split = [&](int parent, int index) {
    const int child = p.N(parent).kids[static_cast<std::size_t>(index)];
    const int sibling = p.Add(p.N(child).leaf);
    Pool::Node& c = p.N(child);
    Pool::Node& s = p.N(sibling);
    s.keys.assign(c.keys.begin() + kT, c.keys.end());
    if (!c.leaf) {
      s.kids.assign(c.kids.begin() + kT, c.kids.end());
      c.kids.resize(kT);
    }
    const int up = c.keys[kT - 1];
    c.keys.resize(kT - 1);
    Pool::Node& par = p.N(parent);
    par.kids.insert(par.kids.begin() + index + 1, sibling);
    par.keys.insert(par.keys.begin() + index, up);
    ++film.Count("splits");
    return up;
  };
  std::string call, said;  // said: what deleteKey prints
  const std::function<void(int, int)> insert_non_full = [&](int node, int key) {
    auto& keys = p.N(node).keys;
    int i = Index(keys, std::upper_bound(keys.begin(), keys.end(), key));
    if (p.N(node).leaf) {
      keys.insert(keys.begin() + i, key);
      tones[node] = Tone::Change;
      picture(call + ": into this leaf.");
      return;
    }
    path.push_back(node);
    if (p.N(p.N(node).kids[static_cast<std::size_t>(i)]).keys.size() == 2 * kT - 1) {
      const int up = split(node, i);
      tones[node] = Tone::Change;
      picture(call + ": a full child splits; " + S(up) + " moves up.");
      if (p.N(node).keys[static_cast<std::size_t>(i)] < key) ++i;
    }
    insert_non_full(p.N(node).kids[static_cast<std::size_t>(i)], key);
  };
  picture("An empty B-tree: 2 to 5 keys a node, root aside.");
  for (int key : script.keys) {
    call = "insert(" + S(key) + ")";
    if (p.root < 0) {
      p.root = p.Add(true);
      p.N(p.root).keys = {key};
      tones[p.root] = Tone::Change;
      picture(call + ": the first key, in a new root.");
    } else if (p.N(p.root).keys.size() == 2 * kT - 1) {  // the only way the tree grows taller
      const int top = p.Add(false);
      p.N(top).kids = {p.root};
      p.root = top;
      const int up = split(top, 0);
      tones[top] = Tone::Change;
      picture(call + ": the root is full; " + S(up) + " goes on top.");
      insert_non_full(p.N(top).kids[p.N(top).keys[0] < key ? 1 : 0], key);
    } else {
      insert_non_full(p.root, key);
    }
  }
  // merge(): child, the key between, and the sibling after it become one node
  const auto merge = [&](int node, int index) {
    const auto at = static_cast<std::size_t>(index);
    Pool::Node& n = p.N(node);
    Pool::Node& child = p.N(n.kids[at]);
    Pool::Node& sibling = p.N(n.kids[at + 1]);
    child.keys.push_back(n.keys[at]);
    child.keys.insert(child.keys.end(), sibling.keys.begin(), sibling.keys.end());
    if (!child.leaf) child.kids.insert(child.kids.end(), sibling.kids.begin(), sibling.kids.end());
    n.keys.erase(n.keys.begin() + index);
    n.kids.erase(n.kids.begin() + index + 1);
    ++film.Count("merges");
    tones[n.kids[at]] = Tone::Change;
  };
  // fill(): give children[index] a third key before going into it
  const auto fill = [&](int node, int index) {
    Pool::Node& n = p.N(node);
    const auto at = static_cast<std::size_t>(index);
    const int count = static_cast<int>(n.keys.size());
    if (index != 0 && p.N(n.kids[at - 1]).keys.size() >= kT) {  // borrowFromPrev()
      Pool::Node& child = p.N(n.kids[at]);
      Pool::Node& sibling = p.N(n.kids[at - 1]);
      child.keys.insert(child.keys.begin(), n.keys[at - 1]);
      if (!child.leaf) {
        child.kids.insert(child.kids.begin(), sibling.kids.back());
        sibling.kids.pop_back();
      }
      n.keys[at - 1] = sibling.keys.back();
      sibling.keys.pop_back();
      ++film.Count("borrows");
      tones[n.kids[at]] = Tone::Change;
      picture("Too thin to go into: borrow from the left.");
    } else if (index != count && p.N(n.kids[at + 1]).keys.size() >= kT) {  // borrowFromNext()
      Pool::Node& child = p.N(n.kids[at]);
      Pool::Node& sibling = p.N(n.kids[at + 1]);
      child.keys.push_back(n.keys[at]);
      if (!child.leaf) {
        child.kids.push_back(sibling.kids.front());
        sibling.kids.erase(sibling.kids.begin());
      }
      n.keys[at] = sibling.keys.front();
      sibling.keys.erase(sibling.keys.begin());
      ++film.Count("borrows");
      tones[n.kids[at]] = Tone::Change;
      picture("Too thin to go into: borrow from the right.");
    } else {
      merge(node, index != count ? index : index - 1);
      picture(std::string("Too thin to go into: merge with the ") + (index != count ? "right." : "left."));
    }
  };
  const std::function<void(int, int)> remove = [&](int node, int key) {
    auto& keys = p.N(node).keys;
    const int index = Index(keys, std::lower_bound(keys.begin(), keys.end(), key));
    const auto at = static_cast<std::size_t>(index);
    if (index < static_cast<int>(keys.size()) && keys[at] == key) {
      if (p.N(node).leaf) {  // removeFromLeaf()
        keys.erase(keys.begin() + index);
        tones[node] = Tone::Change;
        picture(S(key) + " is in a leaf, so it just goes.");
        return;
      }
      // removeFromNonLeaf(): a neighbour from a child with a key to spare, else merge the two
      const int left = p.N(node).kids[at], right = p.N(node).kids[at + 1];
      if (p.N(left).keys.size() >= kT || p.N(right).keys.size() >= kT) {
        const bool before = p.N(left).keys.size() >= kT;
        int leaf = before ? left : right;
        while (!p.N(leaf).leaf) leaf = before ? p.N(leaf).kids.back() : p.N(leaf).kids.front();
        const int with = before ? p.N(leaf).keys.back() : p.N(leaf).keys.front();
        p.N(node).keys[at] = with;
        tones[node] = Tone::Change;
        picture(S(key) + ": " + (before ? "predecessor " : "successor ") + S(with) + " takes its place.");
        remove(before ? left : right, with);
      } else {
        merge(node, index);
        picture(S(key) + ": both sides are thin, so they merge.");
        remove(p.N(node).kids[at], key);
      }
      return;
    }
    if (p.N(node).leaf) {  // not found
      said += "Key " + S(key) + " not found\n";
      tones[node] = Tone::Look;
      picture("Not in this leaf: it prints \"Key " + S(key) + " not found\".");
      return;
    }
    const bool last = index == static_cast<int>(keys.size());
    path.push_back(node);
    if (p.N(p.N(node).kids[at]).keys.size() < kT) fill(node, index);
    // a merge with the left sibling moves the last child down one place
    remove(p.N(node).kids[last && index > static_cast<int>(p.N(node).keys.size()) ? at - 1 : at], key);
  };
  for (int key : script.removed) {
    if (p.root < 0) {
      said += "Tree is empty\n";
      picture("deleteKey(" + S(key) + "): no tree, so \"Tree is empty\".");
      continue;
    }
    tones[p.root] = Tone::Look;
    picture("deleteKey(" + S(key) + "): start at the root.");
    remove(p.root, key);
    if (p.N(p.root).keys.empty()) {
      p.root = p.N(p.root).leaf ? -1 : p.N(p.root).kids[0];
      picture("The root emptied: the tree is a level shorter.");
    }
  }
  std::vector<int> result;
  if (p.root < 0) {
    picture("Done: the tree is empty.");
  } else {
    p.Write(p.root, result);
    int depth = 1, keys = 0;
    for (int k = p.root; !p.N(k).leaf; k = p.N(k).kids[0]) ++depth;
    for (std::size_t at = 0; at < result.size(); at += static_cast<std::size_t>(result[at]) + 1) keys += result[at];
    picture("Done: " + S(keys) + (keys == 1 ? " key" : " keys") + "; every leaf is on level " + S(depth) + ".");
  }
  if (out) *out = result;
  if (printed) *printed = said;
  return film.Take();
}

// ---- B+ tree: keys live in the leaves, which are chained; inner nodes only point the way ----

BPlusScript MakeBPlusScript(const std::vector<int>& input) {
  auto rng = Seeded(input);
  BPlusScript script;
  script.keys = Keys(input, static_cast<std::size_t>(Sized(input, 6, 10)) + 1);
  const int absent = script.keys.back();  // one more than needed, never inserted
  script.keys.pop_back();
  script.searched = {script.keys[rng() % script.keys.size()], absent};
  std::vector<int> sorted = script.keys;
  std::sort(sorted.begin(), sorted.end());
  script.low = sorted[sorted.size() / 4];
  script.high = sorted[sorted.size() * 3 / 4];
  return script;
}

Trace FilmBPlusTree(const BPlusScript& script, std::vector<int>* out) {
  constexpr std::size_t kOrder = 4;  // ORDER in the C: a node splits when it reaches 4 keys
  Film film;
  Pool p;
  std::map<int, Tone> tones;
  std::vector<int> path;
  std::vector<int> printed;  // what rangeQuery has printed, shown while it runs
  bool ranging = false;
  const auto chain = [&] {
    std::vector<int> leaves;
    if (p.root < 0) return leaves;
    int leaf = p.root;
    while (!p.N(leaf).leaf) leaf = p.N(leaf).kids[0];
    for (; leaf >= 0; leaf = p.N(leaf).next) leaves.push_back(leaf);
    return leaves;
  };
  const auto picture = [&](const std::string& caption) {
    for (int k : path) tones.emplace(k, Tone::Look);
    path.clear();
    std::vector<Panel> panels{p.Draw(tones)};
    ListPanel leaves;
    leaves.title = "the leaves, chained by next";
    for (int leaf : chain()) {
      const auto found = tones.find(leaf);
      leaves.nodes.push_back({Pool::Label(p.N(leaf)), found == tones.end() ? Tone::Plain : found->second, ""});
    }
    if (!leaves.nodes.empty()) panels.push_back(leaves);
    if (ranging) {
      GridPanel row;
      row.rows = {"printed"};
      row.cells.emplace_back();
      for (int v : printed) row.cells.back().push_back({S(v), Tone::Done});
      panels.push_back(row);
    }
    film.Shot(panels, caption);
    tones.clear();
  };
  const auto find_leaf = [&](int key) {  // findLeaf(): first key bigger than this one says where
    int at = p.root;
    while (!p.N(at).leaf) {
      path.push_back(at);
      const auto& keys = p.N(at).keys;
      at = p.N(at).kids[static_cast<std::size_t>(Index(keys, std::upper_bound(keys.begin(), keys.end(), key)))];
    }
    return at;
  };
  std::string call, pending;  // pending: said once the new node is linked in, so it shows
  const std::function<bool(int, int, int&, int&)> insert = [&](int node, int key, int& up, int& right) {
    auto& keys = p.N(node).keys;
    const int i = Index(keys, std::upper_bound(keys.begin(), keys.end(), key));
    if (p.N(node).leaf) {
      keys.insert(keys.begin() + i, key);
      tones[node] = Tone::Change;
      if (keys.size() < kOrder) {
        picture(call + ": into its leaf.");
        return false;
      }
      // splitLeaf(): the back half moves to a new leaf after this one; its first key is copied up
      right = p.Add(true);
      Pool::Node& leaf = p.N(node);
      p.N(right).keys.assign(leaf.keys.begin() + 2, leaf.keys.end());
      leaf.keys.resize(2);
      p.N(right).next = leaf.next;
      leaf.next = right;
      up = p.N(right).keys[0];
      tones[right] = Tone::Change;
      ++film.Count("splits");
      pending = call + ": 4 keys is too many; " + S(up) + " is copied up.";
      return true;
    }
    path.push_back(node);
    int child_up = 0, child_right = 0;
    if (!insert(p.N(node).kids[static_cast<std::size_t>(i)], key, child_up, child_right)) return false;
    p.N(node).keys.insert(p.N(node).keys.begin() + i, child_up);  // insertIntoNode()
    p.N(node).kids.insert(p.N(node).kids.begin() + i + 1, child_right);
    tones[node] = Tone::Change;
    picture(pending);
    if (p.N(node).keys.size() < kOrder) return false;
    // splitInternal(): the middle key moves up and is kept in neither half
    right = p.Add(false);
    Pool::Node& inner = p.N(node);
    up = inner.keys[2];
    p.N(right).keys.assign(inner.keys.begin() + 3, inner.keys.end());
    p.N(right).kids.assign(inner.kids.begin() + 3, inner.kids.end());
    inner.keys.resize(2);
    inner.kids.resize(3);
    tones[node] = tones[right] = Tone::Change;
    ++film.Count("splits");
    pending = "That makes 4 here too: split, and " + S(up) + " moves up.";
    return true;
  };
  picture("An empty B+ tree: up to 3 keys a node.");
  for (int key : script.keys) {
    call = "insert(" + S(key) + ")";
    if (p.root < 0) {
      p.root = p.Add(true);
      p.N(p.root).keys = {key};
      tones[p.root] = Tone::Change;
      picture(call + ": the first key, in a new root.");
      continue;
    }
    int up = 0, right = 0;
    if (!insert(p.root, key, up, right)) continue;
    const int top = p.Add(false);
    p.N(top).keys = {up};
    p.N(top).kids = {p.root, right};
    p.root = top;
    picture(pending);
    tones[top] = Tone::Change;
    picture("A new root above: the tree is a level taller.");
  }
  std::vector<int> result;
  p.Write(p.root, result);
  for (int key : script.searched) {
    const int leaf = find_leaf(key);
    const auto& keys = p.N(leaf).keys;
    const bool found = std::find(keys.begin(), keys.end(), key) != keys.end();
    tones[leaf] = found ? Tone::Done : Tone::Look;
    result.push_back(found);
    picture("search(" + S(key) + "): down to its leaf; " + (found ? "there." : "not there."));
  }
  for (int leaf : chain()) result.insert(result.end(), p.N(leaf).keys.begin(), p.N(leaf).keys.end());
  // rangeQuery(): one trip down to where low would be, then along the chain to its very end
  ranging = true;
  const std::string range = "rangeQuery(" + S(script.low) + ", " + S(script.high) + ")";
  bool first = true;
  for (int leaf = find_leaf(script.low); leaf >= 0; leaf = p.N(leaf).next) {
    int count = 0;
    for (int key : p.N(leaf).keys)
      if (key >= script.low && key <= script.high) {
        printed.push_back(key);
        ++count;
      }
    tones[leaf] = Tone::Mark;
    const std::string took = count ? S(count) + " in range." : "none in range";
    picture(first ? range + ": first leaf, " + took + (count ? "" : ".")
                  : "Next leaf along: " + took + (count ? "" : ", but it walks on."));
    first = false;
  }
  result.insert(result.end(), printed.begin(), printed.end());
  picture("Done: the chain ends; " + S(static_cast<int>(printed.size())) + " keys printed.");
  if (out) *out = result;
  return film.Take();
}

Trace RecordBTree(std::vector<int> input) { return FilmBTree(MakeBTreeScript(input)); }
Trace RecordBPlusTree(std::vector<int> input) { return FilmBPlusTree(MakeBPlusScript(input)); }

}  // namespace algoviz
