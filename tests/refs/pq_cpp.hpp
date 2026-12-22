#pragma once
#include <memory>

// What the tests need from your C++ priority queues. Each class is built in its own file with its
// name changed (see tests/CMakeLists.txt), because all three are called PriorityQueue.
struct PqCpp {
  virtual ~PqCpp() = default;
  virtual void insert(int value) = 0;
  virtual int peekMax() = 0;
  virtual int extractMax() = 0;
  virtual void display() = 0;  // prints, as your code does
};

std::unique_ptr<PqCpp> MakeArrayPqCpp();
std::unique_ptr<PqCpp> MakeHeapPqCpp();
std::unique_ptr<PqCpp> MakeBstPqCpp();
