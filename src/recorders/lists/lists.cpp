#include "recorders/lists/lists.hpp"

#include <algorithm>
#include <cstdlib>
#include <map>
#include <string>

#include "recorders/film.hpp"

namespace algoviz {
namespace {

std::string S(int v) { return std::to_string(v); }
template <class V>
decltype(auto) At(V& v, int k) { return v[static_cast<std::size_t>(k)]; }

// `count` distinct two-digit values from the input, in its order.
std::vector<int> Values(const std::vector<int>& input, std::size_t count) {
  std::vector<int> out;
  for (std::size_t k = 0; out.size() < count; ++k) {
    int v = 10 + (input[k % input.size()] % 90 + 90) % 90;
    while (std::find(out.begin(), out.end(), v) != out.end()) v = 10 + (v - 9) % 90;
    out.push_back(v);
  }
  return out;
}

// Pointer names over a node, "/" between two that share it.
std::string Join(const std::string& a, const std::string& b) { return a.empty() ? b : b.empty() ? a : a + "/" + b; }
void Name(std::map<int, std::string>& names, int k, const std::string& who) {
  if (k >= 0) names[k] = Join(names[k], who);
}

}  // namespace

std::vector<ListOp> MakeListScript(const std::vector<int>& input, ListKind kind) {
  auto rng = Seeded(input);
  const auto v = Values(input, 6);
  const int sought = rng() % 3 == 0 ? 100 : v[2];  // 100 is never in the list: values have two digits
  using O = ListOp;
  switch (kind) {
    case ListKind::Singly:
      return {{O::InsertLast, v[0]}, {O::InsertLast, v[1]}, {O::InsertLast, v[2]}, {O::InsertLast, v[3]},
              {O::InsertFirst, v[4]}, {O::InsertAt, 2, v[5]}, {O::Search, sought}, {O::DeleteKey, v[1]},
              {O::DeleteLast}, {O::Reverse}, {O::Middle}};
    case ListKind::Doubly:
      return {{O::InsertLast, v[0]}, {O::InsertLast, v[1]}, {O::InsertLast, v[2]}, {O::InsertFirst, v[3]},
              {O::InsertAt, 2, v[4]}, {O::Search, sought}, {O::DeleteAt, 1}, {O::DeleteKey, v[1]}, {O::Reverse}};
    case ListKind::CircularSingly:
      return {{O::InsertLast, v[0]}, {O::InsertLast, v[1]}, {O::InsertLast, v[2]}, {O::InsertFirst, v[3]},
              {O::InsertAt, 2, v[4]}, {O::Search, sought}, {O::DeleteFirst}, {O::DeleteAt, 2}, {O::DeleteLast}};
    case ListKind::CircularDoubly:
      return {{O::InsertLast, v[0]}, {O::InsertLast, v[1]}, {O::InsertLast, v[2]}, {O::InsertFirst, v[3]},
              {O::InsertAt, 2, v[4]}, {O::Search, sought}, {O::DeleteKey, v[0]}, {O::DeleteFirst}, {O::Reverse}};
  }
  return {};
}

Trace FilmList(ListKind kind, const std::vector<ListOp>& script, std::string* printed_out) {
  Film film;
  const bool doubly = kind == ListKind::Doubly || kind == ListKind::CircularDoubly;
  const bool ring = kind == ListKind::CircularSingly || kind == ListKind::CircularDoubly;
  const bool has_tail = kind != ListKind::Singly;
  std::vector<int> list;  // head first
  std::string printed;
  std::map<int, std::string> names;  // node -> the pointers on it, for the next picture only
  std::map<int, Tone> tones;
  std::vector<int> reversed;  // while a singly list is reversed: the part already turned round
  bool reversing = false;
  const auto size = [&] { return static_cast<int>(list.size()); };
  const auto panel = [&](const std::vector<int>& values, const std::string& title, bool pointers) {
    ListPanel p;
    p.title = title;
    p.link = doubly ? "◀▶" : "─▶";
    p.back = ring && !values.empty() ? 0 : -1;
    for (int k = 0; k < static_cast<int>(values.size()); ++k) {
      ListPanel::Node node{S(At(values, k)), Tone::Plain, ""};
      if (pointers) {
        const bool tail = has_tail && k + 1 == static_cast<int>(values.size());
        node.names = Join(Join(k == 0 ? "head" : "", tail ? "tail" : ""), names.count(k) ? names[k] : "");
        if (tones.count(k)) node.tone = tones[k];
      }
      p.nodes.push_back(node);
    }
    return p;
  };
  const auto picture = [&](const std::string& caption) {
    if (reversing) film.Shot({panel(reversed, "reversed so far", false), panel(list, "still to go", false)}, caption);
    else film.Shot({panel(list, "", true)}, caption);
    names.clear();
    tones.clear();
  };
  // a pointer called `who` walked from the head to node `to`, one picture per node
  const auto walk = [&](const std::string& call, const std::string& who, int to) {
    for (int k = 0; k <= to; ++k) {
      if (k > 0) ++film.Count("hops");
      Name(names, k, who);
      tones[k] = Tone::Look;
      picture(call + ": " + who + (k == 0 ? " starts at the head." : " moves on to " + S(At(list, k)) + "."));
    }
  };
  // the walk of search and deleteKey: until the value, or all the way round
  const auto seek = [&](const std::string& call, int value) {
    int k = 0;
    for (; k < size() && At(list, k) != value; ++k) {
      if (k > 0) ++film.Count("hops");
      Name(names, k, "temp");
      tones[k] = Tone::Look;
      picture(call + ": " + S(At(list, k)) + " is not it.");
    }
    if (k > 0 && k < size()) ++film.Count("hops");
    return k < size() ? k : -1;
  };
  const char* kind_name[] = {"singly", "doubly", "circular singly", "circular doubly"};
  const bool singly = kind == ListKind::Singly;
  const std::string out_of_range = singly ? "Position out of range" : "Invalid position";
  // What deleting prints. The circular files put a space before the colon, except where noted.
  const std::string deleted = ring ? "Deleted value : " : "Deleted value: ";
  // node k is unlinked and freed, and `said` printed with its value
  const auto remove = [&](const std::string& call, int k, const std::string& said) {
    const int gone = At(list, k);
    printed += said + S(gone) + "\n";
    tones[k] = Tone::Change;
    picture(call + ": unlink " + S(gone) + ".");
    list.erase(list.begin() + k);
    picture(call + ": " + S(gone) + " is gone; links close the gap.");
  };
  const auto refuse = [&](const std::string& call) {  // a position the file does not accept
    printed += out_of_range + "\n";
    picture(call + ": " + out_of_range + ".");
  };
  const auto empty = [&](const std::string& call) { picture(call + ": the list is empty."); };
  picture(std::string("An empty ") + kind_name[static_cast<int>(kind)] + " linked list.");
  for (const ListOp& op : script) {
    ++film.Count("calls");
    switch (op.kind) {
      case ListOp::InsertFirst:
        list.insert(list.begin(), op.a);
        tones[0] = Tone::Change;
        picture("insertFirst(" + S(op.a) + "): the new head" + (ring ? "; tail links to it." : "."));
        break;
      case ListOp::InsertLast: {
        const std::string call = "insertLast(" + S(op.a) + ")";
        if (!has_tail && size() > 0) walk(call, "temp", size() - 1);  // no tail: find the end
        list.push_back(op.a);
        tones[size() - 1] = Tone::Change;
        picture(call + (size() == 1 ? ": the only node."
                        : has_tail  ? ": straight after the tail."
                                    : ": linked after temp."));
        break;
      }
      case ListOp::InsertAt: {
        const std::string call = "insertAt(" + S(op.a) + ", " + S(op.b) + ")";
        if (op.a > size()) {
          if (singly) walk(call, "temp", size() - 1);  // walks on until temp is NULL
          refuse(call);
          break;
        }
        if (op.a == 0) {  // insertFirst
          list.insert(list.begin(), op.b);
          tones[0] = Tone::Change;
          picture(call + ": the new head.");
          break;
        }
        if (op.a == size() && (kind == ListKind::Doubly || kind == ListKind::CircularSingly)) {  // insertLast
          list.push_back(op.b);
          tones[size() - 1] = Tone::Change;
          picture(call + ": straight after the tail.");
          break;
        }
        walk(call, "temp", op.a - 1);
        list.insert(list.begin() + op.a, op.b);
        Name(names, op.a - 1, "temp");
        tones[op.a] = Tone::Change;
        picture(call + ": linked in after temp.");
        break;
      }
      case ListOp::Search: {
        const std::string call = "search(" + S(op.a) + ")";
        if (list.empty()) {
          printed += "Empty\n";
          empty(call);
          break;
        }
        const int k = seek(call, op.a);
        if (k >= 0) {
          Name(names, k, "temp");
          tones[k] = Tone::Done;
          printed += "Data " + S(op.a) + " found at position " + S(k) + "\n";
          picture(call + ": found at position " + S(k) + ".");
        } else {
          printed += "Data " + S(op.a) + " not found\n";
          picture(call + (ring ? ": back at the head, not found." : ": reached NULL, not found."));
        }
        break;
      }
      case ListOp::DeleteFirst:
        if (list.empty()) empty("deleteFirst()");
        else remove("deleteFirst()", 0, deleted);
        break;
      case ListOp::DeleteLast:
        if (list.empty()) {
          empty("deleteLast()");
          break;
        }
        if (!doubly && size() > 1) walk("deleteLast()", "temp", size() - 2);  // no prev: find the one before
        remove("deleteLast()", size() - 1, deleted);
        break;
      case ListOp::DeleteAt: {
        const std::string call = "deleteAt(" + S(op.a) + ")";
        if (kind == ListKind::Doubly) {  // checks the position first, even on an empty list
          if (op.a >= size()) refuse(call);
          else if (op.a == 0 || op.a == size() - 1) remove(call, op.a, deleted);  // deleteFirst, deleteLast
          else {
            walk(call, "temp", op.a);  // to the node itself: it has prev
            remove(call, op.a, deleted);
          }
          break;
        }
        if (list.empty()) {
          empty(call);
          break;
        }
        if (op.a == 0) {  // deleteFirst
          remove(call, 0, deleted);
          break;
        }
        if (kind == ListKind::CircularSingly && op.a >= size()) {  // checked before the walk
          refuse(call);
          break;
        }
        walk(call, "temp", std::min(op.a - 1, size() - 1));  // to the one before, or the last
        if (op.a >= size()) refuse(call);
        else remove(call, op.a, kind == ListKind::CircularDoubly ? "Deleted: " : deleted);
        break;
      }
      case ListOp::DeleteKey: {
        const std::string call = "deleteKey(" + S(op.a) + ")";
        if (list.empty()) {
          empty(call);
          break;
        }
        const int k = seek(call, op.a);
        if (k < 0) {
          printed += kind == ListKind::Doubly ? std::string("Data not found\n")
                                              : "Node with given data: " + S(op.a) + " not found\n";
          picture(call + ": not in the list.");
          break;
        }
        // CircularDoubly hands the head and the tail to deleteFirst and deleteLast, which put a space
        // before the colon; it unlinks the only node, or one in the middle, itself, without.
        const bool handed = kind == ListKind::CircularDoubly && size() > 1 && (k == 0 || k == size() - 1);
        remove(call, k, handed ? "Deleted value : " : "Deleted value: ");
        break;
      }
      case ListOp::Reverse:
        if (list.empty()) {
          if (kind == ListKind::CircularDoubly) printed += "Empty List\n";
          empty("reverse()");
          break;
        }
        if (!doubly) {  // prev, current, next: each node in turn is pointed back at the one before
          reversing = true;
          picture("reverse(): take nodes off the front, one by one.");
          while (!list.empty()) {
            reversed.insert(reversed.begin(), list.front());
            list.erase(list.begin());
            picture(S(reversed.front()) + " now points back at " + (reversed.size() > 1 ? S(reversed[1]) : "NULL") +
                    ".");
          }
          list.swap(reversed);
          reversing = false;
          tones[0] = Tone::Done;
          picture("reverse(): the old tail is the head.");
          break;
        }
        for (int k = 0; k < size(); ++k) {  // swap next and prev at every node
          for (int i = 0; i < k; ++i) tones[i] = Tone::Done;
          tones[k] = Tone::Mark;
          Name(names, k, "curr");
          picture("reverse(): swap " + S(At(list, k)) + "'s next and prev.");
        }
        std::reverse(list.begin(), list.end());
        for (int k = 0; k < size(); ++k) tones[k] = Tone::Done;
        picture("reverse(): head and tail trade places.");
        break;
      case ListOp::Middle:
        if (list.empty()) {
          printed += "List is empty\n";
          empty("findMiddle()");
          break;
        }
        for (int slow = 0, fast = 0;; ++slow, fast += 2) {
          Name(names, slow, "slow");
          if (fast < size()) Name(names, fast, "fast");
          tones[slow] = Tone::Mark;
          if (fast + 1 >= size()) {  // fast or fast->next is NULL
            picture("findMiddle(): fast is done; the middle is " + S(At(list, slow)) + ".");
            break;
          }
          picture("findMiddle(): slow steps once, fast twice.");
        }
        break;
    }
  }
  std::string line, shown;
  for (int v : list) {
    line += S(v) + (doubly ? " <-> " : " -> ");
    shown += (shown.empty() ? "" : " ") + S(v);
  }
  printed += ring && list.empty() ? "Empty\n" : line + (ring ? "(back to head)\n" : "NULL\n");
  // the values if they fit on the caption's line, else the ends
  const std::string all = "Done: head to tail, " + shown + ".";
  picture(list.empty()       ? "Done: the list is empty."
          : all.size() <= 49 ? all
                             : "Done: " + S(size()) + " nodes, " + S(list.front()) + " to " + S(list.back()) + ".");
  if (printed_out) *printed_out = printed;
  return film.Take();
}

// ---- Floyd: a slow and a fast pointer meet inside a loop if there is one ----

Loop MakeLoop(const std::vector<int>& input) {
  auto rng = Seeded(input);
  Loop loop;
  loop.values = Values(input, static_cast<std::size_t>(Sized(input, 5, 8)));
  if (rng() % 4 != 0) loop.back = static_cast<int>(rng() % loop.values.size());
  return loop;
}

Trace FilmFloydCycle(const Loop& loop, std::vector<int>* found_out) {
  Film film;
  const int n = static_cast<int>(loop.values.size());
  int back = loop.back;
  const auto next = [&](int k) { return k + 1 < n ? k + 1 : back; };  // -1 is NULL
  const auto value = [&](int k) { return S(At(loop.values, k)); };
  std::map<int, std::string> names;
  std::map<int, Tone> tones;
  const auto picture = [&](const std::string& caption) {
    ListPanel p;
    p.back = back;
    for (int k = 0; k < n; ++k)
      p.nodes.push_back({value(k), tones.count(k) ? tones[k] : Tone::Plain, names.count(k) ? names[k] : ""});
    film.Shot({p}, caption);
    names.clear();
    tones.clear();
  };
  std::vector<int> found(loop.values.begin(), loop.values.end());
  names[0] = "head";
  picture("Does this list loop? Ask two pointers.");
  // getCycleMeetingPoint
  int slow = 0, fast = 0, meet = -1;
  while (fast >= 0 && next(fast) >= 0) {
    slow = next(slow);
    fast = next(next(fast));
    ++film.Count("steps");
    Name(names, slow, "slow");
    Name(names, fast, "fast");
    tones[slow] = Tone::Look;
    if (fast >= 0) tones[fast] = Tone::Mark;
    if (slow == fast) {
      meet = slow;
      picture("They meet at " + value(meet) + ": there is a loop.");
      break;
    }
    picture(fast < 0 || next(fast) < 0 ? "fast has run off the end." : "slow moves one, fast moves two.");
  }
  if (meet < 0) {
    picture("Done: fast reached NULL, so there is no loop.");
    found.insert(found.begin(), {0, -1, 0});
    if (found_out) *found_out = found;
    return film.Take();
  }
  // findCycleStart: one from the head, one from where they met, at the same pace
  int p1 = 0, p2 = meet;
  for (; p1 != p2; p1 = next(p1), p2 = next(p2)) {
    Name(names, p1, "p1");
    Name(names, p2, "p2");
    tones[p1] = tones[p2] = Tone::Look;
    picture("p1 from head, p2 from where they met: step both.");
  }
  const int start = p1;
  Name(names, start, "p1/p2");
  tones[start] = Tone::Mark;
  picture("Both reach " + value(start) + ": the loop starts there.");
  // getCycleLength
  int length = 0;
  for (int t = meet; length == 0 || t != meet; t = next(t)) ++length;
  for (int k = start, i = 0; i < length; ++i, k = next(k)) tones[k] = Tone::Done;
  picture("Around the loop and back: " + S(length) + (length == 1 ? " node." : " nodes."));
  // removeCycle: find the node whose next is the start of the loop
  int q1 = 0, q2 = meet;
  if (q1 == q2) {
    while (next(q2) != 0) q2 = next(q2);
  } else {
    for (; next(q1) != next(q2); q1 = next(q1)) q2 = next(q2);
  }
  Name(names, q2, "p2");
  tones[q2] = Tone::Change;
  picture(value(q2) + " is the last node of the loop: cut its link.");
  back = -1;
  picture("Done: loop at " + value(start) + ", " + S(length) + " long, now removed.");
  found.insert(found.begin(), {1, At(loop.values, start), length});
  if (found_out) *found_out = found;
  return film.Take();
}

// ---- skip list: sorted lists stacked in levels, each level skipping more ----

SkipScript MakeSkipScript(const std::vector<int>& input) {
  auto rng = Seeded(input);
  SkipScript script;
  script.seed = static_cast<unsigned>(rng() % 1000);  // short enough to type as your own
  const auto keys = Values(input, static_cast<std::size_t>(Sized(input, 6, 10)));
  for (int key : keys) script.ops.push_back({SkipOp::Insert, key});
  script.ops.push_back({SkipOp::Search, keys[rng() % keys.size()]});
  script.ops.push_back({SkipOp::Search, 100});  // keys have two digits
  script.ops.push_back({SkipOp::Delete, keys[rng() % keys.size()]});
  return script;
}

Trace FilmSkipList(const SkipScript& script, std::string* printed_out) {
  constexpr int kMaxLevel = 6;
  Film film;
  std::map<int, int> top;  // key -> the highest level it is on
  int level = 0;           // the highest level in use
  std::string printed;
  std::vector<std::pair<int, int>> path;  // (level, key) the last walk passed; key -1 is the head
  int fresh = -1, hit = -1;
  const auto passed = [&](int i, int key) {
    return std::find(path.begin(), path.end(), std::pair{i, key}) != path.end();
  };
  const auto picture = [&](const std::string& caption) {
    GridPanel grid;
    grid.columns.push_back("");
    for (const auto& kv : top) grid.columns.push_back(S(kv.first));
    for (int i = level; i >= 0; --i) {
      grid.rows.push_back("L" + S(i));
      auto& row = grid.cells.emplace_back();
      row.push_back({"H", passed(i, -1) ? Tone::Look : Tone::Dim});
      for (const auto& [key, height] : top) {
        const bool on = height >= i;
        Tone tone = !on ? Tone::Dim : key == fresh ? Tone::Change : key == hit ? Tone::Done
                    : passed(i, key) ? Tone::Look : Tone::Plain;
        row.push_back({on ? S(key) : "──", tone});
      }
    }
    film.Shot({grid}, caption);
    path.clear();
    fresh = hit = -1;
  };
  // where every call starts: right while the next key is smaller, else down a level
  const auto walk = [&](int key) {
    int at = -1;  // the head
    for (int i = level; i >= 0; --i) {
      path.emplace_back(i, at);
      for (;;) {
        auto it = at < 0 ? top.begin() : top.upper_bound(at);
        while (it != top.end() && it->second < i) ++it;  // the next node on this level
        if (it == top.end() || it->first >= key) break;
        at = it->first;
        path.emplace_back(i, at);
        ++film.Count("steps");
      }
    }
  };
  const auto display = [&] {
    for (int i = level; i >= 0; --i) {
      printed += "Level " + S(i) + ":";
      for (const auto& [key, height] : top)
        if (height >= i) printed += " " + S(key);
      printed += "\n";
    }
  };
  // rand() is the C library's, seeded as the test seeds it, so the levels match SkipList.c's
  std::srand(script.seed);
  picture("Sorted lists in levels; each one up skips more.");
  for (const SkipOp& op : script.ops) {
    const std::string key = S(op.key);
    walk(op.key);
    const bool there = top.count(op.key) > 0;
    switch (op.kind) {
      case SkipOp::Insert: {
        if (there) {  // no duplicates, and no coin flips for one
          hit = op.key;
          picture("insert(" + key + "): already there; no duplicates.");
          break;
        }
        picture("insert(" + key + "): walk right, then down, to its place.");
        int height = 0;
        while (std::rand() % 2 == 0 && height < kMaxLevel - 1) ++height;  // randomLevel()
        top[op.key] = height;
        level = std::max(level, height);
        fresh = op.key;
        picture("Coin flips put " + key + (height ? " on levels 0 to " + S(height) + "." : " on level 0 only."));
        break;
      }
      case SkipOp::Search:
        hit = there ? op.key : -1;
        printed += "search " + key + ": " + S(there) + "\n";
        picture("search(" + key + "): " + (there ? "found." : "the next key is bigger: not here."));
        break;
      case SkipOp::Delete:
        printed += "delete " + key + ": " + S(there) + "\n";
        if (!there) {
          picture("delete(" + key + "): not here; returns 0.");
          break;
        }
        fresh = op.key;
        picture("delete(" + key + "): unlink it on every level.");
        top.erase(op.key);
        while (level > 0 && std::none_of(top.begin(), top.end(), [&](const auto& kv) { return kv.second >= level; }))
          --level;
        break;
    }
  }
  display();
  picture("Done: " + S(static_cast<int>(top.size())) + (top.size() == 1 ? " key on " : " keys on ") + S(level + 1) +
          (level ? " levels." : " level."));
  if (printed_out) *printed_out = printed;
  return film.Take();
}

Trace RecordSinglyLinkedList(std::vector<int> input) {
  return FilmList(ListKind::Singly, MakeListScript(input, ListKind::Singly));
}
Trace RecordDoublyLinkedList(std::vector<int> input) {
  return FilmList(ListKind::Doubly, MakeListScript(input, ListKind::Doubly));
}
Trace RecordCircularSinglyLinkedList(std::vector<int> input) {
  return FilmList(ListKind::CircularSingly, MakeListScript(input, ListKind::CircularSingly));
}
Trace RecordCircularDoublyLinkedList(std::vector<int> input) {
  return FilmList(ListKind::CircularDoubly, MakeListScript(input, ListKind::CircularDoubly));
}
Trace RecordFloydCycle(std::vector<int> input) { return FilmFloydCycle(MakeLoop(input)); }
Trace RecordSkipList(std::vector<int> input) { return FilmSkipList(MakeSkipScript(input)); }

}  // namespace algoviz
