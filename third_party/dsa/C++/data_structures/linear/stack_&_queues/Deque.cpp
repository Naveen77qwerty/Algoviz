// Double-ended queue on a doubly linked list, the C++ twin of Deque.c.
// Front and Rear pointers plus prev links make every operation at either
// end O(1). When the last node goes, both ends are reset together.
#include <iostream>
using namespace std;

class Node
{
public:
    int data;
    Node *next;
    Node *prev;

    Node(int val) : data(val), next(nullptr), prev(nullptr) {}
};

class Deque
{
private:
    Node *Front;
    Node *Rear;
    int size;

public:
    Deque() : Front(nullptr), Rear(nullptr), size(0) {}
    // it owns its nodes, so a copy would free them a second time
    Deque(const Deque &) = delete;
    Deque &operator=(const Deque &) = delete;
    ~Deque()
    {
        while (Front != nullptr)
        {
            Node *nextNode = Front->next;
            delete Front;
            Front = nextNode;
        }
    }

    void insertFront(int data)
    {
        Node *newNode = new Node(data);
        if (Front == nullptr)
            Front = Rear = newNode;
        else
        {
            newNode->next = Front;
            Front->prev = newNode;
            Front = newNode;
        }
        size++;
    }

    void insertRear(int data)
    {
        Node *newNode = new Node(data);
        if (Front == nullptr)
            Front = Rear = newNode;
        else
        {
            Rear->next = newNode;
            newNode->prev = Rear;
            Rear = newNode;
        }
        size++;
    }

    void deleteFront()
    {
        if (Front == nullptr)
        {
            cout << "Deque is empty" << endl;
            return;
        }
        Node *tempNode = Front;
        Front = Front->next;
        // a new front must not point back at the freed node; no new front
        // means the deque is empty, so Rear goes too
        if (Front != nullptr)
            Front->prev = nullptr;
        else
            Rear = nullptr;
        cout << "Deleted value: " << tempNode->data << endl;
        delete tempNode;
        size--;
    }

    void deleteRear()
    {
        if (Front == nullptr)
        {
            cout << "Deque is empty" << endl;
            return;
        }
        Node *tempNode = Rear;
        Rear = Rear->prev;
        // mirror of deleteFront
        if (Rear != nullptr)
            Rear->next = nullptr;
        else
            Front = nullptr;
        cout << "Deleted value: " << tempNode->data << endl;
        delete tempNode;
        size--;
    }

    void traverseForward()
    {
        for (Node *node = Front; node != nullptr; node = node->next)
            cout << node->data << " <-> ";
        cout << "NULL" << endl;
    }

    void traverseBackward()
    {
        for (Node *node = Rear; node != nullptr; node = node->prev)
            cout << node->data << " <-> ";
        cout << "NULL" << endl;
    }

    int getSize() { return size; }

    int getfront()
    {
        if (Front == nullptr)
        {
            cout << "List empty" << endl;
            return -1;
        }
        return Front->data;
    }

    int getRear()
    {
        if (Rear == nullptr)
        {
            cout << "List empty" << endl;
            return -1;
        }
        return Rear->data;
    }

    bool isEmpty() { return Front == nullptr; }
};
