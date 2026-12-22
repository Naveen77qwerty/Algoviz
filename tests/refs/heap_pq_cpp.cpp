#include "refs/pq_cpp.hpp"

#define PriorityQueue HeapPqCppQueue
#include "data_structures/non-linear/Priority_Queue/HeapPriorityQueue.cpp"
#undef PriorityQueue

namespace {
struct Adapter : PqCpp {
  HeapPqCppQueue queue;
  void insert(int value) override { queue.insert(value); }
  int peekMax() override { return queue.peekMax(); }
  int extractMax() override { return queue.extractMax(); }
  void display() override { queue.display(); }
};
}  // namespace

std::unique_ptr<PqCpp> MakeHeapPqCpp() { return std::make_unique<Adapter>(); }
