#include <gtest/gtest.h>

#include <algorithm>
#include <functional>
#include <memory>
#include <optional>
#include <random>
#include <regex>
#include <string>

#include "core/input.hpp"
#include "core/player.hpp"
#include "recorders/structures/structures.hpp"
#include "refs/list_cpp.hpp"
#include "refs/pq_cpp.hpp"

// Your C files, renamed at compile time. These structs have the same layout as the ones in them.
struct CNode;
struct CPq { int arr[100]; int size; };
struct CTreeNode { int data; CTreeNode *left, *right; };
struct CBst { CTreeNode* root; };
struct CRing { CNode *head, *tail; int size; };
struct CDeque { CNode *front, *rear; int size; };

extern "C" {
CNode* stack_push(CNode*, int);
CNode* stack_pop(CNode*);
void stack_display(CNode*);
void stack_freeStack(CNode*);
CNode* queue_enqueue(CNode*, int);
CNode* queue_dequeue(CNode*);
void queue_display(CNode*);
void queue_freeQueue(CNode*);
CRing ring_initQueue();
CNode* ring_enqueue(CRing*, int);
CNode* ring_dequeue(CRing*);
void ring_display(CRing*);
void ring_freeQueue(CRing*);
CDeque deque_initList();
CNode* deque_insertFront(CDeque*, int);
CNode* deque_insertRear(CDeque*, int);
CNode* deque_deleteFront(CDeque*);
CNode* deque_deleteRear(CDeque*);
void deque_traverseForward(CDeque*);
void deque_freeDeque(CDeque*);
void array_pq_initQueue(CPq*);
bool array_pq_insert(CPq*, int);
int array_pq_peekMax(CPq*);
int array_pq_extractMax(CPq*);
void array_pq_display(CPq*);
void heap_pq_initQueue(CPq*);
bool heap_pq_insert(CPq*, int);
int heap_pq_peekMax(CPq*);
int heap_pq_extractMax(CPq*);
void heap_pq_display(CPq*);
void bst_pq_initQueue(CBst*);
void bst_pq_insert(CBst*, int);
int bst_pq_peekMax(CBst*);
int bst_pq_extractMax(CBst*);
void bst_pq_display(CBst*);
void bst_pq_freeTree(CTreeNode*);
}

namespace algoviz {
namespace {
using Kind = Action::Kind;

// Your code prints; the tests read what it printed.
std::string Printed(const std::function<void()>& run) {
  testing::internal::CaptureStdout();
  run();
  return testing::internal::GetCapturedStdout();
}

std::vector<int> Ints(const std::string& text) {
  static const std::regex digits("[0-9]+");
  std::vector<int> found;
  for (std::sregex_iterator it(text.begin(), text.end(), digits), end; it != end; ++it) {
    found.push_back(std::stoi(it->str()));
  }
  return found;
}

// One of your structures, in C or C++, driven the way a script drives the animation.
class Reference {
 public:
  virtual ~Reference() = default;
  virtual void Add(int value, bool front) = 0;
  virtual void Remove(bool front) = 0;
  virtual void Peek() {}
  virtual std::vector<int> Contents() = 0;                 // what its display function prints
  virtual std::optional<std::vector<int>> Shape() { return std::nullopt; }  // a tree, preorder
};

class StackRef : public Reference {
 public:
  ~StackRef() override { stack_freeStack(head_); }
  void Add(int value, bool) override { head_ = stack_push(head_, value); }
  void Remove(bool) override { Printed([&] { head_ = stack_pop(head_); }); }
  std::vector<int> Contents() override { return Ints(Printed([&] { stack_display(head_); })); }

 private:
  CNode* head_ = nullptr;
};

class QueueRef : public Reference {
 public:
  ~QueueRef() override { queue_freeQueue(head_); }
  void Add(int value, bool) override { head_ = queue_enqueue(head_, value); }
  void Remove(bool) override { Printed([&] { head_ = queue_dequeue(head_); }); }
  std::vector<int> Contents() override { return Ints(Printed([&] { queue_display(head_); })); }

 private:
  CNode* head_ = nullptr;
};

class RingRef : public Reference {
 public:
  ~RingRef() override { ring_freeQueue(&ring_); }
  void Add(int value, bool) override { ring_enqueue(&ring_, value); }
  void Remove(bool) override { Printed([&] { ring_dequeue(&ring_); }); }
  std::vector<int> Contents() override { return Ints(Printed([&] { ring_display(&ring_); })); }

 private:
  CRing ring_ = ring_initQueue();
};

class DequeRef : public Reference {
 public:
  ~DequeRef() override { deque_freeDeque(&deque_); }
  void Add(int value, bool front) override {
    front ? (void)deque_insertFront(&deque_, value) : (void)deque_insertRear(&deque_, value);
  }
  void Remove(bool front) override {
    Printed([&] { front ? (void)deque_deleteFront(&deque_) : (void)deque_deleteRear(&deque_); });
  }
  std::vector<int> Contents() override {
    return Ints(Printed([&] { deque_traverseForward(&deque_); }));
  }

 private:
  CDeque deque_ = deque_initList();
};

struct CPqApi {
  void (*init)(CPq*);
  bool (*insert)(CPq*, int);
  int (*peek)(CPq*);
  int (*extract)(CPq*);
  void (*display)(CPq*);
};

class CPqRef : public Reference {
 public:
  explicit CPqRef(CPqApi api) : api_(api) { api_.init(&pq_); }
  void Add(int value, bool) override { api_.insert(&pq_, value); }
  void Remove(bool) override { Printed([&] { api_.extract(&pq_); }); }
  void Peek() override { Printed([&] { api_.peek(&pq_); }); }
  std::vector<int> Contents() override { return Ints(Printed([&] { api_.display(&pq_); })); }

 private:
  CPqApi api_;
  CPq pq_;
};

class CppListRef : public Reference {
 public:
  explicit CppListRef(std::unique_ptr<ListCpp> list) : list_(std::move(list)) {}
  void Add(int value, bool front) override { list_->Add(value, front); }
  void Remove(bool front) override { Printed([&] { list_->Remove(front); }); }
  std::vector<int> Contents() override { return Ints(Printed([&] { list_->display(); })); }

 private:
  std::unique_ptr<ListCpp> list_;
};

class CppPqRef : public Reference {
 public:
  explicit CppPqRef(std::unique_ptr<PqCpp> pq) : pq_(std::move(pq)) {}
  void Add(int value, bool) override { pq_->insert(value); }
  void Remove(bool) override { Printed([&] { pq_->extractMax(); }); }
  void Peek() override { Printed([&] { pq_->peekMax(); }); }
  std::vector<int> Contents() override { return Ints(Printed([&] { pq_->display(); })); }

 private:
  std::unique_ptr<PqCpp> pq_;
};

void Preorder(const CTreeNode* node, std::vector<int>& out) {
  if (!node) return out.push_back(-1);
  out.push_back(node->data);
  Preorder(node->left, out);
  Preorder(node->right, out);
}

class BstRef : public Reference {
 public:
  BstRef() { bst_pq_initQueue(&pq_); }
  ~BstRef() override { bst_pq_freeTree(pq_.root); }
  void Add(int value, bool) override { bst_pq_insert(&pq_, value); }
  void Remove(bool) override { Printed([&] { bst_pq_extractMax(&pq_); }); }
  void Peek() override { Printed([&] { bst_pq_peekMax(&pq_); }); }
  std::vector<int> Contents() override { return Ints(Printed([&] { bst_pq_display(&pq_); })); }
  std::optional<std::vector<int>> Shape() override {
    std::vector<int> out;
    Preorder(pq_.root, out);
    return out;
  }

 private:
  CBst pq_;
};

std::unique_ptr<Reference> MakeStack() { return std::make_unique<StackRef>(); }
std::unique_ptr<Reference> MakeQueue() { return std::make_unique<QueueRef>(); }
std::unique_ptr<Reference> MakeRing() { return std::make_unique<RingRef>(); }
std::unique_ptr<Reference> MakeDeque() { return std::make_unique<DequeRef>(); }
std::unique_ptr<Reference> MakeStackCpp_() { return std::make_unique<CppListRef>(MakeStackCpp()); }
std::unique_ptr<Reference> MakeQueueCpp_() { return std::make_unique<CppListRef>(MakeQueueCpp()); }
std::unique_ptr<Reference> MakeRingCpp_() { return std::make_unique<CppListRef>(MakeRingCpp()); }
std::unique_ptr<Reference> MakeDequeCpp_() { return std::make_unique<CppListRef>(MakeDequeCpp()); }
std::unique_ptr<Reference> MakeArrayPqC() {
  return std::make_unique<CPqRef>(CPqApi{array_pq_initQueue, array_pq_insert, array_pq_peekMax,
                                         array_pq_extractMax, array_pq_display});
}
std::unique_ptr<Reference> MakeHeapPqC() {
  return std::make_unique<CPqRef>(CPqApi{heap_pq_initQueue, heap_pq_insert, heap_pq_peekMax,
                                         heap_pq_extractMax, heap_pq_display});
}
std::unique_ptr<Reference> MakeBstPqC() { return std::make_unique<BstRef>(); }
std::unique_ptr<Reference> MakeArrayPqCpp_() { return std::make_unique<CppPqRef>(MakeArrayPqCpp()); }
std::unique_ptr<Reference> MakeHeapPqCpp_() { return std::make_unique<CppPqRef>(MakeHeapPqCpp()); }
std::unique_ptr<Reference> MakeBstPqCpp_() { return std::make_unique<CppPqRef>(MakeBstPqCpp()); }

// ---- what the animation shows, read back from the player ----

enum class Draws { List, Slots, Tree };

void InOrder(const Player& p, int node, std::vector<int>& out) {
  if (node < 0) return;
  InOrder(p, p.Left(node), out);
  out.push_back(p.Values()[static_cast<std::size_t>(node)]);
  InOrder(p, p.Right(node), out);
}

void PreOrder(const Player& p, int node, std::vector<int>& out) {
  if (node < 0) return out.push_back(-1);
  out.push_back(p.Values()[static_cast<std::size_t>(node)]);
  PreOrder(p, p.Left(node), out);
  PreOrder(p, p.Right(node), out);
}

// What display would print for what is on screen. For slots, also checks the array stays packed.
std::vector<int> Shown(const Player& p, Draws draws) {
  std::vector<int> out;
  if (draws == Draws::Tree) {
    InOrder(p, p.Root(), out);
  } else if (draws == Draws::List) {
    out = p.Values();
  } else {
    const auto& v = p.Values();
    const auto free = std::find(v.begin(), v.end(), kEmpty);
    EXPECT_TRUE(std::all_of(free, v.end(), [](int x) { return x == kEmpty; }))
        << "a free slot before a used one";
    out.assign(v.begin(), free);
  }
  return out;
}

struct Structure {
  const char* name;
  Trace (*run)(const std::vector<Action>&);
  Trace (*record)(std::vector<int>);
  std::vector<Action> (*script)(const std::vector<int>&);
  std::unique_ptr<Reference> (*make)();
  Draws draws;
  bool priority;  // actions are add, remove the largest, peek; lists have no peek
};

std::vector<Action> StackScript(const std::vector<int>& in) { return ListScript(in, Ends::Stack); }
std::vector<Action> QueueScript(const std::vector<int>& in) { return ListScript(in, Ends::Queue); }
std::vector<Action> DequeScript(const std::vector<int>& in) { return ListScript(in, Ends::Deque); }
std::vector<Action> AllScript(const std::vector<int>& in) { return PriorityScript(in); }
std::vector<Action> TwelveScript(const std::vector<int>& in) { return PriorityScript(in, 12); }

const Structure kStructures[] = {
    {"Stack", StackRun, RecordStack, StackScript, MakeStack, Draws::List, false},
    {"StackCpp", StackRun, RecordStack, StackScript, MakeStackCpp_, Draws::List, false},
    {"Queue", QueueRun, RecordQueue, QueueScript, MakeQueue, Draws::List, false},
    {"QueueCpp", QueueRun, RecordQueue, QueueScript, MakeQueueCpp_, Draws::List, false},
    {"CircularQueue", CircularQueueRun, RecordCircularQueue, QueueScript, MakeRing, Draws::List, false},
    {"CircularQueueCpp", CircularQueueRun, RecordCircularQueue, QueueScript, MakeRingCpp_, Draws::List,
     false},
    {"Deque", DequeRun, RecordDeque, DequeScript, MakeDeque, Draws::List, false},
    {"DequeCpp", DequeRun, RecordDeque, DequeScript, MakeDequeCpp_, Draws::List, false},
    {"ArrayPqC", ArrayPriorityQueueRun, RecordArrayPriorityQueue, AllScript, MakeArrayPqC,
     Draws::Slots, true},
    {"ArrayPqCpp", ArrayPriorityQueueRun, RecordArrayPriorityQueue, AllScript, MakeArrayPqCpp_,
     Draws::Slots, true},
    {"HeapPqC", HeapPriorityQueueRun, RecordHeapPriorityQueue, AllScript, MakeHeapPqC, Draws::Slots,
     true},
    {"HeapPqCpp", HeapPriorityQueueRun, RecordHeapPriorityQueue, AllScript, MakeHeapPqCpp_,
     Draws::Slots, true},
    {"BstPqC", BstPriorityQueueRun, RecordBstPriorityQueue, TwelveScript, MakeBstPqC, Draws::Tree,
     true},
    {"BstPqCpp", BstPriorityQueueRun, RecordBstPriorityQueue, TwelveScript, MakeBstPqCpp_,
     Draws::Tree, true},
};

class Structures : public testing::TestWithParam<Structure> {
 protected:
  // After every action of the script, what the animation shows must be what your code holds.
  void Judge(const std::vector<Action>& script) {
    const Structure& s = GetParam();
    auto reference = s.make();
    for (std::size_t k = 0; k < script.size(); ++k) {
      const Action& a = script[k];
      if (a.kind == Kind::Add) reference->Add(a.value, a.front);
      else if (a.kind == Kind::Remove) reference->Remove(a.front);
      else reference->Peek();

      Player player;
      player.Load(s.run(std::vector<Action>(script.begin(), script.begin() + static_cast<std::ptrdiff_t>(k) + 1)));
      player.ToEnd();
      ASSERT_EQ(Shown(player, s.draws), reference->Contents()) << "after action " << k + 1;
      if (const auto shape = reference->Shape()) {
        std::vector<int> mine;
        PreOrder(player, player.Root(), mine);
        ASSERT_EQ(mine, *shape) << "the tree looks different after action " << k + 1;
      }
    }
  }

  std::vector<Action> RandomScript(std::mt19937& rng) {
    const Structure& s = GetParam();
    std::vector<Action> script;
    int live = 0;
    const int length = 1 + static_cast<int>(rng() % 60);
    const int spread = rng() % 2 ? 99 : 4;  // sometimes mostly ties
    for (int t = 0; t < length; ++t) {
      const bool front = rng() % 2;
      if (rng() % 3 == 0 && live > 0) {
        script.push_back({Kind::Remove, 0, front});
        --live;
      } else if (s.priority && live > 0 && rng() % 5 == 0) {
        script.push_back({Kind::Peek});
      } else {
        script.push_back({Kind::Add, 1 + static_cast<int>(rng() % static_cast<unsigned>(spread)), front});
        ++live;
      }
    }
    return script;
  }
};

TEST_P(Structures, MatchYourCodeAfterEveryActionOfRandomScripts) {
  std::mt19937 rng(11);
  for (int k = 0; k < 150; ++k) Judge(RandomScript(rng));
}

TEST_P(Structures, MatchYourCodeOnTheScriptsTheAnimationsRun) {
  for (auto kind : {InputKind::Random, InputKind::Reversed, InputKind::NearlySorted, InputKind::FewUnique}) {
    for (int size : {1, 2, 3, 4, 8, 12, 24, 48}) {
      const auto input = MakeInput(kind, size, static_cast<std::uint32_t>(size));
      Judge(GetParam().script(input));
      EXPECT_EQ(GetParam().record(input).steps, GetParam().run(GetParam().script(input)).steps);
    }
  }
}

TEST_P(Structures, EveryStepCanBeUndone) {
  std::mt19937 rng(5);
  for (int k = 0; k < 20; ++k) {
    const Trace trace = GetParam().run(RandomScript(rng));
    Player player;
    player.Load(trace);
    player.ToEnd();
    const auto end_values = player.Values();
    const int end_root = player.Root();
    while (player.Back()) {}
    EXPECT_EQ(player.Values(), trace.input);
    EXPECT_EQ(player.Root(), -1);
    EXPECT_EQ(player.Writes(), 0);
    player.ToEnd();  // and forward again gives the same thing
    EXPECT_EQ(player.Values(), end_values);
    EXPECT_EQ(player.Root(), end_root);
  }
}

INSTANTIATE_TEST_SUITE_P(All, Structures, testing::ValuesIn(kStructures),
                         [](const auto& info) { return std::string(info.param.name); });

TEST(StructureScripts, ABstShowsTheWorstCaseOfSortedInput) {
  // the file says it degrades to O(n) on sorted input: nearly sorted input must give a tall tree
  const auto height = [](const Trace& trace) {
    Player player;
    player.Load(trace);
    int tallest = 0;
    while (player.Forward()) {
      int depth = 0;
      for (int node = player.Root(); node >= 0; node = player.Right(node)) ++depth;
      tallest = std::max(tallest, depth);
    }
    return tallest;
  };
  std::vector<int> ascending(12);
  for (int i = 0; i < 12; ++i) ascending[static_cast<std::size_t>(i)] = i + 1;
  EXPECT_EQ(height(RecordBstPriorityQueue(ascending)), 12);
}

// Matching your result is not enough, so check the steps themselves.
TEST(StructureSteps, AStackPushesAndPopsAtTheHead) {
  const std::vector<Step> expected{
      {Op::Insert, 0, -1, 3, 0}, {Op::Insert, 0, -1, 5, 0}, {Op::Remove, 0, -1, 5, 0}};
  EXPECT_EQ(StackRun({{Kind::Add, 3}, {Kind::Add, 5}, {Kind::Remove}}).steps, expected);
}

TEST(StructureSteps, AQueueWithNoTailWalksToTheEndEveryTime) {
  const std::vector<Step> expected{
      {Op::Insert, 0, -1, 4, 0},
      {Op::Mark, 0, -1, 0, -1},  {Op::Insert, 1, -1, 7, 0}, {Op::Mark, -1, -1, 0, 0},
      {Op::Mark, 0, -1, 0, -1},  {Op::Mark, 1, -1, 0, 0},   {Op::Insert, 2, -1, 9, 0},
      {Op::Mark, -1, -1, 0, 1}};
  EXPECT_EQ(QueueRun({{Kind::Add, 4}, {Kind::Add, 7}, {Kind::Add, 9}}).steps, expected);
}

TEST(StructureSteps, ACircularQueueJustAddsBehindTheTail) {
  const std::vector<Step> expected{
      {Op::Insert, 0, -1, 4, 0}, {Op::Insert, 1, -1, 7, 0}, {Op::Insert, 2, -1, 9, 0}};
  EXPECT_EQ(CircularQueueRun({{Kind::Add, 4}, {Kind::Add, 7}, {Kind::Add, 9}}).steps, expected);
}

TEST(StructureSteps, ADequeWorksAtBothEnds) {
  const std::vector<Step> expected{{Op::Insert, 0, -1, 1, 0}, {Op::Insert, 0, -1, 2, 0},
                                   {Op::Insert, 2, -1, 3, 0}, {Op::Remove, 2, -1, 3, 0},
                                   {Op::Remove, 0, -1, 2, 0}};
  EXPECT_EQ(DequeRun({{Kind::Add, 1, true}, {Kind::Add, 2, true}, {Kind::Add, 3, false},
                      {Kind::Remove, 0, false}, {Kind::Remove, 0, true}})
                .steps,
            expected);
}

TEST(StructureSteps, AHeapBubblesTheNewValueUpAndSinksTheLastOneDown) {
  const std::vector<Step> expected{
      {Op::Write, 0, -1, 3, kEmpty}, {Op::Write, 1, -1, 9, kEmpty}, {Op::Compare, 1, 0, 0, 0},
      {Op::Swap, 1, 0, 0, 0},        {Op::Write, 0, -1, 3, 9},      {Op::Write, 1, -1, kEmpty, 3}};
  const auto trace = HeapPriorityQueueRun({{Kind::Add, 3}, {Kind::Add, 9}, {Kind::Remove}});
  EXPECT_EQ(trace.steps, expected);
  EXPECT_EQ(trace.input, (std::vector<int>{kEmpty, kEmpty}));
}

TEST(StructureSteps, AnArrayQueueScansEverythingToPeek) {
  const auto trace = ArrayPriorityQueueRun({{Kind::Add, 4}, {Kind::Add, 9}, {Kind::Add, 6}, {Kind::Peek}});
  const std::vector<Step> scan(trace.steps.begin() + 3, trace.steps.end());
  const std::vector<Step> expected{{Op::Mark, 0, -1, 0, -1}, {Op::Compare, 1, 0, 0, 0},
                                   {Op::Mark, 1, -1, 0, 0},  {Op::Compare, 2, 1, 0, 0},
                                   {Op::Mark, -1, -1, 0, 1}};
  EXPECT_EQ(scan, expected);
}

TEST(StructureSteps, ABstAddsALeafAndExtractingPutsTheLeftSubtreeInItsPlace) {
  const std::vector<Step> expected{
      {Op::Grow, 0, -1, 5, 0},  {Op::Link, -1, 0, 0, -1},
      {Op::Mark, 0, -1, 0, -1}, {Op::CompareValues, 0, -1, 3, 5}, {Op::Grow, 1, -1, 3, 0},
      {Op::Link, 0, 1, 0, -1},  {Op::Mark, -1, -1, 0, 0}};
  EXPECT_EQ(BstPriorityQueueRun({{Kind::Add, 5}, {Kind::Add, 3}}).steps, expected);

  Player player;  // 5 with 3 on its left and 8 on its right; 8 goes, and the root has no right child
  player.Load(BstPriorityQueueRun({{Kind::Add, 5}, {Kind::Add, 3}, {Kind::Add, 8}, {Kind::Remove}}));
  player.ToEnd();
  EXPECT_EQ(player.Root(), 0);
  EXPECT_EQ(player.Left(0), 1);
  EXPECT_EQ(player.Right(0), -1);
}

}  // namespace
}  // namespace algoviz
