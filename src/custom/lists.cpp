// Your own script for the linked lists, by the names the C files give the functions, and your own
// list for Floyd's cycle detection.
#include <algorithm>
#include <cctype>
#include <map>
#include <set>

#include "custom/calls.hpp"
#include "custom/registry.hpp"
#include "recorders/lists/lists.hpp"

namespace algoviz {
namespace {

constexpr int kMostNodes = 16;  // two rows of boxes with their pointer names, at 80 columns
constexpr int kMostKeys = 14;   // skip list columns, three cells each, across the picture

const Param kValue{"v", 0, 99, "a node is drawn two digits wide"};
const Param kSought{"v", 0, 999, "the caption has room for three digits"};
const Param kPosition{"p", 0, 99, "positions count from 0, the head, and a list here holds at most 16", 1};

struct ListCall {
  Signature signature;
  ListOp::Kind kind;
};

const std::vector<ListCall>& AllCalls() {
  static const std::vector<ListCall> all = {
      {{"insertFirst", {kValue}}, ListOp::InsertFirst}, {{"insertLast", {kValue}}, ListOp::InsertLast},
      {{"insertAt", {kPosition, kValue}}, ListOp::InsertAt}, {{"deleteFirst"}, ListOp::DeleteFirst},
      {{"deleteLast"}, ListOp::DeleteLast},           {{"deleteAt", {kPosition}}, ListOp::DeleteAt},
      {{"deleteKey", {kSought}}, ListOp::DeleteKey},  {{"search", {kSought}}, ListOp::Search},
      {{"reverse"}, ListOp::Reverse},                 {{"findMiddle"}, ListOp::Middle}};
  return all;
}

struct List {
  ListKind kind;
  const char* file;
  std::vector<ListOp::Kind> has;
  const char* out_of_range;  // what it prints for a position past the end
};

const std::vector<ListOp::Kind> kAllButMiddle = {ListOp::InsertFirst, ListOp::InsertLast, ListOp::InsertAt,
                                                 ListOp::DeleteFirst, ListOp::DeleteLast, ListOp::DeleteAt,
                                                 ListOp::DeleteKey,   ListOp::Search,     ListOp::Reverse};
const List kSingly{ListKind::Singly, "SinglyLinkedList.c",
                   {ListOp::InsertFirst, ListOp::InsertLast, ListOp::InsertAt, ListOp::DeleteFirst, ListOp::DeleteLast,
                    ListOp::DeleteAt, ListOp::DeleteKey, ListOp::Search, ListOp::Reverse, ListOp::Middle},
                   "Position out of range"};
const List kDoubly{ListKind::Doubly, "DoublyLinkedList.c", kAllButMiddle, "Invalid position"};
const List kCircularSingly{ListKind::CircularSingly, "CircularSinglyLinkedList.c",
                           {ListOp::InsertFirst, ListOp::InsertLast, ListOp::InsertAt, ListOp::DeleteFirst,
                            ListOp::DeleteLast, ListOp::DeleteAt, ListOp::Search},
                           "Invalid position"};
const List kCircularDoubly{ListKind::CircularDoubly, "CircularDoublyLinkedList.c", kAllButMiddle, "Invalid position"};

const ListCall& CallFor(ListOp::Kind kind) {
  return *std::ranges::find(AllCalls(), kind, &ListCall::kind);
}

Calls CallsOf(const List& l) {
  Calls calls{l.file, {}, {{"push", "is what a stack does"}, {"pop", "is what a stack does"},
                           {"enqueue", "is what a queue does"}, {"dequeue", "is what a queue does"}}};
  for (ListOp::Kind kind : l.has) calls.signatures.push_back(CallFor(kind).signature);
  for (const ListCall& c : AllCalls()) {
    if (std::ranges::find(l.has, c.kind) != l.has.end()) continue;
    std::string name = c.signature.name;
    for (char& ch : name) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    calls.elsewhere[name] = c.kind == ListOp::Middle ? "is only in SinglyLinkedList.c" : "is not written in this file";
  }
  return calls;
}

std::string Text(const std::vector<ListOp>& script) {
  std::vector<std::string> calls;
  for (const ListOp& op : script) {
    const ListCall& call = CallFor(op.kind);
    std::string one = call.signature.name;
    if (!call.signature.params.empty()) one += " " + std::to_string(op.a);
    if (call.signature.params.size() == 2) one += " " + std::to_string(op.b);
    calls.push_back(one);
  }
  return Script("ops", calls);
}

// The most a list takes, 16 nodes, then `then`.
const char* Most(std::vector<std::string> then) {
  std::vector<std::string> calls;
  for (int k = 0; k < kMostNodes; ++k) calls.push_back("insertLast " + std::to_string((k * 37 + 11) % 100));
  calls.insert(calls.end(), then.begin(), then.end());
  return Kept(Script("ops", calls));
}

// Something the C file turns down without changing anything: `head` names the call, `body` says
// what happens. The same note twice is said once, with how often.
struct Turned {
  int line, times;
  std::string head, body;
};
using Turns = std::map<std::string, Turned>;
void Turn(Turns& turns, int line, const std::string& head, const std::string& body) {
  ++turns.try_emplace(head + body, Turned{line, 0, head, body}).first->second.times;
}
void Say(Form& f, const Turns& turns) {
  for (const auto& [key, t] : turns)
    f.Note(t.line, t.head + (t.times > 1 ? " (" + std::to_string(t.times) + " times)" : "") + ": " + t.body);
}

template <const List& L>
Outcome RunList(const std::string& text) {
  Form f(text, {{"ops", "what to do, in order"}});
  const Calls calls = CallsOf(L);
  const auto called = ReadCalls(f, "ops", calls);
  if (!called) return f.Refused();
  std::vector<ListOp> script;
  std::vector<int> list;  // as the C file leaves it, to know its size and what is in it
  Turns turns;
  for (const Called& c : *called) {
    const ListOp::Kind kind = L.has[c.which];
    const std::string name = CallFor(kind).signature.name;
    const int a = c.args.empty() ? 0 : c.args[0], b = c.args.size() > 1 ? c.args[1] : 0;
    const int size = static_cast<int>(list.size());
    const std::string nodes = std::to_string(size) + (size == 1 ? " node" : " nodes");
    const auto past_end = [&](int last) {  // p can be 0 to last
      Turn(turns, c.line, "`" + name + " " + std::to_string(a) + "` is past the end",
           "the list had " + nodes + ", so p can " + (last ? "be 0 to " + std::to_string(last) : std::string("only be 0")) +
               ". " + L.file + " prints \"" + L.out_of_range + "\", and nothing changes.");
    };
    const auto when_empty = [&] {
      Turn(turns, c.line, "`" + name + "` on an empty list", std::string(L.file) + " returns NULL, and nothing changes.");
    };
    switch (kind) {
      case ListOp::InsertFirst: list.insert(list.begin(), a); break;
      case ListOp::InsertLast: list.push_back(a); break;
      case ListOp::InsertAt:
        if (a > size) past_end(size);
        else list.insert(list.begin() + a, b);
        break;
      case ListOp::DeleteFirst:
      case ListOp::DeleteLast:
      case ListOp::DeleteKey:
        if (list.empty()) when_empty();
        else if (kind == ListOp::DeleteFirst) list.erase(list.begin());
        else if (kind == ListOp::DeleteLast) list.pop_back();
        else if (const auto at = std::ranges::find(list, a); at != list.end()) list.erase(at);
        break;
      case ListOp::DeleteAt:  // DoublyLinkedList.c checks the position before it looks for an empty list
        if (list.empty() && L.kind == ListKind::Doubly)
          Turn(turns, c.line, "`deleteAt " + std::to_string(a) + "` on an empty list",
               "DoublyLinkedList.c checks the position first and prints \"Invalid position\". Nothing changes.");
        else if (list.empty()) when_empty();
        else if (a >= size) past_end(size - 1);
        else list.erase(list.begin() + a);
        break;
      case ListOp::Reverse: std::ranges::reverse(list); break;
      case ListOp::Search:
      case ListOp::Middle: break;
    }
    if (static_cast<int>(list.size()) > kMostNodes) {
      f.Refuse(c.line, "That " + name + " is one too many: 16 nodes at once is what fits on the screen.");
      return f.Refused();
    }
    script.push_back({kind, a, b});
  }
  Say(f, turns);
  return f.Run(FilmList(L.kind, script), "Each call that walks the list shows every node it passes.");
}

template <const List& L>
std::string ListText(const std::vector<int>& input) {
  return Text(MakeListScript(input, L.kind));
}

// ---- Floyd ----

std::string FloydText(const std::vector<int>& input) {
  const Loop loop = MakeLoop(input);
  return "values: " + Join(loop.values) + "\nback: " + std::to_string(loop.back);
}

Outcome RunFloyd(const std::string& text) {
  Form f(text, {{"values", "the nodes' values, head first"},
                {"back", "where the last node points: a node's place, or -1 for NULL"}});
  const auto values = f.Ints("values", 0, 99, "a node is drawn two digits wide", 1, kMostNodes,
                             "16 nodes fit on the screen");
  if (!values) return f.Refused();
  const int n = static_cast<int>(values->size());
  const auto back = f.Int("back", -1, n - 1,
                          "-1 is NULL, and " + (n == 1 ? std::string("0 is the node") : "0 to " + std::to_string(n - 1) +
                                                                                             " are the nodes"));
  if (!back) return f.Refused();
  const std::set<int> distinct(values->begin(), values->end());
  if (static_cast<int>(distinct.size()) < n)
    f.Note(f.Find("values")->line, "Some values repeat. The pointers compare nodes, not values, so that changes nothing.");
  if (*back == n - 1) f.Note(f.Find("back")->line, "The last node points to itself: a loop of one node.");
  return f.Run(FilmFloydCycle({*values, *back}));
}

// ---- skip list ----

const Calls kSkipCalls{"SkipList.c",
                       {{"insert", {{"k", 0, 99, "a column is two digits wide"}}},
                        {"search", {{"k", 0, 999, "the caption has room for three digits"}}},
                        {"delete", {{"k", 0, 999, "the caption has room for three digits"}}}},
                       {}};

std::string SkipText(const std::vector<int>& input) {
  const SkipScript script = MakeSkipScript(input);
  std::vector<std::string> calls;
  for (const SkipOp& op : script.ops)
    calls.push_back(std::string(kSkipCalls.signatures[static_cast<std::size_t>(op.kind)].name) + " " +
                    std::to_string(op.key));
  return "seed: " + std::to_string(script.seed) + "\n" + Script("ops", calls);
}

Outcome RunSkip(const std::string& text) {
  Form f(text, {{"seed", "a number for srand(): it decides the coin flips that give each node its levels"},
                {"ops", "what to do, in order"}});
  const auto seed = f.Int("seed", 0, 999, "any of a thousand seeds gives other towers");
  const auto called = ReadCalls(f, "ops", kSkipCalls);
  if (!seed || !called) return f.Refused();
  SkipScript script{static_cast<unsigned>(*seed), {}};
  std::set<int> keys;
  Turns turns;
  for (const Called& c : *called) {
    const auto kind = static_cast<SkipOp::Kind>(c.which);
    const int key = c.args[0];
    if (kind == SkipOp::Insert && !keys.insert(key).second) {
      Turn(turns, c.line, "`insert " + std::to_string(key) + "` again",
           "SkipList.c keeps no duplicates, so it does nothing and flips no coins.");
    }
    if (kind == SkipOp::Delete) keys.erase(key);
    if (static_cast<int>(keys.size()) > kMostKeys) {
      f.Refuse(c.line, "That insert is one too many: 14 keys at once fill the width of the picture.");
      return f.Refused();
    }
    script.ops.push_back({kind, key});
  }
  Say(f, turns);
  return f.Run(FilmSkipList(script));
}

}  // namespace

void AddLists(Customs& all) {
  const std::string l = "data_structures/linear/linked_lists/";
  all[l + "SinglyLinkedList"] = {
      "ops: insertFirst v, insertLast v, insertAt p v, deleteFirst, deleteLast, deleteAt p, deleteKey v, "
      "search v, reverse, findMiddle (v is 0 to 99; p counts from 0)",
      ListText<kSingly>, RunList<kSingly>,
      {{"the most: 16 nodes, then reverse", Most({"reverse", "findMiddle", "deleteAt 15"})},
       {"build it, then reverse it", "ops: insertLast 10, insertLast 20, insertLast 30, reverse"},
       {"insertAt past the end", "ops: insertLast 10, insertLast 20, insertAt 5 99"},
       {"delete from an empty list", "ops: deleteLast, deleteKey 7, insertFirst 4"},
       {"findMiddle of an even count", "ops: insertLast 1, insertLast 2, insertLast 3, insertLast 4,\n  findMiddle"},
       {"findMiddle of an empty list", "ops: findMiddle"},
       {"a negative position (refused)", "ops: insertLast 3, insertAt -1 5"}}};
  all[l + "DoublyLinkedList"] = {
      "ops: insertFirst v, insertLast v, insertAt p v, deleteFirst, deleteLast, deleteAt p, deleteKey v, "
      "search v, reverse (v is 0 to 99; p counts from 0)",
      ListText<kDoubly>, RunList<kDoubly>,
      {{"the most: 16 nodes, then reverse", Most({"reverse", "deleteAt 8"})},
       {"links both ways: reverse swaps them", "ops: insertLast 10, insertLast 20, insertLast 30, reverse"},
       {"deleteAt on an empty list", "ops: deleteAt 0, insertLast 5"},
       {"delete the middle by key", "ops: insertLast 1, insertLast 2, insertLast 3, deleteKey 2"},
       {"a key not there", "ops: insertLast 1, deleteKey 9"},
       {"findMiddle is singly only (refused)", "ops: insertLast 1, findMiddle"}}};
  all[l + "CircularSinglyLinkedList"] = {
      "ops: insertFirst v, insertLast v, insertAt p v, deleteFirst, deleteLast, deleteAt p, search v "
      "(v is 0 to 99; p counts from 0)",
      ListText<kCircularSingly>, RunList<kCircularSingly>,
      {{"the most: 16 nodes", Most({"deleteAt 8", "search 48"})},
       {"the tail links back to the head", "ops: insertLast 10, insertLast 20, insertFirst 5"},
       {"delete the only node", "ops: insertLast 7, deleteFirst, search 7"},
       {"deleteAt past the end", "ops: insertLast 1, insertLast 2, deleteAt 2"},
       {"there is no reverse here (refused)", "ops: insertLast 1, reverse"}}};
  all[l + "CircularDoublyLinkedList"] = {
      "ops: insertFirst v, insertLast v, insertAt p v, deleteFirst, deleteLast, deleteAt p, deleteKey v, "
      "search v, reverse (v is 0 to 99; p counts from 0)",
      ListText<kCircularDoubly>, RunList<kCircularDoubly>,
      {{"the most: 16 nodes, then reverse", Most({"reverse", "deleteAt 15"})},
       {"wraps both ways, then reversed", "ops: insertLast 10, insertLast 20, insertLast 30, reverse"},
       {"delete the only node by key", "ops: insertLast 7, deleteKey 7"},
       {"reverse an empty list", "ops: reverse"},
       {"insertAt at the very end", "ops: insertLast 1, insertLast 2, insertAt 2 3"},
       {"a value of 100 (refused)", "ops: insertLast 100"}}};
  const Custom floyd{"values: up to 16 nodes, each 0 to 99; back: where the last node points (-1 is NULL)",
                     FloydText, RunFloyd,
                     {{"the most: 16 nodes", "values: 11 48 85 22 59 96 33 70 7 44 81 18 55 92 29 66\nback: 3"},
                      {"a ring: back to the head", "values: 10 20 30 40 50\nback: 0"},
                      {"no loop", "values: 10 20 30 40 50\nback: -1"},
                      {"a long tail, a short loop", "values: 1 2 3 4 5 6 7 8 9\nback: 7"},
                      {"one node pointing at itself", "values: 7\nback: 0"},
                      {"repeated values", "values: 5 5 5 5\nback: 1"},
                      {"back past the end (refused)", "values: 1 2 3\nback: 3"}}};
  all[l + "FloydCycleDetection"] = floyd;
  all["Algorithms/Traversal/FloydCycleDetection"] = floyd;
  all[l + "SkipList"] = {"seed: 0 to 999, for the coin flips; ops: insert k, search k, delete k (k is 0 to 99)",
                         SkipText, RunSkip,
                         {{"the most: 14 keys", Kept("seed: 7\n" + [] {
                             std::vector<std::string> calls;
                             for (int k = 0; k < kMostKeys; ++k) calls.push_back("insert " + std::to_string(k * 7));
                             calls.push_back("search 49");
                             calls.push_back("delete 0");
                             return Script("ops", calls);
                           }())},
                          {"insert, search, delete", "seed: 1\nops: insert 30, insert 10, insert 50, insert 20,\n  "
                                                     "search 20, search 40, delete 30"},
                          {"the same, another seed: other towers", "seed: 2\nops: insert 30, insert 10, insert 50, "
                                                                   "insert 20,\n  search 20, search 40, delete 30"},
                          {"a key inserted twice", "seed: 5\nops: insert 10, insert 10, insert 20"},
                          {"delete a key not there", "seed: 5\nops: insert 10, delete 99"},
                          {"no seed (refused)", "ops: insert 10"}}};
}

}  // namespace algoviz
