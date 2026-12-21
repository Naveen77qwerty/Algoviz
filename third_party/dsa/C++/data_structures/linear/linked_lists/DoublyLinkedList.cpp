// Doubly linked list - each node points both ways so, unlike the singly
// linked version, you could walk backward from tail or delete a node in
// O(1) once you're holding a pointer to it (no need to track a "prev" by
// hand). insertFirst/insertLast/insertAt are still stubs below, not implemented yet.
#include <iostream>
using namespace std;

class Node {
public:
    int data;
    Node *prev;
    Node *next;
    Node(int val) : data(val), next(nullptr), prev(nullptr) {}
};

class DoublyLinkedList
{
private:
    Node *head;
    Node *tail;
public:
    DoublyLinkedList() : head(nullptr), tail(nullptr) {} // constrcutor
    ~DoublyLinkedList() {
        //Destrucotr
        // same walk-and-free pattern as the singly linked list -
        // next pointers alone are enough to visit every node
        Node *currNode = head;
        while (currNode != nullptr)
        {
            Node *nextNode = currNode->next;
            delete currNode;
            currNode = nextNode;
        }
        head = tail = nullptr;
    }

    // TODO: not implemented - should create a node, wire it in as the
    // new head, and fix up the old head's prev pointer (or set tail too
    // if the list was empty)
    void insertFirst(int data) {

    }

    // TODO: not implemented - same idea as insertFirst but off the tail end
    void insertLast(int data) {

    }

    // TODO: not implemented - positional insert, would need the extra
    // prev link fixed up on both sides of the new node
    void insertAt(int data) {

    }


};