// Plain singly linked list, no head/tail struct wrapper - functions take
// and return the head pointer directly since insertions/deletions can
// change what the head is. Head insert/delete is O(1); everything that
// has to walk to a position or the end (insertLast, search, deleteLast)
// is O(n) because there's no tail pointer or backward links to shortcut with.
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>


struct Node {
  int data;
  struct Node *next;
};

// declared here because functions above its definition call it
struct Node *search(struct Node *head, int searchData);

struct Node *createNode(int value) {
  struct Node *newNode = (struct Node *)malloc(sizeof(struct Node));
  newNode->data = value;
  newNode->next = NULL;
  return newNode;
}

struct Node *insertFirst(struct Node *head, int value) {
  struct Node *newNode = createNode(value);
  newNode->next = head;
  head = newNode;
  return head;
}

struct Node *insertLast(struct Node *head, int value) {
  struct Node *newNode = createNode(value);
  if (head == NULL)
    return newNode;
  struct Node *tempNode = head;
  while (tempNode->next != NULL)
    tempNode = tempNode->next;
  tempNode->next = newNode;
  return head;
}

struct Node *insertAt(struct Node *head, int position, int value) {
  if (position < 0) {  // the loop below would not run, and it would go in at 1
    printf("Position out of range\n");
    return head;
  }
  if (position == 0)
    return insertFirst(head, value);

  struct Node *tempNode = head;
  for (int i = 0; i < position - 1 && tempNode != NULL; i++)
    tempNode = tempNode->next;

  if (tempNode == NULL) {
    printf("Position out of range\n");
    return head;
  }

  struct Node *newNode = createNode(value);
  newNode->next = tempNode->next;
  tempNode->next = newNode;
  return head;
}

struct Node *insertAfter(struct Node *head, int NodeData, int data) {
  struct Node *newNode = createNode(data);
  if (head == NULL) {
    return newNode;
  }
  struct Node *tempNode = head;
  while (tempNode != NULL && tempNode->data != NodeData) {
    tempNode = tempNode->next;
  }
  if (tempNode == NULL) {
    printf("Node with given data: %d not found\n", NodeData);
    return head;
  }
  newNode->next = tempNode->next;
  tempNode->next = newNode;
  return head;
}

struct Node *deleteFirst(struct Node *head) {
  if (head == NULL)
    return NULL;

  struct Node *tempNode = head;
  head = head->next;
  printf("Deleted value: %d\n", tempNode->data);
  free(tempNode);
  return head;
}

struct Node *deleteLast(struct Node *head) {
  if (head == NULL)
    return NULL;
  if (head->next == NULL) {
    printf("Deleted value: %d\n", head->data);
    free(head);
    return NULL;
  }
  // no tail pointer to jump to, so walk until tempNode is the
  // second-to-last node (the one whose next we need to NULL out)
  struct Node *tempNode = head;
  while (tempNode->next->next != NULL)
    tempNode = tempNode->next;
  printf("Deleted value: %d\n", tempNode->next->data);
  free(tempNode->next);
  tempNode->next = NULL;
  return head;
}

struct Node *deleteAt(struct Node *head, int position) {
  if (head == NULL)
    return NULL;
  if (position < 0) {  // the loop below would not run, and it would delete at 1
    printf("Position out of range\n");
    return head;
  }
  if (position == 0)
    return deleteFirst(head);

  struct Node *tempNode = head;
  for (int i = 0; i < position - 1 && tempNode->next != NULL; i++)
    tempNode = tempNode->next;

  if (tempNode->next == NULL) {
    printf("Position out of range\n");
    return head;
  }

  struct Node *toDelete = tempNode->next;
  tempNode->next = tempNode->next->next;
  printf("Deleted value: %d\n", toDelete->data);
  free(toDelete);
  return head;
}

struct Node *deleteKey(struct Node *head, int deleteData) {
  if (head == NULL)
    return NULL;
  if (head->data == deleteData) {
    struct Node *tempNode = head;
    head = head->next;
    printf("Deleted value: %d\n", tempNode->data);
    free(tempNode);
    return head;
  }

  // trailing pointer trick - keep one node behind so when we find the
  // match we can still relink around it
  struct Node *prev = head;
  struct Node *toDelete = head->next;

  while (toDelete != NULL && toDelete->data != deleteData) {
    prev = toDelete;
    toDelete = toDelete->next;
  }
  if (toDelete == NULL) {
    printf("Node with given data: %d not found\n", deleteData);
    return head;
  }
  prev->next = toDelete->next;
  printf("Deleted value: %d\n", toDelete->data);
  free(toDelete);
  return head;
}

int getSize(struct Node *head) {
  int count = 0;
  while (head != NULL) {
    count++;
    head = head->next;
  }
  return count;
}

void traverse(struct Node *head) {
  while (head != NULL) {
    printf("%d -> ", head->data);
    head = head->next;
  }
  printf("NULL\n");
}

struct Node *update(struct Node *head, int updateValue, int newData) {
  struct Node *tempNode = search(head, updateValue);
  if (tempNode != NULL) {
    tempNode->data = newData;
    return tempNode;
  }
  return NULL;
}

struct Node *search(struct Node *head, int searchData) {
  if (head == NULL) {
    printf("Empty\n");
    return NULL;
  }
  struct Node *tempNode = head;
  int pos = 0;
  while (tempNode != NULL) {
    if (tempNode->data == searchData) {
      printf("Data %d found at position %d\n", tempNode->data, pos);
      return tempNode;
    }
    tempNode = tempNode->next;
    pos++;
  }
  printf("Data %d not found\n", searchData);
  return NULL;
}

int getAtIndex(struct Node *head, int index) {
  int indexCounter = 0;
  while (head != NULL) {
    if (index == indexCounter)
      return head->data;
    head = head->next;
    indexCounter++;
  }
  printf("Index out of range\n");
  return -1;
}

bool isEmpty(struct Node *head) { return head == NULL; }

struct Node *reverse(struct Node *head) {
  if (head == NULL)
    return NULL;
  // three-pointer walk: stash next before we overwrite it, flip the
  // link backward, then step both prev and current forward
  struct Node *prevNode = NULL;
  struct Node *currentNode = head;
  struct Node *nextNode = NULL;

  while (currentNode != NULL) {
    nextNode = currentNode->next;
    currentNode->next = prevNode;
    prevNode = currentNode;
    currentNode = nextNode;
  }
  head = prevNode;  // prevNode is sitting on the old tail once the loop ends
  return head;
}

int last(struct Node *head) {
  if (head == NULL) {
    printf("List empty\n");
    return -1;
  }
  while (head->next != NULL)
    head = head->next;
  return head->data;
}

struct Node *copy(struct Node *head, struct Node *headCopy) {
  if (headCopy != NULL) {
    printf("Warning: destination list not empty. Copy may append to existing "
           "list.\n");
  }
  struct Node *tempNode = head;
  while (tempNode != NULL) {
    headCopy = insertLast(headCopy, tempNode->data);
    tempNode = tempNode->next;
  }
  return headCopy;
}

// tortoise-and-hare: fast moves two steps for every one of slow's, so
// by the time fast falls off the end, slow is sitting right in the
// middle - no need to know the length up front
struct Node *findMiddle(struct Node *head) {
  if (head == NULL) {
    printf("List is empty\n");
    return NULL;
  }
  struct Node *fast = head;
  struct Node *slow = head;
  while (fast != NULL && fast->next != NULL) {
    slow = slow->next;
    fast = fast->next->next;
  }
  return slow;
}

// frees every node, front to back
void freeList(struct Node *head) {
  while (head != NULL) {
    struct Node *next = head->next;
    free(head);
    head = next;
  }
}
