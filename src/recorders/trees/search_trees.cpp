#include "recorders/trees/search_trees.hpp"

#include <algorithm>
#include <functional>
#include <map>
#include <string>

#include "recorders/film.hpp"
#include "recorders/graphs/tree_walks.hpp"

namespace algoviz {
namespace {

std::string S(int v) { return std::to_string(v); }
template <class V>
decltype(auto) At(V& v, int k) { return v[static_cast<std::size_t>(k)]; }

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

// A binary tree kept in arrays. A removed node stays in them, but nothing links to it.
struct Bin {
  std::vector<int> value, left, right;
  int root = -1;

  int Add(int v) {
    value.push_back(v);
    left.push_back(-1);
    right.push_back(-1);
    return static_cast<int>(value.size()) - 1;
  }
  int V(int k) const { return At(value, k); }
  int& L(int k) { return At(left, k); }
  int& R(int k) { return At(right, k); }
  // the link a node hangs from: the root, or its parent's left or right
  int& Slot(int parent, bool is_left) { return parent < 0 ? root : is_left ? L(parent) : R(parent); }
  int Height(int k) const { return k < 0 ? 0 : 1 + std::max(Height(At(left, k)), Height(At(right, k))); }
  void Preorder(int k, std::vector<int>& out) const {
    if (k < 0) return;
    out.push_back(V(k));
    Preorder(At(left, k), out);
    Preorder(At(right, k), out);
  }
  TreePanel Draw(std::map<int, Tone>& tones) const {
    TreePanel panel{"", {}, root};
    for (int k = 0; k < static_cast<int>(value.size()); ++k) {
      std::vector<int> children;
      if (At(left, k) >= 0 || At(right, k) >= 0) children = {At(left, k), At(right, k)};
      panel.nodes.push_back({S(V(k)), tones.count(k) ? tones[k] : Tone::Plain, children});
    }
    tones.clear();
    return panel;
  }
};

std::string Side(bool is_left) { return is_left ? "left" : "right"; }

}  // namespace

TreeScript MakeTreeScript(const std::vector<int>& input) {
  auto rng = Seeded(input);
  TreeScript script;
  script.keys = Keys(input, static_cast<std::size_t>(Sized(input, 6, 10)) + 1);
  const int absent = script.keys.back();  // one more than needed, so it is never inserted
  script.keys.pop_back();
  // three rising keys first, so the balanced trees have to rotate early on
  std::sort(script.keys.begin(), script.keys.begin() + 3);
  // the plain search tree is never rebalanced, and a 50 by 15 pane draws 8 levels of it
  std::vector<int> kept;
  for (int key : script.keys) {
    kept.push_back(key);
    if (LastLevel(kept) > 8) kept.pop_back();
  }
  script.keys = kept;
  script.searched = {script.keys[rng() % script.keys.size()], absent};
  script.removed = {script.keys[0], script.keys[rng() % (script.keys.size() - 1) + 1]};
  return script;
}

// ---- binary search tree: smaller to the left, bigger to the right, never rebalanced ----

Trace FilmBst(const TreeScript& script, std::vector<int>* out) {
  Film film;
  Bin t;
  std::map<int, Tone> tones;
  const auto picture = [&](const std::string& caption) { film.Shot({t.Draw(tones)}, caption); };
  // one step down from `node` toward `key`, shown; returns whether it went left
  const auto step = [&](const std::string& call, int node, int key) {
    const bool is_left = key < t.V(node);
    ++film.Count("compares");
    tones[node] = Tone::Look;
    picture(call + ": " + S(key) + (is_left ? " < " : " > ") + S(t.V(node)) + ", go " + Side(is_left) + ".");
    return is_left;
  };
  picture("An empty binary search tree.");
  for (int key : script.keys) {
    const std::string call = "insert(" + S(key) + ")";
    int parent = -1;
    bool is_left = false;
    int at = t.root;
    for (; at >= 0 && t.V(at) != key; at = is_left ? t.L(at) : t.R(at)) {
      is_left = step(call, at, key);
      parent = at;
    }
    if (at >= 0) {  // the C has no place for an equal key, so it drops it
      tones[at] = Tone::Done;
      picture(call + ": already in the tree, so dropped.");
      continue;
    }
    const int node = t.Add(key);
    t.Slot(parent, is_left) = node;
    tones[node] = Tone::Change;
    picture(parent < 0 ? call + ": the first key is the root."
                       : call + ": it hangs " + Side(is_left) + " of " + S(t.V(parent)) + ".");
  }
  std::vector<int> found;
  for (int key : script.searched) {
    const std::string call = "search(" + S(key) + ")";
    int at = t.root, last = -1;
    while (at >= 0 && t.V(at) != key) {
      last = at;
      at = step(call, at, key) ? t.L(at) : t.R(at);
    }
    found.push_back(at >= 0);
    if (at >= 0) {
      tones[at] = Tone::Done;
      picture(call + ": found it.");
    } else if (last < 0) {
      picture(call + ": the tree is empty.");
    } else {
      tones[last] = Tone::Look;
      picture(call + ": no child there; not in the tree.");
    }
  }
  // delete() as the C has it: a node with a right side takes its successor's value, one with only
  // a left side its predecessor's, and that one is then deleted from below
  const std::function<void(int, bool, int)> remove = [&](int parent, bool is_left, int key) {
    const int node = t.Slot(parent, is_left);
    const std::string call = "delete(" + S(key) + ")";
    if (node < 0) {
      picture(call + (parent < 0 ? ": the tree is empty." : ": not in the tree; nothing changes."));
      return;
    }
    if (key != t.V(node)) {
      remove(node, step(call, node, key), key);
      return;
    }
    if (t.L(node) < 0 && t.R(node) < 0) {
      tones[node] = Tone::Change;
      picture(call + ": a leaf, so it just goes.");
      t.Slot(parent, is_left) = -1;
      picture(call + ": gone.");
      return;
    }
    const bool right = t.R(node) >= 0;
    int next = right ? t.R(node) : t.L(node);
    while ((right ? t.L(next) : t.R(next)) >= 0) next = right ? t.L(next) : t.R(next);
    tones[node] = Tone::Mark;
    tones[next] = Tone::Look;
    picture(call + ": " + (right ? "its successor is " : "its predecessor is ") + S(t.V(next)) + ".");
    At(t.value, node) = t.V(next);
    tones[node] = Tone::Change;
    picture(S(t.V(next)) + " is copied up; now delete the old one.");
    remove(node, !right, t.V(next));
  };
  for (int key : script.removed) remove(-1, false, key);
  std::vector<int> result;
  t.Preorder(t.root, result);
  result.insert(result.end(), found.begin(), found.end());
  if (t.root < 0) {  // findMin and findMax print "Tree is empty" and return -1
    result.insert(result.end(), {-1, -1, 0});
    picture("Done: the tree is empty.");
  } else {
    int low = t.root, high = t.root;
    while (t.L(low) >= 0) low = t.L(low);
    while (t.R(high) >= 0) high = t.R(high);
    result.insert(result.end(), {t.V(low), t.V(high), t.Height(t.root)});
    tones[low] = tones[high] = Tone::Done;
    picture("Done: height " + S(t.Height(t.root)) + "; smallest " + S(t.V(low)) + ", largest " + S(t.V(high)) + ".");
  }
  if (out) *out = result;
  return film.Take();
}

// ---- AVL: after each change, any node two levels lopsided is rotated back ----

Trace FilmAvl(const TreeScript& script, std::vector<int>* out) {
  Film film;
  Bin t;
  std::vector<int> height;  // cached, as the C keeps it
  std::map<int, Tone> tones;
  std::vector<int> path;  // the nodes passed on the way down, shown with the next picture
  const auto picture = [&](const std::string& caption) {
    for (int k : path)
      if (!tones.count(k)) tones[k] = Tone::Look;
    path.clear();
    film.Shot({t.Draw(tones)}, caption);
  };
  const auto h = [&](int k) { return k < 0 ? 0 : At(height, k); };
  const auto update = [&](int k) { At(height, k) = 1 + std::max(h(t.L(k)), h(t.R(k))); };
  const auto balance = [&](int k) { return k < 0 ? 0 : h(t.L(k)) - h(t.R(k)); };
  const auto rotate = [&](int parent, bool is_left, bool to_right) {
    const int y = t.Slot(parent, is_left);
    const int x = to_right ? t.L(y) : t.R(y);
    const int middle = to_right ? t.R(x) : t.L(x);
    (to_right ? t.R(x) : t.L(x)) = y;
    (to_right ? t.L(y) : t.R(y)) = middle;
    update(y);
    update(x);
    t.Slot(parent, is_left) = x;
    ++film.Count("rotations");
  };
  // rebalance() on the node hanging from this link
  const auto rebalance = [&](int parent, bool is_left) {
    const int node = t.Slot(parent, is_left);
    update(node);
    const int b = balance(node);
    if (b >= -1 && b <= 1) return;
    const bool heavy_left = b > 1;
    const int child = heavy_left ? t.L(node) : t.R(node);
    const std::string leans = S(t.V(node)) + " leans " + Side(heavy_left);
    tones[node] = Tone::Mark;
    if (heavy_left ? balance(child) < 0 : balance(child) > 0) {  // a zig-zag: straighten it first
      tones[child] = Tone::Look;
      picture(leans + ", " + S(t.V(child)) + " the other way: turn " + S(t.V(child)) + ".");
      rotate(node, heavy_left, !heavy_left);
      tones[node] = Tone::Mark;
      picture("Now a straight line: rotate " + S(t.V(node)) + " " + Side(!heavy_left) + ".");
    } else {
      picture(leans + " by 2: rotate it " + Side(!heavy_left) + ".");
    }
    rotate(parent, is_left, heavy_left);
    tones[t.Slot(parent, is_left)] = Tone::Done;
    picture("Balanced again, " + S(t.V(t.Slot(parent, is_left))) + " on top here.");
  };
  const std::function<void(int, bool, int)> insert = [&](int parent, bool is_left, int key) {
    const int node = t.Slot(parent, is_left);
    if (node < 0) {
      const int fresh = t.Add(key);
      height.push_back(1);
      t.Slot(parent, is_left) = fresh;
      tones[fresh] = Tone::Change;
      picture("insert(" + S(key) + "): " +
              (parent < 0 ? "the first key is the root." : "a leaf under " + S(t.V(parent)) + "."));
      return;
    }
    if (key == t.V(node)) {  // a duplicate: returned as it is, nothing to rebalance
      tones[node] = Tone::Done;
      picture("insert(" + S(key) + "): already in the tree, so dropped.");
      return;
    }
    path.push_back(node);
    ++film.Count("compares");
    insert(node, key < t.V(node), key);
    rebalance(parent, is_left);
  };
  bool missing = false;  // the key deleted was not there
  const std::function<void(int, bool, int)> remove = [&](int parent, bool is_left, int key) {
    const int node = t.Slot(parent, is_left);
    const std::string call = "deleteNode(" + S(key) + ")";
    if (node < 0) {
      missing = true;
      return;
    }
    if (key != t.V(node)) {
      path.push_back(node);
      ++film.Count("compares");
      remove(node, key < t.V(node), key);
    } else if (t.L(node) < 0 || t.R(node) < 0) {
      tones[node] = Tone::Change;
      picture(call +
              (t.L(node) < 0 && t.R(node) < 0 ? ": a leaf, so it just goes." : ": its one child takes its place."));
      t.Slot(parent, is_left) = t.L(node) >= 0 ? t.L(node) : t.R(node);
      return;  // as in the C, no rebalance at this level
    } else {
      int next = t.R(node);
      while (t.L(next) >= 0) next = t.L(next);
      tones[node] = Tone::Mark;
      tones[next] = Tone::Look;
      picture(call + ": successor " + S(t.V(next)) + " moves up.");
      At(t.value, node) = t.V(next);
      remove(node, false, t.V(next));
    }
    rebalance(parent, is_left);
  };
  picture("An empty AVL tree.");
  for (int key : script.keys) insert(-1, false, key);
  for (int key : script.removed) {
    missing = false;
    remove(-1, false, key);
    picture("deleteNode(" + S(key) +
            (missing ? "): not in the tree; no change." : "): done, and every ancestor checked."));
  }
  std::vector<int> result;
  t.Preorder(t.root, result);
  const int count = static_cast<int>(result.size());
  picture(count ? "Done: " + S(count) + (count == 1 ? " key, height " : " keys, height ") + S(h(t.root)) + "."
                : "Done: the tree is empty.");
  if (out) *out = result;
  return film.Take();
}

// ---- red-black: red nodes never have red children, and every path has as many black ones ----

namespace {

// Node 0 is the sentinel nil, black, as in the C; it stands in for every missing child.
struct Rb {
  std::vector<int> value{0}, left{0}, right{0}, parent{0};
  std::vector<bool> red{false};
  int root = 0;

  int& L(int k) { return At(left, k); }
  int& R(int k) { return At(right, k); }
  int& P(int k) { return At(parent, k); }
  bool Red(int k) const { return At(red, k); }
  void Paint(int k, bool is_red) { At(red, k) = is_red; }
  int V(int k) const { return At(value, k); }
  void Rotate(int x, bool to_left) {
    const int y = to_left ? R(x) : L(x);
    (to_left ? R(x) : L(x)) = to_left ? L(y) : R(y);
    if ((to_left ? L(y) : R(y)) != 0) P(to_left ? L(y) : R(y)) = x;
    P(y) = P(x);
    if (P(x) == 0) root = y;
    else if (x == L(P(x))) L(P(x)) = y;
    else R(P(x)) = y;
    (to_left ? L(y) : R(y)) = x;
    P(x) = y;
  }
  void Transplant(int u, int v) {
    if (P(u) == 0) root = v;
    else if (u == L(P(u))) L(P(u)) = v;
    else R(P(u)) = v;
    P(v) = P(u);
  }
  TreePanel Draw(std::map<int, Tone>& tones) const {
    TreePanel panel{"", {}, root ? root : -1};
    for (int k = 0; k < static_cast<int>(value.size()); ++k) {
      const auto child = [&](int c) { return c == 0 ? -1 : c; };
      std::vector<int> children;
      if (k && (At(left, k) || At(right, k))) children = {child(At(left, k)), child(At(right, k))};
      const Tone colour = Red(k) ? Tone::Change : Tone::Plain;
      panel.nodes.push_back({S(V(k)), tones.count(k) ? tones[k] : colour, children});
    }
    tones.clear();
    return panel;
  }
};

}  // namespace

Trace FilmRedBlack(const TreeScript& script, std::string* printed) {
  Film film;
  Rb t;
  std::map<int, Tone> tones;
  const auto picture = [&](const std::string& caption) { film.Shot({t.Draw(tones)}, caption); };
  const auto name = [&](int k) { return S(t.V(k)); };
  std::string printed_lines;  // what deleteKey prints for a key that is not there
  picture("Red nodes are drawn red, black ones plain.");
  for (int key : script.keys) {
    const std::string call = "insert(" + S(key) + ")";
    int y = 0, x = t.root;
    for (; x != 0 && t.V(x) != key; x = key < t.V(x) ? t.L(x) : t.R(x)) {
      y = x;
      ++film.Count("compares");
    }
    if (x != 0) {  // the C frees the new node and returns
      tones[x] = Tone::Done;
      picture(call + ": already in the tree, so dropped.");
      continue;
    }
    const int z = static_cast<int>(t.value.size());
    t.value.push_back(key);
    t.left.push_back(0);
    t.right.push_back(0);
    t.parent.push_back(y);
    t.red.push_back(true);
    if (y == 0) t.root = z;
    else (key < t.V(y) ? t.L(y) : t.R(y)) = z;
    tones[z] = Tone::Mark;
    picture(y == 0 ? call + ": a red root, for now." : call + ": a new red leaf under " + name(y) + ".");
    // insertFixup: while z and its parent are both red
    for (int at = z; t.Red(t.P(at));) {
      const int p = t.P(at), g = t.P(p);
      const bool on_left = p == t.L(g);
      const int uncle = on_left ? t.R(g) : t.L(g);
      if (t.Red(uncle)) {
        t.Paint(p, false);
        t.Paint(uncle, false);
        t.Paint(g, true);
        at = g;
        ++film.Count("recolours");
        tones[g] = Tone::Mark;
        picture("Red uncle " + name(uncle) + ": recolour three, go up to " + name(g) + ".");
        continue;
      }
      if (at == (on_left ? t.R(p) : t.L(p))) {  // an inner child: turn it outward first
        at = p;
        t.Rotate(at, on_left);
        ++film.Count("rotations");
        tones[t.P(at)] = Tone::Mark;
        picture("Black uncle, inner child: rotate " + name(at) + " " + Side(on_left) + ".");
      }
      t.Paint(t.P(at), false);
      t.Paint(t.P(t.P(at)), true);
      const int top = t.P(t.P(at));
      t.Rotate(top, !on_left);
      ++film.Count("rotations");
      tones[t.P(top)] = Tone::Done;
      picture("Black uncle: swap colours, rotate " + name(top) + "; fixed.");
    }
    if (t.Red(t.root)) {
      t.Paint(t.root, false);
      picture("The root is always black.");
    }
  }
  for (int key : script.removed) {
    const std::string call = "deleteKey(" + S(key) + ")";
    int z = t.root;
    while (z != 0 && t.V(z) != key) {
      z = key < t.V(z) ? t.L(z) : t.R(z);
      ++film.Count("compares");
    }
    if (z == 0) {
      printed_lines += "Key " + S(key) + " not found\n";
      picture(call + ": not found; nothing changes.");
      continue;
    }
    int y = z, x = 0;
    bool removed_black = !t.Red(y);
    tones[z] = Tone::Mark;
    if (t.L(z) == 0 || t.R(z) == 0) {
      picture(call + ": at most one child; it moves up.");
      x = t.L(z) == 0 ? t.R(z) : t.L(z);
      t.Transplant(z, x);
    } else {
      y = t.R(z);
      while (t.L(y) != 0) y = t.L(y);
      tones[y] = Tone::Look;
      picture(call + ": successor " + name(y) + " takes its place.");
      removed_black = !t.Red(y);
      x = t.R(y);
      if (t.P(y) == z) {
        t.P(x) = y;
      } else {
        t.Transplant(y, t.R(y));
        t.R(y) = t.R(z);
        t.P(t.R(y)) = y;
      }
      t.Transplant(z, y);
      t.L(y) = t.L(z);
      t.P(t.L(y)) = y;
      t.Paint(y, t.Red(z));
    }
    if (!removed_black) {
      picture("A red node went, so no path lost a black.");
      continue;
    }
    if (x != 0) tones[x] = Tone::Mark;
    picture("A black node went: that side is one black short.");
    // deleteFixup: x carries an extra black until it can be given away
    while (x != t.root && !t.Red(x)) {
      const bool on_left = x == t.L(t.P(x));
      const auto near = [&](int s) { return on_left ? t.L(s) : t.R(s); };
      const auto far = [&](int s) { return on_left ? t.R(s) : t.L(s); };
      int sibling = on_left ? t.R(t.P(x)) : t.L(t.P(x));
      if (t.Red(sibling)) {
        t.Paint(sibling, false);
        t.Paint(t.P(x), true);
        t.Rotate(t.P(x), on_left);
        ++film.Count("rotations");
        picture("Red sibling " + name(sibling) + ": recolour and rotate.");
        sibling = on_left ? t.R(t.P(x)) : t.L(t.P(x));
      }
      if (!t.Red(near(sibling)) && !t.Red(far(sibling))) {
        t.Paint(sibling, true);
        x = t.P(x);
        tones[x] = Tone::Mark;
        picture("Sibling " + name(sibling) + " goes red; the shortage moves up.");
        continue;
      }
      if (!t.Red(far(sibling))) {
        t.Paint(near(sibling), false);
        t.Paint(sibling, true);
        t.Rotate(sibling, !on_left);
        ++film.Count("rotations");
        sibling = on_left ? t.R(t.P(x)) : t.L(t.P(x));
        picture("Its near child is red: rotate it outward.");
      }
      t.Paint(sibling, t.Red(t.P(x)));
      t.Paint(t.P(x), false);
      t.Paint(far(sibling), false);
      t.Rotate(t.P(x), on_left);
      ++film.Count("rotations");
      x = t.root;
      tones[sibling] = Tone::Done;
      picture("Rotate " + name(sibling) + " up and recolour; fixed.");
    }
    if (t.Red(x)) {
      t.Paint(x, false);
      picture(name(x) + " turns black to make up the count.");
    }
  }
  std::string inorder;
  const std::function<void(int)> walk = [&](int k) {
    if (k == 0) return;
    walk(t.L(k));
    inorder += S(t.V(k)) + (t.Red(k) ? "(R) " : "(B) ");
    walk(t.R(k));
  };
  walk(t.root);
  int black_height = 0;
  for (int k = t.root; k != 0; k = t.L(k)) black_height += !t.Red(k);
  picture(t.root ? "Done: every path down has " + S(black_height) + " black nodes." : "Done: the tree is empty.");
  if (printed) *printed = printed_lines + inorder;
  return film.Take();
}

// ---- a binary tree with no order: built from preorder, then walked level by level ----

PlainTree MakePlainTree(const std::vector<int>& input) {
  auto rng = Seeded(input);
  const auto values = Keys(input, static_cast<std::size_t>(Sized(input, 5, 7)));
  const bool complete = rng() % 3 == 0;  // filled level by level; else each place picked at random
  Bin t;
  t.root = t.Add(values[0]);
  for (std::size_t k = 1; k < values.size(); ++k) {
    std::vector<std::pair<int, bool>> free;
    for (int n = 0; n < static_cast<int>(t.value.size()); ++n) {
      if (t.L(n) < 0) free.emplace_back(n, true);
      if (t.R(n) < 0) free.emplace_back(n, false);
    }
    const auto [parent, is_left] = free[complete ? 0 : rng() % free.size()];  // nodes are in level order
    const int node = t.Add(values[k]);
    t.Slot(parent, is_left) = node;
  }
  PlainTree tree;
  const std::function<void(int)> write = [&](int k) {
    tree.preorder.push_back(k < 0 ? -1 : t.V(k));
    if (k < 0) return;
    write(t.L(k));
    write(t.R(k));
  };
  write(t.root);
  tree.a = values[rng() % values.size()];
  do tree.b = values[rng() % values.size()];
  while (tree.b == tree.a);
  tree.removed = values[rng() % values.size()];
  return tree;
}

namespace {
// The nodes hanging from the root: nodes cut off by a delete stay in the arrays.
std::vector<int> Reachable(Bin& t) {
  std::vector<int> found;
  const std::function<void(int)> walk = [&](int k) {
    if (k < 0) return;
    found.push_back(k);
    walk(t.L(k));
    walk(t.R(k));
  };
  walk(t.root);
  return found;
}
}  // namespace

Trace FilmPlainTree(const PlainTree& plain, std::vector<int>* out) {
  Film film;
  Bin t;
  std::map<int, Tone> tones;
  std::vector<int> result;
  int idx = -1;
  bool building = true, levels = false;
  std::vector<int> queue;  // shown while the level-order check runs
  const auto picture = [&](const std::string& caption) {
    std::vector<Panel> panels{t.Draw(tones)};
    if (building) {
      GridPanel array;
      array.title = "preorder, -1 is no child";
      for (int k = 0; k < static_cast<int>(plain.preorder.size()); ++k) {
        if (k % 8 == 0) array.cells.emplace_back();  // eight to a line
        array.cells.back().push_back({S(At(plain.preorder, k)), k < idx    ? Tone::Dim
                                                                : k == idx ? Tone::Mark
                                                                           : Tone::Plain});
      }
      panels.push_back(array);
    } else if (levels) {
      GridPanel row;
      row.rows = {"queue"};
      row.cells.emplace_back();
      for (int k : queue) row.cells.back().push_back({S(t.V(k)), Tone::Look});
      panels.push_back(row);
    }
    film.Shot(panels, caption);
  };
  picture("buildTree reads the array left to right.");
  // buildTree(): each number is a node, then its left subtree, then its right
  const int n = static_cast<int>(plain.preorder.size());
  const std::function<void(int, bool)> build = [&](int parent, bool is_left) {
    ++idx;
    const bool ran_out = idx >= n;  // buildTree checks, and takes it as NULL
    const int v = ran_out ? -1 : At(plain.preorder, idx);
    const std::string where = parent < 0 ? "the root" : S(t.V(parent)) + "'s " + Side(is_left);
    if (v == -1) {
      if (parent >= 0) tones[parent] = Tone::Look;
      picture(ran_out ? "The array ran out: " + where + " is NULL." : "-1: " + where + " stays empty.");
      return;
    }
    const int node = t.Add(v);
    t.Slot(parent, is_left) = node;
    tones[node] = Tone::Change;
    picture(S(v) + " is " + where + "; next, its left.");
    build(node, true);
    build(node, false);
  };
  build(-1, false);
  if (idx + 1 < n) picture("The tree is whole: " + S(n - idx - 1) + (n - idx - 1 == 1 ? " number is" : " numbers are") +
                           " never read.");
  building = false;
  t.Preorder(t.root, result);
  // findCommonAncestor(): the lowest node with a on one side and b on the other, or a or b itself
  const std::function<int(int)> common = [&](int k) -> int {
    if (k < 0) return -1;
    if (t.V(k) == plain.a || t.V(k) == plain.b) return k;
    const int l = common(t.L(k)), r = common(t.R(k));
    if (l >= 0 && r >= 0) return k;
    return l >= 0 ? l : r;
  };
  const int ancestor = common(t.root);
  bool has_a = false, has_b = false;
  for (int k : Reachable(t)) {
    has_a = has_a || t.V(k) == plain.a;
    has_b = has_b || t.V(k) == plain.b;
    if (t.V(k) == plain.a || t.V(k) == plain.b) tones[k] = Tone::Look;
  }
  const std::string pair = S(plain.a) + ", " + S(plain.b);
  if (ancestor < 0) {
    result.push_back(-1);
    picture("Ancestor of " + pair + ": neither is here; NULL.");
  } else {
    tones[ancestor] = Tone::Done;
    result.push_back(t.V(ancestor));
    picture(has_a && has_b ? "findCommonAncestor(" + pair + "): it is " + S(t.V(ancestor)) + "."
                           : "Ancestor of " + pair + ": only " + S(t.V(ancestor)) + " found; returned.");
  }
  // checkCompleteTree(): level by level, once a child is missing no more may follow
  bool gap = false, complete = true;  // an empty tree has no gap either
  levels = true;
  queue = {};
  if (t.root >= 0) {
    queue = {t.root};
    picture("checkCompleteTree: level by level from the root.");
  } else {
    picture("checkCompleteTree: empty tree, so it returns 1.");
  }
  std::vector<int> seen;
  while (!queue.empty() && complete) {
    const int n = queue.front();
    queue.erase(queue.begin());
    seen.push_back(n);
    const bool had_gap = gap;
    std::string said;
    for (const bool is_left : {true, false}) {
      const int child = is_left ? t.L(n) : t.R(n);
      if (child < 0) {
        gap = true;
      } else if (gap) {
        complete = false;
        tones[child] = Tone::Change;
        said = S(t.V(child)) + " comes after a gap: not complete.";
        break;
      } else {
        queue.push_back(child);
      }
    }
    if (complete) {
      if (t.L(n) >= 0 && t.R(n) >= 0) said = S(t.V(n)) + " has both children.";
      else if (!had_gap) said = S(t.V(n)) + ": no " + Side(t.L(n) < 0) + " child, so nothing may follow.";
      else said = S(t.V(n)) + " has no children, as it should be.";
    }
    for (int k : seen) tones[k] = Tone::Done;
    tones[n] = Tone::Mark;
    picture(said);
  }
  queue.clear();
  levels = false;
  result.push_back(complete);
  if (complete && t.root >= 0) picture("No node came after a gap, so it is complete.");
  // deleteNode(): the last node in level order gives up its value, then goes
  const std::string call = "deleteNode(" + S(plain.removed) + ")";
  if (t.root < 0) {
    picture(call + ": the tree is empty.");
  } else if (t.L(t.root) < 0 && t.R(t.root) < 0) {  // a lone root is only freed if it holds the value
    tones[t.root] = t.V(t.root) == plain.removed ? Tone::Change : Tone::Look;
    picture(call + (t.V(t.root) == plain.removed ? ": the only node, so it goes." : ": the only node is not it."));
    if (t.V(t.root) == plain.removed) t.root = -1;
  } else {
    int target = -1, last = -1, parent_of_last = -1;
    for (std::vector<int> level{t.root}; !level.empty();) {
      last = level.front();
      level.erase(level.begin());
      if (t.V(last) == plain.removed) target = last;
      for (int child : {t.L(last), t.R(last)}) {
        if (child < 0) continue;
        parent_of_last = last;
        level.push_back(child);
      }
    }
    if (target < 0) {
      picture(call + ": \"Value not found in tree\".");
    } else {
      tones[target] = Tone::Mark;
      tones[last] = Tone::Look;
      picture(call + ": " + S(t.V(last)) + " is last in level order.");
      At(t.value, target) = t.V(last);
      (t.L(parent_of_last) == last ? t.L(parent_of_last) : t.R(parent_of_last)) = -1;
      tones[target] = Tone::Change;
      picture(call + ": " + S(t.V(target)) + " moves in; its old node goes.");
    }
  }
  const std::size_t before = result.size();
  t.Preorder(t.root, result);
  const int left = static_cast<int>(result.size() - before);
  result.push_back(t.Height(t.root));
  picture(left ? "Done: " + S(left) + (left == 1 ? " node, height " : " nodes, height ") + S(t.Height(t.root)) + "."
               : "Done: the tree is empty.");
  if (out) *out = result;
  return film.Take();
}

Trace RecordBst(std::vector<int> input) { return FilmBst(MakeTreeScript(input)); }
Trace RecordAvl(std::vector<int> input) { return FilmAvl(MakeTreeScript(input)); }
Trace RecordRedBlack(std::vector<int> input) { return FilmRedBlack(MakeTreeScript(input)); }
Trace RecordPlainTree(std::vector<int> input) { return FilmPlainTree(MakePlainTree(input)); }

}  // namespace algoviz
