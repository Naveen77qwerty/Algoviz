// Your own script for the stacks, queues and priority queues, by the names the C files give the
// functions: `ops: push 5, push 3, pop`.
#include <algorithm>
#include <cctype>
#include <map>

#include "custom/calls.hpp"
#include "custom/registry.hpp"
#include "recorders/structures/structures.hpp"

namespace algoviz {
namespace {

using Kind = Action::Kind;
using Actions = std::vector<Action>;

constexpr int kMostNodes = 48;  // what the screen shows at 80 columns, as for the bars (kMaxBars)

// One function of the C file that the script can call.
struct Call {
  const char* name;
  Kind kind;
  bool front = false;  // lists: at the head
};

struct Structure {
  const char* file;  // "Stack.c"
  const char* what;  // "stack"
  std::vector<Call> calls;
  Trace (*run)(const Actions&);
  int most;              // values it may hold
  bool slot_per_insert;  // an array with a slot for every insert, so it is inserts that are counted
  const char* why_most;
  const char* why_value;
  const char* when_empty;  // what the C does when asked to take from it, or look at it, empty
  const char* why_long;    // what makes a run long
};

std::string Lower(std::string s) {
  for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return s;
}

// The calls as the reader takes them. A name from another structure says whose it is.
Calls CallsOf(const Structure& s) {
  static const std::map<std::string, std::string> owners = {
      {"push", "a stack"},         {"pop", "a stack"},          {"enqueue", "a queue"},
      {"dequeue", "a queue"},      {"insertfront", "a deque"},  {"insertrear", "a deque"},
      {"deletefront", "a deque"},  {"deleterear", "a deque"},   {"insert", "a priority queue"},
      {"extractmax", "a priority queue"}, {"peekmax", "a priority queue"}};
  Calls calls{s.file, {}, {}};
  for (const Call& c : s.calls) {
    calls.signatures.push_back({c.name});
    if (c.kind == Kind::Add) calls.signatures.back().params.push_back({"v", 0, 99, s.why_value});
  }
  for (const auto& entry : owners) {  // not [name, owner]: Clang 14 can't capture those in a lambda
    const std::string& name = entry.first;
    const bool ours = std::ranges::any_of(s.calls, [&](const Call& c) { return Lower(c.name) == name; });
    if (!ours) calls.elsewhere[name] = "is what " + entry.second + " does";
  }
  return calls;
}

// The script typed, or nothing if it cannot be run. Taking from an empty structure is not refused:
// the C files allow it, so it runs, with a note on what the C does.
std::optional<Actions> Read(Form& f, const Structure& s) {
  const auto calls = ReadCalls(f, "ops", CallsOf(s));
  if (!calls) return std::nullopt;
  Actions script;
  int held = 0, inserts = 0;
  struct Empty {
    int line, times;
  };
  std::map<std::string, Empty> empty;  // by call: the first line it found the structure empty
  for (const Called& called : *calls) {
    const Call& call = s.calls[called.which];
    if (call.kind == Kind::Add) {
      ++held;
      ++inserts;
      if ((s.slot_per_insert ? inserts : held) > s.most) {
        f.Refuse(called.line, std::string("That ") + call.name + " is one too many: " + s.why_most + ".");
        return std::nullopt;
      }
      script.push_back({Kind::Add, called.args[0], call.front});
      continue;
    }
    if (held == 0) {
      ++empty.try_emplace(call.name, Empty{called.line, 0}).first->second.times;
    } else if (call.kind == Kind::Remove) {
      --held;
    }
    script.push_back({call.kind, 0, call.front});
  }
  for (const auto& [name, e] : empty) {
    f.Note(e.line, "`" + name + "` on an empty " + s.what +
                       (e.times > 1 ? " (" + std::to_string(e.times) + " times)" : "") + ": " + s.file + " " +
                       s.when_empty);
  }
  return script;
}

// What the values inserted, in order, do to a heap or a search tree.
std::vector<int> Inserted(const Actions& script) {
  std::vector<int> v;
  for (const Action& a : script)
    if (a.kind == Kind::Add) v.push_back(a.value);
  return v;
}

void HeapNotes(Form& f, const Actions& script) {
  const std::vector<int> v = Inserted(script);
  if (v.size() < 3) return;
  if (std::ranges::adjacent_find(v, std::greater_equal<>()) == v.end())
    f.Note(0, "Each value is larger than every one before it, so each climbs all the way to the root: "
              "the most swaps an insert can take, log n.");
  else if (std::ranges::is_sorted(v, std::greater<>()))
    f.Note(0, "Each value is no larger than the ones before it, so it stays where it lands: no swaps at all.");
}

void TreeNotes(Form& f, const Actions& script) {
  const std::vector<int> v = Inserted(script);
  if (v.size() < 3) return;
  if (std::ranges::is_sorted(v))  // ties go right as well
    f.Note(0, "Smallest first: every node goes right, so the tree is one chain and findMax walks all of it. "
              "O(n), not O(log n).");
  else if (std::ranges::adjacent_find(v, std::less_equal<>()) == v.end())
    f.Note(0, "Largest first: every node goes left, so the tree is one chain, but the largest stays at the root "
              "and findMax is instant.");
}

using Notes = void (*)(Form&, const Actions&);
void NoNotes(Form&, const Actions&) {}

// The script as text.
std::string Text(const Structure& s, const Actions& script) {
  std::vector<std::string> calls;
  for (const Action& a : script) {
    const auto call =
        std::ranges::find_if(s.calls, [&](const Call& c) { return c.kind == a.kind && c.front == a.front; });
    calls.push_back(call->name + (a.kind == Kind::Add ? " " + std::to_string(a.value) : ""));
  }
  return Script("ops", calls);
}

// The most a structure takes: `count` values added by `add`, then `then`.
const char* Most(const char* add, int count, std::vector<std::string> then = {}) {
  std::vector<std::string> calls;
  for (int k = 0; k < count; ++k) calls.push_back(std::string(add) + " " + std::to_string((k * 37 + 11) % 100));
  calls.insert(calls.end(), then.begin(), then.end());
  return Kept(Script("ops", calls));
}

template <const Structure& S, Notes N>
Outcome Run(const std::string& text) {
  Form f(text, {{"ops", "what to do, in order"}});
  const auto script = Read(f, S);
  if (!script) return f.Refused();
  N(f, *script);
  return f.Run(S.run(*script), S.why_long);
}

const char* kNodes = "48 nodes at once fill the screen at 80 columns";
const char* kBoxes = "a node is drawn two digits wide";
const char* kTaken = "returns NULL, and nothing changes. Taking from empty is called underflow.";

const Structure kStack{"Stack.c", "stack", {{"push", Kind::Add, true}, {"pop", Kind::Remove, true}},
                       StackRun, kMostNodes, false, kNodes, kBoxes, kTaken, ""};
const Structure kQueue{"Queue.c", "queue", {{"enqueue", Kind::Add}, {"dequeue", Kind::Remove, true}},
                       QueueRun, kMostNodes, false, kNodes, kBoxes, kTaken,
                       "Each enqueue walks to the last node: Queue.c keeps no tail pointer."};
const Structure kCircularQueue{"CircularQueue.c", "queue", {{"enqueue", Kind::Add}, {"dequeue", Kind::Remove, true}},
                               CircularQueueRun, kMostNodes, false, kNodes, kBoxes, kTaken, ""};
const Structure kDeque{"Deque.c", "deque",
                       {{"insertFront", Kind::Add, true}, {"insertRear", Kind::Add},
                        {"deleteFront", Kind::Remove, true}, {"deleteRear", Kind::Remove}},
                       DequeRun, kMostNodes, false, kNodes, kBoxes,
                       "prints \"Deque is empty\", and nothing changes. Taking from empty is called underflow.", ""};
const char* kQueueEmpty = "prints \"Queue is empty\" and returns -1, and nothing changes.";
const Structure kArrayPq{"ArrayPriorityQueue.c", "queue",
                         {{"insert", Kind::Add}, {"extractMax", Kind::Remove}, {"peekMax", Kind::Peek}},
                         ArrayPriorityQueueRun, kMostNodes, true,
                         "each insert takes a slot of the array, and 48 bars fill the screen at 80 columns",
                         "bars are drawn 0 to 99 tall", kQueueEmpty,
                         "Each peekMax and extractMax scans the whole array, O(n)."};
const Structure kHeapPq{"HeapPriorityQueue.c", "queue",
                        {{"insert", Kind::Add}, {"extractMax", Kind::Remove}, {"peekMax", Kind::Peek}},
                        HeapPriorityQueueRun, kMostNodes, true,
                        "each insert takes a slot of the array, and 48 bars fill the screen at 80 columns",
                        "bars are drawn 0 to 99 tall", kQueueEmpty, ""};
const Structure kBstPq{"BSTPriorityQueue.c", "queue",
                       {{"insert", Kind::Add}, {"extractMax", Kind::Remove}, {"peekMax", Kind::Peek}},
                       BstPriorityQueueRun, 12, false,
                       "a tree is drawn one node to a line, so 12 nodes at once is what fits", kBoxes, kQueueEmpty,
                       "Each call walks down the tree, as far as it is tall."};

// What the generated problem runs, as text.
template <const Structure& S, Ends E>
std::string ListText(const std::vector<int>& input) {
  return Text(S, ListScript(input, E));
}
template <const Structure& S, std::size_t Most>
std::string PriorityText(const std::vector<int>& input) {
  return Text(S, PriorityScript(input, Most));
}

std::vector<Example> Priority(const char* smallest_first, const char* largest_first, int most) {
  return {{"the most it takes", Most("insert", most, {"peekMax", "extractMax", "extractMax"})},
          {"the largest comes out first", "ops: insert 30, insert 70, insert 10, insert 50,\n  extractMax, extractMax"},
          {"peekMax looks and leaves it in", "ops: insert 5, insert 9, peekMax, peekMax"},
          {smallest_first, "ops: insert 10, insert 20, insert 30, insert 40, insert 50,\n  insert 60, extractMax"},
          {largest_first, "ops: insert 60, insert 50, insert 40, insert 30, insert 20,\n  insert 10, extractMax"},
          {"extractMax on an empty queue", "ops: extractMax, insert 4"},
          {"a value of 100 (refused)", "ops: insert 100"},
          {"a stack's push (refused)", "ops: push 5"}};
}

}  // namespace

void AddStructures(Customs& all) {
  const std::string l = "data_structures/linear/stack_&_queues/", p = "data_structures/non-linear/Priority_Queue/";
  all[l + "Stack"] = {"ops: push v (v is 0 to 99) or pop, in order",
                      ListText<kStack, Ends::Stack>,
                      Run<kStack, NoNotes>,
                      {{"the most: 48 nodes", Most("push", kMostNodes, {"pop"})},
                       {"last in, first out", "ops: push 1, push 2, push 3, pop, pop, pop"},
                       {"push and pop in turn", "ops: push 5, pop, push 6, pop, push 7"},
                       {"pop on an empty stack", "ops: push 4, pop, pop"},
                       {"a value with no push (refused)", "ops: push 5, 6"},
                       {"a queue's enqueue (refused)", "ops: enqueue 5"}}};
  all[l + "Queue"] = {"ops: enqueue v (v is 0 to 99) or dequeue, in order",
                      ListText<kQueue, Ends::Queue>,
                      Run<kQueue, NoNotes>,
                      {{"the most: 48 nodes", Most("enqueue", kMostNodes, {"dequeue"})},
                       {"first in, first out", "ops: enqueue 1, enqueue 2, enqueue 3, dequeue, dequeue"},
                       {"each enqueue walks further",
                        "ops: enqueue 10, enqueue 20, enqueue 30, enqueue 40,\n  enqueue 50, enqueue 60"},
                       {"dequeue on an empty queue", "ops: dequeue, enqueue 8"},
                       {"a stack's push (refused)", "ops: push 5"},
                       {"dequeue with a value (refused)", "ops: enqueue 3, dequeue 3"}}};
  all[l + "CircularQueue"] = {"ops: enqueue v (v is 0 to 99) or dequeue, in order",
                              ListText<kCircularQueue, Ends::Queue>,
                              Run<kCircularQueue, NoNotes>,
                              {{"the most: 48 nodes", Most("enqueue", kMostNodes, {"dequeue"})},
                               {"first in, first out", "ops: enqueue 1, enqueue 2, enqueue 3, dequeue, dequeue"},
                               {"a tail pointer: no walk",
                                "ops: enqueue 10, enqueue 20, enqueue 30, enqueue 40,\n  enqueue 50, enqueue 60"},
                               {"empty it, then fill it again", "ops: enqueue 1, dequeue, dequeue, enqueue 2"},
                               {"a stack's pop (refused)", "ops: enqueue 1, pop"}}};
  all[l + "Deque"] = {"ops: insertFront v, insertRear v (v is 0 to 99), deleteFront or deleteRear",
                      ListText<kDeque, Ends::Deque>,
                      Run<kDeque, NoNotes>,
                      {{"the most: 48 nodes", Most("insertRear", kMostNodes, {"deleteFront", "deleteRear"})},
                       {"both ends", "ops: insertFront 1, insertRear 2, insertFront 3,\n  deleteRear, deleteFront"},
                       {"one end only: a stack",
                        "ops: insertFront 1, insertFront 2, insertFront 3,\n  deleteFront, deleteFront"},
                       {"in at the rear, out at the front: a queue",
                        "ops: insertRear 1, insertRear 2, insertRear 3,\n  deleteFront, deleteFront"},
                       {"delete from an empty deque", "ops: insertRear 5, deleteRear, deleteFront"},
                       {"insertRear with no value (refused)", "ops: insertRear, deleteFront"}}};
  const char* pq_help = "ops: insert v (v is 0 to 99), extractMax or peekMax";
  all[l + "ArrayPriorityQueue"] = {pq_help, PriorityText<kArrayPq, ~std::size_t{0}>, Run<kArrayPq, NoNotes>,
                                   Priority("inserted smallest first", "inserted largest first", kMostNodes)};
  all[p + "HeapPriorityQueue"] = {pq_help, PriorityText<kHeapPq, ~std::size_t{0}>, Run<kHeapPq, HeapNotes>,
                                  Priority("smallest first: each climbs to the root", "largest first: no swaps",
                                           kMostNodes)};
  all[p + "BSTPriorityQueue"] = {"ops: insert v (v is 0 to 99, 12 at once), extractMax or peekMax",
                                 PriorityText<kBstPq, 12>, Run<kBstPq, TreeNotes>,
                                 Priority("smallest first: a chain to the right",
                                          "largest first: a chain to the left", 12)};
}

}  // namespace algoviz
