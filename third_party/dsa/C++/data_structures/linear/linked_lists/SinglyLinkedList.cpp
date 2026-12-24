// Singly linked list, but unlike the C version this one keeps a tail
// pointer, so insertLast is O(1) instead of having to walk the whole
// list every time. Head operations are still O(1); anything that needs
// a specific position (insertAt, deleteAt) is still O(n) since a
// singly-linked node can't tell you what's before it.
#include <iostream>
using namespace std;

class Node
{
public:
    int data;
    Node *next;

    Node(int val) : data(val), next(nullptr) {}
};

class SinglyLinkedList
{
private:
    Node *head;
    Node *tail;

public:
    SinglyLinkedList() : head(nullptr), tail(nullptr) {} // Constructor
    // it owns its nodes, so a copy would free them a second time
    SinglyLinkedList(const SinglyLinkedList &) = delete;
    SinglyLinkedList &operator=(const SinglyLinkedList &) = delete;
    ~SinglyLinkedList()
    { // Destrcutor
        // walk the whole list freeing as we go, same pattern the C version uses
        Node *currNode = head;
        while (currNode != nullptr)
        {
            Node *nextNode = currNode->next;
            delete currNode;
            currNode = nextNode;
        }
        head = tail = nullptr;
    }

    void insertFirst(int data)
    {
        Node *newNode = new Node(data);
        newNode->next = head;
        head = newNode;
        if (tail == nullptr) // list was empty, so this node is also the tail
            tail = newNode;
    }

    // tail pointer means we don't have to walk anything here
    void insertLast(int data)
    {
        Node *newNode = new Node(data);
        if (head == nullptr)
        {
            head = tail = newNode;
            return;
        }
        tail->next = newNode;
        tail = newNode;
    }

    void insertAt(int pos, int data)
    {
        if (pos < 0) // the loop below would not run, and it would go in at 1
        {
            cout << "Position out of range" << endl;
            return;
        }
        if (pos == 0)
            return insertFirst(data);

        // walk to the node just before the target position
        Node *tempNode = head;
        for (int i = 0; i < pos - 1 && tempNode != nullptr; i++)
            tempNode = tempNode->next;

        if (tempNode == nullptr)
        {
            cout << "Position out of range" << endl;
            return;
        }

        Node *newNode = new Node(data);
        newNode->next = tempNode->next;
        tempNode->next = newNode;
        if (newNode->next == nullptr) // landed at the end, so we're the new tail
            tail = newNode;
    }

    void insertAfter(int Nodedata, int data)
    {
        if (head == nullptr)
        {
            cout << "Empty Linked List" << endl;
            return;
        }

        Node *tempNode = head;
        while (tempNode != nullptr && tempNode->data != Nodedata)
            tempNode = tempNode->next;

        if (tempNode == nullptr)
        {
            cout << "Node with given data: " << Nodedata << " Not Found" << endl;
            return;
        }

        // made only once there is somewhere to put it, so the early returns above leak nothing
        Node *newNode = new Node(data);

        newNode->next = tempNode->next;
        tempNode->next = newNode;
        if (tempNode == tail) // inserted after the last node, so we're the new tail
            tail = newNode;
    }

    void deleteFirst()
    {
        if (isEmpty())
            return;
        Node *tempNode = head;
        head = head->next;
        if (head == nullptr) // that was the only node, tail would otherwise dangle
            tail = nullptr;
        cout << "Deleted value: " << tempNode->data << endl;
        delete tempNode;
    }

    void deleteLast()
    {
        if (isEmpty())
            return;
        if (head == tail)
        {
            cout << "Deleted value: " << head->data << endl;
            delete head;
            head = tail = nullptr;
            return;
        }

        // singly-linked, so the only way to find tail's predecessor is walking from head
        Node *tempNode = head;
        while (tempNode->next != tail)
            tempNode = tempNode->next;

        cout << "Deleted value: " << tail->data << endl;
        delete tail;
        tempNode->next = nullptr;
        tail = tempNode;
    }

    void deleteAt(int pos)
    {
        if (isEmpty())
        {
            cout << "Empty Linkedlist" << endl;
            return;
        }
        if (pos < 0) // the loop below would not run, and it would delete at 1
        {
            cout << "Position out of range" << endl;
            return;
        }
        if (pos == 0)
            return deleteFirst();

        Node *tempNode = head;
        for (int i = 0; i < pos - 1 && tempNode->next != nullptr; i++)
            tempNode = tempNode->next;

        if (tempNode->next == nullptr)
        {
            cout << "Position out of range" << endl;
            return;
        }

        Node *toDelete = tempNode->next;
        tempNode->next = toDelete->next;
        if (toDelete == tail) // deleted node was the tail, tempNode takes over
            tail = tempNode;
        cout << "Deleted value: " << toDelete->data << endl;
        delete toDelete;
    }

    void deleteKey(int deleteData)
    {
        if (isEmpty())
            return;
        if (head->data == deleteData)
        {
            Node *toDelete = head;
            head = head->next;
            if (head == nullptr) // that was the only node
                tail = nullptr;
            cout << "Deleted value: " << toDelete->data << endl;
            delete toDelete;
            return;
        }

        // trailing-pointer walk so we can relink around whichever node matches
        Node *prev = head;
        Node *toDelete = head->next;
        while (toDelete != nullptr && toDelete->data != deleteData)
        {
            prev = toDelete;
            toDelete = toDelete->next;
        }
        if (toDelete == nullptr)
        {
            cout << "Node with given data: " << deleteData << " Not Found" << endl;
            return;
        }
        prev->next = toDelete->next;
        if (toDelete == tail) // removed node was the tail
            tail = prev;
        cout << "Deleted value: " << toDelete->data << endl;
        delete toDelete;
    }

    int getSize()
    {
        int size = 0;
        Node *tempNode = head;
        while (tempNode != nullptr)
        {
            size++;
            tempNode = tempNode->next;
        }
        return size;
    }
    void traverse()
    {
        Node *tempNode = head;
        while (tempNode != nullptr)
        {
            cout << tempNode->data;
            if (tempNode != nullptr)
                cout << " -> ";
            tempNode = tempNode->next;
        }
        cout << endl;
    }

    void update(int updateValue, int newData)
    {
        Node *tempNode = search(updateValue);
        if (tempNode != nullptr)
        {
            tempNode->data = newData;
            cout << "Value of " << updateValue << " has been updated to " << newData << endl;
        }
        else
        {
            cout << "Value not updated\n";
        }
    }

    Node *search(int searchData)
    {
        if (head == nullptr)
        {
            cout << "Empty Linked List" << endl;
            return nullptr;
        }
        Node *searchNode = head;
        int pos = 0;
        while (searchNode != nullptr)
        {
            if (searchNode->data == searchData)
            {
                cout << "Data " << searchNode->data << " found at position " << pos << endl;
                return searchNode;
            }
            searchNode = searchNode->next;
            pos++;
        }
        cout << "Data Not Found: " << searchData << endl;
        return nullptr;
    }

    int getAtIndex(int index)
    {
        int indexCounter = 0;
        // walk with tempNode, not head - mutating head here would lose the
        // front of the list for good
        Node *tempNode = head;
        while (tempNode != nullptr)
        {
            if (index == indexCounter)
                return tempNode->data;
            tempNode = tempNode->next;
            indexCounter++;
        }
        cout << "Index out of range\n";
        return -1; // sentinel - there's no null equivalent for a plain int
    }

    bool isEmpty() { return head == nullptr; }

    // classic three-pointer reversal: stash next before overwriting it,
    // flip the link backward, slide the window forward. O(n), no extra memory.
    void reverse()
    {
        if (isEmpty())
            return;
        Node *prevNode = nullptr;
        Node *currentNode = head;
        Node *nextNode = nullptr;

        while (currentNode != nullptr)
        {
            nextNode = currentNode->next;
            currentNode->next = prevNode;
            prevNode = currentNode;
            currentNode = nextNode;
        }
        head = prevNode; // prevNode ends up sitting on the old tail
        cout << "Reversed\n";
    }

    Node *copy(Node *headCopy, Node *tailCopy)
    {
        if (headCopy != nullptr)
            cout << "Warning: destination list not empty. Copy append to existing" << endl;

        Node *tempNode = head;
        while (tempNode != nullptr)
        {
            Node *newNode = new Node(tempNode->data);
            // first node just becomes head/tail of the copy, everything after
            // that gets linked on at tailCopy - returning early here (as the
            // old code did) meant only ever the first node got copied
            if (headCopy == nullptr)
            {
                headCopy = tailCopy = newNode;
            }
            else
            {
                tailCopy->next = newNode;
                tailCopy = newNode;
            }
            tempNode = tempNode->next;
        }
        return headCopy;
    }

    // tortoise-and-hare: fast advances two nodes for every one of slow's,
    // so when fast hits the end, slow is sitting in the middle - no need
    // to count the list length up front
    Node *findMiddle()
    {
        if (head == nullptr)
        {
            cout << "List is Empty";
            return nullptr;
        }
        Node *fast = head;
        Node *slow = head;
        while (fast != nullptr && fast->next != nullptr)
        {
            slow = slow->next;
            fast = fast->next->next;
        }
        return slow;
    }
    int first()
    {
        if (isEmpty())
            cout << "Empty LinkedList";
        return head->data;
    }

    int last()
    {
        if (isEmpty())
            cout << "Empty LinkedList";
        return tail->data;
    }
};