// Your own script for the stacks, queues and priority queues, by the names the C files give the
// functions: `ops: push 5, push 3, pop`.
#include <algorithm>
#include <cctype>
#include <map>

#include "custom/form.hpp"
#include "custom/registry.hpp"
#include "recorders/structures/structures.hpp"

namespace algoviz {
namespace {

using Kind = Action::Kind;
using Script = std::vector<Action>;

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
  Trace (*run)(const Script&);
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

bool LooksLikeANumber(const std::string& t) {
  const std::size_t digit = t[0] == '-' || t[0] == '+' ? 1 : 0;
  return digit < t.size() && std::isdigit(static_cast<unsigned char>(t[digit]));
}

const Call* Find(const Structure& s, const std::string& token) {
  for (const Call& c : s.calls)
    if (Lower(c.name) == Lower(token)) return &c;
  return nullptr;
}

const Call& Adder(const Structure& s) {  // the call that adds at the back, or the only one
  const Call* found = nullptr;
  for (const Call& c : s.calls)
    if (c.kind == Kind::Add && (!found || found->front)) found = &c;
  return *found;
}

std::string Calls(const Structure& s) {  // "push v, pop"
  std::string out;
  for (const Call& c : s.calls) out += (out.empty() ? "" : ", ") + std::string(c.name) + (c.kind == Kind::Add ? " v" : "");
  return out;
}

// Whose function a name is, when it is not this structure's.
const char* Owner(const std::string& token) {
  static const std::map<std::string, const char*> owners = {
      {"push", "a stack"},          {"pop", "a stack"},          {"enqueue", "a queue"},
      {"dequeue", "a queue"},       {"insertfront", "a deque"},  {"insertrear", "a deque"},
      {"deletefront", "a deque"},   {"deleterear", "a deque"},   {"insert", "a priority queue"},
      {"extractmax", "a priority queue"}, {"peekmax", "a priority queue"}};
  const auto found = owners.find(Lower(token));
  return found == owners.end() ? nullptr : found->second;
}

// The script typed, or nothing if it cannot be run. Taking from an empty structure is not refused:
// the C files allow it, so it runs, with a note on what the C does.
std::optional<Script> Read(Form& f, const Structure& s) {
  const Form::Field* field = f.Need("ops");
  if (!field) return std::nullopt;
  const auto& tokens = field->tokens;
  const std::string adder = Adder(s).name;
  if (tokens.empty()) {
    f.Refuse(field->line, "`ops:` is empty. Say what to do, like `ops: " + adder + " 5`.");
    return std::nullopt;
  }
  Script script;
  int held = 0, inserts = 0;
  struct Empty {
    int line, times;
  };
  std::map<std::string, Empty> empty;  // by call: the first line it found the structure empty
  const Call* before = nullptr;
  for (std::size_t k = 0; k < tokens.size(); ++k) {
    const Form::Token& t = tokens[k];
    const Call* call = Find(s, t.text);
    if (!call && LooksLikeANumber(t.text)) {
      f.Refuse(t.line, before && before->kind != Kind::Add
                           ? std::string(before->name) + " takes no value, so `" + Shown(t.text) +
                                 "` is left over. To add it, write `" + adder + " " + Shown(t.text) + "`."
                           : "`" + Shown(t.text) + "` has no function in front of it. Each value needs its own, like `" +
                                 adder + " " + Shown(t.text) + "`.");
      return std::nullopt;
    }
    if (!call) {
      const char* owner = Owner(t.text);
      f.Refuse(t.line, owner ? "`" + t.text + "` is what " + owner + " does. " + s.file + " has: " + Calls(s) + "."
                             : "`" + Shown(t.text) + "` is not a function here. " + s.file + " has: " + Calls(s) + ".");
      return std::nullopt;
    }
    before = call;
    if (call->kind == Kind::Add) {
      if (k + 1 == tokens.size() || Find(s, tokens[k + 1].text) || Owner(tokens[k + 1].text)) {
        f.Refuse(t.line, std::string("`") + call->name + "` needs a value after it, like `" + call->name + " 5`.");
        return std::nullopt;
      }
      const auto value = f.Number(tokens[++k], 0, 99, s.why_value);
      if (!value) return std::nullopt;
      ++held;
      ++inserts;
      if ((s.slot_per_insert ? inserts : held) > s.most) {
        f.Refuse(t.line, std::string("That ") + call->name + " is one too many: " + s.why_most + ".");
        return std::nullopt;
      }
      script.push_back({Kind::Add, *value, call->front});
      continue;
    }
    if (held == 0) {
      ++empty.try_emplace(call->name, Empty{t.line, 0}).first->second.times;
    } else if (call->kind == Kind::Remove) {
      --held;
    }
    script.push_back({call->kind, 0, call->front});
  }
  for (const auto& [name, e] : empty) {
    f.Note(e.line, "`" + name + "` on an empty " + s.what + (e.times > 1 ? " (" + std::to_string(e.times) + " times)" : "") +
                       ": " + s.file + " " + s.when_empty);
  }
  return script;
}

// What the values inserted, in order, do to a heap or a search tree.
std::vector<int> Inserted(const Script& script) {
  std::vector<int> v;
  for (const Action& a : script)
    if (a.kind == Kind::Add) v.push_back(a.value);
  return v;
}

void HeapNotes(Form& f, const Script& script) {
  const std::vector<int> v = Inserted(script);
  if (v.size() < 3) return;
  if (std::ranges::adjacent_find(v, std::greater_equal<>()) == v.end())
    f.Note(0, "Each value is larger than every one before it, so each climbs all the way to the root: "
              "the most swaps an insert can take, log n.");
  else if (std::ranges::is_sorted(v, std::greater<>()))
    f.Note(0, "Each value is no larger than the ones before it, so it stays where it lands: no swaps at all.");
}

void TreeNotes(Form& f, const Script& script) {
  const std::vector<int> v = Inserted(script);
  if (v.size() < 3) return;
  if (std::ranges::is_sorted(v))  // ties go right as well
    f.Note(0, "Smallest first: every node goes right, so the tree is one chain and findMax walks all of it. "
              "O(n), not O(log n).");
  else if (std::ranges::adjacent_find(v, std::less_equal<>()) == v.end())
    f.Note(0, "Largest first: every node goes left, so the tree is one chain, but the largest stays at the root "
              "and findMax is instant.");
}

using Notes = void (*)(Form&, const Script&);
void NoNotes(Form&, const Script&) {}

// The script as text: six calls to a line.
std::string Text(const Structure& s, const Script& script) {
  std::string out = "ops:";
  int count = 0;
  for (const Action& a : script) {
    const auto call = std::ranges::find_if(s.calls, [&](const Call& c) { return c.kind == a.kind && c.front == a.front; });
    out += count == 0 ? " " : count % 6 == 0 ? ",\n  " : ", ";
    out += call->name;
    if (a.kind == Kind::Add) out += " " + std::to_string(a.value);
    ++count;
  }
  return out;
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

std::vector<Example> Priority(const char* smallest_first, const char* largest_first) {
  return {{"the largest comes out first", "ops: insert 30, insert 70, insert 10, insert 50,\n  extractMax, extractMax"},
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
                      {{"last in, first out", "ops: push 1, push 2, push 3, pop, pop, pop"},
                       {"push and pop in turn", "ops: push 5, pop, push 6, pop, push 7"},
                       {"pop on an empty stack", "ops: push 4, pop, pop"},
                       {"a value with no push (refused)", "ops: push 5, 6"},
                       {"a queue's enqueue (refused)", "ops: enqueue 5"}}};
  all[l + "Queue"] = {"ops: enqueue v (v is 0 to 99) or dequeue, in order",
                      ListText<kQueue, Ends::Queue>,
                      Run<kQueue, NoNotes>,
                      {{"first in, first out", "ops: enqueue 1, enqueue 2, enqueue 3, dequeue, dequeue"},
                       {"each enqueue walks further", "ops: enqueue 10, enqueue 20, enqueue 30, enqueue 40,\n  enqueue 50, enqueue 60"},
                       {"dequeue on an empty queue", "ops: dequeue, enqueue 8"},
                       {"a stack's push (refused)", "ops: push 5"},
                       {"dequeue with a value (refused)", "ops: enqueue 3, dequeue 3"}}};
  all[l + "CircularQueue"] = {"ops: enqueue v (v is 0 to 99) or dequeue, in order",
                              ListText<kCircularQueue, Ends::Queue>,
                              Run<kCircularQueue, NoNotes>,
                              {{"first in, first out", "ops: enqueue 1, enqueue 2, enqueue 3, dequeue, dequeue"},
                               {"a tail pointer: no walk", "ops: enqueue 10, enqueue 20, enqueue 30, enqueue 40,\n  enqueue 50, enqueue 60"},
                               {"empty it, then fill it again", "ops: enqueue 1, dequeue, dequeue, enqueue 2"},
                               {"a stack's pop (refused)", "ops: enqueue 1, pop"}}};
  all[l + "Deque"] = {"ops: insertFront v, insertRear v (v is 0 to 99), deleteFront or deleteRear",
                      ListText<kDeque, Ends::Deque>,
                      Run<kDeque, NoNotes>,
                      {{"both ends", "ops: insertFront 1, insertRear 2, insertFront 3,\n  deleteRear, deleteFront"},
                       {"one end only: a stack", "ops: insertFront 1, insertFront 2, insertFront 3,\n  deleteFront, deleteFront"},
                       {"in at the rear, out at the front: a queue",
                        "ops: insertRear 1, insertRear 2, insertRear 3,\n  deleteFront, deleteFront"},
                       {"delete from an empty deque", "ops: insertRear 5, deleteRear, deleteFront"},
                       {"insertRear with no value (refused)", "ops: insertRear, deleteFront"}}};
  const char* pq_help = "ops: insert v (v is 0 to 99), extractMax or peekMax";
  all[l + "ArrayPriorityQueue"] = {pq_help, PriorityText<kArrayPq, ~std::size_t{0}>, Run<kArrayPq, NoNotes>,
                                   Priority("inserted smallest first", "inserted largest first")};
  all[p + "HeapPriorityQueue"] = {pq_help, PriorityText<kHeapPq, ~std::size_t{0}>, Run<kHeapPq, HeapNotes>,
                                  Priority("smallest first: each climbs to the root", "largest first: no swaps")};
  all[p + "BSTPriorityQueue"] = {"ops: insert v (v is 0 to 99, 12 at once), extractMax or peekMax",
                                 PriorityText<kBstPq, 12>, Run<kBstPq, TreeNotes>,
                                 Priority("smallest first: a chain to the right", "largest first: a chain to the left")};
}

}  // namespace algoviz
