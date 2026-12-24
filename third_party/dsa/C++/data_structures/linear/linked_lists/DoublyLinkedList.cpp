// Doubly linked list - each node points both ways so, unlike the singly
// linked version, you could walk backward from tail or delete a node in
// O(1) once you're holding a pointer to it (no need to track a "prev" by
// hand). It mirrors DoublyLinkedList.c, method for method.
#include <iostream>
using namespace std;

class Node {
public:
    int data;
    Node *prev;
    Node *next;
    Node(int val) : data(val), prev(nullptr), next(nullptr) {}
};

class DoublyLinkedList
{
private:
    Node *head;
    Node *tail;
    int size;
public:
    DoublyLinkedList() : head(nullptr), tail(nullptr), size(0) {} // constrcutor
    // it owns its nodes, so a copy would free them a second time
    DoublyLinkedList(const DoublyLinkedList &) = delete;
    DoublyLinkedList &operator=(const DoublyLinkedList &) = delete;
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

    // wire the new node in as the head, fixing the old head's prev
    // pointer (or setting tail too if the list was empty)
    void insertFirst(int data) {
        Node *newNode = new Node(data);
        if (head == nullptr)
            head = tail = newNode;
        else {
            newNode->next = head;
            head->prev = newNode;
            head = newNode;
        }
        size++;
    }

    // same idea as insertFirst but off the tail end
    void insertLast(int data) {
        Node *newNode = new Node(data);
        if (tail == nullptr)
            head = tail = newNode;
        else {
            newNode->prev = tail;
            tail->next = newNode;
            tail = newNode;
        }
        size++;
    }

    void insertAfter(int afterValue, int data) {
        Node *target = search(afterValue);
        if (target == nullptr) {
            cout << "Value " << afterValue << " not found" << endl;
            return;
        }
        if (target == tail)
            return insertLast(data);
        Node *newNode = new Node(data);
        newNode->next = target->next;
        newNode->prev = target;
        target->next->prev = newNode;
        target->next = newNode;
        size++;
    }

    // positional insert - the extra prev link is fixed up on both sides
    // of the new node
    void insertAt(int position, int data) {
        if (position < 0 || position > size) {
            cout << "Invalid position" << endl;
            return;
        }
        if (position == 0)
            return insertFirst(data);
        if (position == size)
            return insertLast(data);
        Node *tempNode = head;
        for (int i = 0; i < position - 1; i++)
            tempNode = tempNode->next;
        Node *newNode = new Node(data);
        newNode->next = tempNode->next;
        newNode->prev = tempNode;
        tempNode->next->prev = newNode;
        tempNode->next = newNode;
        size++;
    }

    void deleteFirst() {
        if (head == nullptr)
            return;
        Node *tempNode = head;
        if (head == tail)
            head = tail = nullptr;
        else {
            head = head->next;
            head->prev = nullptr;
        }
        cout << "Deleted value: " << tempNode->data << endl;
        delete tempNode;
        size--;
    }

    void deleteLast() {
        if (tail == nullptr)
            return;
        Node *tempNode = tail;
        if (head == tail)
            head = tail = nullptr;
        else {
            tail = tail->prev;
            tail->next = nullptr;
        }
        cout << "Deleted value: " << tempNode->data << endl;
        delete tempNode;
        size--;
    }

    void deleteAt(int position) {
        if (position < 0 || position >= size) {
            cout << "Invalid position" << endl;
            return;
        }
        if (position == 0)
            return deleteFirst();
        if (position == size - 1)
            return deleteLast();
        Node *tempNode = head;
        for (int i = 0; i < position; i++)
            tempNode = tempNode->next;
        // prev pointer means the node can unhook itself, no trailing pointer needed
        tempNode->prev->next = tempNode->next;
        tempNode->next->prev = tempNode->prev;
        cout << "Deleted value: " << tempNode->data << endl;
        delete tempNode;
        size--;
    }

    void deleteKey(int data) {
        if (head == nullptr)
            return;
        if (head->data == data)
            return deleteFirst();
        Node *tempNode = head;
        while (tempNode != nullptr && tempNode->data != data)
            tempNode = tempNode->next;
        if (tempNode == nullptr) {
            cout << "Data not found" << endl;
            return;
        }
        if (tempNode == tail)
            return deleteLast();
        tempNode->prev->next = tempNode->next;
        tempNode->next->prev = tempNode->prev;
        cout << "Deleted value: " << tempNode->data << endl;
        delete tempNode;
        size--;
    }

    Node *search(int value) {
        if (head == nullptr) {
            cout << "Empty" << endl;
            return nullptr;
        }
        int pos = 0;
        for (Node *tempNode = head; tempNode != nullptr; tempNode = tempNode->next, pos++) {
            if (tempNode->data == value) {
                cout << "Data " << tempNode->data << " found at position " << pos << endl;
                return tempNode;
            }
        }
        cout << "Data " << value << " not found" << endl;
        return nullptr;
    }

    void update(int oldValue, int newValue) {
        Node *tempNode = search(oldValue);
        if (tempNode != nullptr)
            tempNode->data = newValue;
    }

    // swap every node's prev and next, then swap head and tail
    void reverse() {
        Node *curr = head;
        while (curr != nullptr) {
            Node *tempNode = curr->prev;
            curr->prev = curr->next;
            curr->next = tempNode;
            curr = curr->prev; // this is the old "next", direction of travel unchanged
        }
        Node *oldHead = head;
        head = tail;
        tail = oldHead;
    }

    // append every value, in order, onto copyList (which should start empty)
    void copy(DoublyLinkedList &copyList) {
        for (Node *tempNode = head; tempNode != nullptr; tempNode = tempNode->next)
            copyList.insertLast(tempNode->data);
    }

    void traverseForward() {
        for (Node *tempNode = head; tempNode != nullptr; tempNode = tempNode->next)
            cout << tempNode->data << " <-> ";
        cout << "NULL" << endl;
    }

    void traverseBackward() {
        for (Node *tempNode = tail; tempNode != nullptr; tempNode = tempNode->prev)
            cout << tempNode->data << " <-> ";
        cout << "NULL" << endl;
    }

    bool isEmpty() { return head == nullptr; }

    int getSize() { return size; }
};
