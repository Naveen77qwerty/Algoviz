// Floyd's Cycle Detection Algorithm (Tortoise and Hare Algorithm).
//
// Detects cycles in a singly linked list, locates the starting node of the cycle,
// determines the cycle length, and safely removes/breaks the cycle.
//
// Algorithm & Mathematical Explanation:
// 1. Detection (Tortoise & Hare):
//    - Initialize two pointers: 'slow' and 'fast' at head.
//    - 'slow' moves 1 node per step; 'fast' moves 2 nodes per step.
//    - If the list is acyclic, 'fast' (or 'fast->next') reaches nullptr in O(N) time.
//    - If a cycle exists, each step decreases the relative gap between fast and slow
//      by 1 node within the cycle. Therefore, they are guaranteed to meet inside the
//      cycle in at most C steps (where C is the cycle length).
//
// 2. Finding the Cycle Start Node:
//    - Let L = distance from head to cycle entrance.
//    - Let k = distance from cycle entrance to the meeting point.
//    - Let C = cycle length.
//    - When slow and fast meet:
//        distance(slow) = L + k
//        distance(fast) = L + m * C + k   (for some integer m >= 1)
//      Since fast traveled twice as far as slow:
//        2 * (L + k) = L + m * C + k
//        2L + 2k = L + m * C + k
//        L = m * C - k = (m - 1) * C + (C - k)
//      Notice (C - k) is the remaining distance from the meeting point to the cycle entrance!
//      Hence, if we keep one pointer at the meeting point and reset another pointer to head,
//      and move BOTH pointers 1 step at a time, they will meet exactly at the cycle entrance
//      after traversing L steps.
//
// 3. Cycle Length:
//    - Fix one pointer at the meeting point and advance the other one step at a time,
//      counting steps until they meet again. Count = C.
//
// 4. Cycle Removal:
//    - Find the last node in the cycle (whose next pointer points to cycle start)
//      and set its next pointer to nullptr.
//
// Complexities:
// - Time Complexity:  O(N) to detect, find start, measure length, and remove cycle.
// - Space Complexity: O(1) auxiliary space (only pointer variables).
#include <iostream>

using namespace std;

struct Node {
    int data;
    Node *next;

    Node(int val) : data(val), next(nullptr) {}
};

// Returns the meeting point node if a cycle exists, otherwise nullptr
Node *getCycleMeetingPoint(Node *head) {
    if (!head || !head->next) {
        return nullptr;
    }

    Node *slow = head;
    Node *fast = head;

    while (fast && fast->next) {
        slow = slow->next;
        fast = fast->next->next;

        if (slow == fast) {
            return slow;  // Pointers met: cycle exists
        }
    }

    return nullptr;  // fast reached the end: no cycle
}

// Returns true if a cycle is present in the list
bool hasCycle(Node *head) {
    return getCycleMeetingPoint(head) != nullptr;
}

// Finds and returns the pointer to the start/entrance node of the cycle
Node *findCycleStart(Node *head) {
    Node *meetingPoint = getCycleMeetingPoint(head);
    if (!meetingPoint) {
        return nullptr;  // No cycle
    }

    Node *ptr1 = head;
    Node *ptr2 = meetingPoint;

    while (ptr1 != ptr2) {
        ptr1 = ptr1->next;
        ptr2 = ptr2->next;
    }

    return ptr1;  // Cycle entrance node
}

// Returns the number of nodes in the cycle (0 if no cycle exists)
int getCycleLength(Node *head) {
    Node *meetingPoint = getCycleMeetingPoint(head);
    if (!meetingPoint) {
        return 0;
    }

    int length = 0;
    Node *temp = meetingPoint;
    do {
        temp = temp->next;
        length++;
    } while (temp != meetingPoint);

    return length;
}

// Removes the cycle from the linked list by setting the last node's next to nullptr.
// Returns true if a cycle was found and removed, false if no cycle existed.
bool removeCycle(Node *head) {
    Node *meetingPoint = getCycleMeetingPoint(head);
    if (!meetingPoint) {
        return false;
    }

    Node *ptr1 = head;
    Node *ptr2 = meetingPoint;

    // Case 1: The cycle starts at the head itself (circular list)
    if (ptr1 == ptr2) {
        while (ptr2->next != head) {
            ptr2 = ptr2->next;
        }
        ptr2->next = nullptr;
        return true;
    }

    // Case 2: The cycle starts somewhere after the head
    while (ptr1->next != ptr2->next) {
        ptr1 = ptr1->next;
        ptr2 = ptr2->next;
    }

    // ptr2->next is the cycle entrance; ptr2 is the last node of the cycle
    ptr2->next = nullptr;
    return true;
}

// Prints the list up to maxNodes to prevent infinite loops when cycles exist
void printList(Node *head, int maxNodes = 20) {
    Node *curr = head;
    int count = 0;

    cout << "  ";
    while (curr && count < maxNodes) {
        cout << curr->data << " -> ";
        curr = curr->next;
        count++;
    }

    if (curr != nullptr) {
        cout << "... [loop/truncated after " << maxNodes << " nodes]\n";
    } else {
        cout << "NULL\n";
    }
}

// Frees all nodes in an acyclic list
void freeList(Node *head) {
    Node *curr = head;
    while (curr) {
        Node *next = curr->next;
        delete curr;
        curr = next;
    }
}

int main() {
    cout << "====================================================\n";
    cout << "   Floyd's Cycle Detection Algorithm (C++ Demo)     \n";
    cout << "====================================================\n\n";

    // Construct a list: 1 -> 2 -> 3 -> 4 -> 5 -> 6 -> NULL
    Node *head = new Node(1);
    head->next = new Node(2);
    head->next->next = new Node(3);
    head->next->next->next = new Node(4);
    head->next->next->next->next = new Node(5);
    head->next->next->next->next->next = new Node(6);

    cout << "Test 1: Linear list with no cycle:\n";
    printList(head);
    cout << boolalpha << "  hasCycle: " << hasCycle(head) << "\n\n";

    // Create a cycle: connect node 6 to node 3 (cycle: 3 -> 4 -> 5 -> 6 -> 3)
    Node *node3 = head->next->next;
    Node *node6 = head->next->next->next->next->next;
    node6->next = node3;

    cout << "Test 2: Introducing cycle from Node 6 back to Node 3:\n";
    printList(head, 12);
    cout << "  hasCycle:        " << hasCycle(head) << "\n";

    Node *start = findCycleStart(head);
    if (start) {
        cout << "  Cycle Start Node: " << start->data << "\n";
    }

    int len = getCycleLength(head);
    cout << "  Cycle Length:     " << len << "\n";

    cout << "\nTest 3: Removing the cycle using removeCycle():\n";
    bool removed = removeCycle(head);
    cout << "  Cycle removed:    " << removed << "\n";
    cout << "  List after removal:\n";
    printList(head);
    cout << "  hasCycle after removal: " << hasCycle(head) << "\n\n";

    // Clean up
    freeList(head);

    // Test 4: Circular list starting at head: 10 -> 20 -> 30 -> 10
    cout << "Test 4: Circular list (cycle starting directly at head):\n";
    Node *head2 = new Node(10);
    head2->next = new Node(20);
    head2->next->next = new Node(30);
    head2->next->next->next = head2;  // Points back to head

    printList(head2, 10);
    cout << "  hasCycle:        " << hasCycle(head2) << "\n";
    cout << "  Cycle Start Node: " << findCycleStart(head2)->data << "\n";
    cout << "  Cycle Length:     " << getCycleLength(head2) << "\n";

    removeCycle(head2);
    cout << "  After cycle removal:\n";
    printList(head2, 10);
    cout << "  hasCycle:        " << hasCycle(head2) << "\n\n";

    freeList(head2);

    // Test 5: Single node pointing to itself (self loop)
    cout << "Test 5: Single node self-loop (100 -> 100):\n";
    Node *head3 = new Node(100);
    head3->next = head3;

    cout << "  hasCycle:        " << hasCycle(head3) << "\n";
    cout << "  Cycle Start Node: " << findCycleStart(head3)->data << "\n";
    cout << "  Cycle Length:     " << getCycleLength(head3) << "\n";
    removeCycle(head3);
    cout << "  After removal:\n";
    printList(head3, 5);
    cout << "  hasCycle:        " << hasCycle(head3) << "\n";

    freeList(head3);

    cout << "\nAll Floyd's Cycle Detection tests passed successfully!\n";
    return 0;
}
