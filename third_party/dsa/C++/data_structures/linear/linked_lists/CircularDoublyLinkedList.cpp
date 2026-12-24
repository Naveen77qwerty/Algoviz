// Circular doubly linked list - like a regular doubly linked list except
// the tail wraps back around to the head (and vice versa), so there's no
// nullptr terminator to walk off of. Every insert/delete has to keep both
// wrap-around links consistent. Insert/delete at head or tail are O(1);
// by position or by key are O(n).
// It mirrors CircularDoublyLinkedList.c, method for method.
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

class CircularDoublyLinkedList
{
private:
    Node *head;
    Node *tail;
    int size;

    // unhook a node from the middle of the ring: its neighbours point
    // past it, in both directions
    void unlink(Node *node)
    {
        node->prev->next = node->next;
        node->next->prev = node->prev;
    }

public:
    CircularDoublyLinkedList() : head(nullptr), tail(nullptr), size(0) {}

    // it owns its nodes, so a copy would free them a second time
    CircularDoublyLinkedList(const CircularDoublyLinkedList &) = delete;
    CircularDoublyLinkedList &operator=(const CircularDoublyLinkedList &) = delete;
    ~CircularDoublyLinkedList()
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
            newNode->next = newNode->prev = newNode;
        }
        else
        {
            newNode->next = head;
            newNode->prev = tail;
            tail->next = newNode;
            head->prev = newNode;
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
            newNode->next = newNode->prev = newNode;
        }
        else
        {
            newNode->prev = tail;
            newNode->next = head;
            tail->next = newNode;
            head->prev = newNode;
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
        newNode->prev = tempNode;
        tempNode->next->prev = newNode;
        tempNode->next = newNode;
        size++;
    }

    void deleteFirst()
    {
        if (head == nullptr)
            return;
        Node *tempNode = head;
        cout << "Deleted value : " << tempNode->data << endl;
        if (head == tail)
            head = tail = nullptr;
        else
        {
            head = head->next;
            unlink(tempNode);
        }
        delete tempNode;
        size--;
    }

    void deleteLast()
    {
        if (head == nullptr)
            return;
        Node *tempNode = tail;
        cout << "Deleted value : " << tempNode->data << endl;
        if (head == tail)
            head = tail = nullptr;
        else
        {
            tail = tail->prev;
            unlink(tempNode);
        }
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
        Node *toDelete = head;
        for (int i = 0; i < position; i++)
            toDelete = toDelete->next;
        cout << "Deleted: " << toDelete->data << endl;
        if (toDelete == tail)
            tail = toDelete->prev;
        unlink(toDelete);
        delete toDelete;
        size--;
    }

    void deleteKey(int deleteData)
    {
        if (head == nullptr)
            return;
        Node *tempNode = head;
        do
        {
            if (tempNode->data == deleteData)
            {
                if (tempNode == head && tempNode == tail)
                {
                    cout << "Deleted value: " << tempNode->data << endl;
                    delete tempNode;
                    head = tail = nullptr;
                    size--;
                }
                else if (tempNode == head)
                    deleteFirst();
                else if (tempNode == tail)
                    deleteLast();
                else
                {
                    unlink(tempNode);
                    cout << "Deleted value: " << tempNode->data << endl;
                    delete tempNode;
                    size--;
                }
                return;
            }
            tempNode = tempNode->next;
        } while (tempNode != head);
        cout << "Node with given data: " << deleteData << " not found" << endl;
    }

    void traverseForward()
    {
        if (head == nullptr)
        {
            cout << "Empty" << endl;
            return;
        }
        Node *tempNode = head;
        do
        {
            cout << tempNode->data << " <-> ";
            tempNode = tempNode->next;
        } while (tempNode != head);
        cout << "(back to head)" << endl;
    }

    void traverseBackward()
    {
        if (head == nullptr)
        {
            cout << "Empty" << endl;
            return;
        }
        Node *tempNode = tail;
        do
        {
            cout << tempNode->data << " <-> ";
            tempNode = tempNode->prev;
        } while (tempNode != tail);
        cout << "(back to tail)" << endl;
    }

    bool isEmpty() { return head == nullptr; }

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

    int getSize() { return size; }

    // swap every node's prev and next, then swap head and tail
    void reverse()
    {
        if (head == nullptr)
        {
            cout << "Empty List" << endl;
            return;
        }
        Node *current = head;
        do
        {
            Node *tempNode = current->prev;
            current->prev = current->next;
            current->next = tempNode;
            current = current->prev; // "prev" is now the old "next", so this still moves forward
        } while (current != head);
        Node *oldHead = head;
        head = tail;
        tail = oldHead;
    }
};
