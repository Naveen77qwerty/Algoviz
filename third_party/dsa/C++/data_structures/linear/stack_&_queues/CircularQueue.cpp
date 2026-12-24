// FIFO queue built on a circular linked list, the C++ twin of
// CircularQueue.c. tail->next always points back at head, so the ring has
// no NULL to special-case; keeping a tail makes enqueue and dequeue O(1).
#include <iostream>
using namespace std;

class Node
{
public:
    int data;
    Node *next;

    Node(int val) : data(val), next(nullptr) {}
};

class CircularQueue
{
private:
    Node *head;
    Node *tail;
    int size;

public:
    CircularQueue() : head(nullptr), tail(nullptr), size(0) {}
    // it owns its array, so a copy would free them a second time
    CircularQueue(const CircularQueue &) = delete;
    CircularQueue &operator=(const CircularQueue &) = delete;
    ~CircularQueue()
    {
        if (head == nullptr)
            return;
        tail->next = nullptr; // cut the ring so the walk below ends
        while (head != nullptr)
        {
            Node *nextNode = head->next;
            delete head;
            head = nextNode;
        }
    }

    // always adds behind the tail - that's the "in" side of FIFO
    void enqueue(int data)
    {
        Node *newNode = new Node(data);
        if (head == nullptr)
        {
            head = tail = newNode;
            newNode->next = newNode;
        }
        else
        {
            tail->next = newNode;
            newNode->next = head; // keep the ring closed
            tail = newNode;
        }
        size++;
    }

    // always removes from the head - the "out" side of FIFO
    void dequeue()
    {
        if (head == nullptr)
            return;
        Node *tempNode = head;
        if (head == tail)
            head = tail = nullptr;
        else
        {
            head = head->next;
            tail->next = head; // ring stays closed after head moves
        }
        cout << "Deleted data : " << tempNode->data << endl;
        delete tempNode;
        size--;
    }

    void display()
    {
        if (head == nullptr)
        {
            cout << "Empty" << endl;
            return;
        }
        Node *tempNode = head;
        do
        {
            cout << tempNode->data << " -> ";
            tempNode = tempNode->next;
        } while (tempNode != head);
        cout << "(back to head)" << endl;
    }

    int front()
    {
        if (head == nullptr)
        {
            cout << "queue empty" << endl;
            return -1;
        }
        return head->data;
    }

    int back()
    {
        if (tail == nullptr)
        {
            cout << "queue empty" << endl;
            return -1;
        }
        return tail->data;
    }

    int getSize() { return size; }

    bool isEmpty() { return head == nullptr; }
};
