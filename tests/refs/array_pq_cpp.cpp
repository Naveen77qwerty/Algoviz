#include "refs/pq_cpp.hpp"

#define PriorityQueue ArrayPqCppQueue
#include "data_structures/linear/stack_&_queues/ArrayPriorityQueue.cpp"
#undef PriorityQueue

namespace {
struct Adapter : PqCpp {
  ArrayPqCppQueue queue;
  void insert(int value) override { queue.insert(value); }
  int peekMax() override { return queue.peekMax(); }
  int extractMax() override { return queue.extractMax(); }
  void display() override { queue.display(); }
};
}  // namespace

std::unique_ptr<PqCpp> MakeArrayPqCpp() { return std::make_unique<Adapter>(); }
