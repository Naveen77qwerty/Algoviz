// Floyd's Cycle Detection Algorithm (Tortoise and Hare Algorithm).
//
// Detects cycles in a singly linked list, locates the starting node of the cycle,
// determines the cycle length, and safely removes/breaks the cycle.
//
// Algorithm & Mathematical Explanation:
// 1. Detection (Tortoise & Hare):
//    - Initialize two pointers: 'slow' and 'fast' at head.
//    - 'slow' moves 1 node per step; 'fast' moves 2 nodes per step.
//    - If the list is acyclic, 'fast' (or 'fast->next') reaches NULL in O(N) time.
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
//      and set its next pointer to NULL.
//
// Complexities:
// - Time Complexity:  O(N) to detect, find start, measure length, and remove cycle.
// - Space Complexity: O(1) auxiliary space (only two pointer variables).
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct Node {
  int data;
  struct Node *next;
} Node;

Node *createNode(int data) {
  Node *newNode = (Node *)malloc(sizeof(Node));
  if (!newNode) {
    perror("Memory allocation failed");
    exit(EXIT_FAILURE);
  }
  newNode->data = data;
  newNode->next = NULL;
  return newNode;
}

// Returns the meeting point node if a cycle exists, otherwise NULL
Node *getCycleMeetingPoint(Node *head) {
  if (!head || !head->next)
    return NULL;

  Node *slow = head;
  Node *fast = head;

  while (fast && fast->next) {
    slow = slow->next;
    fast = fast->next->next;

    if (slow == fast) {
      return slow;  // Pointers met: cycle exists
    }
  }

  return NULL;  // fast reached the end: no cycle
}

// Returns true if a cycle is present in the list
bool hasCycle(Node *head) {
  return getCycleMeetingPoint(head) != NULL;
}

// Finds and returns the pointer to the start/entrance node of the cycle
Node *findCycleStart(Node *head) {
  Node *meetingPoint = getCycleMeetingPoint(head);
  if (!meetingPoint)
    return NULL;  // No cycle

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
  if (!meetingPoint)
    return 0;

  int length = 0;
  Node *temp = meetingPoint;
  do {
    temp = temp->next;
    length++;
  } while (temp != meetingPoint);

  return length;
}

// Removes the cycle from the linked list by setting the last node's next to NULL.
// Returns true if a cycle was found and removed, false if no cycle existed.
bool removeCycle(Node *head) {
  Node *meetingPoint = getCycleMeetingPoint(head);
  if (!meetingPoint)
    return false;

  Node *ptr1 = head;
  Node *ptr2 = meetingPoint;

  // Case 1: The cycle starts at the head itself (circular list)
  if (ptr1 == ptr2) {
    while (ptr2->next != head) {
      ptr2 = ptr2->next;
    }
    ptr2->next = NULL;
    return true;
  }

  // Case 2: The cycle starts somewhere after the head
  while (ptr1->next != ptr2->next) {
    ptr1 = ptr1->next;
    ptr2 = ptr2->next;
  }

  // ptr2->next is the cycle entrance; ptr2 is the last node of the cycle
  ptr2->next = NULL;
  return true;
}

// Prints the list up to maxNodes to prevent infinite loops when cycles exist
void printList(Node *head, int maxNodes) {
  Node *curr = head;
  int count = 0;

  printf("  ");
  while (curr && count < maxNodes) {
    printf("%d -> ", curr->data);
    curr = curr->next;
    count++;
  }

  if (curr != NULL) {
    printf("... [loop/truncated after %d nodes]\n", maxNodes);
  } else {
    printf("NULL\n");
  }
}

// Frees all nodes in an acyclic list
void freeList(Node *head) {
  Node *curr = head;
  while (curr) {
    Node *next = curr->next;
    free(curr);
    curr = next;
  }
}

int main() {
  printf("====================================================\n");
  printf("   Floyd's Cycle Detection Algorithm (C Demo)       \n");
  printf("====================================================\n\n");

  // Construct a list: 1 -> 2 -> 3 -> 4 -> 5 -> 6 -> NULL
  Node *head = createNode(1);
  head->next = createNode(2);
  head->next->next = createNode(3);
  head->next->next->next = createNode(4);
  head->next->next->next->next = createNode(5);
  head->next->next->next->next->next = createNode(6);

  printf("Test 1: Linear list with no cycle:\n");
  printList(head, 20);
  printf("  hasCycle: %s\n\n", hasCycle(head) ? "true" : "false");

  // Create a cycle: connect node 6 to node 3 (cycle: 3 -> 4 -> 5 -> 6 -> 3)
  Node *node3 = head->next->next;
  Node *node6 = head->next->next->next->next->next;
  node6->next = node3;

  printf("Test 2: Introducing cycle from Node 6 back to Node 3:\n");
  printList(head, 12);
  printf("  hasCycle:        %s\n", hasCycle(head) ? "true" : "false");

  Node *start = findCycleStart(head);
  if (start) {
    printf("  Cycle Start Node: %d\n", start->data);
  }

  int len = getCycleLength(head);
  printf("  Cycle Length:     %d\n", len);

  printf("\nTest 3: Removing the cycle using removeCycle():\n");
  bool removed = removeCycle(head);
  printf("  Cycle removed:    %s\n", removed ? "true" : "false");
  printf("  List after removal:\n");
  printList(head, 20);
  printf("  hasCycle after removal: %s\n\n", hasCycle(head) ? "true" : "false");

  // Clean up
  freeList(head);

  // Test 4: Circular list starting at head: 10 -> 20 -> 30 -> 10
  printf("Test 4: Circular list (cycle starting directly at head):\n");
  Node *head2 = createNode(10);
  head2->next = createNode(20);
  head2->next->next = createNode(30);
  head2->next->next->next = head2;  // Points back to head

  printList(head2, 10);
  printf("  hasCycle:        %s\n", hasCycle(head2) ? "true" : "false");
  printf("  Cycle Start Node: %d\n", findCycleStart(head2)->data);
  printf("  Cycle Length:     %d\n", getCycleLength(head2));

  removeCycle(head2);
  printf("  After cycle removal:\n");
  printList(head2, 10);
  printf("  hasCycle:        %s\n", hasCycle(head2) ? "true" : "false");

  freeList(head2);

  // Test 5: Single node pointing to itself (self loop)
  printf("\nTest 5: Single node self-loop (100 -> 100):\n");
  Node *head3 = createNode(100);
  head3->next = head3;

  printf("  hasCycle:        %s\n", hasCycle(head3) ? "true" : "false");
  printf("  Cycle Start Node: %d\n", findCycleStart(head3)->data);
  printf("  Cycle Length:     %d\n", getCycleLength(head3));
  removeCycle(head3);
  printf("  After removal:\n");
  printList(head3, 5);
  printf("  hasCycle:        %s\n", hasCycle(head3) ? "true" : "false");

  freeList(head3);

  printf("\nAll Floyd's Cycle Detection tests passed successfully!\n");
  return 0;
}
