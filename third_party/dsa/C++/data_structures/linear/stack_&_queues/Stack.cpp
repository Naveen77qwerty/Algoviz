// LIFO stack on a singly linked list, the C++ twin of Stack.c - head IS
// the top, so push/pop only ever touch the front node and stay O(1). The
// destructor frees whatever is still on the stack.
#include <iostream>
using namespace std;

class Node
{
public:
    int data;
    Node *next;

    Node(int val) : data(val), next(nullptr) {}
};

class Stack
{
private:
    Node *head; // the top

public:
    Stack() : head(nullptr) {}
    // it owns its nodes, so a copy would free them a second time
    Stack(const Stack &) = delete;
    Stack &operator=(const Stack &) = delete;
    ~Stack()
    {
        while (head != nullptr)
        {
            Node *nextNode = head->next;
            delete head;
            head = nextNode;
        }
    }

    void push(int data)
    {
        Node *newNode = new Node(data);
        newNode->next = head; // new node takes over as the top
        head = newNode;
    }

    void pop()
    {
        if (head == nullptr)
            return;
        Node *tempNode = head;
        head = head->next;
        cout << "Deleted value: " << tempNode->data << endl;
        delete tempNode;
    }

    bool isEmpty() { return head == nullptr; }

    int getSize()
    {
        int count = 0;
        for (Node *node = head; node != nullptr; node = node->next)
            count++;
        return count;
    }

    int top()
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
};
