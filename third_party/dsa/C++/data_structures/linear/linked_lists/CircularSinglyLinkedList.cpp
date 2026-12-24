// Circular singly linked list - the tail points back at the head instead
// of at nullptr, so you can keep walking round from any node. Keeping a
// tail pointer makes insertFirst and insertLast both O(1) (the tail is
// the node whose next has to change); deleteLast still walks the ring,
// since a singly linked node can't tell you who points at it.
// It mirrors CircularSinglyLinkedList.c, method for method.
#include <iostream>
using namespace std;

class Node
{
public:
    int data;
    Node *next;

    Node(int val) : data(val), next(nullptr) {}
};

class CircularSinglyLinkedList
{
private:
    Node *head;
    Node *tail;
    int size;

public:
    CircularSinglyLinkedList() : head(nullptr), tail(nullptr), size(0) {}

    // it owns its nodes, so a copy would free them a second time
    CircularSinglyLinkedList(const CircularSinglyLinkedList &) = delete;
    CircularSinglyLinkedList &operator=(const CircularSinglyLinkedList &) = delete;
    ~CircularSinglyLinkedList()
    {
        if (head == nullptr)
            return;
        tail->next = nullptr; // cut the ring so the walk below has an end
        Node *currNode = head;
        while (currNode != nullptr)
        {
            Node *nextNode = currNode->next;
            delete currNode;
            currNode = nextNode;
        }
    }

    void insertFirst(int value)
    {
        Node *newNode = new Node(value);
        if (head == nullptr)
        {
            head = tail = newNode;
            newNode->next = newNode; // a ring of one points at itself
        }
        else
        {
            newNode->next = head;
            tail->next = newNode;
            head = newNode;
        }
        size++;
    }

    void insertLast(int value)
    {
        Node *newNode = new Node(value);
        if (head == nullptr)
        {
            head = tail = newNode;
            newNode->next = newNode;
        }
        else
        {
            tail->next = newNode;
            newNode->next = head;
            tail = newNode;
        }
        size++;
    }

    void insertAt(int position, int value)
    {
        if (position < 0 || position > size)
        {
            cout << "Invalid position" << endl;
            return;
        }
        if (position == 0)
            return insertFirst(value);
        if (position == size)
            return insertLast(value);
        Node *tempNode = head;
        for (int i = 0; i < position - 1; i++)
            tempNode = tempNode->next;
        Node *newNode = new Node(value);
        newNode->next = tempNode->next;
        tempNode->next = newNode;
        size++;
    }

    void deleteFirst()
    {
        if (head == nullptr)
            return;
        Node *tempNode = head;
        if (head == tail)
            head = tail = nullptr;
        else
        {
            head = head->next;
            tail->next = head; // keep the ring closed after head moves
        }
        cout << "Deleted value : " << tempNode->data << endl;
        delete tempNode;
        size--;
    }

    void deleteLast()
    {
        if (head == nullptr)
            return;
        Node *tempNode = tail;
        if (head == tail)
            head = tail = nullptr;
        else
        {
            Node *beforeTail = head;
            while (beforeTail->next != tail)
                beforeTail = beforeTail->next;
            tail = beforeTail;
            tail->next = head;
        }
        cout << "Deleted value : " << tempNode->data << endl;
        delete tempNode;
        size--;
    }

    void deleteAt(int position)
    {
        if (head == nullptr)
            return;
        if (position < 0 || position >= size)
        {
            cout << "Invalid position" << endl;
            return;
        }
        if (position == 0)
            return deleteFirst();
        Node *tempNode = head;
        for (int i = 0; i < position - 1; i++)
            tempNode = tempNode->next;
        Node *toDelete = tempNode->next;
        tempNode->next = toDelete->next;
        if (toDelete == tail)
            tail = tempNode;
        cout << "Deleted value : " << toDelete->data << endl;
        delete toDelete;
        size--;
    }

    void isEmpty()
    {
        cout << "List " << (head ? "isn't" : "is") << " empty" << endl;
    }

    // do-while, not while: the stop test is "back at head", which is
    // also true before the first step
    void traverse()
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

    int getSize() { return size; }

    Node *update(int updateVal, int newData)
    {
        Node *tempNode = search(updateVal);
        if (tempNode != nullptr)
            tempNode->data = newData;
        return tempNode;
    }

    Node *search(int searchData)
    {
        if (head == nullptr)
        {
            cout << "Empty" << endl;
            return nullptr;
        }
        int pos = 0;
        Node *tempNode = head;
        do
        {
            if (tempNode->data == searchData)
            {
                cout << "Data " << tempNode->data << " found at position " << pos << endl;
                return tempNode;
            }
            pos++;
            tempNode = tempNode->next;
        } while (tempNode != head);
        cout << "Data " << searchData << " not found" << endl;
        return nullptr;
    }
};
