#include <gtest/gtest.h>

#include <cstdlib>
#include <random>
#include <regex>
#include <string>
#include <vector>

#include "capture.hpp"
#include "core/input.hpp"
#include "recorders/lists/lists.hpp"
#include "refs/list_cpp.hpp"

// Your linked list files, renamed per file so they can all be linked (see tests/CMakeLists.txt).
extern "C" {
struct SNode {
  int data;
  SNode* next;
};
SNode* sll_insertFirst(SNode*, int);
SNode* sll_insertLast(SNode*, int);
SNode* sll_insertAt(SNode*, int, int);
SNode* sll_deleteFirst(SNode*);
SNode* sll_deleteLast(SNode*);
SNode* sll_deleteAt(SNode*, int);
SNode* sll_deleteKey(SNode*, int);
SNode* sll_search(SNode*, int);
SNode* sll_reverse(SNode*);
SNode* sll_findMiddle(SNode*);
void sll_traverse(SNode*);
void sll_freeList(SNode*);

// The doubly and the two circular files all keep {head, tail, size}.
struct CList {
  void* head;
  void* tail;
  int size;
};
#define LIST_API(p)                          \
  CList p##_initList();                      \
  void* p##_insertFirst(CList*, int);        \
  void* p##_insertLast(CList*, int);         \
  void* p##_insertAt(CList*, int, int);      \
  void* p##_deleteFirst(CList*);             \
  void* p##_deleteLast(CList*);              \
  void* p##_deleteAt(CList*, int);           \
  void* p##_search(CList*, int);             \
  void p##_freeList(CList*);
LIST_API(dll)
LIST_API(csll)
LIST_API(cdll)
void* dll_deleteKey(CList*, int);
void* dll_reverse(CList*);
void dll_traverseForward(CList*);
void csll_traverse(CList*);
void* cdll_deleteKey(CList*, int);
void* cdll_reverse(CList*);
void cdll_traverseForward(CList*);

struct FNode {
  int data;
  FNode* next;
};
FNode* floyd_createNode(int);
bool floyd_hasCycle(FNode*);
FNode* floyd_findCycleStart(FNode*);
int floyd_getCycleLength(FNode*);
bool floyd_removeCycle(FNode*);
void floyd_printList(FNode*, int);
void floyd_freeList(FNode*);

struct CSkipList;
CSkipList* skip_createSkipList();
void skip_insert(CSkipList*, int);
int skip_search(CSkipList*, int);
int skip_delete(CSkipList*, int);
void skip_display(CSkipList*);
void skip_freeSkipList(CSkipList*);
}

namespace algoviz {
namespace {

std::vector<std::vector<int>> Inputs() {
  std::vector<std::vector<int>> all;
  for (std::uint32_t seed = 1; seed <= 60; ++seed)
    all.push_back(
        MakeInput(seed % 3 ? InputKind::Random : InputKind::FewUnique, 4 + static_cast<int>(seed % 12) * 4, seed));
  return all;
}

std::vector<int> Numbers(const std::string& text) {
  std::vector<int> out;
  const std::regex number("-?[0-9]+");
  for (auto it = std::sregex_iterator(text.begin(), text.end(), number); it != std::sregex_iterator(); ++it)
    out.push_back(std::stoi(it->str()));
  return out;
}

std::string Ours(ListKind kind, const std::vector<ListOp>& script) {
  std::string printed;
  FilmList(kind, script, &printed);
  return printed;
}

TEST(LinkedLists, SinglyPrintsWhatYourCodePrints) {
  for (const auto& input : Inputs()) {
    const auto script = MakeListScript(input, ListKind::Singly);
    SNode* head = nullptr;
    int middle = -1;
    const std::string theirs = Captured([&] {
      for (const ListOp& op : script) {
        switch (op.kind) {
          case ListOp::InsertFirst: head = sll_insertFirst(head, op.a); break;
          case ListOp::InsertLast: head = sll_insertLast(head, op.a); break;
          case ListOp::InsertAt: head = sll_insertAt(head, op.a, op.b); break;
          case ListOp::DeleteLast: head = sll_deleteLast(head); break;
          case ListOp::DeleteKey: head = sll_deleteKey(head, op.a); break;
          case ListOp::Search: sll_search(head, op.a); break;
          case ListOp::Reverse: head = sll_reverse(head); break;
          case ListOp::Middle: middle = sll_findMiddle(head)->data; break;
          default: FAIL() << "not in the singly script";
        }
      }
      sll_traverse(head);
    });
    sll_freeList(head);
    EXPECT_EQ(Ours(ListKind::Singly, script), theirs);
    // findMiddle prints nothing, so its answer is read from the caption that shows it
    std::string shown;
    for (const Scene& scene : FilmList(ListKind::Singly, script).scenes)
      if (scene.caption.rfind("findMiddle(): fast is done", 0) == 0) shown = scene.caption;
    EXPECT_EQ(Numbers(shown), std::vector<int>{middle}) << shown;
  }
}

struct Api {
  CList (*init)();
  void* (*insert_first)(CList*, int);
  void* (*insert_last)(CList*, int);
  void* (*insert_at)(CList*, int, int);
  void* (*delete_first)(CList*);
  void* (*delete_last)(CList*);
  void* (*delete_at)(CList*, int);
  void* (*delete_key)(CList*, int);
  void* (*search)(CList*, int);
  void* (*reverse)(CList*);
  void (*traverse)(CList*);
  void (*free_list)(CList*);
};

std::string Theirs(const Api& api, const std::vector<ListOp>& script) {
  CList list = api.init();
  const std::string printed = Captured([&] {
    for (const ListOp& op : script) {
      switch (op.kind) {
        case ListOp::InsertFirst: api.insert_first(&list, op.a); break;
        case ListOp::InsertLast: api.insert_last(&list, op.a); break;
        case ListOp::InsertAt: api.insert_at(&list, op.a, op.b); break;
        case ListOp::DeleteFirst: api.delete_first(&list); break;
        case ListOp::DeleteLast: api.delete_last(&list); break;
        case ListOp::DeleteAt: api.delete_at(&list, op.a); break;
        case ListOp::DeleteKey: api.delete_key(&list, op.a); break;
        case ListOp::Search: api.search(&list, op.a); break;
        case ListOp::Reverse: api.reverse(&list); break;
        case ListOp::Middle: ADD_FAILURE() << "only the singly list has findMiddle"; break;
      }
    }
    api.traverse(&list);
  });
  api.free_list(&list);
  return printed;
}

const Api kDoubly{dll_initList, dll_insertFirst, dll_insertLast, dll_insertAt, dll_deleteFirst, dll_deleteLast,
                  dll_deleteAt, dll_deleteKey, dll_search, dll_reverse, dll_traverseForward, dll_freeList};
const Api kCircularSingly{csll_initList, csll_insertFirst, csll_insertLast, csll_insertAt, csll_deleteFirst,
                          csll_deleteLast, csll_deleteAt, nullptr, csll_search, nullptr, csll_traverse,
                          csll_freeList};
const Api kCircularDoubly{cdll_initList, cdll_insertFirst, cdll_insertLast, cdll_insertAt, cdll_deleteFirst,
                          cdll_deleteLast, cdll_deleteAt, cdll_deleteKey, cdll_search, cdll_reverse,
                          cdll_traverseForward, cdll_freeList};

TEST(LinkedLists, DoublyPrintsWhatYourCodePrints) {
  for (const auto& input : Inputs()) {
    const auto script = MakeListScript(input, ListKind::Doubly);
    EXPECT_EQ(Ours(ListKind::Doubly, script), Theirs(kDoubly, script));
  }
}

TEST(LinkedLists, CircularSinglyPrintsWhatYourCodePrints) {
  for (const auto& input : Inputs()) {
    const auto script = MakeListScript(input, ListKind::CircularSingly);
    EXPECT_EQ(Ours(ListKind::CircularSingly, script), Theirs(kCircularSingly, script));
  }
}

TEST(LinkedLists, CircularDoublyPrintsWhatYourCodePrints) {
  for (const auto& input : Inputs()) {
    const auto script = MakeListScript(input, ListKind::CircularDoubly);
    EXPECT_EQ(Ours(ListKind::CircularDoubly, script), Theirs(kCircularDoubly, script));
  }
}

// Your C++ lists print what the C ones do, so they must match the same animation.
std::string TheirsCpp(LinkedListCpp& list, const std::vector<ListOp>& script) {
  return Captured([&] {
    for (const ListOp& op : script) {
      switch (op.kind) {
        case ListOp::InsertFirst: list.insertFirst(op.a); break;
        case ListOp::InsertLast: list.insertLast(op.a); break;
        case ListOp::InsertAt: list.insertAt(op.a, op.b); break;
        case ListOp::DeleteFirst: list.deleteFirst(); break;
        case ListOp::DeleteLast: list.deleteLast(); break;
        case ListOp::DeleteAt: list.deleteAt(op.a); break;
        case ListOp::DeleteKey: list.deleteKey(op.a); break;
        case ListOp::Search: list.search(op.a); break;
        case ListOp::Reverse: list.reverse(); break;
        case ListOp::Middle: ADD_FAILURE() << "only the singly list has findMiddle"; break;
      }
    }
    list.traverse();
  });
}

TEST(LinkedLists, YourCppListsPrintWhatTheAnimationsShow) {
  const std::pair<ListKind, std::unique_ptr<LinkedListCpp> (*)()> lists[] = {
      {ListKind::Doubly, MakeDoublyCpp},
      {ListKind::CircularSingly, MakeCircularSinglyCpp},
      {ListKind::CircularDoubly, MakeCircularDoublyCpp}};
  for (const auto& [kind, make] : lists) {
    for (const auto& input : Inputs()) {
      const auto script = MakeListScript(input, kind);
      const auto list = make();
      EXPECT_EQ(Ours(kind, script), TheirsCpp(*list, script));
    }
  }
}

// The animation scripts only make sensible moves. Here anything goes, positions out of range and
// deletes from an empty list included, and your C++ must print what your C prints.
TEST(LinkedLists, YourCppListsMatchYourCOnAnyScript) {
  const struct {
    const Api* c;
    std::unique_ptr<LinkedListCpp> (*cpp)();
    bool has_key_and_reverse;
  } lists[] = {{&kDoubly, MakeDoublyCpp, true},
               {&kCircularSingly, MakeCircularSinglyCpp, false},
               {&kCircularDoubly, MakeCircularDoublyCpp, true}};
  std::mt19937 rng(3);
  for (const auto& list : lists) {
    for (int k = 0; k < 300; ++k) {
      std::vector<ListOp> script(rng() % 60);
      for (ListOp& op : script) {
        do op.kind = static_cast<ListOp::Kind>(rng() % ListOp::Middle);
        while (!list.has_key_and_reverse && (op.kind == ListOp::DeleteKey || op.kind == ListOp::Reverse));
        op.a = static_cast<int>(rng() % 12) - 2;
        op.b = static_cast<int>(rng() % 12) - 2;
      }
      const auto cpp = list.cpp();
      ASSERT_EQ(Theirs(*list.c, script), TheirsCpp(*cpp, script)) << "script " << k;
    }
  }
}

std::string TheirsSingly(const std::vector<ListOp>& script) {
  SNode* head = nullptr;
  const std::string printed = Captured([&] {
    for (const ListOp& op : script) {
      switch (op.kind) {
        case ListOp::InsertFirst: head = sll_insertFirst(head, op.a); break;
        case ListOp::InsertLast: head = sll_insertLast(head, op.a); break;
        case ListOp::InsertAt: head = sll_insertAt(head, op.a, op.b); break;
        case ListOp::DeleteFirst: head = sll_deleteFirst(head); break;
        case ListOp::DeleteLast: head = sll_deleteLast(head); break;
        case ListOp::DeleteAt: head = sll_deleteAt(head, op.a); break;
        case ListOp::DeleteKey: head = sll_deleteKey(head, op.a); break;
        case ListOp::Search: sll_search(head, op.a); break;
        case ListOp::Reverse: head = sll_reverse(head); break;
        case ListOp::Middle: sll_findMiddle(head); break;
      }
    }
    sll_traverse(head);
  });
  sll_freeList(head);
  return printed;
}

// Your own scripts can make any call in any order, so the animation must print what your C prints
// on any script: deletes from an empty list, positions past the end, keys not there. Positions are
// never negative: your own input refuses them, since they count from the head.
TEST(LinkedLists, TheAnimationPrintsWhatYourCPrintsOnAnyScript) {
  const struct {
    ListKind kind;
    const Api* c;  // null for the singly list, which takes and returns its head
    std::vector<ListOp::Kind> calls;
  } lists[] = {
      {ListKind::Singly, nullptr,
       {ListOp::InsertFirst, ListOp::InsertLast, ListOp::InsertAt, ListOp::DeleteFirst, ListOp::DeleteLast,
        ListOp::DeleteAt, ListOp::DeleteKey, ListOp::Search, ListOp::Reverse, ListOp::Middle}},
      {ListKind::Doubly, &kDoubly,
       {ListOp::InsertFirst, ListOp::InsertLast, ListOp::InsertAt, ListOp::DeleteFirst, ListOp::DeleteLast,
        ListOp::DeleteAt, ListOp::DeleteKey, ListOp::Search, ListOp::Reverse}},
      {ListKind::CircularSingly, &kCircularSingly,
       {ListOp::InsertFirst, ListOp::InsertLast, ListOp::InsertAt, ListOp::DeleteFirst, ListOp::DeleteLast,
        ListOp::DeleteAt, ListOp::Search}},
      {ListKind::CircularDoubly, &kCircularDoubly,
       {ListOp::InsertFirst, ListOp::InsertLast, ListOp::InsertAt, ListOp::DeleteFirst, ListOp::DeleteLast,
        ListOp::DeleteAt, ListOp::DeleteKey, ListOp::Search, ListOp::Reverse}}};
  std::mt19937 rng(5);
  for (const auto& list : lists) {
    for (int k = 0; k < 300; ++k) {
      std::vector<ListOp> script(rng() % 30);
      for (ListOp& op : script) {
        op.kind = list.calls[rng() % list.calls.size()];
        op.a = static_cast<int>(rng() % 8);  // a position, or a value often in the list
        op.b = static_cast<int>(rng() % 8);
      }
      const std::string theirs = list.c ? Theirs(*list.c, script) : TheirsSingly(script);
      ASSERT_EQ(Ours(list.kind, script), theirs) << "list " << static_cast<int>(list.kind) << ", script " << k;
    }
  }
}

std::vector<int> TheirsFloyd(const Loop& loop) {
  std::vector<FNode*> nodes;
  for (int v : loop.values) nodes.push_back(floyd_createNode(v));
  for (std::size_t k = 0; k + 1 < nodes.size(); ++k) nodes[k]->next = nodes[k + 1];
  if (loop.back >= 0) nodes.back()->next = nodes[static_cast<std::size_t>(loop.back)];
  FNode* head = nodes.front();
  const bool cycle = floyd_hasCycle(head);
  FNode* start = floyd_findCycleStart(head);
  std::vector<int> theirs{cycle, start ? start->data : -1, floyd_getCycleLength(head)};
  floyd_removeCycle(head);
  for (int v : Numbers(Captured([&] { floyd_printList(head, 20); }))) theirs.push_back(v);
  floyd_freeList(head);
  return theirs;
}

TEST(LinkedLists, FloydFindsWhatYourCodeFinds) {
  int loops = 0;
  for (const auto& input : Inputs()) {
    const Loop loop = MakeLoop(input);
    std::vector<int> ours;
    FilmFloydCycle(loop, &ours);
    EXPECT_EQ(ours, TheirsFloyd(loop));
    loops += ours[0];
  }
  EXPECT_GT(loops, 20);  // most inputs make a loop, some don't
  EXPECT_LT(loops, 60);
}

// Every list your own input can make: 1 to 16 nodes, the last pointing nowhere or back to any of
// them. Values repeat, since the pointers compare nodes, not values.
TEST(LinkedLists, FloydFindsWhatYourCodeFindsOnEveryShape) {
  for (int n = 1; n <= 16; ++n) {
    for (int back = -1; back < n; ++back) {
      Loop loop{{}, back};
      for (int k = 0; k < n; ++k) loop.values.push_back(10 + k % 4);
      std::vector<int> ours;
      FilmFloydCycle(loop, &ours);
      ASSERT_EQ(ours, TheirsFloyd(loop)) << n << " nodes, back to " << back;
    }
  }
}

std::string TheirsSkip(const SkipScript& script) {
  std::srand(script.seed);
  CSkipList* list = skip_createSkipList();
  std::string theirs;
  for (const SkipOp& op : script.ops) {
    const std::string key = std::to_string(op.key);
    if (op.kind == SkipOp::Insert) skip_insert(list, op.key);
    if (op.kind == SkipOp::Search) theirs += "search " + key + ": " + std::to_string(skip_search(list, op.key)) + "\n";
    if (op.kind == SkipOp::Delete) theirs += "delete " + key + ": " + std::to_string(skip_delete(list, op.key)) + "\n";
  }
  theirs += Captured([&] { skip_display(list); });
  skip_freeSkipList(list);
  return theirs;
}

// Any calls in any order: keys inserted twice (no coin flips then), deleted when not there.
TEST(LinkedLists, TheSkipListPrintsWhatYourCPrintsOnAnyScript) {
  std::mt19937 rng(9);
  for (int k = 0; k < 300; ++k) {
    SkipScript script{static_cast<unsigned>(rng()), std::vector<SkipOp>(rng() % 30)};
    for (SkipOp& op : script.ops) op = {static_cast<SkipOp::Kind>(rng() % 3), static_cast<int>(rng() % 12)};
    std::string ours;
    FilmSkipList(script, &ours);
    ASSERT_EQ(ours, TheirsSkip(script)) << "script " << k;
  }
}

TEST(LinkedLists, SkipListPrintsWhatYourCodePrints) {
  for (const auto& input : Inputs()) {
    const SkipScript script = MakeSkipScript(input);
    std::string ours;
    FilmSkipList(script, &ours);
    EXPECT_EQ(ours, TheirsSkip(script));
  }
}

}  // namespace
}  // namespace algoviz
