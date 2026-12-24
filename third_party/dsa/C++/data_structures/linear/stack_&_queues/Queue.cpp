// Bare-bones FIFO queue on a singly linked list, the C++ twin of Queue.c.
// Like the C version it keeps no tail pointer, so enqueue walks the whole
// list to find the end - O(n) instead of the O(1) a tail would give (see
// CircularQueue.cpp for that). dequeue stays O(1).
#include <iostream>
using namespace std;

class Node
{
public:
    int data;
    Node *next;

    Node(int val) : data(val), next(nullptr) {}
};

class Queue
{
private:
    Node *head; // the front

public:
    Queue() : head(nullptr) {}
    // it owns its nodes, so a copy would free them a second time
    Queue(const Queue &) = delete;
    Queue &operator=(const Queue &) = delete;
    ~Queue()
    {
        while (head != nullptr)
        {
            Node *nextNode = head->next;
            delete head;
            head = nextNode;
        }
    }

    void enqueue(int data)
    {
        Node *newNode = new Node(data);
        if (head == nullptr)
        {
            head = newNode;
            return;
        }
        // no tail pointer means we have to walk to the end every single time
        Node *tempNode = head;
        while (tempNode->next != nullptr)
            tempNode = tempNode->next;
        tempNode->next = newNode;
    }

    void dequeue()
    {
        if (head == nullptr)
            return;
        Node *tempNode = head;
        head = head->next;
        cout << "Deleted value: " << tempNode->data << endl;
        delete tempNode;
    }

    int getSize()
    {
        int count = 0;
        for (Node *node = head; node != nullptr; node = node->next)
            count++;
        return count;
    }

    int front()
    {
        if (head == nullptr)
        {
            cout << "List empty" << endl;
            return -1;
        }
        return head->data;
    }

    void display()
    {
        for (Node *node = head; node != nullptr; node = node->next)
            cout << node->data << " -> ";
        cout << "NULL" << endl;
    }

    bool isEmpty() { return head == nullptr; }
};
