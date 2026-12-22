#include "refs/pq_cpp.hpp"

#define PriorityQueue BstPqCppQueue
#define Node BstNodeCpp
#include "data_structures/non-linear/Priority_Queue/BSTPriorityQueue.cpp"
#undef PriorityQueue
#undef Node

namespace {
struct Adapter : PqCpp {
  BstPqCppQueue queue;
  void insert(int value) override { queue.insert(value); }
  int peekMax() override { return queue.peekMax(); }
  int extractMax() override { return queue.extractMax(); }
  void display() override { queue.display(); }
};
}  // namespace

std::unique_ptr<PqCpp> MakeBstPqCpp() { return std::make_unique<Adapter>(); }
