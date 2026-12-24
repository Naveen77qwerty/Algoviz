#pragma once
#include <string>
#include <vector>

#include "core/step.hpp"

// The linked lists in third_party/dsa/C/data_structures/linear/linked_lists. Each list runs a short
// script of calls made up from the input; `printed`, if given, receives exactly what the C
// functions print for that script, ending with a traverse.
namespace algoviz {

enum class ListKind { Singly, Doubly, CircularSingly, CircularDoubly };

struct ListOp {
  enum Kind {
    InsertFirst,
    InsertLast,
    InsertAt,
    DeleteFirst,
    DeleteLast,
    DeleteAt,
    DeleteKey,
    Search,
    Reverse,
    Middle
  };
  Kind kind = InsertLast;
  int a = 0;  // the value, or the position for InsertAt and DeleteAt
  int b = 0;  // the value for InsertAt
};

std::vector<ListOp> MakeListScript(const std::vector<int>& input, ListKind kind);
Trace FilmList(ListKind kind, const std::vector<ListOp>& script, std::string* printed = nullptr);

// A list whose last node may point back into it.
struct Loop {
  std::vector<int> values;
  int back = -1;  // the node the last one points to, or -1 for none
};
Loop MakeLoop(const std::vector<int>& input);
// `found` receives: 1 or 0 for a cycle, the value where it starts (-1), its length (0), then the
// values of the list once the cycle is removed.
Trace FilmFloydCycle(const Loop& loop, std::vector<int>* found = nullptr);

struct SkipOp {
  enum Kind { Insert, Search, Delete };
  Kind kind = Insert;
  int key = 0;
};
struct SkipScript {
  unsigned seed = 1;  // for rand(), which picks each new node's level as SkipList.c does
  std::vector<SkipOp> ops;
};
// Every key inserted, then one searched for that is there and one that is not, and one deleted.
SkipScript MakeSkipScript(const std::vector<int>& input);
// `printed`: "search k: 1" (or 0) for each search, "delete k: 1" (or 0) for each delete, then
// display().
Trace FilmSkipList(const SkipScript& script, std::string* printed = nullptr);

Trace RecordSinglyLinkedList(std::vector<int> input);
Trace RecordDoublyLinkedList(std::vector<int> input);
Trace RecordCircularSinglyLinkedList(std::vector<int> input);
Trace RecordCircularDoublyLinkedList(std::vector<int> input);
Trace RecordFloydCycle(std::vector<int> input);
Trace RecordSkipList(std::vector<int> input);

}  // namespace algoviz
