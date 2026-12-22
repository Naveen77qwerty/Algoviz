#include "recorders/structures/structures.hpp"

#include <algorithm>
#include <utility>

namespace algoviz {
namespace {
using Kind = Action::Kind;

// A list of nodes, head first. Adding or removing a node is one step: a linked list moves nothing.
struct Nodes {
  std::vector<int> v;
  Trace trace;
  int mark = -1;

  int Size() const { return static_cast<int>(v.size()); }
  void Insert(int at, int value) {
    trace.steps.push_back({Op::Insert, at, -1, value, 0});
    v.insert(v.begin() + at, value);
  }
  void Remove(int at) {
    trace.steps.push_back({Op::Remove, at, -1, v[at], 0});
    v.erase(v.begin() + at);
  }
  void Mark(int i) {
    trace.steps.push_back({Op::Mark, i, -1, 0, mark});
    mark = i;
  }
};

// An array with room for `capacity` values and a count of how many are in use.
struct Slots {
  std::vector<int> a;  // kEmpty where nothing is stored
  int size = 0;
  Trace trace;
  int mark = -1;

  explicit Slots(int capacity) : a(static_cast<std::size_t>(capacity), kEmpty), trace{a, {}} {}
  void Write(int i, int value) {
    trace.steps.push_back({Op::Write, i, -1, value, a[i]});
    a[i] = value;
  }
  void Compare(int i, int j) { trace.steps.push_back({Op::Compare, i, j, 0, 0}); }
  void Swap(int i, int j) {
    trace.steps.push_back({Op::Swap, i, j, 0, 0});
    std::swap(a[i], a[j]);
  }
  void Mark(int i) {
    trace.steps.push_back({Op::Mark, i, -1, 0, mark});
    mark = i;
  }
};

int Adds(const std::vector<Action>& script) {
  return static_cast<int>(std::ranges::count(script, Kind::Add, &Action::kind));
}

// ---- trees ----

struct Tree {
  std::vector<int> v, left, right;  // node i holds v[i]; -1 is no child
  int root = -1;
  Trace trace;
  int mark = -1;

  int Grow(int value) {
    const int id = static_cast<int>(v.size());
    trace.steps.push_back({Op::Grow, id, -1, value, 0});
    v.push_back(value);
    left.push_back(-1);
    right.push_back(-1);
    return id;
  }
  // parent < 0 changes the root
  void Link(int parent, int side, int child) {
    int& slot = parent < 0 ? root : (side ? right : left)[static_cast<std::size_t>(parent)];
    trace.steps.push_back({Op::Link, parent, child, side, slot});
    slot = child;
  }
  void Mark(int i) {
    trace.steps.push_back({Op::Mark, i, -1, 0, mark});
    mark = i;
  }
  // BSTPriorityQueue insertNode: smaller goes left, everything else (ties too) goes right
  void Insert(int value) {
    if (root < 0) {
      Link(-1, 0, Grow(value));
      return;
    }
    int node = root;
    for (;;) {
      Mark(node);
      trace.steps.push_back({Op::CompareValues, node, -1, value, v[static_cast<std::size_t>(node)]});
      const int side = value < v[static_cast<std::size_t>(node)] ? 0 : 1;
      const int next = (side ? right : left)[static_cast<std::size_t>(node)];
      if (next < 0) {
        Link(node, side, Grow(value));
        break;
      }
      node = next;
    }
    Mark(-1);
  }
  // findMax: walk right until there is no right child
  int Largest() {
    int node = root;
    Mark(node);
    while (right[static_cast<std::size_t>(node)] >= 0) {
      node = right[static_cast<std::size_t>(node)];
      Mark(node);
    }
    return node;
  }
  // extractMax finds the largest, then deleteMax walks right again and puts the left subtree of
  // the largest node where that node was
  void Extract() {
    Largest();
    int parent = -1, node = root;
    Mark(node);
    while (right[static_cast<std::size_t>(node)] >= 0) {
      parent = node;
      node = right[static_cast<std::size_t>(node)];
      Mark(node);
    }
    Link(parent, 1, left[static_cast<std::size_t>(node)]);
    Mark(-1);
  }
};

}  // namespace

std::vector<Action> ListScript(const std::vector<int>& input, Ends ends) {
  std::vector<Action> script;
  int live = 0, taken = 0;
  for (std::size_t t = 0; t < input.size(); ++t) {
    const int value = input[t];
    const bool front = ends == Ends::Stack || (ends == Ends::Deque && value % 2 == 1);
    script.push_back({Kind::Add, value, front});
    ++live;
    if (t % 3 == 2 && live > 1) {
      // a stack and a queue take from the front; a deque takes from each end in turn
      script.push_back({Kind::Remove, 0, ends != Ends::Deque || taken++ % 2 == 0});
      --live;
    }
  }
  return script;
}

std::vector<Action> PriorityScript(const std::vector<int>& input, std::size_t most) {
  std::vector<Action> script;
  const std::size_t adds = std::min(input.size(), most);
  for (std::size_t i = 0; i < adds; ++i) script.push_back({Kind::Add, input[i]});
  script.push_back({Kind::Peek});
  for (std::size_t i = 0, takes = std::min(adds, std::max<std::size_t>(2, adds / 4)); i < takes; ++i) {
    script.push_back({Kind::Remove});
  }
  return script;
}

Trace StackRun(const std::vector<Action>& script) {
  Nodes s;
  for (const Action& a : script) {
    if (a.kind == Kind::Add) s.Insert(0, a.value);  // the head is the top
    else if (a.kind == Kind::Remove && s.Size() > 0) s.Remove(0);
  }
  return std::move(s.trace);
}

Trace QueueRun(const std::vector<Action>& script) {
  Nodes q;
  for (const Action& a : script) {
    if (a.kind == Kind::Add) {
      // no tail pointer: walk from the head to the last node every time
      for (int i = 0; i < q.Size(); ++i) q.Mark(i);
      q.Insert(q.Size(), a.value);
      if (q.mark >= 0) q.Mark(-1);
    } else if (a.kind == Kind::Remove && q.Size() > 0) {
      q.Remove(0);
    }
  }
  return std::move(q.trace);
}

Trace CircularQueueRun(const std::vector<Action>& script) {
  Nodes q;
  for (const Action& a : script) {
    if (a.kind == Kind::Add) q.Insert(q.Size(), a.value);  // a tail pointer: no walk
    else if (a.kind == Kind::Remove && q.Size() > 0) q.Remove(0);
  }
  return std::move(q.trace);
}

Trace DequeRun(const std::vector<Action>& script) {
  Nodes d;
  for (const Action& a : script) {
    if (a.kind == Kind::Add) d.Insert(a.front ? 0 : d.Size(), a.value);
    else if (a.kind == Kind::Remove && d.Size() > 0) d.Remove(a.front ? 0 : d.Size() - 1);
  }
  return std::move(d.trace);
}

Trace ArrayPriorityQueueRun(const std::vector<Action>& script) {
  Slots q(Adds(script));
  // peekMax and extractMax scan everything for the largest, the first one on a tie
  const auto largest = [&] {
    int best = 0;
    q.Mark(0);
    for (int i = 1; i < q.size; ++i) {
      q.Compare(i, best);
      if (q.a[static_cast<std::size_t>(i)] > q.a[static_cast<std::size_t>(best)]) {
        best = i;
        q.Mark(i);
      }
    }
    return best;
  };
  for (const Action& a : script) {
    if (a.kind == Kind::Add) {
      q.Write(q.size, a.value);
      ++q.size;
    } else if (q.size > 0) {
      const int best = largest();
      if (a.kind == Kind::Remove) {
        // shift what is after it one place left, so the array stays packed
        for (int i = best; i < q.size - 1; ++i) q.Write(i, q.a[static_cast<std::size_t>(i) + 1]);
        q.Write(q.size - 1, kEmpty);
        --q.size;
      }
      q.Mark(-1);
    }
  }
  return std::move(q.trace);
}

Trace HeapPriorityQueueRun(const std::vector<Action>& script) {
  Slots q(Adds(script));
  const auto at = [&](int i) { return q.a[static_cast<std::size_t>(i)]; };
  for (const Action& a : script) {
    if (a.kind == Kind::Add) {
      q.Write(q.size, a.value);
      // heapifyUp: while it is bigger than its parent, swap with it
      for (int i = q.size; i > 0;) {
        const int parent = (i - 1) / 2;
        q.Compare(i, parent);
        if (at(i) <= at(parent)) break;
        q.Swap(i, parent);
        i = parent;
      }
      ++q.size;
    } else if (q.size > 0 && a.kind == Kind::Peek) {
      q.Mark(0);  // the largest is always the root
      q.Mark(-1);
    } else if (q.size > 0) {
      // extractMax: the last value takes the root's place and sinks back down
      const int last = q.size - 1;
      if (last > 0) q.Write(0, at(last));
      q.Write(last, kEmpty);
      --q.size;
      for (int i = 0;;) {
        const int left = 2 * i + 1, right = 2 * i + 2;
        int largest = i;
        if (left < q.size) {
          q.Compare(left, largest);
          if (at(left) > at(largest)) largest = left;
        }
        if (right < q.size) {
          q.Compare(right, largest);
          if (at(right) > at(largest)) largest = right;
        }
        if (largest == i) break;
        q.Swap(i, largest);
        i = largest;
      }
    }
  }
  return std::move(q.trace);
}

Trace BstPriorityQueueRun(const std::vector<Action>& script) {
  Tree t;
  for (const Action& a : script) {
    if (a.kind == Kind::Add) t.Insert(a.value);
    else if (t.root >= 0 && a.kind == Kind::Peek) {
      t.Largest();
      t.Mark(-1);
    } else if (t.root >= 0) {
      t.Extract();
    }
  }
  return std::move(t.trace);
}

Trace RecordStack(std::vector<int> input) { return StackRun(ListScript(input, Ends::Stack)); }
Trace RecordQueue(std::vector<int> input) { return QueueRun(ListScript(input, Ends::Queue)); }
Trace RecordCircularQueue(std::vector<int> input) {
  return CircularQueueRun(ListScript(input, Ends::Queue));
}
Trace RecordDeque(std::vector<int> input) { return DequeRun(ListScript(input, Ends::Deque)); }
Trace RecordArrayPriorityQueue(std::vector<int> input) {
  return ArrayPriorityQueueRun(PriorityScript(input));
}
Trace RecordHeapPriorityQueue(std::vector<int> input) {
  return HeapPriorityQueueRun(PriorityScript(input));
}
// a tree is drawn one node to a line, so a dozen is what fits
Trace RecordBstPriorityQueue(std::vector<int> input) {
  return BstPriorityQueueRun(PriorityScript(input, 12));
}

}  // namespace algoviz
