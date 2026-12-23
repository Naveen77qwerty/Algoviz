#include "recorders/graphs/tree_walks.hpp"

#include <algorithm>
#include <string>
#include <utility>

#include "recorders/film.hpp"

namespace algoviz {
namespace {

std::string S(int v) { return std::to_string(v); }

// What the walk has printed, under the tree, and the stack or queue it keeps.
GridPanel Rows(const std::vector<std::pair<std::string, std::vector<int>>>& rows) {
  GridPanel grid;
  for (const auto& [name, values] : rows) {
    grid.rows.push_back(name);
    grid.cells.emplace_back();
    for (std::size_t k = 0; k < values.size(); ++k)
      grid.cells.back().push_back({S(values[k]), name == "printed" ? Tone::Done
                                                 : k + 1 == values.size() ? Tone::Mark
                                                                          : Tone::Look});
  }
  return grid;
}

// Draws the tree: printed nodes green, the ones waiting yellow, the current one lit. `thread`, if
// set, is a temporary right link from one node back up to another, as Morris makes them.
struct Walk {
  const BinaryTree& tree;
  Film& film;
  std::string title;
  std::vector<int> printed;
  std::vector<int> all;  // printed by every walk so far, for the tests
  std::vector<bool> waiting;
  std::vector<std::pair<int, int>> threads;

  Walk(const BinaryTree& t, Film& f) : tree(t), film(f), waiting(t.value.size(), false) {}

  TreePanel Panel(int cur) const {
    TreePanel panel{title, {}, tree.root};
    for (std::size_t k = 0; k < tree.value.size(); ++k) {
      std::string label = S(tree.value[k]);
      for (auto [from, to] : threads)
        if (from == static_cast<int>(k)) label += "↗" + S(tree.value[static_cast<std::size_t>(to)]);
      const bool done = std::find(printed.begin(), printed.end(), tree.value[k]) != printed.end();
      Tone tone = done ? Tone::Done : waiting[k] ? Tone::Look : Tone::Plain;
      if (static_cast<int>(k) == cur) tone = Tone::Mark;
      std::vector<int> children;
      if (tree.left[k] >= 0 || tree.right[k] >= 0) children = {tree.left[k], tree.right[k]};
      panel.nodes.push_back({label, tone, children});
    }
    return panel;
  }
  void Shot(int cur, std::vector<std::pair<std::string, std::vector<int>>> rows, const std::string& caption) {
    rows.push_back({"printed", printed});
    film.Shot({Panel(cur), Rows(rows)}, caption);
  }
  void Print(int node) {
    printed.push_back(tree.value[static_cast<std::size_t>(node)]);
    all.push_back(tree.value[static_cast<std::size_t>(node)]);
    ++film.Count("printed");
  }
  void Start(const std::string& name) {
    title = name;
    printed.clear();
    std::fill(waiting.begin(), waiting.end(), false);
  }
  std::vector<int> Values(const std::vector<int>& nodes) const {
    std::vector<int> out;
    for (int k : nodes) out.push_back(tree.value[static_cast<std::size_t>(k)]);
    return out;
  }
  int V(int node) const { return tree.value[static_cast<std::size_t>(node)]; }
};

}  // namespace

BinaryTree TreeOf(const std::vector<int>& values) {
  BinaryTree tree;
  for (int v : values) {
    const int node = static_cast<int>(tree.value.size());
    tree.value.push_back(v);
    tree.left.push_back(-1);
    tree.right.push_back(-1);
    if (tree.root < 0) {
      tree.root = node;
      continue;
    }
    for (int at = tree.root;;) {
      int& next = v < tree.value[static_cast<std::size_t>(at)] ? tree.left[static_cast<std::size_t>(at)]
                                                               : tree.right[static_cast<std::size_t>(at)];
      if (next < 0) {
        next = node;
        break;
      }
      at = next;
    }
  }
  return tree;
}

int LastLevel(const std::vector<int>& values) {
  const BinaryTree tree = TreeOf(values);
  const int last = static_cast<int>(values.size()) - 1;
  int level = 1;
  for (int at = tree.root; at != last; ++level) {
    const auto k = static_cast<std::size_t>(at);
    at = values.back() < tree.value[k] ? tree.left[k] : tree.right[k];
  }
  return level;
}

BinaryTree FromLevelOrder(const std::vector<int>& values) {
  BinaryTree tree;
  std::size_t next = 0;
  const auto take = [&]() -> int {  // a new node for the next value, or -1
    if (next >= values.size() || values[next] == -1) return ++next, -1;
    tree.value.push_back(values[next++]);
    tree.left.push_back(-1);
    tree.right.push_back(-1);
    return static_cast<int>(tree.value.size()) - 1;
  };
  tree.root = take();
  for (std::size_t at = 0; at < tree.value.size() && next < values.size(); ++at) {
    const int left = take();
    tree.left[at] = left;
    const int right = take();
    tree.right[at] = right;
  }
  return tree;
}

std::vector<int> LevelOrder(const BinaryTree& tree) {
  std::vector<int> out;
  std::vector<int> queue{tree.root};
  for (std::size_t at = 0; at < queue.size(); ++at) {
    const int node = queue[at];
    out.push_back(node < 0 ? -1 : tree.value[static_cast<std::size_t>(node)]);
    if (node < 0) continue;
    queue.push_back(tree.left[static_cast<std::size_t>(node)]);
    queue.push_back(tree.right[static_cast<std::size_t>(node)]);
  }
  while (!out.empty() && out.back() == -1) out.pop_back();
  return out;
}

BinaryTree MakeBinaryTree(const std::vector<int>& input) {
  // the tree is drawn above two or three rows of calls and prints, so 15 lines leave it 5 levels
  constexpr int kMostLevels = 5;
  std::vector<int> values;
  const auto n = static_cast<std::size_t>(Sized(input, 5, 9));
  for (int v : input) {
    if (values.size() == n) break;
    if (std::find(values.begin(), values.end(), v) != values.end()) continue;
    values.push_back(v);
    if (LastLevel(values) > kMostLevels) values.pop_back();  // it would land too deep to draw
  }
  return FromLevelOrder(LevelOrder(TreeOf(values)));  // numbered level by level, as a typed tree is
}

// ---- recursive: the calls waiting are the path from the root ----

Trace FilmRecursiveTraversals(const BinaryTree& tree, std::vector<int>* out) {
  Film film;
  Walk walk(tree, film);
  std::vector<int> calls;
  const auto shot = [&](int cur, const std::string& caption) {
    walk.Shot(cur, {{"calls", walk.Values(calls)}}, caption);
  };
  // which: 0 pre, 1 in, 2 post
  const auto order = [&](const auto& self, int node, int which) -> void {
    if (node < 0) return;
    calls.push_back(node);
    walk.waiting[static_cast<std::size_t>(node)] = true;
    const std::string v = S(walk.V(node));
    if (which == 0) {
      walk.Print(node);
      shot(node, "Print " + v + ", then its left, then its right.");
    } else {
      shot(node, "At " + v + ": its left side first.");
    }
    self(self, tree.left[static_cast<std::size_t>(node)], which);
    if (which == 1) {
      walk.Print(node);
      shot(node, "Left of " + v + " done: print " + v + ", go right.");
    }
    self(self, tree.right[static_cast<std::size_t>(node)], which);
    if (which == 2) {
      walk.Print(node);
      shot(node, "Both sides of " + v + " done: print " + v + ".");
    }
    walk.waiting[static_cast<std::size_t>(node)] = false;
    calls.pop_back();
  };
  const char* names[] = {"pre-order: root, left, right", "in-order: left, root, right",
                         "post-order: left, right, root"};
  for (int which = 0; which < 3; ++which) {
    walk.Start(names[which]);
    order(order, tree.root, which);
    shot(-1, std::string(which == 0 ? "Pre" : which == 1 ? "In" : "Post") + "-order printed " +
                 std::to_string(walk.printed.size()) + " nodes.");
  }
  // level order: for each level, walk down from the root to it
  const auto height = [&](const auto& self, int node) -> int {
    if (node < 0) return 0;
    return std::max(self(self, tree.left[static_cast<std::size_t>(node)]),
                    self(self, tree.right[static_cast<std::size_t>(node)])) + 1;
  };
  const int h = height(height, tree.root);
  walk.Start("level order: one level at a time");
  const auto level = [&](const auto& self, int node, int depth) -> void {
    if (node < 0) return;
    calls.push_back(node);
    if (depth == 1) {
      walk.Print(node);
      shot(node, "On the level: print " + S(walk.V(node)) + ".");
    } else {
      shot(node, "Pass " + S(walk.V(node)) + " on the way down.");
      self(self, tree.left[static_cast<std::size_t>(node)], depth - 1);
      self(self, tree.right[static_cast<std::size_t>(node)], depth - 1);
    }
    calls.pop_back();
  };
  shot(-1, "The tree is " + S(h) + " levels high; walk to each.");
  for (int i = 1; i <= h; ++i) level(level, tree.root, i);
  shot(-1, "Done: pre, in, post and level order printed.");
  if (out) *out = walk.all;
  return film.Take();
}

// ---- iterative: the stack or queue is kept by hand ----

Trace FilmIterativeTraversals(const BinaryTree& tree, std::vector<int>* out) {
  Film film;
  Walk walk(tree, film);
  const auto L = [&](int node) { return tree.left[static_cast<std::size_t>(node)]; };
  const auto R = [&](int node) { return tree.right[static_cast<std::size_t>(node)]; };
  const auto mark = [&](const std::vector<int>& held) {
    std::fill(walk.waiting.begin(), walk.waiting.end(), false);
    for (int k : held) walk.waiting[static_cast<std::size_t>(k)] = true;
  };

  // pre-order: pop, print, push right then left so left comes off first
  walk.Start("pre-order with a stack");
  std::vector<int> stack{tree.root};
  const auto pre = [&](int cur, const std::string& caption) {
    mark(stack);
    walk.Shot(cur, {{"stack", walk.Values(stack)}}, caption);
  };
  pre(-1, "Push the root. The stack top is on the right.");
  while (!stack.empty()) {
    const int cur = stack.back();
    stack.pop_back();
    walk.Print(cur);
    if (R(cur) >= 0) stack.push_back(R(cur));
    if (L(cur) >= 0) stack.push_back(L(cur));
    pre(cur, "Pop " + S(walk.V(cur)) + ", print it, push right then left.");
  }

  // in-order: go left as far as possible, then pop, print, go right
  walk.Start("in-order with a stack");
  stack.clear();
  int cur = tree.root;
  while (cur >= 0 || !stack.empty()) {
    while (cur >= 0) {
      stack.push_back(cur);
      cur = L(cur);
    }
    cur = stack.back();
    stack.pop_back();
    walk.Print(cur);
    mark(stack);
    walk.Shot(cur, {{"stack", walk.Values(stack)}}, "Leftmost waiting is " + S(walk.V(cur)) + ": print, go right.");
    cur = R(cur);
  }

  // post-order with two stacks: the second fills in root, right, left order and is read backwards
  walk.Start("post-order with two stacks");
  std::vector<int> first{tree.root}, second;
  const auto two = [&](int at, const std::string& caption) {
    mark(first);
    walk.Shot(at, {{"stack 1", walk.Values(first)}, {"stack 2", walk.Values(second)}}, caption);
  };
  while (!first.empty()) {
    const int top = first.back();
    first.pop_back();
    second.push_back(top);
    if (L(top) >= 0) first.push_back(L(top));
    if (R(top) >= 0) first.push_back(R(top));
    two(top, "Move " + S(walk.V(top)) + " to stack 2, push its children.");
  }
  while (!second.empty()) {
    const int top = second.back();
    second.pop_back();
    walk.Print(top);
    two(top, "Pop " + S(walk.V(top)) + " from stack 2 and print it.");
  }

  // post-order with one stack: print a node once its right side is done
  walk.Start("post-order with one stack");
  stack.clear();
  cur = tree.root;
  int last = -1;
  while (cur >= 0 || !stack.empty()) {
    if (cur >= 0) {
      stack.push_back(cur);
      cur = L(cur);
      continue;
    }
    const int peek = stack.back();
    if (R(peek) >= 0 && last != R(peek)) {
      cur = R(peek);
      mark(stack);
      walk.Shot(peek, {{"stack", walk.Values(stack)}}, S(walk.V(peek)) + "'s right side is not done: go there.");
    } else {
      walk.Print(peek);
      last = peek;
      stack.pop_back();
      mark(stack);
      walk.Shot(peek, {{"stack", walk.Values(stack)}}, "Both sides of " + S(walk.V(peek)) + " done: print it.");
    }
  }

  // level order with a queue
  walk.Start("level order with a queue");
  std::vector<int> queue{tree.root};
  for (std::size_t front = 0; front < queue.size(); ++front) {
    const int at = queue[front];
    walk.Print(at);
    if (L(at) >= 0) queue.push_back(L(at));
    if (R(at) >= 0) queue.push_back(R(at));
    const std::vector<int> held(queue.begin() + static_cast<std::ptrdiff_t>(front) + 1, queue.end());
    mark(held);
    walk.Shot(at, {{"queue", walk.Values(held)}}, "Take " + S(walk.V(at)) + ", print it, queue its children.");
  }
  walk.Shot(-1, {}, "Done: five walks, no recursion.");
  if (out) *out = walk.all;
  return film.Take();
}

// ---- Morris: no stack; a temporary link from each predecessor finds the way back up ----

Trace FilmMorrisTraversal(const BinaryTree& tree, std::vector<int>* out) {
  Film film;
  Walk walk(tree, film);
  const auto L = [&](int node) { return tree.left[static_cast<std::size_t>(node)]; };
  const auto R = [&](int node) {
    for (auto [from, to] : walk.threads)
      if (from == node) return to;
    return tree.right[static_cast<std::size_t>(node)];
  };
  for (int preorder = 0; preorder < 2; ++preorder) {
    walk.Start(preorder ? "Morris pre-order" : "Morris in-order");
    walk.Shot(-1, {}, "A ↗ link is a thread back up, made for a while.");
    int cur = tree.root;
    while (cur >= 0) {
      const std::string v = S(walk.V(cur));
      if (L(cur) < 0) {
        walk.Print(cur);
        walk.Shot(cur, {}, "No left child: print " + v + ", go right.");
        cur = R(cur);
        continue;
      }
      int pred = L(cur);
      while (R(pred) >= 0 && R(pred) != cur) pred = R(pred);
      ++film.Count("predecessor walks");
      if (R(pred) < 0) {
        walk.threads.emplace_back(pred, cur);
        if (preorder) walk.Print(cur);
        walk.Shot(cur, {}, (preorder ? "Print " + v + ". " : "") + "Thread " + S(walk.V(pred)) + " back to " + v +
                               ", go left.");
        cur = L(cur);
      } else {
        walk.threads.erase(std::find(walk.threads.begin(), walk.threads.end(), std::pair{pred, cur}));
        if (!preorder) walk.Print(cur);
        walk.Shot(cur, {}, "Back via the thread: cut it" + std::string(preorder ? "" : ", print " + v) +
                               ", go right.");
        cur = R(cur);
      }
    }
  }
  walk.Shot(-1, {}, "Done: both orders, no stack, the tree as it was.");
  if (out) *out = walk.all;
  return film.Take();
}

Trace RecordRecursiveTraversals(std::vector<int> input) { return FilmRecursiveTraversals(MakeBinaryTree(input)); }
Trace RecordIterativeTraversals(std::vector<int> input) { return FilmIterativeTraversals(MakeBinaryTree(input)); }
Trace RecordMorrisTraversal(std::vector<int> input) { return FilmMorrisTraversal(MakeBinaryTree(input)); }

}  // namespace algoviz
