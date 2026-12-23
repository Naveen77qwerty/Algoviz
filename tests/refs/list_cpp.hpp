#pragma once
#include <memory>

// What the tests need from your C++ stack, queues, deque and linked lists. Each file calls its node
// class Node, so they are included one at a time with the name changed (see refs/list_cpp.cpp).
struct ListCpp {
  virtual ~ListCpp() = default;
  virtual void Add(int value, bool front) = 0;
  virtual void Remove(bool front) = 0;
  virtual void display() = 0;  // prints, as your code does
};

std::unique_ptr<ListCpp> MakeStackCpp();
std::unique_ptr<ListCpp> MakeQueueCpp();
std::unique_ptr<ListCpp> MakeRingCpp();
std::unique_ptr<ListCpp> MakeDequeCpp();

// The doubly and the two circular linked lists, driven the way tests/list_test.cpp drives the C.
struct LinkedListCpp {
  virtual ~LinkedListCpp() = default;
  virtual void insertFirst(int value) = 0;
  virtual void insertLast(int value) = 0;
  virtual void insertAt(int position, int value) = 0;
  virtual void deleteFirst() = 0;
  virtual void deleteLast() = 0;
  virtual void deleteAt(int position) = 0;
  virtual void deleteKey(int value) = 0;  // stops the test where the file has none
  virtual void search(int value) = 0;
  virtual void reverse() = 0;  // stops the test where the file has none
  virtual void traverse() = 0;  // front to back
};

std::unique_ptr<LinkedListCpp> MakeDoublyCpp();
std::unique_ptr<LinkedListCpp> MakeCircularSinglyCpp();
std::unique_ptr<LinkedListCpp> MakeCircularDoublyCpp();
