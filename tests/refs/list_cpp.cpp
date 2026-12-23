#include "refs/list_cpp.hpp"

#define Node StackNodeCpp
#include "data_structures/linear/stack_&_queues/Stack.cpp"
#undef Node
#define Node QueueNodeCpp
#include "data_structures/linear/stack_&_queues/Queue.cpp"
#undef Node
#define Node RingNodeCpp
#include "data_structures/linear/stack_&_queues/CircularQueue.cpp"
#undef Node
#define Node DequeNodeCpp
#include "data_structures/linear/stack_&_queues/Deque.cpp"
#undef Node
#define Node DoublyNodeCpp
#include "data_structures/linear/linked_lists/DoublyLinkedList.cpp"
#undef Node
#define Node CircularSinglyNodeCpp
#include "data_structures/linear/linked_lists/CircularSinglyLinkedList.cpp"
#undef Node
#define Node CircularDoublyNodeCpp
#include "data_structures/linear/linked_lists/CircularDoublyLinkedList.cpp"
#undef Node

#include <cstdlib>

namespace {
struct StackAdapter : ListCpp {
  Stack stack;
  void Add(int value, bool) override { stack.push(value); }
  void Remove(bool) override { stack.pop(); }
  void display() override { stack.display(); }
};
struct QueueAdapter : ListCpp {
  Queue queue;
  void Add(int value, bool) override { queue.enqueue(value); }
  void Remove(bool) override { queue.dequeue(); }
  void display() override { queue.display(); }
};
struct RingAdapter : ListCpp {
  CircularQueue queue;
  void Add(int value, bool) override { queue.enqueue(value); }
  void Remove(bool) override { queue.dequeue(); }
  void display() override { queue.display(); }
};
struct DequeAdapter : ListCpp {
  Deque deque;
  void Add(int value, bool front) override { front ? deque.insertFront(value) : deque.insertRear(value); }
  void Remove(bool front) override { front ? deque.deleteFront() : deque.deleteRear(); }
  void display() override { deque.traverseForward(); }
};

template <class List>
struct LinkedAdapter : LinkedListCpp {
  List list;
  void insertFirst(int value) override { list.insertFirst(value); }
  void insertLast(int value) override { list.insertLast(value); }
  void insertAt(int position, int value) override { list.insertAt(position, value); }
  void deleteFirst() override { list.deleteFirst(); }
  void deleteLast() override { list.deleteLast(); }
  void deleteAt(int position) override { list.deleteAt(position); }
  void deleteKey(int value) override {
    if constexpr (requires { list.deleteKey(value); }) list.deleteKey(value);
    else std::abort();
  }
  void search(int value) override { list.search(value); }
  void reverse() override {
    if constexpr (requires { list.reverse(); }) list.reverse();
    else std::abort();
  }
  void traverse() override {
    if constexpr (requires { list.traverseForward(); }) list.traverseForward();
    else list.traverse();
  }
};
}  // namespace

std::unique_ptr<ListCpp> MakeStackCpp() { return std::make_unique<StackAdapter>(); }
std::unique_ptr<ListCpp> MakeQueueCpp() { return std::make_unique<QueueAdapter>(); }
std::unique_ptr<ListCpp> MakeRingCpp() { return std::make_unique<RingAdapter>(); }
std::unique_ptr<ListCpp> MakeDequeCpp() { return std::make_unique<DequeAdapter>(); }
std::unique_ptr<LinkedListCpp> MakeDoublyCpp() { return std::make_unique<LinkedAdapter<DoublyLinkedList>>(); }
std::unique_ptr<LinkedListCpp> MakeCircularSinglyCpp() {
  return std::make_unique<LinkedAdapter<CircularSinglyLinkedList>>();
}
std::unique_ptr<LinkedListCpp> MakeCircularDoublyCpp() {
  return std::make_unique<LinkedAdapter<CircularDoublyLinkedList>>();
}
